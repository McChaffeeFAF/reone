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

#include "reone/game/coopminigame.h"

#include <algorithm>
#include <cmath>

#include "reone/game/party.h"

namespace reone {

namespace game {

StoryState captureStory(Game &game) {
    StoryState state;
    state.strings = game.globalStrings();
    state.booleans = game.globalBooleans();
    state.numbers = game.globalNumbers();
    state.gold = game.party().gold();
    state.xp = game.party().xp();
    return state;
}

void restoreStory(Game &game, const StoryState &state) {
    for (const auto &[name, value] : game.globalStrings()) {
        auto it = state.strings.find(name);
        std::string wanted = it != state.strings.end() ? it->second : std::string();
        if (value != wanted) {
            game.setGlobalString(name, wanted);
        }
    }
    for (const auto &[name, value] : game.globalBooleans()) {
        auto it = state.booleans.find(name);
        bool wanted = it != state.booleans.end() && it->second;
        if (value != wanted) {
            game.setGlobalBoolean(name, wanted);
        }
    }
    for (const auto &[name, value] : game.globalNumbers()) {
        auto it = state.numbers.find(name);
        int wanted = it != state.numbers.end() ? it->second : 0;
        if (value != wanted) {
            game.setGlobalNumber(name, wanted);
        }
    }
    int gold = game.party().gold();
    if (gold > state.gold) {
        game.party().takeGold(gold - state.gold);
    } else if (gold < state.gold) {
        game.party().giveGold(state.gold - gold);
    }
    if (game.party().xp() != state.xp) {
        game.party().setXP(state.xp);
    }
}

void CoopMiniGame::begin(net::MiniGameKind kind, std::string module, uint32_t client, std::string owner, bool sandboxed) {
    *this = CoopMiniGame();
    _running = true;
    _kind = kind;
    _module = std::move(module);
    _client = client;
    _owner = std::move(owner);
    _sandboxed = sandboxed && client != 0;
}

void CoopMiniGame::handOver(uint32_t client, std::string owner) {
    if (!_running) {
        return;
    }
    _client = client;
    _owner = client ? std::move(owner) : std::string();
    _hasControl = false;
    _lastSeq = 0;
    _pendingPitch = _pendingYaw = 0.0f;
}

CoopMiniGame::Verdict CoopMiniGame::submit(uint32_t client, const net::MiniGameControl &control, uint64_t tick) {
    if (!remoteOwned()) {
        return Verdict::NotRunning;
    }
    if (client != _client) {
        return Verdict::NotOwner;
    }
    if (_hasControl && control.seq <= _lastSeq) {
        return Verdict::Stale;
    }
    _hasControl = true;
    _lastSeq = control.seq;
    _lastTick = tick;
    _control = control;
    // One-shot aim adds up until the next tick uses it; a flood cannot turn the turret more than half a turn.
    _pendingPitch = std::clamp(_pendingPitch + control.pitchDelta, -90.0f, 90.0f);
    _pendingYaw = std::clamp(_pendingYaw + control.yawDelta, -90.0f, 90.0f);
    return Verdict::Accepted;
}

CoopMiniGame::Verdict CoopMiniGame::quit(uint32_t client) {
    if (!remoteOwned()) {
        return Verdict::NotRunning;
    }
    if (client != _client) {
        return Verdict::NotOwner;
    }
    _quit = true;
    _client = 0;
    _owner.clear();
    _hasControl = false;
    _pendingPitch = _pendingYaw = 0.0f;
    return Verdict::Accepted;
}

void CoopMiniGame::apply(MiniGameInput &input, uint64_t tick) {
    if (!remoteOwned()) {
        return;
    }
    bool fresh = _hasControl && tick >= _lastTick && tick - _lastTick <= kMiniGameInputHoldTicks;
    input.steer = fresh ? _control.steer : 0.0f;
    input.fire = fresh && _control.fire;
    input.pitchRate = fresh ? _control.pitchRate : 0.0f;
    input.yawRate = fresh ? _control.yawRate : 0.0f;
    input.pitchDelta = _pendingPitch;
    input.yawDelta = _pendingYaw;
    _pendingPitch = 0.0f;
    _pendingYaw = 0.0f;
}

CoopMiniGame::Outcome CoopMiniGame::end(uint64_t ticks, float elapsed, bool playerDead, int racePrize) {
    Outcome outcome;
    outcome.client = _client;
    outcome.owner = _owner;
    outcome.kind = _kind;
    outcome.quit = _quit;
    outcome.finished = !_quit && !playerDead;
    outcome.elapsed = std::max(0.0f, elapsed);
    outcome.ticks = ticks;
    outcome.sandboxed = _sandboxed;
    outcome.prize = _client != 0 ? miniGamePrize(_kind, outcome.finished, outcome.quit, racePrize) : 0;
    _running = false;
    return outcome;
}

int miniGamePrize(net::MiniGameKind kind, bool finished, bool quit, int racePrize) {
    return kind == net::MiniGameKind::SwoopRace && finished && !quit ? std::max(0, racePrize) : 0;
}

net::MiniGameState captureMiniGameState(const MiniGameSession &session, const std::string &module, const std::string &owner) {
    net::MiniGameState state;
    state.kind = session.type() == MinigameType::Turret ? net::MiniGameKind::Turret : net::MiniGameKind::SwoopRace;
    state.module = module.substr(0, 16);
    state.owner = owner.substr(0, 32);
    state.tick = static_cast<uint32_t>(std::min<uint64_t>(session.tickCount(), UINT32_MAX));
    state.elapsed = std::max(0.0f, session.elapsed());
    state.speed = session.playerSpeed();
    auto finite = [](float v) { return std::isfinite(v) ? std::clamp(v, -99999.0f, 99999.0f) : 0.0f; };
    state.offset = {finite(session.offset().x), finite(session.offset().y), finite(session.offset().z)};
    if (auto player = session.player()) {
        state.hp = static_cast<int16_t>(std::clamp(player->hitPoints, 0, 32767));
        state.maxHp = static_cast<int16_t>(std::clamp(player->maxHitPoints, 0, 32767));
        state.finished = player->dead;
    }
    for (const auto &actor : session.actors()) {
        if (state.actors.size() >= net::kMaxMiniGameActors) {
            break;
        }
        net::MiniGameActorState entry;
        entry.kind = actor.kind == MiniGameActorKind::Player     ? net::MiniGameRole::Player
                     : actor.kind == MiniGameActorKind::Obstacle ? net::MiniGameRole::Obstacle
                                                                 : net::MiniGameRole::Enemy;
        entry.hp = static_cast<int16_t>(std::clamp(actor.hitPoints, 0, 32767));
        entry.dead = actor.dead;
        entry.position = {finite(actor.position.x), finite(actor.position.y), finite(actor.position.z)};
        state.actors.push_back(entry);
    }
    return state;
}

} // namespace game

} // namespace reone
