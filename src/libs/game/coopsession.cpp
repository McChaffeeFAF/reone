/* Copyright (c) 2026 The reone project contributors */

#include "reone/game/coopsession.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

#include <boost/algorithm/string.hpp>

#include "reone/game/attack.h"
#include "reone/game/coopreplication.h"
#include "reone/game/game.h"
#include "reone/game/gui/computer.h"
#include "reone/game/gui/container.h"
#include "reone/game/gui/conversation.h"
#include "reone/game/gui/dialog.h"
#include "reone/game/location.h"
#include "reone/game/object/area.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/door.h"
#include "reone/game/object/item.h"
#include "reone/game/object/module.h"
#include "reone/game/object/placeable.h"
#include "reone/game/party.h"
#include "reone/game/reputes.h"
#include "reone/game/script/runner.h"
#include "reone/game/visualeffects.h"
#include "reone/net/fingerprint.h"
#include "reone/resource/dialog.h"
#include "reone/resource/gff.h"
#include "reone/resource/provider/dialogs.h"
#include "reone/scene/graph.h"
#include "reone/scene/graphs.h"
#include "reone/system/logutil.h"

using namespace reone::net;

namespace json = boost::json;

namespace reone {

namespace game {

namespace {

constexpr uint32_t kMaxViolations = 8;
constexpr size_t kMaxPendingCommands = 32;
constexpr size_t kMaxResults = 64;
/** Animation drift, in seconds, past which the host resends the time. */
constexpr float kAnimResync = 0.25f;

std::string sanitizeName(const std::string &name) {
    std::string result;
    for (char c : name) {
        if (std::isprint(static_cast<unsigned char>(c)) && result.size() < 32) {
            result.push_back(c);
        }
    }
    return result.empty() ? std::string("Player") : result;
}

json::array vec3Json(const Vec3 &v) {
    return json::array {v.x, v.y, v.z};
}

bool sameWorldFade(const WorldState &a, const WorldState &b) {
    return std::fabs(a.fadeOpacity - b.fadeOpacity) < 0.004f && a.fadeColor == b.fadeColor;
}

float lerpAngle(float from, float to, float alpha) {
    constexpr float kPi = 3.14159265358979f;
    float delta = std::fmod(to - from, 2.0f * kPi);
    if (delta > kPi) {
        delta -= 2.0f * kPi;
    } else if (delta < -kPi) {
        delta += 2.0f * kPi;
    }
    return from + delta * alpha;
}

} // namespace

const char *coopRoleName(CoopRole role) {
    switch (role) {
    case CoopRole::Host:
        return "host";
    case CoopRole::Client:
        return "client";
    default:
        return "none";
    }
}

CoopSession::CoopSession(Game &game, CoopConfig config, std::unique_ptr<ITransport> transport) :
    _game(game),
    _config(std::move(config)),
    _transport(std::move(transport)) {
    // MVP: every join is accepted. The hook is where the host's
    // "<name> wants to join as <companion>" Accept/Decline prompt goes.
    _approver = [](const CoopJoinRequest &request) {
        info("Co-op: auto-accepting " + request.playerName + " as " + request.companionTag);
        return true;
    };
    if (isClient()) {
        // A client never runs game scripts: the host owns every story decision.
        _game.scriptRunner().setSuppressed(true);
    }
    _pauseCooldown.setSeconds(_config.pauseCooldown);
    _scale = coopEnemyScale(1, _config.enemyScaling);
    info(std::string("Co-op: ") + coopRoleName(_config.role) + " session, mode " + _config.mode + ", over " +
         (_transport ? _transport->describe() : std::string("no transport")));
}

CoopSession::~CoopSession() {
    if (_transport) {
        Bye bye {"session ended"};
        auto bytes = encode(bye);
        if (isHost()) {
            for (auto &[connection, client] : _clients) {
                _transport->send(connection, bytes, SendMode::Reliable);
            }
        } else if (_hostConnection) {
            _transport->send(_hostConnection, bytes, SendMode::Reliable);
        }
    }
    for (auto &projectile : _projectiles) {
        if (projectile.projectile) {
            projectile.projectile->reset();
        }
    }
}

void CoopSession::send(ConnectionId connection, const std::vector<uint8_t> &data) {
    if (_transport) {
        _transport->send(connection, data, SendMode::Reliable);
    }
}

// Network

void CoopSession::pollNetwork() {
    if (!_transport) {
        return;
    }
    std::vector<TransportEvent> events;
    _transport->poll(events);
    for (auto &event : events) {
        if (isHost()) {
            switch (event.type) {
            case TransportEventType::Connected:
                hostHandleConnected(event);
                break;
            case TransportEventType::Disconnected:
                hostHandleDisconnected(event);
                break;
            case TransportEventType::Message: {
                auto it = _clients.find(event.connection);
                if (it == _clients.end()) {
                    break;
                }
                if (event.data.size() > kMaxClientMessageBytes) {
                    hostViolation(it->second, "oversized message (" + std::to_string(event.data.size()) + " bytes)");
                    break;
                }
                hostHandleMessage(it->second, event.data);
                break;
            }
            }
        } else {
            switch (event.type) {
            case TransportEventType::Connected: {
                _hostConnection = event.connection;
                _clientState = ClientState::Handshaking;
                Hello hello;
                hello.build = _config.build;
                hello.mode = _config.mode;
                hello.playerName = _config.playerName;
                hello.k1 = _config.k1;
                hello.k2 = _config.k2;
                send(_hostConnection, encode(hello));
                info("Co-op: connected to host " + event.reason + "; handshaking");
                break;
            }
            case TransportEventType::Disconnected:
                if (_clientState != ClientState::Rejected) {
                    _clientState = ClientState::Disconnected;
                }
                _disconnectReason = event.reason;
                _hostConnection = 0;
                warn("Co-op: disconnected from host: " + event.reason);
                break;
            case TransportEventType::Message:
                _bytesReceived += event.data.size();
                clientHandleMessage(event.data);
                break;
            }
        }
    }
}

// Host

void CoopSession::hostHandleConnected(const TransportEvent &event) {
    HostClient client;
    client.connection = event.connection;
    client.clientId = _nextClientId++;
    client.address = event.reason;
    _clients[event.connection] = std::move(client);
    info("Co-op: client connected from " + event.reason + "; awaiting hello");
}

void CoopSession::hostHandleDisconnected(const TransportEvent &event) {
    auto it = _clients.find(event.connection);
    if (it == _clients.end()) {
        return;
    }
    auto &client = it->second;
    info("Co-op: client " + std::to_string(client.clientId) + " (" + client.name + ") left: " + event.reason);
    if (client.welcomed && client.slot.status == SlotStatus::Assigned) {
        // Design item 10: the AI takes the companion over (it is no longer
        // player-controlled, so its heartbeat and combat scripts run again),
        // and the same player gets it back on rejoin.
        _reservations[client.name] = client.slot.tag;
        info("Co-op: the AI takes over " + client.slot.tag + " until " + client.name + " rejoins");
    }
    if (_ready.active()) {
        _ready.removePlayer(client.clientId);
    }
    if (client.viewing) {
        if (auto placeable = _game.getObjectById<Placeable>(client.viewing); placeable && client.slot.status == SlotStatus::Assigned) {
            placeable->signalClosed(client.slot.creatureId);
        }
    }
    _clients.erase(it);
}

void CoopSession::hostViolation(HostClient &client, const std::string &what) {
    ++client.violations;
    warn("Co-op: client " + std::to_string(client.clientId) + " sent " + what);
    if (client.violations >= kMaxViolations) {
        hostReject(client, RejectReason::Kicked, "too many malformed messages");
    }
}

void CoopSession::hostReject(HostClient &client, RejectReason reason, const std::string &detail) {
    Reject reject;
    reject.reason = reason;
    reject.detail = detail.substr(0, kMaxStringBytes);
    send(client.connection, encode(reject));
    warn(std::string("Co-op: rejecting client ") + std::to_string(client.clientId) + ": " + rejectReasonName(reason) +
         (detail.empty() ? "" : " (" + detail + ")"));
    auto connection = client.connection;
    _transport->close(connection, rejectReasonName(reason));
    // The Disconnected event the transport queues removes the entry.
}

void CoopSession::hostHandleMessage(HostClient &client, const std::vector<uint8_t> &data) {
    auto type = peekType(data);
    if (!type || !isClientMessage(*type)) {
        hostViolation(client, "a message type a client may not send");
        return;
    }
    switch (*type) {
    case MessageType::Hello: {
        Hello hello;
        if (client.welcomed || !decode(data, hello)) {
            hostViolation(client, client.welcomed ? "a second hello" : "a malformed hello");
            if (!client.welcomed) {
                hostReject(client, RejectReason::Malformed, "hello");
            }
            return;
        }
        hostHandleHello(client, hello);
        break;
    }
    case MessageType::SlotRequest: {
        SlotRequest request;
        if (!client.welcomed || !decode(data, request)) {
            hostViolation(client, "a slot request out of turn or malformed");
            return;
        }
        client.slotRequested = true;
        client.preferredTag = request.preferredTag;
        info("Co-op: client " + std::to_string(client.clientId) + " asks for a companion slot" +
             (request.preferredTag.empty() ? std::string() : " (" + request.preferredTag + ")"));
        hostUpdateSlots();
        break;
    }
    case MessageType::Command: {
        Command command;
        if (!client.welcomed || !decode(data, command)) {
            hostViolation(client, "a command out of turn or malformed");
            return;
        }
        if (client.pending.size() >= kMaxPendingCommands) {
            CommandResult result {command.seq, false, CommandReject::RateLimited, static_cast<uint32_t>(_game.tickCount())};
            send(client.connection, encode(result));
            ++client.commandsRejected;
            ++client.rejectCounts[static_cast<uint8_t>(CommandReject::RateLimited)];
            return;
        }
        client.pending.push_back(command);
        break;
    }
    case MessageType::Bye: {
        Bye bye;
        decode(data, bye);
        info("Co-op: client " + std::to_string(client.clientId) + " says bye: " + bye.reason);
        _transport->close(client.connection, "bye");
        break;
    }
    default:
        break;
    }
}

void CoopSession::hostHandleHello(HostClient &client, const Hello &hello) {
    if (hello.protocol != kProtocolVersion) {
        hostReject(client, RejectReason::ProtocolMismatch,
                   "host protocol " + std::to_string(kProtocolVersion) + ", client " + std::to_string(hello.protocol));
        return;
    }
    if (hello.build != _config.build) {
        hostReject(client, RejectReason::BuildMismatch, "host build " + _config.build);
        return;
    }
    if (hello.mode != _config.mode) {
        hostReject(client, RejectReason::ModeMismatch, "host mode " + _config.mode);
        return;
    }
    if (hello.k1 != _config.k1) {
        hostReject(client, RejectReason::FilesMismatchK1, "K1 install differs: " + fingerprintDifference(_config.k1, hello.k1));
        return;
    }
    if ((_config.k2.present || hello.k2.present) && hello.k2 != _config.k2) {
        hostReject(client, RejectReason::FilesMismatchK2, "K2 install differs: " + fingerprintDifference(_config.k2, hello.k2));
        return;
    }
    int welcomed = static_cast<int>(std::count_if(_clients.begin(), _clients.end(), [](const auto &entry) {
        return entry.second.welcomed;
    }));
    if (welcomed >= _config.maxClients) {
        hostReject(client, RejectReason::SessionFull, "Story Mode takes " + std::to_string(_config.maxClients + 1) + " players");
        return;
    }
    client.name = sanitizeName(hello.playerName);
    // Names identify a player on rejoin, so two connected players never share one.
    for (int suffix = 2; std::any_of(_clients.begin(), _clients.end(), [&](const auto &entry) {
             return entry.second.welcomed && entry.second.name == client.name;
         });
         ++suffix) {
        client.name = sanitizeName(hello.playerName) + " (" + std::to_string(suffix) + ")";
    }
    client.welcomed = true;
    Welcome welcome;
    welcome.clientId = client.clientId;
    welcome.hostTick = static_cast<uint32_t>(_game.tickCount());
    welcome.tickRate = static_cast<uint16_t>(_game.tickRate());
    welcome.mode = _config.mode;
    send(client.connection, encode(welcome));
    info("Co-op: welcomed client " + std::to_string(client.clientId) + " (" + client.name + ")");
    if (_ready.active()) {
        CoopReadyCheck::Player player;
        player.key = client.clientId;
        player.name = client.name;
        _ready.addPlayer(player);
        hostSendReady(client, true);
    }
    if (hasHostModule()) {
        hostSendModuleInfo(client);
    }
}

void CoopSession::hostSendModuleInfo(HostClient &client) {
    auto module = _game.module();
    if (!module) {
        return;
    }
    net::ModuleInfo message;
    message.generation = _generation;
    message.module = module->name();
    if (auto player = _game.party().player()) {
        message.player.hostId = player->id();
        message.player.appearance = player->appearance();
        message.player.gender = static_cast<uint8_t>(player->gender());
        message.player.name = player->name().substr(0, kMaxStringBytes);
        message.player.portrait = player->portraitId();
    }
    send(client.connection, encode(message));
    client.moduleGeneration = _generation;
    client.baseline.clear();
    client.worldBaseline = WorldState();
    client.needFull = true;
    info("Co-op: client " + std::to_string(client.clientId) + " -> module " + message.module + " (generation " +
         std::to_string(_generation) + ")");
}

void CoopSession::hostDetectModuleChange() {
    auto module = _game.module();
    std::shared_ptr<Module> current = module && module->area() ? module : nullptr;
    if (current == _hostModule.lock()) {
        return;
    }
    _hostModule = current;
    if (!current) {
        return;
    }
    ++_generation;
    _hostVfx.clear();
    _pendingEvents.clear();
    _scaled.clear();
    for (auto &[connection, client] : _clients) {
        client.viewing = 0;
        client.viewSent.clear();
        client.insideExit = 0;
    }
    if (_ready.active()) {
        _ready.reset();
    }
    for (auto &[connection, client] : _clients) {
        if (client.welcomed) {
            hostSendModuleInfo(client);
        }
    }
}

bool CoopSession::isPlayerControlled(uint32_t creatureId) const {
    if (!isHost() || creatureId == 0) {
        return false;
    }
    for (const auto &[connection, client] : _clients) {
        if (client.welcomed && client.slot.status == SlotStatus::Assigned && client.slot.creatureId == creatureId) {
            return true;
        }
    }
    return false;
}

bool CoopSession::isReservedForOther(const std::string &tag, const std::string &name) const {
    for (const auto &[player, reserved] : _reservations) {
        if (player != name && boost::iequals(reserved, tag)) {
            return true;
        }
    }
    return false;
}

void CoopSession::hostTakeControl(Creature &creature) {
    // Drop what the party AI queued (a follow, a combat round) so the
    // player's first order is not fighting it; a scene's actions stay.
    if (creature.isCommandable() && !creature.isInConversation()) {
        creature.clearAllActions();
    }
}

void CoopSession::hostUpdateSlots() {
    auto &party = _game.party();
    std::set<uint32_t> taken;
    for (auto &[connection, client] : _clients) {
        if (client.slot.status == SlotStatus::Assigned) {
            taken.insert(client.slot.creatureId);
        }
    }
    for (auto &[connection, client] : _clients) {
        if (!client.welcomed || !client.slotRequested || client.slot.status == SlotStatus::Declined) {
            continue;
        }
        auto previous = client.slot;
        if (client.slot.status == SlotStatus::Assigned) {
            auto creature = _game.getObjectById<Creature>(client.slot.creatureId);
            if (!creature || !party.isMember(*creature)) {
                taken.erase(client.slot.creatureId);
                client.slot = SlotAssign();
                client.slot.status = SlotStatus::Released;
                info("Co-op: client " + std::to_string(client.clientId) + "'s companion left the party");
            }
        }
        if (client.slot.status != SlotStatus::Assigned) {
            std::shared_ptr<Creature> choice;
            int choiceNpc = -1;
            // A rejoining player gets their companion back first.
            auto reserved = _reservations.find(client.name);
            std::string wanted = reserved != _reservations.end() ? reserved->second : client.preferredTag;
            for (const auto &member : party.members()) {
                if (member.npc == kNpcPlayer || !member.creature || taken.count(member.creature->id())) {
                    continue;
                }
                if (isReservedForOther(member.creature->tag(), client.name)) {
                    continue;
                }
                bool preferred = !wanted.empty() && boost::iequals(member.creature->tag(), wanted);
                if (!choice || preferred) {
                    choice = member.creature;
                    choiceNpc = member.npc;
                }
                if (preferred) {
                    break;
                }
            }
            if (choice) {
                CoopJoinRequest request {client.clientId, client.name, choice->tag()};
                if (_approver && !_approver(request)) {
                    client.slot = SlotAssign();
                    client.slot.status = SlotStatus::Declined;
                } else {
                    client.slot.status = SlotStatus::Assigned;
                    client.slot.npc = choiceNpc;
                    client.slot.creatureId = choice->id();
                    client.slot.tag = choice->tag();
                    taken.insert(choice->id());
                    _reservations.erase(client.name);
                    hostTakeControl(*choice);
                    info("Co-op: client " + std::to_string(client.clientId) + " (" + client.name + ") controls " +
                         choice->tag() + " (id " + std::to_string(choice->id()) + ")");
                }
            } else if (client.slot.status != SlotStatus::Released) {
                client.slot.status = SlotStatus::Waiting;
            }
        }
        bool changed = previous.status != client.slot.status || previous.creatureId != client.slot.creatureId;
        if (changed || !client.slotAnswered) {
            client.slotAnswered = true;
            send(client.connection, encode(client.slot));
            if (changed && client.viewing) {
                hostSendContainer(client, false);
            }
        }
    }
}

void CoopSession::beforeTick() {
    if (!isHost()) {
        return;
    }
    uint64_t tick = _game.tickCount();
    for (auto &[connection, client] : _clients) {
        while (!client.pending.empty()) {
            Command command = client.pending.front();
            client.pending.pop_front();
            CommandReject reason;
            CoopCommandTargets targets;
            bool session = false;
            if (!client.limiter.allow(tick, _game.tickRate())) {
                reason = CommandReject::RateLimited;
            } else {
                reason = hostSessionCommand(client, command, session);
                if (!session) {
                    uint32_t controlled = client.slot.status == SlotStatus::Assigned ? client.slot.creatureId : 0;
                    reason = validateCoopCommand(_game, command, controlled, targets);
                    if (reason == CommandReject::None && targets.use == CoopUse::Transition && _config.hostOnlyTransitions) {
                        reason = CommandReject::HostOnlyTransitions;
                    }
                }
            }
            if (reason == CommandReject::None) {
                if (!session) {
                    if (targets.use == CoopUse::Normal) {
                        executeCoopCommand(_game, command, targets);
                    } else {
                        hostCarryOutUse(client, command, targets);
                    }
                }
                ++client.commandsAccepted;
            } else {
                ++client.commandsRejected;
                ++client.rejectCounts[static_cast<uint8_t>(reason)];
            }
            info(std::string("Co-op: client ") + std::to_string(client.clientId) + " command " + std::to_string(command.seq) +
                 " " + commandTypeName(command.type) + " target " + std::to_string(command.target) + " -> " +
                 (reason == CommandReject::None ? "accepted" : commandRejectName(reason)) + " before tick " +
                 std::to_string(tick + 1));
            CommandResult result {command.seq, reason == CommandReject::None, reason, static_cast<uint32_t>(tick + 1)};
            send(client.connection, encode(result));
        }
    }
}

std::map<uint32_t, EntityState> CoopSession::hostCaptureEntities() const {
    std::map<uint32_t, EntityState> result;
    auto module = _game.module();
    if (!module || !module->area()) {
        return result;
    }
    auto player = _game.party().player();
    for (const auto &object : module->area()->objects()) {
        if (!object || !object->isRuntimeLive() || !CoopReplication::isReplicated(*object)) {
            continue;
        }
        std::string key;
        auto found = _hostKeys.find(object->id());
        if (found != _hostKeys.end()) {
            key = found->second;
        } else if (object == player) {
            key = kPlayerLoadKey;
        }
        auto state = CoopReplication::capture(*object, key);
        if (object->type() == ObjectType::Creature) {
            if (_game.party().isMember(*object)) {
                state.flags |= kFlagPartyMember;
            }
            if (object == _game.party().getLeader() || isPlayerControlled(object->id())) {
                state.flags |= kFlagPlayer;
            }
        }
        result.emplace(object->id(), std::move(state));
    }
    return result;
}

std::vector<CoopSession::MapMarker> CoopSession::mapMarkers() const {
    std::vector<MapMarker> markers;
    if (isHost()) {
        for (const auto &[connection, client] : _clients) {
            if (!client.welcomed || client.slot.status != SlotStatus::Assigned) {
                continue;
            }
            if (auto object = _game.getObjectById(client.slot.creatureId)) {
                markers.push_back({std::move(object), true});
            }
        }
        return markers;
    }
    uint32_t controlled = controlledHostId();
    for (const auto &[hostId, replica] : _replicas) {
        if (hostId == controlled || replica.localId == 0 ||
            (replica.state.flags & (kFlagPartyMember | kFlagPlayer)) == 0 || replica.state.dead) {
            continue;
        }
        if (auto object = _game.getObjectById(replica.localId)) {
            markers.push_back({std::move(object), (replica.state.flags & kFlagPlayer) != 0});
        }
    }
    return markers;
}

WorldState CoopSession::hostCaptureWorld() const {
    WorldState world;
    world.screen = static_cast<uint8_t>(_game._screen);
    world.fadeOpacity = std::clamp(_game._globalFade.opacity(), 0.0f, 1.0f);
    const auto &color = _game._globalFade.color();
    world.fadeColor = {color.x, color.y, color.z};
    world.movie = static_cast<bool>(_game._movie);
    if (world.movie) {
        world.movieName = _hostMovieName;
    }
    world.cameraType = static_cast<uint8_t>(_game._cameraType);
    if (_game._screen == Game::Screen::Conversation && _game._conversation) {
        auto state = _game._conversation->inspectionState();
        if (state.dialog) {
            auto &conversation = world.conversation;
            conversation.active = true;
            conversation.kind = _game._conversation == static_cast<Conversation *>(_game._dialog.get()) ? 0 : 1;
            conversation.dialog = state.dialog->resRef.substr(0, kMaxStringBytes);
            const auto &entries = state.dialog->entries;
            if (state.entry && !entries.empty() && state.entry >= entries.data() && state.entry < entries.data() + entries.size()) {
                conversation.entry = static_cast<int32_t>(state.entry - entries.data());
                conversation.speaker = state.entry->speaker.substr(0, kMaxStringBytes);
            }
            conversation.owner = state.owner ? state.owner->id() : 0;
            const auto &replies = state.dialog->replies;
            for (auto *reply : state.replies) {
                if (conversation.replies.size() >= kMaxReplies) {
                    break;
                }
                if (!replies.empty() && reply >= replies.data() && reply < replies.data() + replies.size()) {
                    conversation.replies.push_back(static_cast<int32_t>(reply - replies.data()));
                }
            }
            conversation.entryEnded = state.entryEnded;
        }
    }
    for (const auto &member : _game.party().members()) {
        if (member.creature && world.party.size() < kMaxPartyEntries) {
            world.party.push_back({static_cast<int8_t>(member.npc), member.creature->id()});
        }
    }
    if (auto leader = _game.party().getLeader()) {
        world.leader = leader->id();
    }
    world.paused = _game.isPaused();
    if (world.paused) {
        world.pausedBy = _pausedBy.substr(0, kMaxStringBytes);
    }
    return world;
}

void CoopSession::hostCollectVfxEnds() {
    for (auto it = _hostVfx.begin(); it != _hostVfx.end();) {
        // Ended by the simulation, or finished and dropped by the presenter.
        if (!it->request || it->request->ended || it->request.use_count() == 1) {
            NetEvent event;
            event.kind = net::EventKind::VfxEnd;
            event.handle = it->handle;
            _pendingEvents.push_back(event);
            it = _hostVfx.erase(it);
        } else {
            ++it;
        }
    }
}

void CoopSession::onVisualEffectBegin(const std::shared_ptr<VisualEffectPresenter::Request> &request) {
    if (!isHost() || !request || !request->desc || _pendingEvents.size() >= kMaxEvents / 2) {
        return;
    }
    NetEvent event;
    event.kind = net::EventKind::VfxBegin;
    event.handle = _nextVfxHandle++;
    event.row = request->desc->id;
    event.a = request->targetId;
    event.location = {request->location.x, request->location.y, request->location.z};
    event.facing = request->facing;
    _pendingEvents.push_back(event);
    _hostVfx.push_back({event.handle, request});
}

void CoopSession::onProjectileFired(const Creature &attacker, const Object &target, bool offhand, bool miss) {
    if (!isHost() || _pendingEvents.size() >= kMaxEvents / 2) {
        return;
    }
    NetEvent event;
    event.kind = net::EventKind::Projectile;
    event.a = attacker.id();
    event.b = target.id();
    event.flags = static_cast<uint8_t>((offhand ? 1 : 0) | (miss ? 2 : 0));
    _pendingEvents.push_back(event);
}

void CoopSession::afterTick() {
    if (!isHost()) {
        return;
    }
    hostDetectModuleChange();
    hostUpdateSlots();
    hostCollectVfxEnds();
    hostUpdateContainers();
    hostCheckClientExits();
    hostUpdateReadyCheck();
    hostUpdatePause();
    hostUpdateScaling();
    bool anyReady = hasHostModule() && std::any_of(_clients.begin(), _clients.end(), [this](const auto &entry) {
        return entry.second.welcomed && entry.second.moduleGeneration == _generation;
    });
    if (!anyReady) {
        _pendingEvents.clear();
        return;
    }
    auto entities = hostCaptureEntities();
    auto world = hostCaptureWorld();
    for (auto &[connection, client] : _clients) {
        if (client.welcomed && client.moduleGeneration == _generation) {
            hostSendSnapshot(client, entities, world, _pendingEvents);
        }
    }
    _pendingEvents.clear();
}

void CoopSession::hostSendSnapshot(HostClient &client, const std::map<uint32_t, EntityState> &entities,
                                   const WorldState &world, const std::vector<NetEvent> &events) {
    Snapshot snapshot;
    snapshot.tick = static_cast<uint32_t>(_game.tickCount());
    snapshot.generation = _generation;
    snapshot.full = client.needFull;

    uint16_t worldFields = 0;
    const auto &base = client.worldBaseline;
    if (snapshot.full) {
        worldFields = kWorldAllMask;
    } else {
        if (base.screen != world.screen) {
            worldFields |= kWorldScreen;
        }
        if (!sameWorldFade(base, world)) {
            worldFields |= kWorldFade;
        }
        if (base.movie != world.movie || base.movieName != world.movieName) {
            worldFields |= kWorldMovie;
        }
        if (base.cameraType != world.cameraType || base.cameraId != world.cameraId) {
            worldFields |= kWorldCamera;
        }
        if (base.conversation != world.conversation) {
            worldFields |= kWorldConversation;
        }
        if (base.party != world.party || base.leader != world.leader) {
            worldFields |= kWorldParty;
        }
        if (base.paused != world.paused || base.pausedBy != world.pausedBy) {
            worldFields |= kWorldPause;
        }
    }
    snapshot.worldFields = worldFields;
    snapshot.world = world;
    if (worldFields & kWorldFade) {
        client.worldBaseline.fadeOpacity = world.fadeOpacity;
        client.worldBaseline.fadeColor = world.fadeColor;
    }
    auto fadeBase = client.worldBaseline;
    client.worldBaseline = world;
    if (!(worldFields & kWorldFade)) {
        // Keep the last fade actually sent, so slow fades still go out.
        client.worldBaseline.fadeOpacity = fadeBase.fadeOpacity;
        client.worldBaseline.fadeColor = fadeBase.fadeColor;
    }

    float dt = _game.tickSeconds();
    for (const auto &[id, current] : entities) {
        auto it = client.baseline.find(id);
        if (it == client.baseline.end()) {
            EntityRecord record;
            record.fields = static_cast<uint16_t>(kFieldAllMask & ~kFieldRemoved);
            record.state = current;
            snapshot.entities.push_back(std::move(record));
            client.baseline.emplace(id, current);
            continue;
        }
        auto &baseline = it->second;
        // The client advances animation time on its own; resend it only
        // when the host's clip has drifted from where the client will be.
        baseline.animTime += dt * baseline.animSpeed;
        uint16_t mask = diffEntity(baseline, current);
        if (!(mask & kFieldAnim) && !current.anim.empty() && std::fabs(current.animTime - baseline.animTime) > kAnimResync) {
            mask |= kFieldAnim;
        }
        if (mask) {
            EntityRecord record;
            record.fields = mask;
            record.state = current;
            snapshot.entities.push_back(std::move(record));
            mergeEntity(baseline, current, mask);
        }
    }
    for (auto it = client.baseline.begin(); it != client.baseline.end();) {
        if (!entities.count(it->first)) {
            EntityRecord record;
            record.fields = kFieldRemoved;
            record.state.id = it->first;
            snapshot.entities.push_back(std::move(record));
            it = client.baseline.erase(it);
        } else {
            ++it;
        }
    }
    snapshot.events = events;

    auto bytes = encode(snapshot);
    send(client.connection, bytes);
    ++client.snapshotsSent;
    client.snapshotBytes += bytes.size();
    client.maxSnapshotBytes = std::max<uint64_t>(client.maxSnapshotBytes, bytes.size());
    if (snapshot.full) {
        client.fullSnapshotBytes = bytes.size();
    }
    client.needFull = false;
}

// Both

void CoopSession::onModuleStructureLoaded() {
    auto module = _game.module();
    if (!module || !module->area()) {
        return;
    }
    std::vector<LoadEntry> entries;
    for (const auto &object : module->area()->objects()) {
        if (!object || !CoopReplication::isReplicated(*object)) {
            continue;
        }
        LoadEntry entry;
        entry.id = object->id();
        entry.type = static_cast<int>(object->type());
        entry.tag = object->tag();
        entry.resref = object->blueprintResRef();
        entry.x = object->position().x;
        entry.y = object->position().y;
        entries.push_back(std::move(entry));
    }
    auto keys = assignLoadKeys(entries);
    if (isHost()) {
        _hostKeys.clear();
        for (auto &[id, key] : keys) {
            _hostKeys[id] = key;
        }
        info("Co-op: host load keys for " + module->name() + ": " + std::to_string(keys.size()) + " objects");
    } else {
        _localKeys.clear();
        _localKeyById.clear();
        for (auto &[id, key] : keys) {
            _localKeys[key] = id;
            _localKeyById[id] = key;
        }
        info("Co-op: client load keys for " + module->name() + ": " + std::to_string(keys.size()) + " objects");
    }
}

// Client

void CoopSession::clientHandleMessage(const std::vector<uint8_t> &data) {
    auto type = peekType(data);
    if (!type || !isHostMessage(*type) || data.size() > kMaxHostMessageBytes) {
        ++_hostMessageViolations;
        warn("Co-op: the host sent an invalid message");
        return;
    }
    bool ok = true;
    switch (*type) {
    case MessageType::Welcome:
        ok = decode(data, _welcome);
        if (ok) {
            _clientState = ClientState::Joined;
            info("Co-op: joined as client " + std::to_string(_welcome.clientId) + "; asking for a companion");
            SlotRequest request;
            request.preferredTag = _config.preferredTag;
            send(_hostConnection, encode(request));
        }
        break;
    case MessageType::Reject:
        ok = decode(data, _reject);
        if (ok) {
            _clientState = ClientState::Rejected;
            warn(std::string("Co-op: the host rejected the join: ") + rejectReasonName(_reject.reason) + " " + _reject.detail);
        }
        break;
    case MessageType::SlotAssign: {
        SlotAssign slot;
        ok = decode(data, slot);
        if (ok) {
            _slot = slot;
            info(std::string("Co-op: slot ") + slotStatusName(slot.status) +
                 (slot.status == SlotStatus::Assigned ? " -> " + slot.tag + " (host id " + std::to_string(slot.creatureId) + ")" : ""));
            if (slot.status == SlotStatus::Released) {
                // Design, "Lost companion": watch the host until a companion is free.
                showNotice(NoticeKind::Info, "Your companion left the party: watching until a companion is free");
            } else if (slot.status == SlotStatus::Assigned && _lastSlotStatus != SlotStatus::Assigned) {
                showNotice(NoticeKind::Info, "You control " + slot.tag);
            }
            _lastSlotStatus = slot.status;
            if (_clientViewing && slot.status != SlotStatus::Assigned) {
                clientCloseContainerScreen(true);
            }
            clientMirrorParty();
        }
        break;
    }
    case MessageType::ModuleInfo: {
        net::ModuleInfo module;
        ok = decode(data, module);
        if (ok) {
            _module = module;
            clientEnterModule();
        }
        break;
    }
    case MessageType::Snapshot: {
        Snapshot snapshot;
        ok = decode(data, snapshot);
        if (ok) {
            if (snapshot.generation < _module.generation) {
                ++_snapshotsDropped;
            } else {
                _snapshots.push_back(std::move(snapshot));
            }
        }
        break;
    }
    case MessageType::CommandResult: {
        CommandResult result;
        ok = decode(data, result);
        if (ok) {
            _results.push_back(result);
            while (_results.size() > kMaxResults) {
                _results.pop_front();
            }
            if (!result.accepted) {
                warn(std::string("Co-op: command ") + std::to_string(result.seq) + " rejected: " + commandRejectName(result.reason));
                clientShowRejection(result);
            }
        }
        break;
    }
    case MessageType::Bye: {
        Bye bye;
        ok = decode(data, bye);
        if (ok) {
            _disconnectReason = bye.reason;
            info("Co-op: the host ended the session: " + bye.reason);
        }
        break;
    }
    case MessageType::Notice: {
        Notice notice;
        ok = decode(data, notice);
        if (ok) {
            clientHandleNotice(notice);
        }
        break;
    }
    case MessageType::ContainerView: {
        ContainerView view;
        ok = decode(data, view);
        if (ok) {
            clientHandleContainer(view);
        }
        break;
    }
    case MessageType::ReadyCheck: {
        ReadyCheck check;
        ok = decode(data, check);
        if (ok) {
            clientHandleReady(check);
        }
        break;
    }
    default:
        ok = false;
        break;
    }
    if (!ok) {
        ++_hostMessageViolations;
        warn(std::string("Co-op: malformed ") + messageTypeName(*type) + " from the host");
    }
}

void CoopSession::clientEnterModule() {
    info("Co-op: the host is in " + _module.module + " (generation " + std::to_string(_module.generation) +
         "); loading it from the local install");
    // Party creatures travel with the party into the new module: remember
    // which host ids they stand for, so they are rebound, not spawned again.
    _carried.clear();
    for (const auto &member : _game.party().members()) {
        if (member.creature && member.npc != kNpcPlayer) {
            if (auto host = _ids.host(member.creature->id())) {
                _carried[*host] = member.creature->id();
            }
        }
    }
    _ids.clear();
    _replicas.clear();
    _clientViewing = 0;
    _clientItems.clear();
    if (_game._conversation && _game._conversation->isReplica()) {
        _game._conversation->endReplica();
    }
    _replicaDialog.clear();
    for (auto &[handle, request] : _clientVfx) {
        request->ended = true;
    }
    _clientVfx.clear();
    for (auto &projectile : _projectiles) {
        projectile.projectile->reset();
    }
    _projectiles.clear();
    _snapshots.erase(std::remove_if(_snapshots.begin(), _snapshots.end(), [this](const Snapshot &s) {
                         return s.generation < _module.generation;
                     }),
                     _snapshots.end());
    _moduleLoaded = false;
    _idsEqual = 0;
    _idsBoundByKey = 0;
    _unmatchedSpawns = 0;
    _spawnFailures = 0;

    if (!_game.party().player()) {
        // First entry: build the host's player character from its look, as
        // character generation would. It stands in for the host; its state
        // comes from the snapshots.
        _game.retireRuntimeSession();
        std::vector<std::shared_ptr<Object>> noObsolete;
        std::shared_ptr<Creature> player;
        _game.replaceRuntimeObjectGraph(
            noObsolete,
            [&]() {
                player = _game.newCreature();
                player->setTag(kObjectTagPlayer);
                player->setName(_module.player.name);
                player->setGender(static_cast<Gender>(_module.player.gender));
                player->setAppearance(_module.player.appearance);
                player->loadAppearance();
                player->setFaction(Faction::Player);
                player->setIsPC(true);
            },
            []() noexcept {});
        auto &party = _game.party();
        party.reset();
        party.initializeNewGameState();
        party.addMember(kNpcPlayer, player);
        party.setPlayer(player);
        party.setActualPlayer(player);
    }
    _moduleLoaded = _game.loadModule(_module.module);
    _loadedGeneration = _module.generation;
    if (!_moduleLoaded) {
        warn("Co-op: could not load " + _module.module + " from the local install");
    }
}

void CoopSession::clientTick(float dt) {
    if (!isClient()) {
        return;
    }
    // Interpolation runs from where each object stood at the start of this
    // tick to where this tick's snapshots put it.
    for (auto &[id, replica] : _replicas) {
        replica.previousPosition = replica.state.position;
        replica.previousFacing = replica.state.facing;
        replica.interpolate = false;
    }
    if (_moduleLoaded) {
        // One snapshot a tick keeps pace with the host; a backlog (a load, a
        // stall) is caught up at once, keeping one in hand for smoothing.
        size_t queued = _snapshots.size();
        size_t count = queued == 0 ? 0 : (queued > 3 ? queued - 1 : 1);
        for (size_t i = 0; i < count && !_snapshots.empty(); ++i) {
            Snapshot snapshot = std::move(_snapshots.front());
            _snapshots.pop_front();
            if (snapshot.generation != _loadedGeneration) {
                ++_snapshotsDropped;
                continue;
            }
            clientApplySnapshot(snapshot);
        }
        if (auto module = _game.module(); module && module->area()) {
            // What Area::update does for a viewer: removals, room and object
            // visibility, and what the pointer can select. Nothing else.
            auto &area = *module->area();
            flushDestroyedObjects(area);
            area.updateRoomVisibility();
            area.updateVisibility();
            area.updateObjectSelection();
        }
    }
    for (auto &[id, replica] : _replicas) {
        replica.interpolate = replica.state.type == static_cast<uint8_t>(ObjectType::Creature) &&
                              (replica.previousPosition != replica.state.position || replica.previousFacing != replica.state.facing);
    }
    clientUpdateProjectiles(dt);
    clientPromptReady();
}

void CoopSession::clientApplySnapshot(const Snapshot &snapshot) {
    for (const auto &record : snapshot.entities) {
        clientApplyEntity(record);
    }
    if (snapshot.worldFields) {
        clientApplyWorld(snapshot.worldFields, snapshot.world);
    }
    for (const auto &event : snapshot.events) {
        clientApplyEvent(event);
    }
    if (snapshot.full) {
        clientRetireUnbound();
        clientMirrorParty();
        info("Co-op: full snapshot at host tick " + std::to_string(snapshot.tick) + ": " + std::to_string(_replicas.size()) +
             " objects, " + std::to_string(_idsBoundByKey) + " bound by load key (" + std::to_string(_idsEqual) +
             " with the same id), " + std::to_string(_unmatchedSpawns) + " spawned, " + std::to_string(_spawnFailures) + " unmatched");
    }
    _appliedTick = snapshot.tick;
    ++_snapshotsApplied;
}

std::shared_ptr<Object> CoopSession::clientBind(Replica &replica) {
    const auto &s = replica.state;
    auto module = _game.module();
    if (!module || !module->area()) {
        return nullptr;
    }
    std::shared_ptr<Object> object;
    bool byKey = false;
    if (auto carried = _carried.find(s.id); carried != _carried.end()) {
        // A party member that came along from the previous module.
        auto local = _game.getObjectById(carried->second);
        _carried.erase(carried);
        if (local && local->isRuntimeLive()) {
            object = local;
        }
    }
    if (object) {
        // bound to the carried party creature above
    } else if (s.key == kPlayerLoadKey) {
        object = _game.party().player();
    } else if (!s.key.empty()) {
        auto it = _localKeys.find(s.key);
        if (it != _localKeys.end()) {
            object = _game.getObjectById(it->second);
            byKey = object != nullptr;
        }
    }
    auto type = static_cast<ObjectType>(s.type);
    if (!object && type == ObjectType::Placeable && s.resref.rfind(kAppearancePrefix, 0) == 0) {
        // A placeable the host built in code (a body bag): build the same shell.
        int appearance = 0;
        try {
            appearance = std::stoi(s.resref.substr(std::strlen(kAppearancePrefix)));
        } catch (const std::exception &) {
            appearance = -1;
        }
        if (appearance >= 0 && appearance < 100000) {
            auto gff = resource::Gff::Builder()
                           .field(resource::Gff::Field::newCExoString("Tag", s.tag))
                           .field(resource::Gff::Field::newDword("Appearance", static_cast<uint32_t>(appearance)))
                           .field(resource::Gff::Field::newByte("Useable", 1))
                           .field(resource::Gff::Field::newByte("HasInventory", 1))
                           .field(resource::Gff::Field::newFloat("Bearing", s.facing))
                           .field(resource::Gff::Field::newFloat("X", s.position.x))
                           .field(resource::Gff::Field::newFloat("Y", s.position.y))
                           .field(resource::Gff::Field::newFloat("Z", s.position.z))
                           .build();
            if (auto placeable = _game.newPlaceableFromGff(*gff, "coopshell")) {
                module->area()->add(placeable);
                object = placeable;
                replica.spawned = true;
                ++_unmatchedSpawns;
            }
        }
    } else if (!object && !s.resref.empty() && (type == ObjectType::Creature || type == ObjectType::Placeable)) {
        // Created at runtime on the host: spawn our own copy from the same
        // template. Its spawn script does not run (a client runs no scripts).
        auto location = std::make_shared<Location>(glm::vec3(s.position.x, s.position.y, s.position.z), s.facing);
        try {
            object = module->area()->createObject(type, boost::to_lower_copy(s.resref), location);
        } catch (const std::exception &e) {
            warn("Co-op: cannot spawn " + s.resref + ": " + e.what());
            object.reset();
        }
        if (object) {
            replica.spawned = true;
            ++_unmatchedSpawns;
        }
    }
    if (!object) {
        ++_spawnFailures;
        return nullptr;
    }
    if (auto previous = _ids.host(object->id()); previous && *previous != s.id) {
        _replicas.erase(*previous);
    }
    replica.localId = object->id();
    _ids.bind(s.id, object->id());
    if (byKey) {
        ++_idsBoundByKey;
        if (object->id() == s.id) {
            ++_idsEqual;
        }
    }
    return object;
}

void CoopSession::clientApplyEntity(const EntityRecord &record) {
    uint32_t id = record.state.id;
    if (record.fields & kFieldRemoved) {
        auto it = _replicas.find(id);
        if (it == _replicas.end()) {
            return;
        }
        auto object = it->second.localId ? _game.getObjectById(it->second.localId) : nullptr;
        auto module = _game.module();
        if (object && object != _game.party().player() && module && module->area() &&
            object->type() != ObjectType::Door) {
            module->area()->destroyObject(*object);
        }
        _ids.unbindHost(id);
        _replicas.erase(it);
        return;
    }
    auto &replica = _replicas[id];
    bool unbound = replica.localId == 0;
    if (unbound && !(record.fields & kFieldIdentity)) {
        // A delta for an object we could not bind: nothing to apply it to.
        mergeEntity(replica.state, record.state, record.fields);
        return;
    }
    mergeEntity(replica.state, record.state, record.fields);
    std::shared_ptr<Object> object = replica.localId ? _game.getObjectById(replica.localId) : nullptr;
    if (!object) {
        replica.localId = 0;
        object = clientBind(replica);
        if (!object) {
            return;
        }
        replica.previousPosition = replica.state.position;
        replica.previousFacing = replica.state.facing;
        CoopReplication::apply(_game, *object, replica.state, static_cast<uint16_t>(kFieldAllMask & ~kFieldRemoved & ~kFieldIdentity));
        return;
    }
    CoopReplication::apply(_game, *object, replica.state, record.fields);
    if ((record.fields & kFieldPosition) && object->type() == ObjectType::Creature) {
        if (auto module = _game.module(); module && module->area()) {
            module->area()->determineObjectRoom(*object);
        }
    }
}

void CoopSession::clientRetireUnbound() {
    auto module = _game.module();
    if (!module || !module->area()) {
        return;
    }
    auto player = _game.party().player();
    std::vector<std::shared_ptr<Object>> retire;
    for (const auto &object : module->area()->objects()) {
        if (!object || object == player || !CoopReplication::isReplicated(*object) || object->type() == ObjectType::Door) {
            continue;
        }
        if (!_ids.host(object->id())) {
            retire.push_back(object);
        }
    }
    for (auto &object : retire) {
        module->area()->destroyObject(*object);
    }
    if (!retire.empty()) {
        info("Co-op: removed " + std::to_string(retire.size()) + " local objects the host no longer has");
    }
}

void CoopSession::clientApplyWorld(uint16_t fields, const WorldState &world) {
    if (fields & kWorldScreen) {
        _world.screen = world.screen;
    }
    if (fields & kWorldFade) {
        _world.fadeOpacity = world.fadeOpacity;
        _world.fadeColor = world.fadeColor;
        _game._globalFade.applyReplicated(world.fadeOpacity, glm::vec3(world.fadeColor.x, world.fadeColor.y, world.fadeColor.z));
    }
    if (fields & kWorldMovie) {
        _world.movie = world.movie;
        _world.movieName = world.movieName;
        clientShowMovie();
    }
    if (fields & kWorldCamera) {
        _world.cameraType = world.cameraType;
        _world.cameraId = world.cameraId;
    }
    if (fields & kWorldConversation) {
        _world.conversation = world.conversation;
        clientShowConversation(world.conversation);
    }
    if (fields & kWorldPause) {
        _world.paused = world.paused;
        _world.pausedBy = world.pausedBy;
        clientShowPause();
    }
    if (fields & kWorldParty) {
        _world.party = world.party;
        _world.leader = world.leader;
        clientMirrorParty();
    }
}

void CoopSession::clientApplyEvent(const NetEvent &event) {
    switch (event.kind) {
    case net::EventKind::VfxBegin: {
        auto desc = _game._services.game.visualEffects.get(event.row);
        if (!desc || !*desc || _clientVfx.size() > 512) {
            break;
        }
        auto request = std::make_shared<VisualEffectPresenter::Request>();
        request->desc = *desc;
        request->location = glm::vec3(event.location.x, event.location.y, event.location.z);
        request->facing = event.facing;
        if (event.a) {
            auto local = _ids.local(event.a);
            if (!local) {
                break;
            }
            request->targetId = *local;
        }
        _game.visualEffectPresenter().begin(request);
        _clientVfx[event.handle] = request;
        break;
    }
    case net::EventKind::VfxEnd: {
        auto it = _clientVfx.find(event.handle);
        if (it != _clientVfx.end()) {
            it->second->ended = true;
            _clientVfx.erase(it);
        }
        break;
    }
    case net::EventKind::Projectile: {
        auto attacker = std::dynamic_pointer_cast<Creature>(localObjectForHost(event.a));
        auto target = localObjectForHost(event.b);
        if (!attacker || !target || _projectiles.size() > 64) {
            break;
        }
        ClientProjectile flying;
        flying.projectile = std::make_unique<Projectile>((event.flags & 1) ? Projectile::Offhand : Projectile::Main,
                                                         (event.flags & 2) != 0);
        flying.projectile->fire(*attacker, *target, _game._services.scene.graphs.get(kSceneMain));
        _projectiles.push_back(std::move(flying));
        break;
    }
    }
}

void CoopSession::clientShowConversation(const ConversationState &conversation) {
    auto *current = _game._conversation;
    bool replicaRunning = current && current->isReplica();
    if (!conversation.active || conversation.entry < 0) {
        if (replicaRunning) {
            current->endReplica();
        }
        _replicaDialog.clear();
        return;
    }
    // The host leads; the client watches the full conversation screen: text,
    // speaker camera, animations and the replies, which it cannot pick. The
    // lines come from the client's own install; only indices cross the wire.
    Conversation *gui = conversation.kind == 1 ? static_cast<Conversation *>(_game._computer.get())
                                               : static_cast<Conversation *>(_game._dialog.get());
    auto module = _game.module();
    if (!gui || !module || !module->area()) {
        return;
    }
    if (!replicaRunning || current != gui || _replicaDialog != conversation.dialog) {
        std::shared_ptr<resource::Dialog> dialog;
        try {
            dialog = _game._services.resource.dialogs.get(conversation.dialog);
        } catch (const std::exception &e) {
            warn("Co-op: cannot load conversation " + conversation.dialog + ": " + e.what());
        }
        if (!dialog || conversation.entry >= static_cast<int>(dialog->entries.size())) {
            warn("Co-op: the host's conversation " + conversation.dialog + " is not in the local install");
            return;
        }
        if (replicaRunning) {
            current->endReplica();
        }
        auto owner = localObjectForHost(conversation.owner);
        _game._conversation = gui;
        gui->startReplica(dialog, owner);
        _replicaDialog = conversation.dialog;
    }
    gui->showReplicaEntry(conversation.entry, conversation.replies, conversation.entryEnded);
    if (_game._screen != Game::Screen::Conversation) {
        if (_game._container && _game._screen == Game::Screen::Container) {
            clientCloseContainerScreen(true);
        }
        _game.stopMovement();
        _game.setRelativeMouseMode(false);
        _game.setCursorType(resource::CursorType::Default);
        _game.changeScreen(Game::Screen::Conversation);
    }
}

void CoopSession::clientShowMovie() {
    // Everyone watches in sync; only the host can skip (design item 7).
    if (_world.movie && !_game._movie && !_world.movieName.empty()) {
        if (!_game.startVideo(_world.movieName)) {
            warn("Co-op: the host's movie " + _world.movieName + " is not in the local install");
        }
    } else if (!_world.movie && _game._movie) {
        _game._movie.reset();
        _game._globalFade.setMovieOverride(false);
        _game._timingDiscontinuity = true;
    }
}

void CoopSession::clientShowPause() {
    _game._paused = _world.paused;
    if (_world.paused) {
        showNotice(NoticeKind::Pause, "Paused by " + (_world.pausedBy.empty() ? std::string("the host") : _world.pausedBy));
    } else {
        showNotice(NoticeKind::Pause, std::string());
    }
}

void CoopSession::showNotice(NoticeKind kind, const std::string &text) {
    _lastNotice = text;
    if (kind == NoticeKind::Pause) {
        // Held while the pause lasts; cleared on resume.
        bark(text, text.empty() ? 0.0f : 1.0e6f);
    } else if (!text.empty()) {
        bark(text, 4.0f);
    }
    if (!text.empty()) {
        _notices.push_back(text);
        while (_notices.size() > 16) {
            _notices.pop_front();
        }
        info("Co-op notice: " + text);
    }
}

void CoopSession::onMovieStarted(const std::string &name) {
    if (isHost()) {
        _hostMovieName = name.substr(0, kMaxStringBytes);
    }
}

void CoopSession::flushDestroyedObjects(Area &area) {
    area.doDestroyObjects();
}

void CoopSession::clientUpdateProjectiles(float dt) {
    for (auto it = _projectiles.begin(); it != _projectiles.end();) {
        it->age += dt;
        if (it->projectile->update(dt) || it->age > 5.0f) {
            it->projectile->reset();
            it = _projectiles.erase(it);
        } else {
            ++it;
        }
    }
}

void CoopSession::clientMirrorParty() {
    if (!isClient() || !_moduleLoaded) {
        return;
    }
    // The client's own party is presentation: its leader is the creature this
    // player controls, so the camera and HUD follow it.
    auto &party = _game.party();
    auto controlled = std::dynamic_pointer_cast<Creature>(localObjectForHost(controlledHostId()));
    try {
        std::vector<int> stale;
        for (const auto &member : party.members()) {
            if (member.npc != kNpcPlayer && (!controlled || member.creature != controlled)) {
                stale.push_back(member.npc);
            }
        }
        if (!stale.empty()) {
            party.setPartyLeader(kNpcPlayer);
            for (int npc : stale) {
                party.removeMember(npc);
            }
        }
        if (controlled && _slot.npc >= 0) {
            if (!party.isMember(*controlled)) {
                if (!party.isMemberAvailable(_slot.npc)) {
                    party.addAvailableMember(_slot.npc, controlled);
                }
                party.addMember(_slot.npc, controlled);
            }
            if (party.isMember(*controlled)) {
                party.setPartyLeader(_slot.npc);
            }
        }
    } catch (const std::exception &e) {
        warn(std::string("Co-op: could not mirror the party: ") + e.what());
    }
}

void CoopSession::present(float alpha) {
    if (!isClient() || !_moduleLoaded) {
        return;
    }
    for (auto &[id, replica] : _replicas) {
        if (!replica.interpolate || !replica.localId) {
            continue;
        }
        auto object = _game.getObjectById(replica.localId);
        if (!object) {
            continue;
        }
        const auto &from = replica.previousPosition;
        const auto &to = replica.state.position;
        Vec3 position {from.x + (to.x - from.x) * alpha, from.y + (to.y - from.y) * alpha, from.z + (to.z - from.z) * alpha};
        CoopReplication::presentTransform(*object, position, lerpAngle(replica.previousFacing, replica.state.facing, alpha));
    }
}

bool CoopSession::interceptClick(const std::shared_ptr<Object> &object) {
    if (!isClient()) {
        return false;
    }
    if (!object) {
        return true;
    }
    auto hostId = _ids.host(object->id());
    uint32_t controlled = controlledHostId();
    if (!hostId || !controlled) {
        return true;
    }
    Command command;
    command.actor = controlled;
    command.target = *hostId;
    switch (object->type()) {
    case ObjectType::Creature: {
        auto creature = std::static_pointer_cast<Creature>(object);
        auto actor = std::dynamic_pointer_cast<Creature>(localObjectForHost(controlled));
        bool hostile = actor && !creature->isDead() && _game._services.game.reputes.getIsEnemy(*actor, *creature);
        command.type = hostile ? CommandType::Attack : CommandType::UseObject;
        break;
    }
    case ObjectType::Door:
        command.type = CommandType::OpenDoor;
        break;
    default:
        command.type = CommandType::UseObject;
        break;
    }
    submitCommand(command);
    return true;
}

uint32_t CoopSession::submitCommand(Command command) {
    if (!isClient() || _clientState != ClientState::Joined || !_hostConnection) {
        return 0;
    }
    command.seq = _nextSeq++;
    if (!command.actor) {
        command.actor = controlledHostId();
    }
    send(_hostConnection, encode(command));
    return command.seq;
}

const CommandResult *CoopSession::commandResult(uint32_t seq) const {
    for (auto it = _results.rbegin(); it != _results.rend(); ++it) {
        if (it->seq == seq) {
            return &*it;
        }
    }
    return nullptr;
}

std::shared_ptr<Object> CoopSession::localObjectForHost(uint32_t hostId) const {
    if (!hostId) {
        return nullptr;
    }
    auto local = _ids.local(hostId);
    return local ? _game.getObjectById(*local) : nullptr;
}

uint32_t CoopSession::resolveHostId(const std::string &idOrTag) const {
    if (idOrTag.empty()) {
        return 0;
    }
    bool numeric = std::all_of(idOrTag.begin(), idOrTag.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
    if (numeric) {
        uint32_t id = static_cast<uint32_t>(std::stoul(idOrTag));
        return _replicas.count(id) ? id : 0;
    }
    for (const auto &[id, replica] : _replicas) {
        if (boost::iequals(replica.state.tag, idOrTag)) {
            return id;
        }
    }
    return 0;
}

// Harness

json::object CoopSession::statusJson() const {
    json::object root;
    root["role"] = coopRoleName(_config.role);
    root["mode"] = _config.mode;
    root["transport"] = _transport ? _transport->describe() : std::string("none");
    root["build"] = _config.build;
    root["k1"] = describeFingerprint(_config.k1);
    root["k2"] = describeFingerprint(_config.k2);
    root["tick"] = _game.tickCount();
    if (_transport) {
        auto stats = _transport->stats();
        json::object transport;
        transport["bytesSent"] = stats.bytesSent;
        transport["bytesReceived"] = stats.bytesReceived;
        transport["messagesSent"] = stats.messagesSent;
        transport["messagesReceived"] = stats.messagesReceived;
        root["traffic"] = std::move(transport);
    }
    if (isHost()) {
        root["generation"] = _generation;
        auto module = _game.module();
        root["module"] = module ? json::value(module->name()) : json::value(nullptr);
        root["loadKeys"] = _hostKeys.size();
        json::array clients;
        for (const auto &[connection, client] : _clients) {
            json::object entry;
            entry["id"] = client.clientId;
            entry["name"] = client.name;
            entry["address"] = client.address;
            entry["welcomed"] = client.welcomed;
            json::object slot;
            slot["status"] = client.slotRequested ? slotStatusName(client.slot.status) : "not_requested";
            slot["npc"] = client.slot.npc;
            slot["id"] = client.slot.creatureId;
            slot["tag"] = client.slot.tag;
            entry["slot"] = std::move(slot);
            entry["generation"] = client.moduleGeneration;
            entry["commandsAccepted"] = client.commandsAccepted;
            entry["commandsRejected"] = client.commandsRejected;
            json::object rejects;
            for (const auto &[reason, count] : client.rejectCounts) {
                rejects[commandRejectName(static_cast<CommandReject>(reason))] = count;
            }
            entry["rejects"] = std::move(rejects);
            entry["violations"] = client.violations;
            entry["snapshots"] = client.snapshotsSent;
            entry["snapshotBytes"] = client.snapshotBytes;
            entry["avgSnapshotBytes"] = client.snapshotsSent ? static_cast<double>(client.snapshotBytes) / client.snapshotsSent : 0.0;
            entry["maxSnapshotBytes"] = client.maxSnapshotBytes;
            entry["fullSnapshotBytes"] = client.fullSnapshotBytes;
            entry["baseline"] = client.baseline.size();
            entry["pingMs"] = _transport ? _transport->pingMs(connection) : -1;
            entry["viewing"] = client.viewing;
            entry["controlled"] = isPlayerControlled(client.slot.creatureId);
            clients.push_back(std::move(entry));
        }
        root["clients"] = std::move(clients);
        json::object reservations;
        for (const auto &[name, tag] : _reservations) {
            reservations[name] = tag;
        }
        root["reservations"] = std::move(reservations);
        json::object controlled;
        for (const auto &[connection, client] : _clients) {
            if (isPlayerControlled(client.slot.creatureId)) {
                controlled[client.slot.tag] = client.name;
            }
        }
        root["controlled"] = std::move(controlled);
        root["players"] = hostPlayerCount();
        json::object scale;
        scale["hp"] = _scale.hp;
        scale["damage"] = _scale.damage;
        scale["scaledCreatures"] = _scaled.size();
        root["enemyScale"] = std::move(scale);
        json::object options;
        options["hostOnlyTransitions"] = _config.hostOnlyTransitions;
        options["noPause"] = _config.noPause;
        options["pauseCooldown"] = _config.pauseCooldown;
        options["enemyScaling"] = _config.enemyScaling;
        root["options"] = std::move(options);
        root["paused"] = _game.isPaused();
        root["pausedBy"] = _game.isPaused() ? _pausedBy : std::string();
        {
            auto message = _ready.message(hostNow());
            json::object ready;
            ready["id"] = message.id;
            ready["active"] = _ready.active();
            ready["state"] = static_cast<int>(message.state);
            ready["destination"] = message.destination;
            ready["initiator"] = message.initiator;
            ready["secondsLeft"] = message.secondsLeft;
            json::array players;
            for (const auto &player : message.players) {
                players.push_back(json::object {{"name", player.name}, {"answer", static_cast<int>(player.answer)}, {"busy", player.busy}});
            }
            ready["players"] = std::move(players);
            root["readyCheck"] = std::move(ready);
        }
    } else {
        static const char *kStates[] {"connecting", "handshaking", "joined", "rejected", "disconnected"};
        root["state"] = kStates[static_cast<int>(_clientState)];
        if (_clientState == ClientState::Rejected) {
            json::object reject;
            reject["reason"] = rejectReasonName(_reject.reason);
            reject["detail"] = _reject.detail;
            root["reject"] = std::move(reject);
        }
        if (!_disconnectReason.empty()) {
            root["disconnect"] = _disconnectReason;
        }
        root["clientId"] = _welcome.clientId;
        json::object slot;
        slot["status"] = slotStatusName(_slot.status);
        slot["npc"] = _slot.npc;
        slot["id"] = _slot.creatureId;
        slot["tag"] = _slot.tag;
        root["slot"] = std::move(slot);
        root["module"] = _module.module;
        root["generation"] = _module.generation;
        root["loaded"] = _moduleLoaded;
        root["appliedTick"] = _appliedTick;
        root["queued"] = _snapshots.size();
        root["snapshotsApplied"] = _snapshotsApplied;
        root["snapshotsDropped"] = _snapshotsDropped;
        root["bytesReceived"] = _bytesReceived;
        root["replicas"] = _replicas.size();
        root["bound"] = _ids.size();
        root["boundByKey"] = _idsBoundByKey;
        root["idsEqual"] = _idsEqual;
        root["spawned"] = _unmatchedSpawns;
        root["unmatched"] = _spawnFailures;
        root["violations"] = _hostMessageViolations;
        root["scriptsSuppressed"] = _game.scriptRunner().isSuppressed();
        root["paused"] = _world.paused;
        root["pausedBy"] = _world.pausedBy;
        root["screen"] = static_cast<int>(_game._screen);
        root["conversationReplica"] = _game._conversation && _game._conversation->isReplica() ? json::value(_replicaDialog) : json::value(nullptr);
        if (_game._conversation && _game._conversation->isReplica()) {
            root["conversationEntry"] = _game._conversation->currentEntryIndex();
        }
        root["movie"] = static_cast<bool>(_game._movie);
        root["viewing"] = _clientViewing;
        if (_clientViewing) {
            json::array items;
            if (auto local = localObjectForHost(_clientViewing)) {
                for (const auto &item : local->items()) {
                    items.push_back(json::object {{"local", item->id()}, {"host", hostItemId(item->id())}, {"tag", item->tag()},
                                                  {"stack", item->stackSize()}});
                }
            }
            root["containerItems"] = std::move(items);
        }
        {
            json::object ready;
            ready["id"] = _clientReady.id;
            ready["state"] = static_cast<int>(_clientReady.state);
            ready["destination"] = _clientReady.destination;
            ready["initiator"] = _clientReady.initiator;
            ready["secondsLeft"] = _clientReady.secondsLeft;
            ready["answered"] = _clientReadyAnswered;
            root["readyCheck"] = std::move(ready);
        }
        json::array notices;
        for (const auto &notice : _notices) {
            notices.push_back(json::value(notice));
        }
        root["notices"] = std::move(notices);
        if (auto leader = _game.party().getLeader()) {
            root["localLeader"] = leader->tag();
        }
        if (!_results.empty()) {
            const auto &last = _results.back();
            json::object result;
            result["seq"] = last.seq;
            result["accepted"] = last.accepted;
            result["reason"] = commandRejectName(last.reason);
            result["hostTick"] = last.hostTick;
            root["lastResult"] = std::move(result);
        }
    }
    return root;
}

json::object CoopSession::dumpJson() const {
    json::object root;
    root["role"] = coopRoleName(_config.role);
    if (!isClient()) {
        return root;
    }
    root["tick"] = _appliedTick;
    root["generation"] = _loadedGeneration;
    root["controlled"] = controlledHostId();
    json::array objects;
    for (const auto &[id, replica] : _replicas) {
        const auto &s = replica.state;
        json::object entry;
        entry["id"] = id;
        entry["local"] = replica.localId;
        entry["type"] = s.type;
        entry["tag"] = s.tag;
        if (!s.key.empty()) {
            entry["key"] = s.key;
        }
        entry["pos"] = vec3Json(s.position);
        entry["facing"] = s.facing;
        if (!s.anim.empty()) {
            entry["anim"] = s.anim;
        }
        entry["hp"] = s.hp;
        entry["maxhp"] = s.maxHp;
        entry["dead"] = s.dead;
        if (s.type == static_cast<uint8_t>(ObjectType::Door) || s.type == static_cast<uint8_t>(ObjectType::Placeable)) {
            entry["open"] = s.open;
            entry["locked"] = s.locked;
        }
        if (s.attackTarget) {
            entry["attackTarget"] = s.attackTarget;
        }
        if (!s.rightWeapon.empty()) {
            entry["weapon"] = s.rightWeapon;
        }
        if (!s.armor.empty()) {
            entry["armor"] = s.armor;
        }
        if (!s.headgear.empty()) {
            entry["headgear"] = s.headgear;
        }
        if (replica.spawned) {
            entry["spawned"] = true;
        }
        // Where the client's own copy stands: must equal the host state.
        if (auto object = localObjectForHost(id)) {
            entry["localPos"] = json::array {object->position().x, object->position().y, object->position().z};
            if (auto creature = std::dynamic_pointer_cast<Creature>(object)) {
                entry["localHp"] = creature->currentHitPoints();
                entry["localDead"] = creature->isDead();
                auto equipped = [&](int slot) {
                    auto item = creature->getEquippedItem(slot);
                    return item ? item->blueprintResRef() : std::string();
                };
                entry["localArmor"] = equipped(InventorySlots::body);
                entry["localWeapon"] = equipped(InventorySlots::rightWeapon);
                entry["localAppearance"] = creature->appearance();
            }
            if (auto door = std::dynamic_pointer_cast<Door>(object)) {
                entry["localOpen"] = door->isOpen();
            }
        } else {
            entry["unbound"] = true;
        }
        objects.push_back(std::move(entry));
    }
    root["objects"] = std::move(objects);
    json::object world;
    world["screen"] = _world.screen;
    world["fade"] = _world.fadeOpacity;
    world["movie"] = _world.movie;
    world["camera"] = _world.cameraType;
    json::array party;
    for (const auto &entry : _world.party) {
        party.push_back(json::object {{"npc", entry.npc}, {"id", entry.id}});
    }
    world["party"] = std::move(party);
    world["leader"] = _world.leader;
    const auto &conversation = _world.conversation;
    if (conversation.active) {
        json::object dialog;
        dialog["dialog"] = conversation.dialog;
        dialog["entry"] = conversation.entry;
        dialog["owner"] = conversation.owner;
        dialog["speaker"] = conversation.speaker;
        json::array replies;
        for (auto reply : conversation.replies) {
            replies.push_back(reply);
        }
        dialog["replies"] = std::move(replies);
        dialog["entryEnded"] = conversation.entryEnded;
        world["conversation"] = std::move(dialog);
    } else {
        world["conversation"] = nullptr;
    }
    root["world"] = std::move(world);
    return root;
}

} // namespace game

} // namespace reone
