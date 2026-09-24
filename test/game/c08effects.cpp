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

// Campaign batch C08: combat effects.
// Behaviour notes: eval/spec/c08_effects.md.

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "../fixtures/engine.h"
#include "../fixtures/game.h"
#include "../fixtures/scene.h"

#include "reone/game/action/wait.h"
#include "reone/game/effect/cutsceneparalyze.h"
#include "reone/game/effect/cutscenestunned.h"
#include "reone/game/effect/droidstun.h"
#include "reone/game/effect/forcepushed.h"
#include "reone/game/effect/forcepushtargeted.h"
#include "reone/game/effect/horrified.h"
#include "reone/game/effect/immunity.h"
#include "reone/game/effect/knockdown.h"
#include "reone/game/effect/paralyze.h"
#include "reone/game/effect/sleep.h"
#include "reone/game/effect/whirlwind.h"
#include "reone/game/game.h"
#include "reone/game/location.h"
#include "reone/game/object/area.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/module.h"
#include "reone/game/script/routines.h"
#include "reone/scene/collision.h"
#include "reone/script/executioncontext.h"
#include "reone/script/variable.h"

using namespace reone;
using namespace reone::game;
using namespace reone::resource;
using namespace reone::scene;
using namespace reone::script;
using namespace testing;

namespace {

constexpr float kTick = 1.0f / 30.0f;
using Phase = Creature::KnockdownPhase;

/** A game with no module: creatures move over a flat, open plane. */
class C08Test : public Test {
protected:
    void SetUp() override {
        _engine.init();
        _game = std::make_unique<Game>(GameID::KotOR, std::filesystem::path {}, _engine.options(), _engine.services(), _console);
        _routines = std::make_unique<Routines>(GameID::KotOR, _game.get(), &_engine.services());
        _routines->init();
    }

    std::shared_ptr<Creature> creature(glm::vec3 position = glm::vec3(0.0f)) {
        auto result = _game->newCreature();
        result->setPosition(position);
        result->setMaxHitPoints(100);
        result->setCurrentHitPoints(100);
        return result;
    }

    std::shared_ptr<Effect> pushFrom(const std::shared_ptr<Object> &caster) {
        auto effect = std::make_shared<ForcePushedEffect>();
        effect->setSaveFacingCreator(caster);
        return effect;
    }

    void run(Creature &target, float seconds) {
        int ticks = static_cast<int>(std::lround(seconds / kTick));
        for (int i = 0; i < ticks; ++i) {
            target.update(kTick);
        }
    }

    Variable call(const std::string &name, std::vector<Variable> args, std::shared_ptr<Object> caller = nullptr) {
        Routine &routine = _routines->get(_routines->getIndexByName(name));
        ExecutionContext execution;
        execution.routines = _routines.get();
        if (caller) {
            execution.args.push_back(Argument(ArgKind::Caller, Variable::ofObject(caller->id())));
        }
        return routine.invoke(args, execution);
    }

    TestEngine _engine;
    StubConsole _console;
    std::unique_ptr<Game> _game;
    std::unique_ptr<Routines> _routines;
};

/**
 * An area whose walkmesh is walkable for x < meshEdge, with a wall at
 * x = wallX that blocks straight walks crossing it.
 */
class C08AreaTest : public C08Test {
protected:
    void SetUp() override {
        C08Test::SetUp();
        ON_CALL(_engine.sceneModule().graphs(), get(_)).WillByDefault(ReturnRef(_sceneGraph));
        ON_CALL(_sceneGraph, testElevation(_, _)).WillByDefault(Invoke([this](const glm::vec3 &position, Collision &collision) {
            if (position.x >= _meshEdge) {
                return false;
            }
            collision.intersection = glm::vec3(position.x, position.y, 0.5f);
            collision.user = nullptr;
            return true;
        }));
        ON_CALL(_sceneGraph, testWalk(_, _, _, _)).WillByDefault(Invoke([this](const glm::vec3 &origin, const glm::vec3 &dest, const IUser *, Collision &) {
            return (origin.x < _wallX) != (dest.x < _wallX);
        }));
        _area = _game->newArea();
        TestGameModule::setActiveModuleArea(*_game, _area);
    }

    std::shared_ptr<Creature> placed(glm::vec3 position) {
        auto result = creature(position);
        _area->add(result);
        return result;
    }

    NiceMock<MockSceneGraph> _sceneGraph;
    std::shared_ptr<Area> _area;
    float _meshEdge {100.0f};
    float _wallX {100.0f};
};

} // namespace

// Force push: the throw.

TEST_F(C08Test, force_pushed_throws_the_target_away_from_its_creator_over_ticks) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);

    // Not teleported: the throw starts on the next tick.
    EXPECT_FLOAT_EQ(1.0f, target->position().x);
    EXPECT_NEAR(ForcePushedEffect::kPushDistance, target->knockbackRemaining(), 1e-4f);

    target->update(kTick);
    EXPECT_NEAR(1.0f + Creature::kKnockbackSpeed * kTick, target->position().x, 1e-4f);

    run(*target, 1.0f);
    EXPECT_NEAR(1.0f + ForcePushedEffect::kPushDistance, target->position().x, 1e-3f);
    EXPECT_NEAR(0.0f, target->position().y, 1e-4f);
    EXPECT_FLOAT_EQ(0.0f, target->knockbackRemaining());

    // It faces the caster: (-sin f, cos f) points back at the origin.
    float facing = target->getFacing();
    EXPECT_NEAR(-1.0f, -std::sin(facing), 1e-4f);
}

TEST_F(C08Test, force_pushed_takes_half_a_second_to_cover_its_distance) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(0.0f, -2.0f, 0.0f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*target, 0.3f);
    EXPECT_GT(target->knockbackRemaining(), 0.0f);
    EXPECT_NEAR(-2.0f - 0.3f * Creature::kKnockbackSpeed, target->position().y, 1e-3f);
    run(*target, 0.2f);
    EXPECT_NEAR(-2.0f - ForcePushedEffect::kPushDistance, target->position().y, 1e-3f);
}

TEST_F(C08Test, force_pushed_without_a_creator_goes_straight_backwards) {
    auto target = creature(glm::vec3(0.0f));
    target->setFacing(0.0f); // facing +y
    target->applyEffect(std::make_shared<ForcePushedEffect>(), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_NEAR(0.0f, target->position().x, 1e-4f);
    EXPECT_NEAR(-ForcePushedEffect::kPushDistance, target->position().y, 1e-3f);
}

TEST_F(C08Test, force_pushed_created_by_the_target_itself_goes_backwards) {
    auto target = creature(glm::vec3(5.0f, 5.0f, 0.0f));
    target->setFacing(0.0f);
    target->applyEffect(pushFrom(target), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_NEAR(5.0f - ForcePushedEffect::kPushDistance, target->position().y, 1e-3f);
}

TEST_F(C08Test, force_pushed_routine_stamps_the_caller_as_the_source) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(-1.0f, 0.0f, 0.0f));
    auto value = call("EffectForcePushed", {}, caster);
    auto effect = std::dynamic_pointer_cast<Effect>(value.engineType);
    ASSERT_TRUE(effect);
    target->applyEffect(effect, DurationType::Temporary, 0.1f);
    run(*target, 1.0f);
    EXPECT_NEAR(-1.0f - ForcePushedEffect::kPushDistance, target->position().x, 1e-3f);
}

TEST_F(C08Test, force_pushed_leaves_the_dead_and_the_immune) {
    auto caster = creature(glm::vec3(0.0f));
    auto corpse = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    corpse->damage(1000, nullptr);
    ASSERT_TRUE(corpse->isDead());
    corpse->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*corpse, 1.0f);
    EXPECT_FLOAT_EQ(1.0f, corpse->position().x);
    EXPECT_FALSE(corpse->isKnockedDown());

    auto rancor = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    rancor->applyEffect(std::make_shared<ImmunityEffect>(ImmunityType::Knockdown), DurationType::Permanent);
    rancor->applyEffect(pushFrom(caster), DurationType::Temporary, 0.25f);
    run(*rancor, 1.0f);
    EXPECT_FLOAT_EQ(1.0f, rancor->position().x);
    EXPECT_FALSE(rancor->isKnockedDown());
    EXPECT_FALSE(rancor->hasEffect(EffectType::ForcePushed));
}

// Force push: the knockdown.

TEST_F(C08Test, instant_push_falls_then_gets_up_without_lying) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    ASSERT_FALSE(target->isMovementRestricted());
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    EXPECT_EQ(Phase::Falling, target->knockdownPhase());
    EXPECT_TRUE(target->isHeldInPose());
    EXPECT_TRUE(target->isMovementRestricted());

    // No model: the fall is 1.0 s and the get-up 1.5 s.
    run(*target, 0.9f);
    EXPECT_EQ(Phase::Falling, target->knockdownPhase());
    run(*target, 0.2f);
    EXPECT_EQ(Phase::GettingUp, target->knockdownPhase());
    EXPECT_TRUE(target->isMovementRestricted());
    run(*target, 1.5f);
    EXPECT_EQ(Phase::None, target->knockdownPhase());
    EXPECT_FALSE(target->isHeldInPose());
    EXPECT_FALSE(target->isMovementRestricted());
}

TEST_F(C08Test, a_long_push_effect_keeps_the_target_down_until_it_ends) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    target->applyEffect(pushFrom(caster), DurationType::Temporary, 2.0f);
    run(*target, 1.1f);
    EXPECT_EQ(Phase::Down, target->knockdownPhase());
    run(*target, 0.8f);
    EXPECT_EQ(Phase::Down, target->knockdownPhase());
    run(*target, 0.2f);
    EXPECT_EQ(Phase::GettingUp, target->knockdownPhase());
}

TEST_F(C08Test, a_second_push_while_down_throws_again_without_restarting_the_fall) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*target, 0.6f);
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    EXPECT_NEAR(ForcePushedEffect::kPushDistance, target->knockbackRemaining(), 1e-4f);
    // The fall carries on from where it was: it ends 1.0 s after the first push.
    run(*target, 0.5f);
    EXPECT_EQ(Phase::GettingUp, target->knockdownPhase());
    run(*target, 0.5f);
    EXPECT_NEAR(1.0f + 2.0f * ForcePushedEffect::kPushDistance, target->position().x, 1e-3f);
}

TEST_F(C08Test, knocked_down_target_keeps_its_action_queue_suspended) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    target->addAction(_game->newAction<WaitAction>(0.5f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);

    // Down for 2.5 s: longer than the wait, which still has not run.
    run(*target, 2.4f);
    ASSERT_EQ(1u, target->actions().size());
    EXPECT_EQ(ActionType::Wait, target->actions().front()->type());

    // Up again: the queue resumes where it was.
    run(*target, 0.2f);
    EXPECT_EQ(Phase::None, target->knockdownPhase());
    run(*target, 0.6f);
    EXPECT_TRUE(target->actions().empty());
}

TEST_F(C08Test, dying_while_down_ends_the_knockdown) {
    auto caster = creature(glm::vec3(0.0f));
    auto target = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*target, 0.1f);
    target->damage(1000, nullptr);
    target->update(kTick);
    EXPECT_EQ(Phase::None, target->knockdownPhase());
    EXPECT_FLOAT_EQ(0.0f, target->knockbackRemaining());
}

// Knockdown.

TEST_F(C08Test, knockdown_holds_the_creature_down_for_its_duration_without_moving_it) {
    auto target = creature(glm::vec3(2.0f, 3.0f, 0.0f));
    target->applyEffect(std::make_shared<KnockdownEffect>(), DurationType::Temporary, 3.0f);
    EXPECT_EQ(Phase::Falling, target->knockdownPhase());
    run(*target, 1.1f);
    EXPECT_EQ(Phase::Down, target->knockdownPhase());
    run(*target, 2.0f);
    EXPECT_EQ(Phase::GettingUp, target->knockdownPhase());
    run(*target, 1.5f);
    EXPECT_EQ(Phase::None, target->knockdownPhase());
    EXPECT_FLOAT_EQ(2.0f, target->position().x);
    EXPECT_FLOAT_EQ(3.0f, target->position().y);
}

TEST_F(C08Test, knockdown_respects_immunity) {
    auto target = creature();
    target->applyEffect(std::make_shared<ImmunityEffect>(ImmunityType::Knockdown), DurationType::Permanent);
    target->applyEffect(std::make_shared<KnockdownEffect>(), DurationType::Temporary, 3.0f);
    EXPECT_FALSE(target->isKnockedDown());
    EXPECT_FALSE(target->hasEffect(EffectType::Knockdown));
}

// Force push targeted.

TEST_F(C08Test, force_push_targeted_throws_from_the_location_and_knocks_down) {
    auto target = creature(glm::vec3(0.0f, 1.0f, 0.0f));
    auto centre = std::make_shared<Location>(glm::vec3(0.0f), 0.0f);
    target->applyEffect(std::make_shared<ForcePushTargetedEffect>(centre, false), DurationType::Temporary, 0.5f);
    EXPECT_EQ(Phase::Falling, target->knockdownPhase());
    run(*target, 1.0f);
    EXPECT_NEAR(1.0f + ForcePushTargetedEffect::kPushDistance, target->position().y, 1e-3f);
}

TEST_F(C08Test, cutscene_push_ignores_knockdown_immunity) {
    auto target = creature(glm::vec3(1.0f, 0.0f, 0.0f));
    target->applyEffect(std::make_shared<ImmunityEffect>(ImmunityType::Knockdown), DurationType::Permanent);
    auto centre = std::make_shared<Location>(glm::vec3(0.0f), 0.0f);
    target->applyEffect(std::make_shared<ForcePushTargetedEffect>(centre, true), DurationType::Instant);
    EXPECT_TRUE(target->isKnockedDown());
    target->applyEffect(std::make_shared<ForcePushTargetedEffect>(centre, false), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_NEAR(1.0f + ForcePushTargetedEffect::kPushDistance, target->position().x, 1e-3f);
}

// The throw along the walkmesh.

TEST_F(C08AreaTest, push_lands_on_the_walkmesh_height) {
    auto caster = placed(glm::vec3(0.0f));
    auto target = placed(glm::vec3(1.0f, 0.0f, 0.5f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_NEAR(1.0f + ForcePushedEffect::kPushDistance, target->position().x, 1e-3f);
    EXPECT_FLOAT_EQ(0.5f, target->position().z);
}

TEST_F(C08AreaTest, push_stops_at_the_edge_of_the_walkmesh) {
    _meshEdge = 2.5f;
    auto caster = placed(glm::vec3(0.0f));
    auto target = placed(glm::vec3(1.0f, 0.0f, 0.5f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_LT(target->position().x, _meshEdge);
    EXPECT_GT(target->position().x, _meshEdge - Creature::kKnockbackSpeed * kTick - 1e-4f);
    EXPECT_FLOAT_EQ(0.0f, target->knockbackRemaining());
    // Still knocked down: the wall ends the throw, not the fall.
    EXPECT_TRUE(target->isKnockedDown());
}

TEST_F(C08AreaTest, push_never_passes_through_a_wall) {
    _wallX = 2.0f;
    auto caster = placed(glm::vec3(0.0f));
    auto target = placed(glm::vec3(1.0f, 0.0f, 0.5f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_LT(target->position().x, _wallX);
    EXPECT_GT(target->position().x, _wallX - Creature::kKnockbackSpeed * kTick - 1e-4f);
}

TEST_F(C08AreaTest, push_stops_against_another_creature) {
    auto caster = placed(glm::vec3(0.0f));
    auto target = placed(glm::vec3(1.0f, 0.0f, 0.5f));
    auto bystander = placed(glm::vec3(2.5f, 0.0f, 0.5f));
    target->applyEffect(pushFrom(caster), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_LT(target->position().x, 2.5f);
    EXPECT_FLOAT_EQ(2.5f, bystander->position().x);
}

TEST_F(C08AreaTest, cutscene_push_passes_walls_but_not_the_mesh_edge) {
    _wallX = 2.0f;
    _meshEdge = 3.5f;
    auto target = placed(glm::vec3(1.0f, 0.0f, 0.5f));
    auto centre = std::make_shared<Location>(glm::vec3(0.0f), 0.0f);
    target->applyEffect(std::make_shared<ForcePushTargetedEffect>(centre, true), DurationType::Instant);
    run(*target, 1.0f);
    EXPECT_GT(target->position().x, _wallX);
    EXPECT_LT(target->position().x, _meshEdge);
}

// Held states.

TEST_F(C08Test, held_state_effects_hold_the_pose_and_release_it) {
    struct Case {
        std::shared_ptr<Effect> effect;
        std::string pose;
    };
    std::vector<Case> cases {
        {std::make_shared<WhirlWindEffect>(), "whirlwind"},
        {std::make_shared<ParalyzeEffect>(), "paralyzed"},
        {std::make_shared<CutsceneParalyzeEffect>(), "paralyzed"},
        {std::make_shared<SleepEffect>(), "sleep"},
        {std::make_shared<HorrifiedEffect>(), "horror"},
    };
    for (const auto &c : cases) {
        auto target = creature();
        target->addAction(_game->newAction<WaitAction>(0.1f));
        target->applyEffect(c.effect, DurationType::Permanent);
        EXPECT_EQ(c.pose, target->getHeldPoseAnimation());
        EXPECT_TRUE(target->isHeldInPose());
        EXPECT_TRUE(target->isMovementRestricted());
        run(*target, 0.5f);
        EXPECT_EQ(1u, target->actions().size()) << c.pose;

        target->removeEffect(c.effect);
        EXPECT_EQ("", target->getHeldPoseAnimation());
        EXPECT_FALSE(target->isMovementRestricted());
        run(*target, 0.2f);
        EXPECT_TRUE(target->actions().empty()) << c.pose;
    }
}

TEST_F(C08Test, held_states_expire_with_their_duration) {
    auto target = creature();
    target->applyEffect(std::make_shared<WhirlWindEffect>(), DurationType::Temporary, 1.0f);
    run(*target, 0.9f);
    EXPECT_TRUE(target->isHeldInPose());
    run(*target, 0.2f);
    EXPECT_FALSE(target->isHeldInPose());
}

TEST_F(C08Test, paralyze_sleep_and_horror_respect_immunity_but_cutscene_forms_do_not) {
    auto target = creature();
    target->applyEffect(std::make_shared<ImmunityEffect>(ImmunityType::Paralysis), DurationType::Permanent);
    target->applyEffect(std::make_shared<ImmunityEffect>(ImmunityType::Sleep), DurationType::Permanent);
    target->applyEffect(std::make_shared<ImmunityEffect>(ImmunityType::Fear), DurationType::Permanent);
    target->applyEffect(std::make_shared<ParalyzeEffect>(), DurationType::Permanent);
    target->applyEffect(std::make_shared<SleepEffect>(), DurationType::Permanent);
    target->applyEffect(std::make_shared<HorrifiedEffect>(), DurationType::Permanent);
    EXPECT_FALSE(target->isHeldInPose());
    target->applyEffect(std::make_shared<CutsceneParalyzeEffect>(), DurationType::Permanent);
    EXPECT_EQ("paralyzed", target->getHeldPoseAnimation());
}

TEST_F(C08Test, droid_stun_holds_droids_only) {
    auto human = creature();
    human->setRacialType(RacialType::Human);
    human->applyEffect(std::make_shared<DroidStunEffect>(), DurationType::Permanent);
    EXPECT_FALSE(human->hasEffect(EffectType::DroidStun));
    EXPECT_FALSE(human->isHeldInPose());

    auto droid = creature();
    droid->setRacialType(RacialType::Droid);
    droid->applyEffect(std::make_shared<DroidStunEffect>(), DurationType::Temporary, 1.0f);
    EXPECT_EQ("disabled", droid->getHeldPoseAnimation());
    EXPECT_TRUE(droid->isMovementRestricted());
    run(*droid, 1.1f);
    EXPECT_FALSE(droid->isHeldInPose());
}

TEST_F(C08Test, cutscene_stun_stops_actions) {
    auto target = creature();
    auto stun = std::make_shared<CutsceneStunnedEffect>();
    target->applyEffect(stun, DurationType::Permanent);
    EXPECT_TRUE(target->isMovementRestricted());
    target->removeEffect(stun);
    EXPECT_FALSE(target->isMovementRestricted());
}

TEST_F(C08Test, knockdown_takes_the_pose_over_a_held_state) {
    auto target = creature();
    target->applyEffect(std::make_shared<ParalyzeEffect>(), DurationType::Permanent);
    target->applyEffect(std::make_shared<KnockdownEffect>(), DurationType::Instant);
    EXPECT_TRUE(target->isKnockedDown());
    run(*target, 3.0f);
    EXPECT_FALSE(target->isKnockedDown());
    EXPECT_TRUE(target->isHeldInPose());
}
