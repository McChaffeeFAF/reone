/* Copyright (c) 2026 The reone project contributors */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace reone {

namespace net {

/**
 * Co-op wire protocol (eval/spec/coop_net.md).
 *
 * Host-authoritative: the host simulates, clients send input commands and
 * render the snapshots the host sends back. Every message starts with a
 * MessageType byte. Every decoder rejects truncated input, trailing bytes,
 * over-long strings, oversized lists, out-of-range enums and non-finite
 * floats, so nothing malformed reaches the game.
 */

constexpr uint16_t kProtocolVersion = 1;

/** A client message is small: a hello, a slot request or one command. */
constexpr size_t kMaxClientMessageBytes = 2048;
/** A full snapshot of a large area stays well under this. */
constexpr size_t kMaxHostMessageBytes = 1024 * 1024;
constexpr size_t kMaxStringBytes = 128;
constexpr size_t kMaxEntities = 4096;
constexpr size_t kMaxEvents = 1024;
constexpr size_t kMaxReplies = 64;
constexpr size_t kMaxPartyEntries = 16;

enum class MessageType : uint8_t {
    Hello = 1,         // client -> host
    Welcome = 2,       // host -> client
    Reject = 3,        // host -> client
    SlotRequest = 4,   // client -> host
    SlotAssign = 5,    // host -> client
    ModuleInfo = 6,    // host -> client
    Snapshot = 7,      // host -> client
    Command = 8,       // client -> host
    CommandResult = 9, // host -> client
    Bye = 10           // either way
};

/** Message types a host accepts from a client. Anything else is a violation. */
bool isClientMessage(MessageType type);
/** Message types a client accepts from the host. */
bool isHostMessage(MessageType type);

/** First byte of a message, if it is a known type. */
std::optional<MessageType> peekType(const std::vector<uint8_t> &bytes);

const char *messageTypeName(MessageType type);

struct Vec3 {
    float x {0.0f};
    float y {0.0f};
    float z {0.0f};

    bool operator==(const Vec3 &o) const { return x == o.x && y == o.y && z == o.z; }
    bool operator!=(const Vec3 &o) const { return !(*this == o); }
};

// Handshake

/** Install fingerprint: hashes over chitin.key, the module list and dialog.tlk. */
struct Fingerprint {
    bool present {false};
    uint64_t key {0};
    uint64_t modules {0};
    uint64_t tlk {0};

    bool operator==(const Fingerprint &o) const {
        return present == o.present && key == o.key && modules == o.modules && tlk == o.tlk;
    }
    bool operator!=(const Fingerprint &o) const { return !(*this == o); }
};

struct Hello {
    uint16_t protocol {kProtocolVersion};
    std::string build;
    std::string mode; // "story" (MVP) or "free"
    std::string playerName;
    Fingerprint k1;
    Fingerprint k2;
};

struct Welcome {
    uint32_t clientId {0};
    uint32_t hostTick {0};
    uint16_t tickRate {30};
    std::string mode;
};

enum class RejectReason : uint8_t {
    ProtocolMismatch = 1,
    BuildMismatch = 2,
    FilesMismatchK1 = 3,
    FilesMismatchK2 = 4,
    ModeMismatch = 5,
    SessionFull = 6,
    Declined = 7,
    Malformed = 8,
    Kicked = 9
};

const char *rejectReasonName(RejectReason reason);

struct Reject {
    RejectReason reason {RejectReason::Malformed};
    std::string detail;
};

/** The client asks for a companion slot. Empty tag: any free companion. */
struct SlotRequest {
    std::string preferredTag;
};

enum class SlotStatus : uint8_t {
    Assigned = 1, // the client controls creatureId
    Waiting = 2,  // accepted, but no companion is free yet
    Released = 3, // the companion left the party; waiting again
    Declined = 4  // the host declined the request
};

const char *slotStatusName(SlotStatus status);

struct SlotAssign {
    SlotStatus status {SlotStatus::Waiting};
    int32_t npc {-1};
    uint32_t creatureId {0};
    std::string tag;
};

/** What the client needs to build the host's player character locally. */
struct PlayerLook {
    uint32_t hostId {0};
    int32_t appearance {0};
    uint8_t gender {0};
    std::string name;
};

/** The host entered a module: the client loads it from its own install. */
struct ModuleInfo {
    uint32_t generation {0};
    std::string module;
    PlayerLook player;
};

// Snapshots

enum EntityField : uint16_t {
    kFieldIdentity = 1 << 0, // type, key, tag, template: sent once per module visit
    kFieldPosition = 1 << 1,
    kFieldFacing = 1 << 2,
    kFieldAnim = 1 << 3, // animation name and the time into it
    kFieldVitals = 1 << 4,
    kFieldWeapons = 1 << 5, // main hand, off hand and body armor templates
    kFieldOpenLock = 1 << 6,
    kFieldDoor = 1 << 7,
    kFieldFlags = 1 << 8,
    kFieldRemoved = 1 << 9,
    kFieldTarget = 1 << 10,
    kFieldAllMask = (1 << 11) - 1
};

enum EntityFlag : uint8_t {
    kFlagVisible = 1 << 0,
    kFlagSelectable = 1 << 1,
    kFlagInCombat = 1 << 2,
    kFlagInConversation = 1 << 3
};

/** Replicated state of one object, keyed by the host's object id. */
struct EntityState {
    uint32_t id {0};
    uint8_t type {0}; // game::ObjectType
    std::string key;  // stable load key: matches the client's own copy
    std::string tag;
    std::string resref;
    Vec3 position;
    float facing {0.0f};
    std::string anim;
    float animTime {0.0f};
    uint16_t animFlags {0}; // scene::AnimationFlags of the playing channel
    float animSpeed {1.0f};
    int16_t hp {0};
    int16_t maxHp {0};
    bool dead {false};
    std::string rightWeapon;
    std::string leftWeapon;
    std::string armor;
    bool open {false};
    bool locked {false};
    uint8_t doorState {0};
    uint8_t doorTransition {0};
    uint8_t flags {0};
    uint32_t attackTarget {0};
};

/** One entity in a snapshot: the id and the fields that changed. */
struct EntityRecord {
    uint16_t fields {0};
    EntityState state;
};

enum WorldField : uint16_t {
    kWorldScreen = 1 << 0,
    kWorldFade = 1 << 1,
    kWorldMovie = 1 << 2,
    kWorldCamera = 1 << 3,
    kWorldConversation = 1 << 4,
    kWorldParty = 1 << 5,
    kWorldAllMask = (1 << 6) - 1
};

struct ConversationState {
    bool active {false};
    uint8_t kind {0}; // 0 dialog, 1 computer
    std::string dialog;
    int32_t entry {-1};
    uint32_t owner {0};
    std::string speaker;
    std::vector<int32_t> replies; // reply node indices, in list order
    bool entryEnded {false};

    bool operator==(const ConversationState &o) const {
        return active == o.active && kind == o.kind && dialog == o.dialog && entry == o.entry &&
               owner == o.owner && speaker == o.speaker && replies == o.replies && entryEnded == o.entryEnded;
    }
    bool operator!=(const ConversationState &o) const { return !(*this == o); }
};

struct PartyEntry {
    int8_t npc {-1};
    uint32_t id {0};

    bool operator==(const PartyEntry &o) const { return npc == o.npc && id == o.id; }
};

struct WorldState {
    uint8_t screen {0}; // game::Game::Screen
    float fadeOpacity {0.0f};
    Vec3 fadeColor;
    bool movie {false};
    uint8_t cameraType {0};
    uint32_t cameraId {0};
    ConversationState conversation;
    std::vector<PartyEntry> party;
    uint32_t leader {0};
};

enum class EventKind : uint8_t {
    VfxBegin = 1,  // handle, row, target (0: at location), location, facing
    VfxEnd = 2,    // handle
    Projectile = 3 // a: attacker, b: target, flags: bit0 offhand, bit1 miss
};

struct NetEvent {
    EventKind kind {EventKind::VfxBegin};
    uint32_t handle {0};
    uint32_t row {0};
    uint32_t a {0};
    uint32_t b {0};
    Vec3 location;
    float facing {0.0f};
    uint8_t flags {0};
};

struct Snapshot {
    uint32_t tick {0};
    uint32_t generation {0};
    bool full {false};
    uint16_t worldFields {0};
    WorldState world;
    std::vector<EntityRecord> entities;
    std::vector<NetEvent> events;
};

// Input

enum class CommandType : uint8_t {
    MoveTo = 1,
    Attack = 2,
    UseObject = 3,
    OpenDoor = 4,
    Cancel = 5,
    UseItem = 6,
    UseFeat = 7,
    UsePower = 8,
    UseSkill = 9 // param: skill id, on a door, placeable or mine (Security on a locked door)
};

const char *commandTypeName(CommandType type);

/** One input command. The host checks it against the sender's creature. */
struct Command {
    uint32_t seq {0};
    CommandType type {CommandType::Cancel};
    uint32_t actor {0};  // host id of the creature the client claims to control
    uint32_t target {0}; // host id, 0 for none
    Vec3 point;
    bool run {true};
    int32_t param {0};  // feat, spell or skill id
    std::string item;   // item tag or template for UseItem
};

enum class CommandReject : uint8_t {
    None = 0,
    NoSlot = 1,          // the client controls nothing yet
    NotControlled = 2,   // actor is not the client's creature
    ActorUnavailable = 3, // dead, gone, or not in the area
    TargetInvalid = 4,
    TargetTooFar = 5,
    PointInvalid = 6,
    Busy = 7,            // a conversation, cutscene or load is running
    RateLimited = 8,
    NotSupported = 9,
    ItemUnavailable = 10,
    FeatUnavailable = 11,
    PowerUnavailable = 12,
    SkillUnavailable = 13
};

const char *commandRejectName(CommandReject reason);

struct CommandResult {
    uint32_t seq {0};
    bool accepted {false};
    CommandReject reason {CommandReject::None};
    uint32_t hostTick {0};
};

struct Bye {
    std::string reason;
};

// Encoding. encode* returns the whole message, type byte included.

std::vector<uint8_t> encode(const Hello &message);
std::vector<uint8_t> encode(const Welcome &message);
std::vector<uint8_t> encode(const Reject &message);
std::vector<uint8_t> encode(const SlotRequest &message);
std::vector<uint8_t> encode(const SlotAssign &message);
std::vector<uint8_t> encode(const ModuleInfo &message);
std::vector<uint8_t> encode(const Snapshot &message);
std::vector<uint8_t> encode(const Command &message);
std::vector<uint8_t> encode(const CommandResult &message);
std::vector<uint8_t> encode(const Bye &message);

// Decoding: false for anything malformed; the output is then unspecified.

bool decode(const std::vector<uint8_t> &bytes, Hello &out);
bool decode(const std::vector<uint8_t> &bytes, Welcome &out);
bool decode(const std::vector<uint8_t> &bytes, Reject &out);
bool decode(const std::vector<uint8_t> &bytes, SlotRequest &out);
bool decode(const std::vector<uint8_t> &bytes, SlotAssign &out);
bool decode(const std::vector<uint8_t> &bytes, ModuleInfo &out);
bool decode(const std::vector<uint8_t> &bytes, Snapshot &out);
bool decode(const std::vector<uint8_t> &bytes, Command &out);
bool decode(const std::vector<uint8_t> &bytes, CommandResult &out);
bool decode(const std::vector<uint8_t> &bytes, Bye &out);

// Entity deltas

/** Fields of cur that differ from prev beyond the replication tolerances. */
uint16_t diffEntity(const EntityState &prev, const EntityState &cur);

/** Copy the fields named in mask from src into dst. */
void mergeEntity(EntityState &dst, const EntityState &src, uint16_t mask);

/** Facing is sent as a u16 over [0, 2pi). */
uint16_t quantizeFacing(float radians);
float dequantizeFacing(uint16_t value);

} // namespace net

} // namespace reone
