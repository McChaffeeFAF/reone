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

// Playtest 1 combat fixes (batch P1-Combat, eval/spec/p1_combat.md).

#include <gtest/gtest.h>

#include "reone/game/attack.h"

using namespace reone;
using namespace reone::game;

// Item 18: the Endar Spire troopers' end_onedam rifles have the no-damage
// property plus +1 damage. The one-point floor on the weapon's own damage
// made every hit deal 2 (3 on a critical) instead of 1.
TEST(P1Combat, NoDamageWeaponHasNoBaseFloor) {
    EXPECT_EQ(0, weaponBaseDamage(0, /*noDamage=*/true));
    EXPECT_EQ(0, weaponBaseDamage(-1, /*noDamage=*/true));
    EXPECT_EQ(2, weaponBaseDamage(2, /*noDamage=*/true));
    // An ordinary weapon keeps the one-point floor.
    EXPECT_EQ(1, weaponBaseDamage(0, /*noDamage=*/false));
    EXPECT_EQ(1, weaponBaseDamage(-3, /*noDamage=*/false));
    EXPECT_EQ(5, weaponBaseDamage(5, /*noDamage=*/false));
}
