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

// Playtest 1 gameplay fixes (batch P1-Game, eval/spec/p1_game.md).

#include <gtest/gtest.h>

#include "reone/game/game.h"
#include "reone/game/mapexploration.h"

using namespace reone;
using namespace reone::game;

TEST(P1GameAutosave, ModuleSaveRules) {
    EXPECT_EQ(AutosaveOnEnter::Force, parseAutosaveOnEnter(std::string("force")));
    EXPECT_EQ(AutosaveOnEnter::Yes, parseAutosaveOnEnter(std::string("YES")));
    EXPECT_EQ(AutosaveOnEnter::No, parseAutosaveOnEnter(std::string("no")));
    EXPECT_EQ(AutosaveOnEnter::Missing, parseAutosaveOnEnter(std::nullopt));

    // force always saves; no never does.
    EXPECT_TRUE(shouldAutosaveOnEnter(AutosaveOnEnter::Force, false, false));
    EXPECT_FALSE(shouldAutosaveOnEnter(AutosaveOnEnter::No, true, true));
    // yes waits 15 minutes and needs the AutoSave option.
    EXPECT_FALSE(shouldAutosaveOnEnter(AutosaveOnEnter::Yes, true, false));
    EXPECT_FALSE(shouldAutosaveOnEnter(AutosaveOnEnter::Yes, false, true));
    EXPECT_TRUE(shouldAutosaveOnEnter(AutosaveOnEnter::Yes, true, true));
    // A module with no row waits 15 minutes only.
    EXPECT_TRUE(shouldAutosaveOnEnter(AutosaveOnEnter::Missing, false, true));
    EXPECT_FALSE(shouldAutosaveOnEnter(AutosaveOnEnter::Missing, true, false));
}

TEST(P1GameMapFog, PartyRevealIsADiamondOfOne) {
    MapExploration grid;
    grid.reset(89, 44);
    grid.reveal(glm::vec2(0.5f, 0.5f), MapExploration::kPartyRevealRadius);
    EXPECT_EQ(5, grid.exploredCount());
    EXPECT_TRUE(grid.isExplored(44, 22));
    EXPECT_TRUE(grid.isExplored(45, 22));
    EXPECT_TRUE(grid.isExplored(44, 21));
    EXPECT_FALSE(grid.isExplored(45, 23));
}

TEST(P1GameMapFog, PackedGridRoundTrips) {
    MapExploration grid;
    grid.reset(89, 44);
    grid.reveal(glm::vec2(0.1f, 0.9f), 3);
    grid.reveal(glm::vec2(0.8f, 0.2f), 1);
    auto words = grid.packed();
    EXPECT_EQ(89u * 44u / 32u + 1u, words.size());

    MapExploration restored;
    restored.reset(89, 44);
    ASSERT_TRUE(restored.unpack(89, 44, words));
    EXPECT_EQ(grid.exploredCount(), restored.exploredCount());
    for (int row = 0; row < 44; ++row) {
        for (int column = 0; column < 89; ++column) {
            EXPECT_EQ(grid.isExplored(column, row), restored.isExplored(column, row));
        }
    }
    // A grid of another size is refused.
    EXPECT_FALSE(restored.unpack(40, 20, words));
}

TEST(P1GameMapFog, SharedGridBytesAggregateAndApply) {
    // The host's grid is the union of what each player's character revealed;
    // a client applies it exactly (replace), never adds cells of its own.
    MapExploration host;
    host.reset(89, 44);
    host.reveal(glm::vec2(0.2f, 0.2f), MapExploration::kPartyRevealRadius); // the host's character
    host.reveal(glm::vec2(0.8f, 0.7f), MapExploration::kPartyRevealRadius); // a guest's character
    auto bytes = host.bytes();
    EXPECT_EQ((89u * 44u + 7u) / 8u, bytes.size());

    MapExploration client;
    client.reset(89, 44);
    client.reveal(glm::vec2(0.5f, 0.5f), 2); // local-only cells vanish when the host's grid arrives
    ASSERT_TRUE(client.setBytes(89, 44, bytes));
    EXPECT_EQ(host.exploredCount(), client.exploredCount());
    EXPECT_EQ(bytes, client.bytes());
    EXPECT_FALSE(client.isExplored(44, 22));

    // merge is a union; a wrong size or short buffer changes nothing.
    MapExploration other;
    other.reset(89, 44);
    other.reveal(glm::vec2(0.5f, 0.5f), 1);
    ASSERT_TRUE(client.mergeBytes(89, 44, other.bytes()));
    EXPECT_EQ(host.exploredCount() + other.exploredCount(), client.exploredCount());
    int before = client.exploredCount();
    EXPECT_FALSE(client.setBytes(40, 20, bytes));
    EXPECT_FALSE(client.setBytes(89, 44, std::vector<uint8_t>(10, 0xff)));
    EXPECT_FALSE(client.mergeBytes(89, 44, std::vector<uint8_t>(10, 0xff)));
    EXPECT_EQ(before, client.exploredCount());
}
