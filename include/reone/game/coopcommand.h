/* Copyright (c) 2026 The reone project contributors */

#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <string>

#include "reone/net/protocol.h"

namespace reone {

namespace game {

class Creature;
class Game;
class Object;

/** How far, in metres, a command may reach from the actor. */
constexpr float kCoopMaxCommandRange = 60.0f;
/** Commands a client may send per second of simulation. */
constexpr int kCoopMaxCommandsPerSecond = 15;

/** What a use of an object turns out to be; the session carries out the last two. */
enum class CoopUse {
    Normal,     // an action queued on the creature (executeCoopCommand)
    Container,  // walk there, then the client opens its own container screen
    Transition  // an area exit: the ready check
};

/** What a validated command acts on. */
struct CoopCommandTargets {
    std::shared_ptr<Creature> actor;
    std::shared_ptr<Object> target;
    CoopUse use {CoopUse::Normal};
};

/**
 * Does any node of this dialog open a store, start Pazaak or load a
 * minigame module (a "*mg" module)? Read from the action scripts' compiled
 * code, never run. Cached per dialog.
 */
bool coopDialogOffersStoreOrMinigame(Game &game, const std::string &dialogResRef);

/**
 * Check one client command against the creature that client controls.
 *
 * The host is the authority: a client may only drive its own creature, only
 * while it is alive and in the current area, only at targets that exist in
 * that area within reach, and only with items, feats and powers that
 * creature actually has. Story state the host owns (a conversation or a
 * cutscene in progress, a load) blocks input for everyone.
 */
net::CommandReject validateCoopCommand(
    Game &game,
    const net::Command &command,
    uint32_t controlledId,
    CoopCommandTargets &targets);

/**
 * Queue a validated command as the normal action a player's input queues:
 * the same actions Module::onObjectClick and the action bar queue. Uses the
 * session carries out itself (containers, exits) are left alone.
 */
void executeCoopCommand(Game &game, const net::Command &command, const CoopCommandTargets &targets);

/** A sliding one-second window over simulation ticks. */
class CoopRateLimiter {
public:
    bool allow(uint64_t tick, int tickRate, int perSecond = kCoopMaxCommandsPerSecond);

private:
    std::deque<uint64_t> _ticks;
};

} // namespace game

} // namespace reone
