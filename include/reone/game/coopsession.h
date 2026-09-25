/* Copyright (c) 2026 The reone project contributors */

#pragma once

#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <boost/json.hpp>

#include "reone/net/protocol.h"
#include "reone/net/transport.h"

#include "coopcommand.h"
#include "coopidmap.h"
#include "visualeffectpresenter.h"

namespace reone {

namespace scene {
class ModelSceneNode;
}

namespace game {

class Area;
class Creature;
class Game;
class Object;
class Projectile;

enum class CoopRole {
    None,
    Host,
    Client
};

const char *coopRoleName(CoopRole role);

struct CoopConfig {
    CoopRole role {CoopRole::None};
    std::string mode {"story"};
    std::string playerName;
    std::string preferredTag; // client: companion wanted; empty for any
    std::string build;        // must match the peer's exactly
    net::Fingerprint k1;
    net::Fingerprint k2;
    int maxClients {2}; // Story Mode: the host plus two companions
};

/** What the command line asks for: --host, --join, --coop-mode and friends. */
struct CoopLaunch {
    CoopRole role {CoopRole::None};
    uint16_t port {0};    // host: UDP port to listen on
    std::string address;  // client: host "ip:port"
    std::string mode {"story"};
    std::string playerName;
    std::string preferredTag;
    std::filesystem::path gamePath;
    std::filesystem::path k2Path; // empty unless --k2game
    std::filesystem::path executablePath;
};

/** A join request as the host's Accept/Decline prompt would show it. */
struct CoopJoinRequest {
    uint32_t clientId {0};
    std::string playerName;
    std::string companionTag;
};

/** Returns true to accept. The MVP default accepts everyone. */
using CoopJoinApprover = std::function<bool(const CoopJoinRequest &)>;

/**
 * A co-op session in Story Mode (eval/spec/coop_net.md).
 *
 * Host: runs the full single-player simulation untouched. Between ticks it
 * applies the input commands its clients sent, after validating each
 * against that client's creature; after each tick it sends every client a
 * delta snapshot of the replicated state.
 *
 * Client: a thin viewer. It loads the host's module from its own install,
 * runs no scripts and no simulation, binds its copy of each object to the
 * host's id, applies snapshots on its own ticks and interpolates between
 * them through Game::tickAlpha(). Its player sends commands.
 *
 * With no session, Game behaves exactly as single-player.
 */
class CoopSession {
public:
    CoopSession(Game &game, CoopConfig config, std::unique_ptr<net::ITransport> transport);
    ~CoopSession();

    CoopRole role() const { return _config.role; }
    bool isHost() const { return _config.role == CoopRole::Host; }
    bool isClient() const { return _config.role == CoopRole::Client; }

    // Game hooks

    /** Once per frame: transport events and messages. */
    void pollNetwork();
    /** Host, before each simulation tick: apply queued client commands. */
    void beforeTick();
    /** Host, after each simulation tick: slots, then snapshots. */
    void afterTick();
    /** Client, on each of its own ticks: apply received snapshots. */
    void clientTick(float dt);
    /** Client, per frame: interpolate replicated transforms. */
    void present(float alpha);
    /** Both: the area's GIT objects exist and no script has run yet. */
    void onModuleStructureLoaded();
    /** Client: a world click turns into a command. True when consumed. */
    bool interceptClick(const std::shared_ptr<Object> &object);
    /** Host: a visual effect started; replicated with its target. */
    void onVisualEffectBegin(const std::shared_ptr<VisualEffectPresenter::Request> &request);
    /** Host: a projectile left a weapon. */
    void onProjectileFired(const Creature &attacker, const Object &target, bool offhand, bool miss);

    void setJoinApprover(CoopJoinApprover approver) { _approver = std::move(approver); }

    /**
     * Carry out the area's pending object removals now. Area::update does it
     * on the host; a client never updates its area, so it flushes them.
     */
    static void flushDestroyedObjects(Area &area);

    // Client input

    /** Send a command for the controlled creature. Returns its sequence number. */
    uint32_t submitCommand(net::Command command);
    uint32_t controlledHostId() const { return _slot.status == net::SlotStatus::Assigned ? _slot.creatureId : 0; }
    /** Client: a host id from a host id or a tag of a replicated object. */
    uint32_t resolveHostId(const std::string &idOrTag) const;
    std::shared_ptr<Object> localObjectForHost(uint32_t hostId) const;

    // Harness

    boost::json::object statusJson() const;
    /** Client: every replicated object as its host state and local binding. */
    boost::json::object dumpJson() const;
    /** Last command result the host sent for a sequence number. */
    const net::CommandResult *commandResult(uint32_t seq) const;

private:
    struct HostClient {
        net::ConnectionId connection {0};
        uint32_t clientId {0};
        std::string name;
        std::string address;
        bool welcomed {false};
        bool slotRequested {false};
        bool slotAnswered {false};
        std::string preferredTag;
        net::SlotAssign slot;
        uint32_t moduleGeneration {0};
        bool needFull {true};
        std::map<uint32_t, net::EntityState> baseline;
        net::WorldState worldBaseline;
        CoopRateLimiter limiter;
        std::deque<net::Command> pending;
        uint32_t violations {0};
        uint64_t commandsAccepted {0};
        uint64_t commandsRejected {0};
        std::map<uint8_t, uint64_t> rejectCounts;
        uint64_t snapshotsSent {0};
        uint64_t snapshotBytes {0};
        uint64_t maxSnapshotBytes {0};
        uint64_t fullSnapshotBytes {0};
    };

    struct Replica {
        net::EntityState state;
        uint32_t localId {0};
        net::Vec3 previousPosition;
        float previousFacing {0.0f};
        bool interpolate {false};
        bool spawned {false}; // created by the client from its template
    };

    struct ClientProjectile {
        std::unique_ptr<Projectile> projectile;
        float age {0.0f};
    };

    Game &_game;
    CoopConfig _config;
    std::unique_ptr<net::ITransport> _transport;
    CoopJoinApprover _approver;

    // Host
    std::map<net::ConnectionId, HostClient> _clients;
    uint32_t _nextClientId {1};
    uint32_t _generation {0};
    const void *_hostModule {nullptr};
    std::map<uint32_t, std::string> _hostKeys; // host id -> load key
    std::vector<net::NetEvent> _pendingEvents;
    struct HostVfx {
        uint32_t handle {0};
        std::shared_ptr<VisualEffectPresenter::Request> request;
    };
    std::vector<HostVfx> _hostVfx;
    uint32_t _nextVfxHandle {1};

    // Client
    enum class ClientState {
        Connecting,
        Handshaking,
        Joined,
        Rejected,
        Disconnected
    };
    ClientState _clientState {ClientState::Connecting};
    net::ConnectionId _hostConnection {0};
    net::Welcome _welcome;
    net::Reject _reject;
    std::string _disconnectReason;
    net::SlotAssign _slot;
    net::ModuleInfo _module;
    uint32_t _loadedGeneration {0};
    bool _moduleLoaded {false};
    std::map<std::string, uint32_t> _localKeys; // load key -> local id
    std::map<uint32_t, std::string> _localKeyById;
    NetIdMap _ids;
    std::map<uint32_t, Replica> _replicas; // host id -> replica
    std::deque<net::Snapshot> _snapshots;
    net::WorldState _world;
    uint32_t _appliedTick {0};
    uint64_t _snapshotsApplied {0};
    uint64_t _snapshotsDropped {0};
    uint64_t _bytesReceived {0};
    uint32_t _nextSeq {1};
    std::deque<net::CommandResult> _results;
    std::map<uint32_t, std::shared_ptr<VisualEffectPresenter::Request>> _clientVfx; // by host handle
    std::vector<ClientProjectile> _projectiles;
    uint32_t _unmatchedSpawns {0};
    uint32_t _spawnFailures {0};
    uint32_t _idsEqual {0};
    uint32_t _idsBoundByKey {0};
    uint32_t _hostMessageViolations {0};
    std::string _lastBarkText;

    // Host
    void hostHandleConnected(const net::TransportEvent &event);
    void hostHandleDisconnected(const net::TransportEvent &event);
    void hostHandleMessage(HostClient &client, const std::vector<uint8_t> &data);
    void hostHandleHello(HostClient &client, const net::Hello &hello);
    void hostReject(HostClient &client, net::RejectReason reason, const std::string &detail);
    void hostViolation(HostClient &client, const std::string &what);
    void hostUpdateSlots();
    void hostSendModuleInfo(HostClient &client);
    void hostDetectModuleChange();
    std::map<uint32_t, net::EntityState> hostCaptureEntities() const;
    net::WorldState hostCaptureWorld() const;
    void hostSendSnapshot(HostClient &client, const std::map<uint32_t, net::EntityState> &entities,
                          const net::WorldState &world, const std::vector<net::NetEvent> &events);
    void hostCollectVfxEnds();
    void send(net::ConnectionId connection, const std::vector<uint8_t> &data);

    // Client
    void clientHandleMessage(const std::vector<uint8_t> &data);
    void clientEnterModule();
    void clientApplySnapshot(const net::Snapshot &snapshot);
    void clientApplyEntity(const net::EntityRecord &record);
    std::shared_ptr<Object> clientBind(Replica &replica);
    void clientApplyWorld(uint16_t fields, const net::WorldState &world);
    void clientApplyEvent(const net::NetEvent &event);
    void clientRetireUnbound();
    void clientMirrorParty();
    void clientUpdateProjectiles(float dt);
};

/**
 * The build identity compared in the handshake: the protocol version and a
 * hash of the engine executable, so only identical builds play together.
 */
std::string coopBuildVersion(const std::filesystem::path &executable);

/**
 * Fingerprint the installs, open the transport and start a session on game.
 * Returns null with error set when the launch is invalid or the transport
 * cannot start. Nothing is created for CoopRole::None.
 */
std::shared_ptr<CoopSession> startCoopSession(Game &game, const CoopLaunch &launch, std::string &error);

} // namespace game

} // namespace reone
