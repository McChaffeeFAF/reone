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

// A companion leading the party hands a conversation to the PC (playtest 2,
// item 28; eval/spec/c11_data.md).

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "../fixtures/engine.h"

#include "reone/game/action/movetopoint.h"
#include "reone/game/game.h"
#include "reone/game/object/area.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/module.h"
#include "reone/game/party.h"
#include "reone/resource/2da.h"
#include "reone/resource/gff.h"

using namespace reone;
using namespace reone::game;
using namespace reone::resource;
using namespace testing;

namespace {

class ConversationLeaderTest : public Test {
protected:
    void SetUp() override {
        _engine.init();
        ON_CALL(_engine.sceneModule().graphs(), get(_)).WillByDefault(ReturnRef(_sceneGraph));
        TwoDA::Builder appearance;
        appearance.columns({"modeltype", "walkdist", "rundist", "footsteptype", "envmap", "race", "racetex"});
        appearance.row({"S", "1", "1", "-1", "", "", ""});
        std::shared_ptr<TwoDA> table(appearance.build());
        ON_CALL(_engine.resourceModule().twoDas(), get("appearance")).WillByDefault(Return(table));
        _game = std::make_unique<Game>(GameID::KotOR, "", _engine.options(), _engine.services(), _console);
        _game->initLocalServices(); // upstream runs the leader-changed script on a switch
        _area = _game->newArea();
        TestGameModule::setActiveModuleArea(*_game, _area);

        _pc = addCreature("player", glm::vec3(1.0f, 0.0f, 0.0f));
        _pc->setPC(true); // the only player character: the lead goes back to it
        _game->party().addMember(kNpcPlayer, _pc);
        _game->party().setPlayer(_pc);
        _game->party().setActualPlayer(_pc);

        _carth = addCreature("carth", glm::vec3(5.0f, 5.0f, 0.0f));
        _game->party().addAvailableMember(2, _carth);
        _game->party().addMember(2, _carth);
        _game->party().setPartyLeader(2);
        ASSERT_EQ(_game->party().getLeader(), _carth);
    }

    std::shared_ptr<Creature> addCreature(const std::string &tag, glm::vec3 position, bool partyInteract = false) {
        auto gff = Gff::Builder()
                       .field(Gff::Field::newCExoString("Tag", tag))
                       .field(Gff::Field::newDword("Appearance_Type", 0))
                       .field(Gff::Field::newWord("SoundSetFile", 0xffff))
                       .field(Gff::Field::newByte("BodyBag", 0xff))
                       .field(Gff::Field::newByte("PerceptionRange", 0xff))
                       .field(Gff::Field::newByte("PartyInteract", partyInteract ? 1 : 0))
                       .build();
        auto creature = _game->newCreature();
        creature->deserialize(*gff, SerializedIdentityContext::templateResource());
        // Upstream creatures start as player characters, whose maximum is their level history: these fixtures
        // give NPC records (IsPC 0), so the base hit points count.
        creature->setPC(false);
        creature->setMaxHitPoints(10); // MERGE-NOTE(buildfix): upstream derives the maximum from the base
        creature->setCurrentHitPoints(10);
        creature->setPosition(position);
        _area->add(creature);
        return creature;
    }

    TestEngine _engine;
    StubConsole _console;
    NiceMock<scene::MockSceneGraph> _sceneGraph;
    std::unique_ptr<Game> _game;
    std::shared_ptr<Area> _area;
    std::shared_ptr<Creature> _pc;
    std::shared_ptr<Creature> _carth;
};

} // namespace

// Upstream hands a companion's conversation to the PC in
// StartConversationAction (handOffToPlayer / takeOverFromCompanion) and hands
// control back in Game::finishPostDialogCharacterSwitch; our
// handConversationToPlayer is no longer called. Retired with it (upstream's
// rule, which needs the fade and action pipeline): the hand-off itself, a
// party-interact object, the PC leading, a party member as the other side.
// What stays: control goes back to the companion after the conversation, and
// CancelPostDialogCharacterSwitch leaves the PC in control.

TEST_F(ConversationLeaderTest, control_goes_back_to_the_companion_when_the_conversation_ends) {
    _game->party().setPartyLeader(kNpcPlayer); // as the hand-off leaves it
    ASSERT_EQ(_game->party().getLeader(), _pc);
    _game->setPostDialogCharacterSwitch(_carth);

    _game->finishPostDialogCharacterSwitch();

    EXPECT_EQ(_game->party().getLeader(), _carth);
}

TEST_F(ConversationLeaderTest, cancelled_switch_back_leaves_the_pc_in_control) {
    _game->party().setPartyLeader(kNpcPlayer);
    _game->setPostDialogCharacterSwitch(_carth);

    _game->cancelPostDialogCharacterSwitch(); // CancelPostDialogCharacterSwitch
    _game->finishPostDialogCharacterSwitch();

    EXPECT_EQ(_game->party().getLeader(), _pc);
}

// --- Leader switch and action queues ------------------------------------------

// The owner's Taris back room (playtest 2, item 33): Carth leads and is sent to
// pick the lab door; the player switches back to the PC before he gets there.
// His order must survive the switch, or the door never opens and the scene
// behind it is lost.
TEST_F(ConversationLeaderTest, a_players_order_survives_a_leader_switch_out_of_combat) {
    auto order = _game->newAction<MoveToPointAction>(glm::vec3(20.0f, 0.0f, 0.0f));
    order->setUserAction(true);
    _carth->addAction(order);

    _game->party().setPartyLeader(kNpcPlayer);

    ASSERT_EQ(_game->party().getLeader(), _pc);
    EXPECT_EQ(_carth->getCurrentAction(), order);
}

// Retired: automatic_actions_are_reset_by_a_leader_switch. Upstream lets every member carry on
// across a leader switch (Party::onLeaderChanged MERGE-NOTE); only the combat hand-over is kept.

// Retired by the next/tests pass (eval/local_data/next/report_tests.md): a_leading_companion_hands_an_npc_conversation_to_the_pc,
// a_party_interact_object_talks_to_the_companion, the_pc_leading_keeps_its_conversation and
// a_companion_talking_to_a_party_member_is_not_handed_over tested handConversationToPlayer, which has
// no callers since upstream's StartConversationAction (handOffToPlayer / takeOverFromCompanion) owns the hand-off.
