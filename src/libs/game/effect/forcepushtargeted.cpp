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

#include "reone/game/effect/forcepushtargeted.h"

#include "reone/game/game.h"
#include "reone/game/object/area.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/module.h"

namespace reone {

namespace game {

void ForcePushTargetedEffect::applyTo(Object &object) {
    auto *creature = dyn_cast<Creature>(&object);
    if (!creature || !_centre || creature->isDead()) {
        return;
    }
    const glm::vec3 origin(creature->position());
    const glm::vec3 centre(_centre->position());

    // Straight away from the centre; from the exact centre, backwards.
    glm::vec2 away(origin.x - centre.x, origin.y - centre.y);
    if (glm::length(away) < 1e-3f) {
        float facing = creature->getFacing();
        away = glm::vec2(std::sin(facing), -std::cos(facing));
    }
    away = glm::normalize(away);

    std::optional<glm::vec3> destination;
    auto module = creature->game().module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        destination = origin + glm::vec3(away * kPushDistance, 0.0f);
    } else if (_ignoreTestDirectLine) {
        // Cutscene pushes cover the full distance whatever is in the way.
        glm::vec3 target(origin + glm::vec3(away * kPushDistance, 0.0f));
        destination = area->walkablePointAt(target).value_or(target);
    } else {
        // Otherwise the push stops short of whatever blocks it.
        constexpr float kStep = 0.25f;
        for (float distance = kPushDistance; distance > 0.0f; distance -= kStep) {
            glm::vec3 candidate(origin + glm::vec3(away * distance, 0.0f));
            if (!area->isStraightWalkClear(origin, candidate, creature)) {
                continue;
            }
            if (auto landed = area->walkablePointAt(candidate)) {
                destination = landed;
                break;
            }
        }
    }

    if (destination) {
        creature->setPosition(*destination);
        if (area) {
            area->determineObjectRoom(*creature);
        }
    }
    creature->face(centre);
}

} // namespace game

} // namespace reone
