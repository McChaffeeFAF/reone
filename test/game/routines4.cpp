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

// NWScript routines implemented in tranche 4 (docs/routines_missing.md): the
// remaining string, message, creature, party, item and placeable routines.
// Where the public documentation is silent the chosen behaviour is stated in
// the test and in docs/routines_missing.md.

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "../fixtures/engine.h"
#include "../fixtures/game.h"

#include "reone/game/effect/savingthrowincrease.h"
#include "reone/game/game.h"
#include "reone/game/location.h"
#include "reone/game/object/area.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/door.h"
#include "reone/game/object/encounter.h"
#include "reone/game/object/item.h"
#include "reone/game/object/module.h"
#include "reone/game/object/trigger.h"
#include "reone/game/object/waypoint.h"
#include "reone/game/script/routines.h"
#include "reone/resource/2da.h"
#include "reone/resource/gff.h"
#include "reone/script/executioncontext.h"
#include "reone/script/variable.h"

using namespace reone;
using namespace reone::game;
using namespace reone::resource;
using namespace reone::script;
using namespace testing;

namespace {

class Tranche4Routines : public TestWithParam<GameID> {
protected:
    void SetUp() override {
        engine.init();
        for (const char *table : {"genericdoors", "placeables"}) {
            TwoDA::Builder builder;
            builder.columns({"modelname"});
            builder.row({""});
            ON_CALL(engine.resourceModule().twoDas(), get(std::string(table)))
                .WillByDefault(Return(std::shared_ptr<TwoDA>(builder.build())));
        }
        TwoDA::Builder baseItems;
        baseItems.columns({"weapontype", "itemclass"});
        baseItems.row({"0", "armor"});
        baseItems.row({"4", "pistol"}); // WeaponType::Ranged
        ON_CALL(engine.resourceModule().twoDas(), get(std::string("baseitems")))
            .WillByDefault(Return(std::shared_ptr<TwoDA>(baseItems.build())));

        game = std::make_unique<Game>(GetParam(), std::filesystem::path {}, engine.options(), engine.services(), console);
        game->initLocalServices();
        ON_CALL(engine.sceneModule().graphs(), get(_)).WillByDefault(ReturnRef(sceneGraph));
        routines = std::make_unique<Routines>(GetParam(), game.get(), &engine.services());
        routines->init();
        area = game->newArea();
        TestGameModule::setActiveModuleArea(*game, area);
    }

    std::shared_ptr<Creature> addCreature(const glm::vec3 &position = glm::vec3(0.0f)) {
        auto creature = game->newCreature();
        creature->setPosition(position);
        area->add(creature);
        return creature;
    }

    Variable call(const std::string &name, std::vector<Variable> args) {
        int index = routines->getIndexByName(name);
        EXPECT_GE(index, 0) << name << " is not registered";
        return routines->get(index).invoke(args, execution);
    }

    static Variable object(const std::shared_ptr<Object> &o) { return Variable::ofObject(o->id()); }
    static Variable i(int v) { return Variable::ofInt(v); }
    static Variable at(float x, float y) {
        return Variable::ofLocation(std::make_shared<Location>(glm::vec3(x, y, 0.0f), 0.0f));
    }

    TestEngine engine;
    StubConsole console;
    NiceMock<scene::MockSceneGraph> sceneGraph;
    std::unique_ptr<Game> game;
    std::unique_ptr<Routines> routines;
    std::shared_ptr<Area> area;
    ExecutionContext execution;
};

constexpr int kObjectTypeCreature = 1;
constexpr int kObjectTypeWaypoint = 32;

} // namespace

// Strings

TEST_P(Tranche4Routines, insert_string_clamps_the_position_to_the_string) {
    auto insert = [&](const char *dest, const char *s, int position) {
        return call("InsertString", {Variable::ofString(dest), Variable::ofString(s), i(position)}).strValue;
    };
    EXPECT_EQ("abXYcd", insert("abcd", "XY", 2));
    EXPECT_EQ("XYabcd", insert("abcd", "XY", 0));
    EXPECT_EQ("abcdXY", insert("abcd", "XY", 4));
    EXPECT_EQ("XYabcd", insert("abcd", "XY", -3)) << "before the start inserts at the start";
    EXPECT_EQ("abcdXY", insert("abcd", "XY", 99)) << "past the end appends";
    EXPECT_EQ("XY", insert("", "XY", 5));
}

TEST_P(Tranche4Routines, int_to_hex_string_is_0x_and_eight_lower_case_digits) {
    auto hex = [&](int value) { return call("IntToHexString", {i(value)}).strValue; };
    EXPECT_EQ("0x0000007b", hex(123));
    EXPECT_EQ("0x00000000", hex(0));
    EXPECT_EQ("0xffffffff", hex(-1));
    EXPECT_EQ("0x7fffffff", hex(2147483647));
}

TEST_P(Tranche4Routines, patterns_match_wildcards_blocks_and_alternatives_ignoring_case) {
    auto test = [&](const char *pattern, const char *text) {
        return call("TestStringAgainstPattern", {Variable::ofString(pattern), Variable::ofString(text)}).intValue;
    };
    EXPECT_EQ(1, test("**(bash|open|unlock)**(chest|door)", "open the door please"));
    EXPECT_EQ(1, test("**(bash|open|unlock)**(chest|door)", "he just bashed that chest!"));
    EXPECT_EQ(0, test("**(bash|open|unlock)**(chest|door)", "close the window"));
    EXPECT_EQ(1, test("FOO**", "foobar"));
    EXPECT_EQ(1, test("foo", "FOO"));
    EXPECT_EQ(1, test("foo", "foobar")) << "text after the last piece is ignored";
    EXPECT_EQ(0, test("foo", "a foo")) << "anchored at the start";
    EXPECT_EQ(1, test("**", ""));
    EXPECT_EQ(1, test("hello*wworld", "hello \t world"));
    EXPECT_EQ(0, test("hello*wworld", "helloworld")) << "*w is one or more";
    EXPECT_EQ(1, test("room *n", "room 101"));
    EXPECT_EQ(0, test("room *n", "room x"));
    EXPECT_EQ(1, test("wow*p", "wow!!"));
    EXPECT_EQ(1, test("*a", "abc"));
    EXPECT_EQ(1, test("*a", "ab1")) << "one or more letters, the rest ignored";
    EXPECT_EQ(0, test("*a", "1ab"));
    EXPECT_EQ(1, test("yes|no", "NO")) << "top-level alternatives";
}

TEST_P(Tranche4Routines, matched_substrings_follow_the_pattern_pieces_of_the_latest_test) {
    call("TestStringAgainstPattern", {Variable::ofString("FOO**"), Variable::ofString("foobar")});
    EXPECT_EQ(2, call("GetMatchedSubstringsCount", {}).intValue);
    EXPECT_EQ("foo", call("GetMatchedSubstring", {i(0)}).strValue);
    EXPECT_EQ("bar", call("GetMatchedSubstring", {i(1)}).strValue);
    EXPECT_EQ("", call("GetMatchedSubstring", {i(2)}).strValue);
    EXPECT_EQ("", call("GetMatchedSubstring", {i(-1)}).strValue);

    call("TestStringAgainstPattern", {Variable::ofString("**(open|bash)**"), Variable::ofString("please open it")});
    EXPECT_EQ(3, call("GetMatchedSubstringsCount", {}).intValue);
    EXPECT_EQ("please ", call("GetMatchedSubstring", {i(0)}).strValue);
    EXPECT_EQ("open", call("GetMatchedSubstring", {i(1)}).strValue);
    EXPECT_EQ(" it", call("GetMatchedSubstring", {i(2)}).strValue) << "the trailing ** takes the rest";

    call("TestStringAgainstPattern", {Variable::ofString("nothing"), Variable::ofString("else")});
    EXPECT_EQ(0, call("GetMatchedSubstringsCount", {}).intValue) << "a failed match leaves no substrings";
}

// Logging and messages

TEST_P(Tranche4Routines, messages_to_the_player_reach_the_console_and_log_entries_do_not_throw) {
    auto player = addCreature();
    call("SendMessageToPC", {object(player), Variable::ofString("hello")});
    ASSERT_EQ(1u, console.lines.size());
    EXPECT_EQ("hello", console.lines[0]);
    call("SendMessageToPC", {Variable::ofObject(kObjectInvalid), Variable::ofString("nobody")});
    EXPECT_EQ(1u, console.lines.size());
    EXPECT_NO_THROW(call("WriteTimestampedLogEntry", {Variable::ofString("an entry")}));
}

TEST_P(Tranche4Routines, floating_text_on_a_creature_floats_the_string_over_it) {
    auto creature = addCreature();
    call("FloatingTextStringOnCreature", {Variable::ofString("Ouch"), object(creature), i(1)});
    EXPECT_TRUE(game->floatingText().hasText(creature->id(), "Ouch"));
    call("FloatingTextStringOnCreature", {Variable::ofString("Nope"), Variable::ofObject(kObjectInvalid), i(1)});
    EXPECT_FALSE(game->floatingText().hasText(kObjectInvalid, "Nope"));
}

TEST_P(Tranche4Routines, intentionally_stubbed_routines_answer_their_documented_defaults) {
    EXPECT_EQ(0, call("StopRumblePattern", {i(1)}).intValue);
    EXPECT_EQ("", call("RandomName", {}).strValue);
    EXPECT_NO_THROW(call("ExportAllCharacters", {}));
    EXPECT_NO_THROW(call("SuppressStatusSummaryEntry", {i(1)}));
}

INSTANTIATE_TEST_SUITE_P(BothGames, Tranche4Routines, Values(GameID::KotOR, GameID::TSL));
