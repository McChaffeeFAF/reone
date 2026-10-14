/*
 * Copyright (c) 2026 The reone project contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "reone/game/coopsession.h"

#include <algorithm>
#include <cstdio>

#include <boost/algorithm/string.hpp>

#include "reone/game/game.h"
#include "reone/game/gui/confirmpopup.h"
#include "reone/game/party.h"
#include "reone/resource/dialog.h"
#include "reone/resource/provider/dialogs.h"
#include "reone/resource/provider/scripts.h"
#include "reone/script/program.h"
#include "reone/script/routines.h"
#include "reone/system/logutil.h"

using namespace reone::net;

namespace reone {

namespace game {

// Minigames. Whoever starts a minigame plays it and the others watch (design, "Minigames").
// The host's game runs the simulation as it always has; a guest who drives it sends its input
// as MiniGameControl messages, and the host writes that into the one input seam in place of
// its own keys. A race a guest starts has its story effects undone when it ends (unless the
// host allows them), and pays the guest, not the party.

namespace {

// The "*mg" module an NPC's conversation starts, read from the compiled scripts' constants.
std::string miniGameModuleOf(Game &game, const std::string &dialogResRef) {
    if (dialogResRef.empty()) {
        return std::string();
    }
    try {
        auto dialog = game.services().resource.dialogs.get(boost::to_lower_copy(dialogResRef));
        if (!dialog) {
            return std::string();
        }
        int startNewModule = game.routines().getIndexByName("StartNewModule");
        for (const auto *nodes : {&dialog->entries, &dialog->replies}) {
            for (const auto &node : *nodes) {
                for (const auto *name : {&node.script, &node.script2}) {
                    if (name->empty()) {
                        continue;
                    }
                    auto program = game.services().resource.scripts.get(boost::to_lower_copy(*name));
                    if (!program) {
                        continue;
                    }
                    std::string module;
                    for (const auto &instruction : program->instructions()) {
                        if (instruction.type == script::InstructionType::CONSTS) {
                            auto value = boost::to_lower_copy(instruction.strValue);
                            if (value.size() > 2 && value.size() <= 16 && value.compare(value.size() - 2, 2, "mg") == 0) {
                                module = value;
                            }
                        } else if (instruction.type == script::InstructionType::ACTION && instruction.routine == startNewModule &&
                                   !module.empty()) {
                            return module;
                        }
                    }
                }
            }
        }
    } catch (const std::exception &) {
    }
    return std::string();
}

std::string timeText(float seconds) {
    int whole = static_cast<int>(seconds);
    char text[32];
    std::snprintf(text, sizeof(text), "%d:%04.1f", whole / 60, seconds - static_cast<float>(whole / 60 * 60));
    return text;
}

} // namespace

bool CoopSession::handMiniGame(uint32_t clientId, bool on) {
    if (!isHost() || !_miniGame.running()) {
        return false;
    }
    if (!on) {
        if (_miniGame.client() == clientId || clientId == 0) {
            _miniGame.handOver(0, std::string());
            info("Co-op: the host took the minigame back");
            return true;
        }
        return false;
    }
    for (auto &[connection, client] : _clients) {
        if (client.clientId != clientId || !client.welcomed) {
            continue;
        }
        _miniGame.handOver(client.clientId, client.name);
        hostNotice(client, NoticeKind::Info, "The host handed you the controls");
        info("Co-op: the host handed the minigame to " + client.name);
        return true;
    }
    return false;
}

void CoopSession::hostPromptMiniGameHandOver() {
    if (!showsPrompts() || _game.currentScreen() == Game::Screen::Conversation) {
        return;
    }
    if (!_game._confirmPopup) {
        _game._confirmPopup = _game.tryLoadGUI<ConfirmPopup>();
    }
    if (!_game._confirmPopup || _game._confirmPopup->isVisible()) {
        return;
    }
    std::vector<ConfirmPopup::Choice> choices;
    for (auto &[connection, client] : _clients) {
        if (client.welcomed && choices.size() < 3) {
            uint32_t clientId = client.clientId;
            choices.push_back({"Hand to " + client.name, [this, clientId]() { handMiniGame(clientId, true); }});
        }
    }
    if (choices.empty()) {
        return;
    }
    choices.push_back({"Keep", []() {}});
    _game._confirmPopup->showChoices("Hand the controls to another player?", std::move(choices));
}

CommandReject CoopSession::hostRequestGuestMiniGame(HostClient &client) {
    auto npc = _game.getObjectById(client.offer.target);
    auto module = npc ? miniGameModuleOf(_game, npc->conversation()) : std::string();
    client.offer = Offer();
    if (!_config.guestMinigames || module.empty()) {
        return CommandReject::GuestsCannotRace;
    }
    if (_miniGame.running() || !_pendingMiniGame.module.empty() || _game.miniGame() ||
        _game.currentScreen() != Game::Screen::InGame) {
        return CommandReject::MiniGameBusy;
    }
    _pendingMiniGame.client = client.clientId;
    _pendingMiniGame.module = module;
    // The story as it is now: the minigame's scripts run in the host's game, and a guest's race changes nothing in it.
    _pendingMiniGame.story = captureStory(_game);
    info("Co-op: " + client.name + " starts " + module + " (nothing it does counts for the story)");
    _game.scheduleModuleTransition(module, std::string());
    return CommandReject::None;
}

void CoopSession::onMiniGameStarted(MinigameType type, const std::string &module) {
    if (!isHost()) {
        return;
    }
    auto kind = type == MinigameType::Turret ? MiniGameKind::Turret : MiniGameKind::SwoopRace;
    auto pending = std::move(_pendingMiniGame);
    _pendingMiniGame = PendingMiniGame();
    for (auto &[connection, client] : _clients) {
        if (pending.client != 0 && client.clientId == pending.client && client.welcomed &&
            boost::iequals(pending.module, module)) {
            bool sandbox = !_config.guestMinigamesAffectStory;
            _miniGame.begin(kind, module, client.clientId, client.name, sandbox);
            if (sandbox) {
                _miniGame.saved() = std::move(pending.story);
            }
            hostNotice(client, NoticeKind::Info, "Your " + std::string(kind == MiniGameKind::Turret ? "turret run" : "race") + " starts");
            hostBroadcastMiniGame();
            return;
        }
    }
    // The host's own minigame (or the one a guest asked for is gone): the host plays, the others watch.
    _miniGame.begin(kind, module, 0, std::string(), false);
    if (kind == MiniGameKind::Turret) {
        hostPromptMiniGameHandOver();
    }
    hostBroadcastMiniGame();
}

void CoopSession::applyMiniGameInput(MiniGameInput &input) {
    if (isHost()) {
        _miniGame.apply(input, _game.tickCount());
    }
}

void CoopSession::hostHandleMiniGameControl(HostClient &client, const MiniGameControl &control) {
    auto verdict = _miniGame.submit(client.clientId, control, _game.tickCount());
    if (verdict == CoopMiniGame::Verdict::NotOwner || verdict == CoopMiniGame::Verdict::NotRunning) {
        // A late message from a player who has just let go, or one that was never allowed: ignored, counted.
        ++client.miniGameIgnored;
    }
}

CommandReject CoopSession::hostMiniGameCommand(HostClient &client, const Command &command, bool &handled) {
    handled = true;
    if (command.type != CommandType::MiniGameQuit) {
        handled = false;
        return CommandReject::None;
    }
    switch (_miniGame.quit(client.clientId)) {
    case CoopMiniGame::Verdict::Accepted:
        // The controls go back to the host, who finishes it (a minigame ends when its own scripts leave the module).
        info("Co-op: " + client.name + " let go of the minigame");
        return CommandReject::None;
    case CoopMiniGame::Verdict::NotOwner:
        return CommandReject::NotYourMiniGame;
    default:
        return CommandReject::NotYourMiniGame;
    }
}

void CoopSession::hostSendMiniGame(const MiniGameState &state) {
    auto bytes = encode(state);
    for (auto &[connection, client] : _clients) {
        if (client.welcomed) {
            send(connection, bytes);
        }
    }
}

void CoopSession::hostBroadcastMiniGame() {
    auto session = _game.miniGame();
    if (!isHost() || !session || !_miniGame.running()) {
        return;
    }
    hostSendMiniGame(captureMiniGameState(*session, _miniGame.module(), _miniGame.owner()));
}

void CoopSession::onMiniGameEnded(const MiniGameSession &session) {
    if (!isHost() || !_miniGame.running()) {
        return;
    }
    auto player = session.player();
    auto outcome = _miniGame.end(session.tickCount(), session.elapsed(), player && player->dead, _config.guestRacePrize);
    auto state = captureMiniGameState(session, _miniGame.module(), outcome.owner);
    state.active = false;
    state.finished = outcome.finished;
    state.quit = outcome.quit;
    state.prize = outcome.prize;
    if (outcome.sandboxed) {
        // A guest's race leaves the story as it was.
        restoreStory(_game, _miniGame.saved());
    }
    for (auto &[connection, client] : _clients) {
        if (client.clientId != outcome.client || outcome.client == 0) {
            continue;
        }
        std::string text = outcome.quit ? "You left the minigame" : outcome.finished ? "You finished in " + timeText(outcome.elapsed) : "The run is over";
        if (outcome.prize > 0) {
            if (freeMode()) {
                // Free Mode: the guest's own credits.
                if (auto record = _guests.find(client.name); record != _guests.end()) {
                    record->second.credits = static_cast<int32_t>(std::min<int64_t>(
                        static_cast<int64_t>(record->second.credits) + outcome.prize, 10000000));
                }
            } else {
                // Story Mode: the shared credits.
                _game.party().giveGold(outcome.prize);
            }
            text += " and won " + std::to_string(outcome.prize) + " credits";
        }
        hostNotice(client, NoticeKind::Info, text);
        info("Co-op: " + client.name + "'s minigame ended: " + text);
    }
    hostSendMiniGame(state);
}

void CoopSession::clientHandleMiniGameState(const MiniGameState &state) {
    _miniGameState = state;
    if (!state.active) {
        _miniGameControlSeq = 0;
        if (state.prize > 0) {
            showNotice(NoticeKind::Info, "You won " + std::to_string(state.prize) + " credits");
        }
    }
}

bool CoopSession::clientSendMiniGameControl(MiniGameControl control) {
    if (!isClient() || !_miniGameState.active || _miniGameState.owner != _config.playerName || _miniGameState.owner.empty()) {
        return false;
    }
    auto clamp = [](float v, float limit) { return std::isfinite(v) ? std::clamp(v, -limit, limit) : 0.0f; };
    control.seq = ++_miniGameControlSeq;
    control.steer = clamp(control.steer, 1.0f);
    control.pitchRate = clamp(control.pitchRate, 1.0f);
    control.yawRate = clamp(control.yawRate, 1.0f);
    control.pitchDelta = clamp(control.pitchDelta, kMaxMiniGameDelta);
    control.yawDelta = clamp(control.yawDelta, kMaxMiniGameDelta);
    if (_clientState != ClientState::Joined || !_hostConnection) {
        return false;
    }
    send(_hostConnection, encode(control));
    return true;
}

bool CoopSession::clientQuitMiniGame() {
    if (!isClient() || !_miniGameState.active || _miniGameState.owner != _config.playerName || _miniGameState.owner.empty()) {
        return false;
    }
    submitRequest(CommandType::MiniGameQuit, 0, 0);
    return true;
}

} // namespace game

} // namespace reone
