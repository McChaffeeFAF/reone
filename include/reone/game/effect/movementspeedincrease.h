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

#include "../effect.h"

namespace reone {

namespace game {

<<<<<<< HEAD
/** Speeds movement: the speed percentage is integer 0. */
class MovementSpeedIncreaseEffect : public CopyableEffect<MovementSpeedIncreaseEffect> {
=======
/** Contributes while applied, through Creature::getMovementSpeedFactor. */
class MovementSpeedIncreaseEffect : public Effect {
>>>>>>> coop/harness
public:
    MovementSpeedIncreaseEffect(int newSpeedPercent) :
        CopyableEffect(EffectType::MovementSpeedIncrease) {
        setSaveFacingInteger(0, newSpeedPercent);
    }

<<<<<<< HEAD
    EffectApplicationResult onApply(Object &object, EffectInstance &) override;
    void onRemove(Object &object, const EffectInstance &) override;
=======
    void applyTo(Object &object) override {}

    int newSpeedPercent() const { return _newSpeedPercent; }

private:
    int _newSpeedPercent;
>>>>>>> coop/harness
};

} // namespace game

} // namespace reone
