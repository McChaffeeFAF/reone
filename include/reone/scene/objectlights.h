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

#include "reone/graphics/types.h"

namespace reone {

namespace scene {

/**
 * Per-object lighting of dynamic objects (creatures, placeables, doors and
 * what they carry). Rooms keep their baked lightmaps and are not lit this way.
 *
 * Each dynamic object is lit by at most kMaxObjectLights lights, picked from
 * every light in the scene:
 *
 * - a light qualifies when it is flagged to affect dynamic objects, either by
 *   its dynamic type (1 or 2) or by its affect-dynamic flag, has a positive
 *   radius and a non-black colour, and the object's centre lies within its
 *   radius;
 * - qualifying lights are ordered by priority (1 first, 5 last), then by
 *   dynamic type (1, then 2, then the rest), then by distance relative to the
 *   radius (nearest first); the first kMaxObjectLights are used.
 *
 * The chosen lights fall off as 1 / (1 + 4.5 (d / r)^2).
 */
struct ObjectLightSource {
    glm::vec3 position {0.0f};
    glm::vec3 color {0.0f};
    float multiplier {1.0f};
    float radius {0.0f};
    int priority {0};
    int dynamicType {0};
    bool affectDynamic {false};
    bool ambientOnly {false};
};

/** Whether the light may light dynamic objects at all. */
bool isDynamicObjectLight(const ObjectLightSource &light);

/**
 * Indices into lights of the lights that light an object centred at
 * objectCenter, best first, at most maxLights.
 */
std::vector<int> selectObjectLights(const std::vector<ObjectLightSource> &lights,
                                    const glm::vec3 &objectCenter,
                                    int maxLights = graphics::kMaxObjectLights);

/** Fall-off of an object light of the given radius at distance. */
float objectLightAttenuation(float radius, float distance);

} // namespace scene

} // namespace reone
