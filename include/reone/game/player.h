/*
 * Copyright (c) 2020-2023 The reone project contributors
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

#pragma once

#include <memory>

#include <glm/vec2.hpp>

#include "reone/input/event.h"

namespace reone {

namespace game {

class Area;
class Camera;
class Creature;
class Module;
class Party;
class Game;

/** How a driven step went (driveLeader). */
enum class DriveStep {
    /** The step was taken as asked. */
    Straight,
    /** Something was in the way: the leader went another way (slid along a wall, the edge of ground it cannot walk
     *  on, or past a creature, or was moved to a spot it fits). */
    Turned,
    /** The leader did not move. */
    Stayed
};

/**
 * Co-op fork: drives `leader` a step of `step` metres along `dir` as the keys
 * drive the party leader (Player::update). The co-op host steers a guest's
 * creature with it too, so it never steps onto ground it cannot walk on.
 * Returns how the step went.
 */
DriveStep driveLeader(Game &game, Area &area, const std::shared_ptr<Creature> &leader, const glm::vec2 &dir, float step);

/**
 * Encapsulates third-person player controls.
 */
class Player : boost::noncopyable {
public:
    Player(Module &module, Area &area, Camera &camera, const Party &party) :
        _module(module),
        _area(area),
        _camera(camera),
        _party(party) {
    }

    bool handle(const input::Event &event);
    void update(float dt);

    void stopMovement();

    bool isMovementRequested() const;
    /** Whether the last update moved the leader under direct control. */
    bool isMoving() const { return _moving; }

    /** The direction the keys ask for (camera-relative, as update() moves), and walk or run. False when no key is held. */
    bool requestedMove(float &facing, bool &walk) const;

private:
    Module &_module;
    Area &_area;
    Camera &_camera;
    const Party &_party;

    bool _moveForward {false};
    bool _moveLeft {false};
    bool _moveBackward {false};
    bool _moveRight {false};
    bool _leftPressedInMouseLook {false};
    bool _walk {false};
    bool _moving {false};

    bool handleKeyDown(const input::KeyEvent &event);
    bool handleKeyUp(const input::KeyEvent &event);
    bool handleMouseButtonDown(const input::MouseButtonEvent &event);
    bool handleMouseButtonUp(const input::MouseButtonEvent &event);
};

} // namespace game

} // namespace reone
