/* Copyright (c) 2026 The reone project contributors */

// Game's co-op seams (eval/spec/coop_net.md): the client tick, the harness
// commands, and starting a session from the command line.

#include "reone/game/game.h"

#include <cctype>
#include <cstdio>
#include <map>

#include <boost/algorithm/string.hpp>
#include <boost/json.hpp>

#include "reone/game/coopsession.h"
#include "reone/game/script/runner.h"
#include "reone/net/bytes.h"
#include "reone/net/fingerprint.h"
#include "reone/scene/graph.h"
#include "reone/scene/graphs.h"
#include "reone/system/logutil.h"
#include "reone/system/randomutil.h"

namespace reone {

namespace game {

void Game::setCoopSession(std::shared_ptr<CoopSession> session) {
    _coop = std::move(session);
}

void Game::tickCoopClient(float dt) {
    // No scripts, no actions, no combat, no dice: the host decides. What is
    // left is what a viewer needs: screens, module loads the host started,
    // the replicated state for this tick, and model animation.
    updateCameraType();
    processPendingScreens();
    if (!_nextModule.empty()) {
        loadNextModule();
    }
    {
        // Presentation layers the client runs itself: the conversation's own
        // fade layer (the host's global fade arrives in the snapshots).
        GameplayRandomForbidden fade;
        _dialogFade.update(dt);
    }
    _coop->clientTick(dt);
    if (!_movie && getActiveCamera()) {
        auto &sceneGraph = _services.scene.graphs.get(kSceneMain);
        // The host's tactical pause freezes the scene here too.
        sceneGraph.setUpdateRoots(!_paused);
        sceneGraph.updateModelRoots(dt);
    }
}

namespace {

std::string compact(const boost::json::value &value) {
    return boost::json::serialize(value);
}

float parseFloat(const ConsoleArgs &args, size_t index, const char *name) {
    auto value = args.get<float>(index);
    if (!value) {
        throw std::runtime_error(std::string("expected a number for ") + name);
    }
    return *value;
}

} // namespace

void Game::initCoopConsole() {
    _console.registerCommand("netstatus", "print the co-op session state as one line of JSON", [this](const ConsoleArgs &) {
        if (!_coop) {
            _console.printLine("{\"role\":\"none\"}");
            return;
        }
        _console.printLine(compact(_coop->statusJson()));
    });
    _console.registerCommand("coopdump", "co-op client: print the replicated objects as one line of JSON", [this](const ConsoleArgs &) {
        if (!_coop) {
            throw std::runtime_error("no co-op session");
        }
        _console.printLine(compact(_coop->dumpJson()));
    });

    auto clientSession = [this]() -> CoopSession & {
        if (!_coop || !_coop->isClient()) {
            throw std::runtime_error("not a co-op client");
        }
        return *_coop;
    };
    auto submit = [this, clientSession](net::Command command, const std::string &what) {
        auto &session = clientSession();
        if (!session.controlledHostId()) {
            throw std::runtime_error("no companion is assigned yet");
        }
        uint32_t seq = session.submitCommand(command);
        if (!seq) {
            throw std::runtime_error("not connected to a host");
        }
        _console.printLine("coop " + what + " seq=" + std::to_string(seq) + " actor=" + std::to_string(session.controlledHostId()) +
                           " target=" + std::to_string(command.target));
    };
    auto target = [clientSession](const ConsoleArgs &args, size_t index) -> uint32_t {
        auto arg = args[index];
        if (!arg) {
            throw std::runtime_error("expected a target: a host id or a tag");
        }
        uint32_t id = clientSession().resolveHostId(std::string(*arg));
        if (!id) {
            throw std::runtime_error("no replicated object " + std::string(*arg));
        }
        return id;
    };

    _console.registerCommand("coopmove", "co-op client: walk the controlled creature to a point: coopmove x y [run=1]", [=](const ConsoleArgs &args) {
        if (args.size() < 3 || args.size() > 4) {
            throw std::runtime_error("Usage: coopmove x y [run=1]");
        }
        net::Command command;
        command.type = net::CommandType::MoveTo;
        command.point = {parseFloat(args, 1, "x"), parseFloat(args, 2, "y"), 0.0f};
        command.run = args.size() < 4 || args[3].value() != "0";
        if (auto actor = clientSession().localObjectForHost(clientSession().controlledHostId())) {
            command.point.z = actor->position().z;
        }
        submit(command, "move_to");
    });
    _console.registerCommand("coopattack", "co-op client: attack a creature: coopattack <host id|tag>", [=](const ConsoleArgs &args) {
        net::Command command;
        command.type = net::CommandType::Attack;
        command.target = target(args, 1);
        submit(command, "attack");
    });
    _console.registerCommand("coopuse", "co-op client: use an object as a click does: coopuse <host id|tag>", [=](const ConsoleArgs &args) {
        net::Command command;
        command.type = net::CommandType::UseObject;
        command.target = target(args, 1);
        submit(command, "use_object");
    });
    _console.registerCommand("coopdoor", "co-op client: open a door: coopdoor <host id|tag>", [=](const ConsoleArgs &args) {
        net::Command command;
        command.type = net::CommandType::OpenDoor;
        command.target = target(args, 1);
        submit(command, "open_door");
    });
    _console.registerCommand("coopcancel", "co-op client: clear the controlled creature's actions", [=](const ConsoleArgs &) {
        net::Command command;
        command.type = net::CommandType::Cancel;
        submit(command, "cancel");
    });
    _console.registerCommand("coopitem", "co-op client: use an item: coopitem <item tag|template> [host id|tag]", [=](const ConsoleArgs &args) {
        if (args.size() < 2) {
            throw std::runtime_error("Usage: coopitem <item> [target]");
        }
        net::Command command;
        command.type = net::CommandType::UseItem;
        command.item = std::string(*args[1]).substr(0, 32);
        command.target = args.size() > 2 ? target(args, 2) : 0;
        submit(command, "use_item");
    });
    _console.registerCommand("coopfeat", "co-op client: use a feat: coopfeat <feat id> <host id|tag>", [=](const ConsoleArgs &args) {
        auto feat = args.get<int>(1);
        if (!feat || args.size() != 3) {
            throw std::runtime_error("Usage: coopfeat <feat id> <target>");
        }
        net::Command command;
        command.type = net::CommandType::UseFeat;
        command.param = *feat;
        command.target = target(args, 2);
        submit(command, "use_feat");
    });
    _console.registerCommand("cooppower", "co-op client: use a Force power: cooppower <spell id> [host id|tag]", [=](const ConsoleArgs &args) {
        auto spell = args.get<int>(1);
        if (!spell) {
            throw std::runtime_error("Usage: cooppower <spell id> [target]");
        }
        net::Command command;
        command.type = net::CommandType::UsePower;
        command.param = *spell;
        command.target = args.size() > 2 ? target(args, 2) : 0;
        submit(command, "use_power");
    });
    _console.registerCommand("coopskill", "co-op client: use a skill on an object: coopskill <security|computeruse|repair|demolitions> <host id|tag>", [=](const ConsoleArgs &args) {
        static const std::map<std::string, int> kSkills {
            {"computeruse", 0}, {"demolitions", 1}, {"repair", 5}, {"security", 6}};
        auto name = args[1];
        auto skill = name ? kSkills.find(boost::to_lower_copy(std::string(*name))) : kSkills.end();
        if (skill == kSkills.end() || args.size() != 3) {
            throw std::runtime_error("Usage: coopskill <security|computeruse|repair|demolitions> <target>");
        }
        net::Command command;
        command.type = net::CommandType::UseSkill;
        command.param = skill->second;
        command.target = target(args, 2);
        submit(command, "use_skill");
    });
    auto anySession = [this]() -> CoopSession & {
        if (!_coop) {
            throw std::runtime_error("no co-op session");
        }
        return *_coop;
    };
    _console.registerCommand("coopready", "co-op: answer the area-exit ready check: coopready [1|0]", [=](const ConsoleArgs &args) {
        bool ready = args.size() < 2 || args[1].value() != "0";
        if (!anySession().answerReady(ready)) {
            throw std::runtime_error("no ready check is running");
        }
        _console.printLine(std::string("coop ready=") + (ready ? "1" : "0"));
    });
    _console.registerCommand("coopforce", "co-op host: move the party now, whoever is ready", [=](const ConsoleArgs &) {
        if (!anySession().forceTransition()) {
            throw std::runtime_error("no ready check is running");
        }
        _console.printLine("coop forced");
    });
    _console.registerCommand("cooppause", "co-op: pause or resume for everyone: cooppause [1|0]", [=](const ConsoleArgs &args) {
        auto &session = anySession();
        bool pause = args.size() < 2 || args[1].value() != "0";
        if (session.isClient()) {
            uint32_t seq = session.submitRequest(net::CommandType::Pause, 0, pause ? 1 : 0);
            if (!seq) {
                throw std::runtime_error("not connected to a host");
            }
            _console.printLine("coop pause seq=" + std::to_string(seq));
            return;
        }
        if (pause != isPaused() && !session.handlePauseKey()) {
            setPaused(pause);
        }
        _console.printLine(std::string("coop paused=") + (isPaused() ? "1" : "0"));
    });
    _console.registerCommand("cooptake", "co-op client: take from the open container: cooptake [all|<host item id>]", [=](const ConsoleArgs &args) {
        auto &session = clientSession();
        auto container = session.statusJson().at("viewing").as_uint64();
        if (!container) {
            throw std::runtime_error("no container is open");
        }
        int32_t item = 0;
        if (args.size() > 1 && args[1].value() != "all") {
            auto id = args.get<int>(1);
            if (!id) {
                throw std::runtime_error("Usage: cooptake [all|<host item id>]");
            }
            item = *id;
        }
        uint32_t seq = session.submitRequest(net::CommandType::TakeItem, static_cast<uint32_t>(container), item);
        _console.printLine("coop take seq=" + std::to_string(seq) + " container=" + std::to_string(container));
    });
    _console.registerCommand("coopclose", "co-op client: close the open container screen", [=](const ConsoleArgs &) {
        if (!clientSession().clientContainerClose()) {
            throw std::runtime_error("not a co-op client");
        }
        _console.printLine("coop closed");
    });
    _console.registerCommand("cooppick", "co-op client: pick a free companion: cooppick <tag>", [=](const ConsoleArgs &args) {
        if (args.size() != 2) {
            throw std::runtime_error("Usage: cooppick <tag>");
        }
        uint32_t seq = clientSession().submitRequest(net::CommandType::PickSlot, 0, 0, std::string(*args[1]));
        _console.printLine("coop pick seq=" + std::to_string(seq));
    });
    _console.registerCommand("coopresult", "co-op client: the host's answer to a command: coopresult <seq>", [=](const ConsoleArgs &args) {
        auto seq = args.get<uint32_t>(1);
        if (!seq) {
            throw std::runtime_error("Usage: coopresult <seq>");
        }
        auto *result = clientSession().commandResult(*seq);
        if (!result) {
            _console.printLine("{\"seq\":" + std::to_string(*seq) + ",\"pending\":true}");
            return;
        }
        _console.printLine("{\"seq\":" + std::to_string(result->seq) + ",\"accepted\":" + (result->accepted ? "true" : "false") +
                           ",\"reason\":\"" + net::commandRejectName(result->reason) + "\",\"hostTick\":" + std::to_string(result->hostTick) + "}");
    });
}

std::string coopBuildVersion(const std::filesystem::path &executable) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "reone-coop/p%u/%016llx", static_cast<unsigned>(net::kProtocolVersion),
                  static_cast<unsigned long long>(net::hashFile(executable)));
    return buffer;
}

std::shared_ptr<CoopSession> startCoopSession(Game &game, const CoopLaunch &launch, std::string &error) {
    if (launch.role == CoopRole::None) {
        return nullptr;
    }
    if (launch.mode != "story") {
        error = "only --coop-mode story is available in this build (Free Mode comes later)";
        return nullptr;
    }
    CoopConfig config;
    config.role = launch.role;
    config.mode = launch.mode;
    config.playerName = launch.playerName.empty() ? std::string(launch.role == CoopRole::Host ? "Host" : "Player") : launch.playerName;
    config.preferredTag = launch.preferredTag;
    config.hostOnlyTransitions = launch.hostOnlyTransitions;
    config.noPause = launch.noPause;
    config.pauseCooldown = launch.pauseCooldown;
    config.enemyScaling = launch.enemyScaling;
    config.build = coopBuildVersion(launch.executablePath);
    // Bring your own files: only fingerprints cross the wire.
    config.k1 = net::fingerprintInstall(launch.gamePath);
    if (!launch.k2Path.empty()) {
        config.k2 = net::fingerprintInstall(launch.k2Path);
    }
    info("Co-op: build " + config.build + "; K1 " + net::describeFingerprint(config.k1) +
         (config.k2.present ? "; K2 " + net::describeFingerprint(config.k2) : std::string()));

    std::unique_ptr<net::ITransport> transport;
    if (launch.role == CoopRole::Host) {
        transport = net::createHostTransport(launch.port, config.maxClients, error);
    } else {
        transport = net::createClientTransport(launch.address, error);
    }
    if (!transport) {
        return nullptr;
    }
    auto session = std::make_shared<CoopSession>(game, std::move(config), std::move(transport));
    game.setCoopSession(session);
    return session;
}

} // namespace game

} // namespace reone
