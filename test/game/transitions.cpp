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

// Area transitions: transition doors and walk-over transition triggers
// (eval/spec/transitions.md).
//
// Mock defaults here are ON_CALLs only, so they never shadow another suite's.

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "../fixtures/engine.h"

#include "reone/game/game.h"
#include "reone/game/object/area.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/door.h"
#include "reone/game/object/module.h"
#include "reone/game/object/trigger.h"
#include "reone/game/party.h"
#include "reone/resource/2da.h"
#include "reone/resource/gff.h"
#include "reone/scene/collision.h"
#include "reone/scene/node/trigger.h"

using namespace reone;
using namespace reone::game;
using namespace reone::resource;
using namespace testing;

namespace {

scene::MockSceneGraph &transitionSceneGraph(TestEngine &engine) {
    static NiceMock<scene::MockSceneGraph> graph;
    // ON_CALL, not EXPECT_CALL: a default must not outlive this suite and
    // shadow the ON_CALL defaults later suites install for themselves.
    ON_CALL(engine.sceneModule().graphs(), get(_)).WillByDefault(ReturnRef(graph));
    ON_CALL(graph, newTrigger(_))
        .WillByDefault(Invoke([&engine](std::vector<glm::vec3> geometry) {
            return std::make_shared<scene::TriggerSceneNode>(
                std::move(geometry),
                graph,
                engine.services().graphics,
                engine.services().audio,
                engine.services().resource);
        }));
    ON_CALL(graph, testWalk(_, _, _, _)).WillByDefault(Return(false));
    ON_CALL(graph, testElevation(_, _))
        .WillByDefault(Invoke([](const glm::vec3 &position, scene::Collision &collision) {
            collision.intersection = position;
            collision.intersection.z = 0.0f;
            collision.material = 0;
            collision.user = nullptr;
            return true;
        }));
    return graph;
}

std::shared_ptr<TwoDA> appearanceTable() {
    TwoDA::Builder builder;
    builder.columns({"modeltype", "walkdist", "rundist", "footsteptype", "envmap", "race", "racetex"});
    builder.row({"S", "1", "1", "-1", "", "", ""});
    return std::shared_ptr<TwoDA>(builder.build());
}

std::shared_ptr<TwoDA> genericDoorsTable() {
    TwoDA::Builder builder;
    builder.columns({"modelname"});
    builder.row({""});
    return std::shared_ptr<TwoDA>(builder.build());
}

class TransitionsTest : public Test {
protected:
    void SetUp() override {
        transitionSceneGraph(_engine);
        ON_CALL(_engine.resourceModule().twoDas(), get("appearance")).WillByDefault(Return(appearanceTable()));
        ON_CALL(_engine.resourceModule().twoDas(), get("genericdoors")).WillByDefault(Return(genericDoorsTable()));
        // Other suites may leave expectations on these mocks; the model-less
        // test door asks for resource "0", which none of them names.
        EXPECT_CALL(_engine.resourceModule().walkmeshes(), get("0", _)).Times(AnyNumber());
        EXPECT_CALL(_engine.resourceModule().models(), get("0")).Times(AnyNumber());

        _game = std::make_unique<Game>(GameID::KotOR, "", _engine.options(), _engine.services(), _console);
        _area = _game->newArea();
        _engine.gameModule().setActiveModuleArea(*_game, _area);

        _leader = newCreature();
        _leader->setPosition(glm::vec3(0.0f, -1.5f, 0.0f));
        _area->add(_leader);
        _game->party().addMember(kNpcPlayer, _leader);
        _game->party().setPlayer(_leader);
        _game->party().setActualPlayer(_leader);
    }

    std::shared_ptr<Creature> newCreature() {
        auto gff = Gff::Builder()
                       .field(Gff::Field::newDword("Appearance_Type", 0))
                       .field(Gff::Field::newWord("SoundSetFile", 0xffff))
                       .field(Gff::Field::newByte("BodyBag", 0xff))
                       .field(Gff::Field::newByte("PerceptionRange", 0xff))
                       .build();
        auto creature = _game->newCreature();
        creature->deserialize(*gff, SerializedIdentityContext::templateResource());
        creature->setCurrentHitPoints(10);
        return creature;
    }

    /** A shut transition door, as the Taris elevator tar02_lowdoor is authored. */
    std::shared_ptr<Door> addTransitionDoor(bool locked, std::string onFailToOpen = "") {
        auto gff = Gff::Builder()
                       .field(Gff::Field::newByte("GenericType", 0))
                       .field(Gff::Field::newByte("Static", 0))
                       .field(Gff::Field::newByte("Locked", locked ? 1 : 0))
                       .field(Gff::Field::newByte("Plot", 1))
                       .field(Gff::Field::newByte("OpenLockDC", 100))
                       .field(Gff::Field::newResRef("OnFailToOpen", std::move(onFailToOpen)))
                       .field(Gff::Field::newFloat("X", 0.0f))
                       .field(Gff::Field::newFloat("Y", 5.0f))
                       .field(Gff::Field::newFloat("Z", 0.0f))
                       .field(Gff::Field::newByte("LinkedToFlags", 1))
                       .field(Gff::Field::newResRef("LinkedToModule", "tar_m03aa"))
                       .field(Gff::Field::newCExoString("LinkedTo", "tar03_sw03aai"))
                       .build();
        auto door = _game->newDoor();
        door->deserialize(*gff, SerializedIdentityContext::templateResource());
        _area->add(door);
        return door;
    }

    void click(const std::shared_ptr<Object> &object) {
        _game->module()->onObjectClick(object);
    }

    /** Door updates for the given simulation time, in 1/30 s steps. */
    void runDoor(Door &door, float seconds) {
        for (float t = 0.0f; t < seconds; t += 1.0f / 30.0f) {
            door.update(1.0f / 30.0f);
        }
    }

    std::pair<std::string, std::string> scheduled() const {
        return _engine.gameModule().scheduledTransition(*_game);
    }

    static std::pair<std::string, std::string> none() {
        return {std::string(), std::string()};
    }

    static std::pair<std::string, std::string> lowerCity() {
        return {std::string("tar_m03aa"), std::string("tar03_sw03aai")};
    }

    TestEngine &_engine {testEngine()};
    StubConsole _console;
    std::unique_ptr<Game> _game;
    std::shared_ptr<Area> _area;
    std::shared_ptr<Creature> _leader;
};

} // namespace

// --- Transition doors --------------------------------------------------------

TEST_F(TransitionsTest, unlocked_transition_door_click_moves_the_party) {
    auto door = addTransitionDoor(/*locked=*/false);

    click(door);

    EXPECT_EQ(scheduled(), lowerCity());
}

TEST_F(TransitionsTest, locked_transition_door_click_does_not_move_the_party) {
    auto door = addTransitionDoor(/*locked=*/true);

    click(door);
    runDoor(*door, 1.0f);

    EXPECT_EQ(scheduled(), none());
    EXPECT_FALSE(door->isOpen());
}

// k_ptar_alertsith, the elevator's OnFailToOpen, opens the door for a party in
// Sith uniform without unlocking it. The leader's try goes on through.
TEST_F(TransitionsTest, locked_transition_door_opened_by_its_fail_script_moves_the_party) {
    auto door = addTransitionDoor(/*locked=*/true);

    click(door);
    ASSERT_EQ(scheduled(), none());
    door->open(); // what the fail-to-open script's ActionOpenDoor(OBJECT_SELF) does
    runDoor(*door, 0.5f);

    EXPECT_TRUE(door->isLocked());
    EXPECT_EQ(scheduled(), lowerCity());
}

// A later click on the open, still locked door uses it: retail checks the lock
// only on a shut door.
TEST_F(TransitionsTest, open_locked_transition_door_click_moves_the_party) {
    auto door = addTransitionDoor(/*locked=*/true);
    door->open();
    runDoor(*door, 0.5f);
    ASSERT_TRUE(door->isOpen());

    click(door);

    EXPECT_EQ(scheduled(), lowerCity());
}

TEST_F(TransitionsTest, locked_transition_door_opened_long_after_the_click_does_not_move_the_party) {
    auto door = addTransitionDoor(/*locked=*/true);

    click(door);
    runDoor(*door, 6.0f);
    door->open();
    runDoor(*door, 0.5f);

    EXPECT_EQ(scheduled(), none());
}

TEST_F(TransitionsTest, pending_door_use_is_dropped_when_another_member_leads) {
    auto door = addTransitionDoor(/*locked=*/true);
    auto companion = newCreature();
    _area->add(companion);
    _game->party().addAvailableMember(0, companion);

    click(door);
    _game->party().setControlledMember(0, companion);
    ASSERT_EQ(_game->party().getLeader(), companion);
    door->open();
    runDoor(*door, 0.5f);

    EXPECT_EQ(scheduled(), none());
}
