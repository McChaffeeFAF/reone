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

<<<<<<< HEAD
#include <algorithm>
#include <array>
#include <functional>

#include "reone/game/action/attackobject.h"
#include "reone/game/action/docommand.h"
#include "reone/game/action/jumptolocation.h"
#include "reone/game/action/jumptoobject.h"
#include "reone/game/action/playanimation.h"
#include "reone/game/combatfeedback.h"
#include "reone/game/d20/classes.h"
#include "reone/game/d20/feats.h"
#include "reone/game/d20/spells.h"
#include "reone/game/difficultyoptions.h"
#include "reone/game/effect/creaturestate.h"
=======
#include <cmath>
#include <cstdio>

#include "reone/system/portablemath.h"
#include "reone/game/d20/forms.h"
#include "reone/resource/k2merge.h"
#include "reone/game/d20/k2feats.h"
#include "reone/game/d20/prestige.h"
#include "reone/game/action/attackobject.h"
#include "reone/game/action/interactobject.h"
#include "reone/game/action/unlockobject.h"
#include "reone/game/action/useskill.h"
#include "reone/game/action/cutsceneattack.h"
#include "reone/game/action/barkstring.h"
#include "reone/game/action/docommand.h"
#include "reone/game/action/jumptolocation.h"
#include "reone/game/action/jumptoobject.h"
#include "reone/game/action/movetolocation.h"
>>>>>>> coop/harness
#include "reone/game/effect/linkeffects.h"
#include "reone/game/effect/visual.h"
#include "reone/game/equipmentrules.h"
#include "reone/game/event.h"
<<<<<<< HEAD
#include "reone/game/forcerules.h"
#include "reone/game/game.h"
#include "reone/game/menupresentation.h"
#include "reone/game/object/areaofeffect.h"
=======
#include "reone/game/coopcontrol_policy.h"
#include "reone/game/coopsession.h"
#include "reone/game/game.h"
#include "reone/game/creaturestates.h"
#include "reone/game/gameclock.h"
>>>>>>> coop/harness
#include "reone/game/object/door.h"
#include "reone/game/object/encounter.h"
#include "reone/game/object/placeable.h"
#include "reone/game/object/trigger.h"
#include "reone/game/reputes.h"
#include "reone/game/shapequery.h"
#include "reone/game/script/routine/argutil.h"
#include "reone/game/script/routine/patternmatch.h"
#include "reone/game/script/routine/context.h"
#include "reone/game/script/routine/objectutil.h"
#include "reone/game/script/routines.h"
#include "reone/game/shaperules.h"
#include "reone/game/talent.h"
#include "reone/game/talents.h"
#include "reone/game/party.h"
#include "reone/game/action/movetoobject.h"
#include "reone/game/object/item.h"
#include "reone/audio/di/services.h"
#include "reone/audio/mixer.h"
#include "reone/game/di/services.h"
#include "reone/game/difficultyoptions.h"
#include "reone/game/object/area.h"
#include "reone/game/object/module.h"
#include "reone/game/journal.h"
#include "reone/resource/provider/dialogs.h"
#include "reone/game/object/sound.h"
#include "reone/game/traps.h"
#include "reone/resource/di/services.h"
#include "reone/resource/provider/audioclips.h"
#include "reone/resource/2da.h"
#include "reone/resource/provider/2das.h"
#include "reone/resource/provider/gffs.h"
<<<<<<< HEAD
=======
#include "reone/resource/gff.h"
>>>>>>> coop/harness
#include "reone/resource/strings.h"
#include "reone/scene/collision.h"
#include "reone/script/executioncontext.h"
#include "reone/script/routine/exception/argument.h"
#include "reone/script/routine/exception/notimplemented.h"
#include "reone/script/variable.h"
#include "reone/system/logutil.h"
#include "reone/system/randomutil.h"

#define R_VOID script::VariableType::Void
#define R_INT script::VariableType::Int
#define R_FLOAT script::VariableType::Float
#define R_OBJECT script::VariableType::Object
#define R_STRING script::VariableType::String
#define R_EFFECT script::VariableType::Effect
#define R_EVENT script::VariableType::Event
#define R_LOCATION script::VariableType::Location
#define R_TALENT script::VariableType::Talent
#define R_VECTOR script::VariableType::Vector
#define R_ACTION script::VariableType::Action

#ifdef _DEBUG
static constexpr bool kShipBuild = false;
#else
static constexpr bool kShipBuild = true;
#endif

using namespace reone::script;
using namespace reone::scene;

namespace reone {

namespace game {

<<<<<<< HEAD
// An optional creature argument: scripts pass OBJECT_INVALID for it, and a
// routine treats that like an object that is not a creature.
static std::shared_ptr<Creature> getCreatureOrNull(const std::vector<Variable> &args, int index, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, index, ctx);
    return object ? dyn_cast<Creature>(object) : nullptr;
}

// The metamagic answered outside a cast: none.
static constexpr int kNoMetaMagic = 255;

// An object that may be absent, as the rules take it: none for OBJECT_INVALID.
static std::optional<std::reference_wrapper<const Object>> getOptionalObject(const std::shared_ptr<Object> &object) {
    if (!object) {
        return std::nullopt;
    }
    return std::cref(*object);
}

=======
// dyn_cast that tolerates a null object (an OBJECT_INVALID argument).
// The calling object, null when the routine runs without one (tests, console).
static std::shared_ptr<Object> callerOrNull(const RoutineContext &ctx) {
    const Variable *caller = ctx.execution.findArg(ArgKind::Caller);
    return caller ? ctx.game.getObjectById(caller->objectId) : nullptr;
}

static std::shared_ptr<Creature> asCreature(const std::shared_ptr<Object> &object) {
    return object ? dyn_cast<Creature>(object) : nullptr;
}

>>>>>>> coop/harness
static Variable Random(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nMaxInteger = getInt(args, 0);
    if (nMaxInteger <= 0) {
        return Variable::ofInt(0);
    }

    // Transform

    // Execute
    return Variable::ofInt(randomInt(0, nMaxInteger - 1));
}

static Variable PrintString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);

    // Transform

    // Execute
    info(sString);
    return Variable::ofNull();
}

static Variable PrintFloat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fFloat = getFloat(args, 0);
    auto nWidth = getIntOrElse(args, 1, 18);
    auto nDecimals = getIntOrElse(args, 2, 9);

    // Transform

    // Execute
    // Debug output only: width and decimals as documented, to the log like PrintString.
    char text[128];
    std::snprintf(text, sizeof(text), "%*.*f", std::clamp(nWidth, 0, 64), std::clamp(nDecimals, 0, 32), fFloat);
    info(text);
    return Variable::ofNull();
}

static Variable FloatToString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fFloat = getFloat(args, 0);
    auto nWidth = getIntOrElse(args, 1, 18);
    auto nDecimals = getIntOrElse(args, 2, 9);

    // Transform
    // nwscript.nss: the width is 0 to 18 and the decimals 0 to 9; the number is
    // right-justified in that width, and keeps its decimal point when there are
    // no decimals (printf "%#*.*f"): the swoop dashboard builds "meter" +
    // FloatToString(x, 1, 0) and drops the last character to name its
    // animation, which only gives "meter4" when the result is "4.".
    int width = glm::clamp(nWidth, 0, 18);
    int decimals = glm::clamp(nDecimals, 0, 9);

    // Execute
    char text[64];
    std::snprintf(text, sizeof(text), "%#*.*f", width, decimals, std::isfinite(fFloat) ? fFloat : 0.0f);
    return Variable::ofString(text);
}

static Variable PrintInteger(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nInteger = getInt(args, 0);

    // Transform

    // Execute
    info(std::to_string(nInteger));
    return Variable::ofNull();
}

static Variable PrintObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    info("Object " + std::to_string(oObject ? oObject->id() : kObjectInvalid));
    return Variable::ofNull();
}

static Variable AssignCommand(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oActionSubject = getObject(args, 0, ctx);
    auto aActionToAssign = getAction(args, 1);

    // Transform

    // Execute
    // An assigned command runs in place as the subject, it is not itself
    // queued. What it contains decides what reaches the queue: an Action
    // routine inside it queues on the subject, anything else takes effect now.
    //
    // Queueing the command starves it behind whatever the subject is already
    // doing, and scripts rely on the difference. 103PER rolls the player
    // mid-run with AssignCommand(oPC, PlayOverlayAnimation(...)) while an
    // ActionMoveToLocation is still in flight, then queues a head turn behind
    // that move - a sequence that only reads correctly if the overlay lands
    // immediately and the head turn waits.
    //
    // The subject takes the command as it takes any event: a creature that has
    // not yet run its creation script runs it first, so what that script
    // queues comes before the command.
    if (auto creature = dyn_cast<Creature>(oActionSubject)) {
        creature->runSpawnScript();
    }
    runCommandAsActor(*aActionToAssign, *oActionSubject);
    return Variable::ofNull();
}

static Variable DelayCommand(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fSeconds = getFloat(args, 0);
    auto aActionToDelay = getAction(args, 1);

    // Transform

    // Execute
    auto commandAction = ctx.game.newAction<DoCommandAction>(std::move(aActionToDelay));
    getCaller(ctx)->delayAction(std::move(commandAction), fSeconds);
    return Variable::ofNull();
}

static Variable ExecuteScript(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sScript = getString(args, 0);
    auto oTarget = getObject(args, 1, ctx);
    auto nScriptVar = getIntOrElse(args, 2, -1);

    // Transform

    // Execute
    std::vector<script::Argument> scriptArgs;
    scriptArgs.emplace_back(script::ArgKind::Caller, Variable::ofObject(oTarget->id()));
    scriptArgs.emplace_back(script::ArgKind::ScriptVar, Variable::ofInt(nScriptVar));

    // Copy all arguments from the parent execution context. This essentially
    // extends lifetime of arguments to the callee script. For example, onNotice
    // scripts call ExecuteScript for k_ai_master, which in turn needs
    // GetLastPerception and other perception arguments.
    for (const Argument &origArg : ctx.execution.args) {
        scriptArgs.emplace_back(origArg);
    }

    // A K2 program (the K2 systems merge) runs K2's script of that name.
    if (ctx.execution.routines && ctx.execution.routines != &ctx.game.routines() &&
        !resource::isK2ScriptName(sScript)) {
        sScript = std::string(resource::kK2ScriptPrefix) + sScript;
    }

    ctx.game.scriptRunner().run(sScript, scriptArgs);

    return Variable::ofNull();
}

static Variable ClearAllActions(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    getCaller(ctx)->clearAllActions();
    return Variable::ofNull();
}

static Variable SetFacing(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fDirection = getFloat(args, 0);

    // Transform

    // Execute: a creature's model turns to the new facing, giving up any
    // object it kept turning toward.
    auto caller = getCaller(ctx);
    const float facing = objectFacingFromScript(glm::radians(fDirection));
    if (auto creature = dyn_cast<Creature>(caller)) {
        creature->dropOrientationLock();
        creature->turnTo(facing);
    } else {
        caller->setFacing(facing);
    }
    return Variable::ofNull();
}

static Variable SwitchPlayerCharacter(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform

    // Execute
    Party &party = ctx.game.party();

    // The canonical PC is not a roster entry: -1 asks for it back. Only an
    // available companion can take control, and asking for the actor already
    // in control changes nothing.
    const int previousNpc = party.controlledNpc();
    if (nNPC != kNpcPlayer && !party.isMemberAvailable(nNPC)) {
        return Variable::ofInt(0);
    }
    if (nNPC == previousNpc) {
        return Variable::ofInt(1);
    }
    // A companion giving up control stops being a player character, and its
    // record is saved as it stands.
    const auto previous = party.player();
    if (previousNpc != kNpcPlayer && previous) {
        previous->setPC(false);
        ctx.game.saveRosterState({RosterKind::Npc, previousNpc}, *previous);
    }
    std::shared_ptr<Creature> creature =
        nNPC == kNpcPlayer ? party.actualPlayer() : party.getAvailableMember(nNPC, true);
    if (!creature) {
        warn("Party: NPC not found: " + std::to_string(nNPC));
        return Variable::ofInt(0);
    }

    // An actor not yet in the world arrives where the one giving up control
    // stands; one already there stays where it is.
    auto currentLeader = party.getLeader();
    glm::vec3 position(currentLeader ? currentLeader->position() : creature->position());
    float facing = currentLeader ? currentLeader->getFacing() : creature->getFacing();

    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    const bool resident = area && area->isObjectResident(*creature);

    // The actor giving up control leaves the world: a companion's creature is
    // destroyed, and the player character waits outside it until it takes
    // control again. Either way the events still pending for it are dropped.
    if (previous) {
        if (previousNpc != kNpcPlayer) {
            ctx.game.killRosterCreature({RosterKind::Npc, previousNpc});
        } else {
            if (module) {
                module->dropPendingEvents(*previous);
            }
            if (area) {
                area->retirePartyMemberAreaRuntime(previous);
            }
        }
    }
    // Every other companion travelling with the party leaves it, last first,
    // and its creature is taken out of the world. One the party refuses to
    // let go stays with it, and alive.
    std::vector<int> leaving;
    for (const auto &member : party.members()) {
        if (member.npc != kNpcPlayer && member.npc != nNPC && member.npc != party.controlledNpc()) {
            leaving.push_back(member.npc);
        }
    }
    for (auto npc = leaving.rbegin(); npc != leaving.rend(); ++npc) {
        party.removeMember(*npc);
        if (!party.isFollower(*npc)) {
            ctx.game.killRosterCreature({RosterKind::Npc, *npc});
        }
    }
    party.setControlledMember(nNPC, creature);

    if (area) {
        if (!resident) {
            area->placeControlledCreature(creature, position, facing);
        }
        area->onPartyLeaderMoved(true);
        area->update3rdPersonCameraFacing();
    }
    return Variable::ofInt(1);
}

static Variable SetTime(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nHour = getInt(args, 0);
    auto nMinute = getInt(args, 1);
    auto nSecond = getInt(args, 2);
    auto nMillisecond = getInt(args, 3);

    // Execute
    // Forward only: an earlier time of day is reached on the next day.
    int minutesPerHour = ctx.game.minutesPerHour() == 0 ? 5 : ctx.game.minutesPerHour();
    uint32_t hour = static_cast<uint32_t>(std::clamp(nHour, 0, 23));
    uint32_t minute = static_cast<uint32_t>(std::clamp(nMinute, 0, minutesPerHour - 1));
    uint32_t second = static_cast<uint32_t>(std::clamp(nSecond, 0, 59));
    uint32_t millisecond = static_cast<uint32_t>(std::clamp(nMillisecond, 0, 999));
    ctx.game.setTimeOfDayForward(
        hour * static_cast<uint32_t>(minutesPerHour) * 60000u + minute * 60000u + second * 1000u + millisecond);
    return Variable::ofNull();
}

static Variable SetPartyLeader(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform

<<<<<<< HEAD
    // Execute
    return Variable::ofInt(static_cast<int>(ctx.game.party().setPartyLeader(nNPC)));
=======
    // Execute: handing the lead to the player character stands a downed one up first (and
    // leaves it raiseable), whether or not it already leads.
    auto &party = ctx.game.party();
    if (nNPC == kNpcPlayer) {
        for (int i = 0; i < static_cast<int>(party.getSize()); ++i) {
            auto member = party.getMember(i);
            if (member && member->isPC() && member->isTemporarilyDead()) {
                member->setRaiseable(true);
                if (!member->resurrect(0)) {
                    member->setCurrentHitPoints(1); // down but not dead: back on its feet
                }
            }
        }
    }
    return Variable::ofInt(party.setPartyLeader(nNPC) ? 1 : 0);
>>>>>>> coop/harness
}

static Variable SetAreaUnescapable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bUnescapable = getInt(args, 0);

    // Transform
    auto unescapable = static_cast<bool>(bUnescapable);

    // Execute
    ctx.game.module()->area()->setUnescapable(unescapable);
    return Variable::ofNull();
}

static Variable GetAreaUnescapable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    bool unescapable = ctx.game.module()->area()->isUnescapable();
    return Variable::ofInt(static_cast<int>(unescapable));
}

// Game time. The day has 24 hours of Mod_MinPerHour real minutes each:
// GetTimeHour is the hour of the day, GetTimeMinute the minute within the
// hour (0 .. MinPerHour - 1), then the second and millisecond within that
// minute. The swoop race timers compute elapsed time from exactly these.
static uint32_t millisecondsPerGameHour(const RoutineContext &ctx) {
    uint32_t minutes = ctx.game.minutesPerHour() == 0 ? 5u : ctx.game.minutesPerHour();
    return minutes * 60u * 1000u;
}

// Day, night, dawn and dusk from the module's Mod_DawnHour/Mod_DuskHour.
static DayState currentDayState(const RoutineContext &ctx) {
    int hour = static_cast<int>(ctx.game.worldTimeOfDay() / millisecondsPerGameHour(ctx));
    auto module = ctx.game.module();
    if (!module) {
        return dayStateAt(hour, 0, 0);
    }
    return dayStateAt(hour, module->info().dawnHour, module->info().duskHour);
}

static Variable GetTimeHour(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(static_cast<int>(ctx.game.worldTimeOfDay() / millisecondsPerGameHour(ctx)));
}

static Variable GetTimeMinute(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    uint32_t withinHour = ctx.game.worldTimeOfDay() % millisecondsPerGameHour(ctx);
    return Variable::ofInt(static_cast<int>(withinHour / 60000u));
}

static Variable GetTimeSecond(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(static_cast<int>((ctx.game.worldTimeOfDay() % 60000u) / 1000u));
}

static Variable GetTimeMillisecond(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(static_cast<int>(ctx.game.worldTimeOfDay() % 1000u));
}

static Variable GetArea(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);

    // Transform

    // Execute
    auto area = ctx.game.module()->area();
    return Variable::ofObject(getObjectIdOrInvalid(area));
}

static Variable GetEnteringObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Execute: the object that last came into, or at, the caller; only the
    // module, areas, triggers, encounters, areas of effect, doors and
    // placeables keep one.
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto caller = callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr;
    if (!caller) {
        return Variable::ofObject(kObjectInvalid);
    }
    switch (caller->type()) {
    case ObjectType::Module:
        return Variable::ofObject(static_cast<const Module &>(*caller).lastEnteredId());
    case ObjectType::Area:
        return Variable::ofObject(static_cast<const Area &>(*caller).lastEnteredId());
    case ObjectType::Trigger:
        return Variable::ofObject(static_cast<const Trigger &>(*caller).lastEnteredId());
    case ObjectType::Encounter:
        return Variable::ofObject(getObjectIdOrInvalid(static_cast<const Encounter &>(*caller).lastEntered()));
    case ObjectType::AreaOfEffect:
        return Variable::ofObject(getObjectIdOrInvalid(static_cast<const AreaOfEffect &>(*caller).lastEntered()));
    case ObjectType::Door:
        return Variable::ofObject(static_cast<const Door &>(*caller).lastEnteredId());
    case ObjectType::Placeable:
        return Variable::ofObject(static_cast<const Placeable &>(*caller).lastEnteredId());
    default:
        return Variable::ofObject(kObjectInvalid);
=======
    // Execute: what the caller keeps (so a delayed or executed script still reads it), else the
    // event's own argument.
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto caller = callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr;
    if (caller && caller->lastEnteredId() != kObjectInvalid) {
        return Variable::ofObject(caller->lastEnteredId());
    }
    if (const Variable *entering = ctx.execution.findArg(ArgKind::EnteringObject)) {
        return *entering;
>>>>>>> coop/harness
    }
}

static Variable GetExitingObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Execute: the object that last left the caller; only areas, triggers,
    // encounters and areas of effect keep one.
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto caller = callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr;
    if (!caller) {
        return Variable::ofObject(kObjectInvalid);
    }
    switch (caller->type()) {
    case ObjectType::Area:
        return Variable::ofObject(static_cast<const Area &>(*caller).lastLeftId());
    case ObjectType::Trigger:
        return Variable::ofObject(static_cast<const Trigger &>(*caller).lastLeftId());
    case ObjectType::Encounter:
        return Variable::ofObject(getObjectIdOrInvalid(static_cast<const Encounter &>(*caller).lastLeft()));
    case ObjectType::AreaOfEffect:
        return Variable::ofObject(getObjectIdOrInvalid(static_cast<const AreaOfEffect &>(*caller).lastLeft()));
    default:
        return Variable::ofObject(kObjectInvalid);
=======
    // Execute: as GetEnteringObject, for who last left.
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto caller = callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr;
    if (caller && caller->lastLeftId() != kObjectInvalid) {
        return Variable::ofObject(caller->lastLeftId());
    }
    if (const Variable *exiting = ctx.execution.findArg(ArgKind::ExitingObject)) {
        return *exiting;
>>>>>>> coop/harness
    }
}

static Variable GetPosition(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofVector(oTarget->position());
}

static Variable GetFacing(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);

    // Transform

    // Execute: counter-clockwise from +X, within [0, 360)
    float facing = std::fmod(glm::degrees(scriptFacingFromObject(oTarget->getFacing())) + 360.0f, 360.0f);
    return Variable::ofFloat(facing);
}

static Variable GetItemPossessor(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);

    // Transform
<<<<<<< HEAD
    auto item = oItem ? dyn_cast<Item>(oItem) : nullptr;

    // Execute: whoever holds the item (the player character for the party
    // inventory, or a container or store); none for an item on the ground.
    return Variable::ofObject(item ? item->owner() : kObjectInvalid);
=======
    auto item = std::dynamic_pointer_cast<Item>(oItem);

    // Execute
    // The object whose inventory or equipment holds the item (c11_data.md);
    // an item on the ground or in nobody's hands has no possessor.
    if (!item || item->owner() == 0 || item->owner() == kObjectInvalid) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto possessor = ctx.game.getObjectById(item->owner());
    return Variable::ofObject(getObjectIdOrInvalid(possessor));
>>>>>>> coop/harness
}

static Variable GetItemPossessedBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto sItemTag = getString(args, 1);

    // Transform
    auto itemTag = boost::to_lower_copy(sItemTag);

    // Execute
    if (itemTag.empty()) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto item = oObject->getItemByTag(itemTag);
    if (!item) {
        if (auto creature = dyn_cast<Creature>(oObject)) {
            for (auto &[slot, equippedItem] : creature->equipment()) {
                if (equippedItem->tag() == itemTag) {
                    item = equippedItem;
                }
            }
        }
    }

    return Variable::ofObject(getObjectIdOrInvalid(item));
}

static Variable CreateItemOnObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sItemTemplate = getString(args, 0);
    auto oTarget = getObjectOrNull(args, 1, ctx);
    auto nStackSize = getIntOrElse(args, 2, 1);
    auto nHideMessage = getIntOrElse(args, 3, 0);

    // Transform
    auto itemTemplate = boost::to_lower_copy(sItemTemplate);

    // Execute
    // Nothing is created without a target or a template, and only creatures,
    // placeables and stores receive the item. The stack holds at most as many
    // as the base item stacks, and nothing is created for a stack of none.
    const bool receives = oTarget && (oTarget->type() == ObjectType::Creature ||
                                      oTarget->type() == ObjectType::Placeable ||
                                      oTarget->type() == ObjectType::Store);
    if (!receives || itemTemplate.empty() ||
        !ctx.services.resource.gffs.get(itemTemplate, resource::ResType::Uti)) {
        return Variable::ofObject(kObjectInvalid);
    }
<<<<<<< HEAD
    auto item = ctx.game.newItemFromBlueprint(itemTemplate);
    const int stackSize = std::min(nStackSize, item->maxStackSize());
    if (stackSize <= 0) {
        ctx.game.destroyRuntimeObjectGraph(item);
        return Variable::ofObject(kObjectInvalid);
    }
    item->setStackSize(stackSize);
    item->setDropable(true);
    const std::string name = item->localizedName();
    // The object answered is the stack now holding the item, or none when the
    // item was counted instead of kept.
    auto held = ctx.game.party().sharedInventoryReceiver(oTarget)->addItem(item);
    // An item created on a party member is reported in the status summary,
    // unless the script hides it.
    if (ctx.game.party().isMember(*oTarget) && !nHideMessage) {
        ctx.game.submitStatusSummary(StatusSummaryCategory::ItemsReceived, 0, {name});
    }
    return Variable::ofObject(getObjectIdOrInvalid(held));
}

static Variable GetLastAttacker(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto recipient = getObjectOrCaller(args, 0, ctx);
    auto attacker = recipient ? recipient->savedReference("LastAttacker") : nullptr;
    return Variable::ofObject(getObjectIdOrInvalid(attacker));
}

// The three criteria pairs of the nearest creature searches: the first two
// arguments, then the pairs after the search centre and nNth.
static Area::SearchCriteriaList getCreatureSearchCriteria(const std::vector<Variable> &args) {
    return {
        {static_cast<CreatureType>(getInt(args, 0)), getInt(args, 1)},
        {static_cast<CreatureType>(getIntOrElse(args, 4, -1)), getIntOrElse(args, 5, -1)},
        {static_cast<CreatureType>(getIntOrElse(args, 6, -1)), getIntOrElse(args, 7, -1)}};
=======
    auto receiver = ctx.game.party().sharedInventoryReceiver(oTarget);
    auto item = receiver->addItem(itemTemplate, nStackSize, true);
    // A created item has no previous possessor.
    raisePartyItemEvents(ctx.game, itemTemplate, item, nullptr, receiver.get());
    return Variable::ofObject(getObjectIdOrInvalid(item));
}

static Variable GetLastAttacker(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oAttackee = getObjectOrNull(args, 0, ctx);
    if (args.empty() || args[0].objectId == kObjectSelf) {
        oAttackee = getCaller(ctx);
    }

    // Execute
    if (!oAttackee) {
        return Variable::ofObject(kObjectInvalid);
    }
    // Inside the attackee's own attack/damage/death event, the event's
    // attacker. Anywhere else, the attackee's remembered last attacker.
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    bool isCaller = callerArg && callerArg->objectId == oAttackee->id();
    if (isCaller) {
        if (const Variable *attacker = ctx.execution.findArg(ArgKind::LastAttacker)) {
            return *attacker;
        }
    }
    return Variable::ofObject(oAttackee->getLastHostileActor());
>>>>>>> coop/harness
}

static Variable GetNearestCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrCaller(args, 2, ctx);
    auto nNth = getIntOrElse(args, 3, 1);

    // Execute
    auto creature = ctx.game.module()->area()->getNearestCreature(oTarget, getCreatureSearchCriteria(args), nNth - 1);
    return Variable::ofObject(getObjectIdOrInvalid(creature));
}

static Variable GetDistanceToObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    auto caller = getCaller(ctx);
    return Variable::ofFloat(caller->getDistanceTo(*oObject));
}

static Variable GetIsObjectValid(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, 0, ctx);
    return Variable::ofInt(static_cast<int>(static_cast<bool>(object)));
}

static Variable SetCameraFacing(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto fDirection = getFloat(args, 0);
    (void)fDirection;

    // Execute
    // intentionally stubbed: the chase camera follows the party leader; a script cannot turn it
    return Variable::ofNull();
}

static Variable PlaySound(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sSoundName = getString(args, 0);

    // Transform
    auto caller = getCaller(ctx);

    // Execute
    // A one-shot sound at the calling object. The module and areas have no
    // place in the world, so a sound played from their scripts is silent.
    if (sSoundName.empty() || caller->type() == ObjectType::Module || caller->type() == ObjectType::Area) {
        return Variable::ofNull();
    }
    auto clip = ctx.services.resource.audioClips.get(boost::to_lower_copy(sSoundName));
    if (!clip) {
        return Variable::ofNull();
    }
    glm::vec3 position(caller->position());
    if (caller->type() == ObjectType::Creature) {
        position.z += 1.7f; // head height, as creature sound sets
    }
    ctx.services.audio.mixer.play(std::move(clip), audio::AudioType::Sound, 1.0f, false, position);
    // A minigame's scripts run on the co-op host only: its guests hear this through the state.
    ctx.game.recordMiniGameSound(boost::to_lower_copy(sSoundName));
    return Variable::ofNull();
}

<<<<<<< HEAD
// The script's caller; none when it no longer exists.
static std::shared_ptr<Object> getCallerOrNull(const RoutineContext &ctx) {
    const auto caller = ctx.execution.findArg(ArgKind::Caller);
    return caller ? ctx.game.getObjectById(caller->objectId) : nullptr;
}

static Variable GetSpellTargetObject(const std::vector<Variable> &, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    const auto target = caller && (isa<Creature>(caller) || isa<Placeable>(caller))
                            ? caller->spellScriptContext().target()
                            : nullptr;
    return Variable::ofObject(target ? target->id() : script::kObjectInvalid);
=======
static Variable GetSpellTargetObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Set by CastSpellAtObjectAction for the impact script it runs.
    if (const Variable *target = ctx.execution.findArg(ArgKind::SpellTargetObject)) {
        return *target;
    }
    return Variable::ofObject(kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetCurrentHitPoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrCaller(args, 0, ctx);

    // Transform

    // Execute
    int hitPoints = oObject->currentHitPoints();
    return Variable::ofInt(hitPoints);
}

static Variable GetMaxHitPoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrCaller(args, 0, ctx);

    // Transform

    // Execute
    int hitPoints = oObject->maxHitPoints();
    return Variable::ofInt(hitPoints);
}

static Variable GetLastItemEquipped(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().equipped);
=======
    // The item most recently put on by any creature; invalid once it has gone from the world.
    if (auto module = ctx.game.module()) {
        uint32_t id = module->lastItemEquipped();
        if (id != script::kObjectInvalid && ctx.game.getObjectById(id)) {
            return Variable::ofObject(id);
        }
    }
    return Variable::ofObject(script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetSubScreenID(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(ctx.game.subScreenId());
}

static Variable CancelCombat(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    const int runEndRound = getIntOrElse(args, 1, 0);
    if (creature) {
        creature->cancelCombat(runEndRound);
=======
    // Load
    auto oidCreature = getObjectOrNull(args, 0, ctx);

    // Execute
    if (auto creature = asCreature(oidCreature)) {
        creature->cancelCombat();
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetCurrentForcePoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
=======
    // Load
    auto oObject = getObjectOrCaller(args, 0, ctx);

    // Execute: 0 for anything but a creature (eval/spec/c03_stats.md).
    auto creature = asCreature(oObject);
>>>>>>> coop/harness
    return Variable::ofInt(creature ? creature->currentForce() : 0);
}

static Variable GetMaxForcePoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
=======
    // Load
    auto oObject = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto creature = asCreature(oObject);
>>>>>>> coop/harness
    return Variable::ofInt(creature ? creature->maxForcePoints() : 0);
}

static Variable PauseGame(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bPause = getInt(args, 0);

    // Execute
    ctx.game.setPaused(bPause != 0);
    return Variable::ofNull();
}

static Variable SetPlayerRestrictMode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bRestrict = getInt(args, 0);

    // Transform
    auto restrict = static_cast<bool>(bRestrict);

    // Execute
    if (auto area = ctx.game.module()->area()) {
        area->setPlayerRestrictMode(restrict);
    }
    return Variable::ofNull();
}

static Variable GetStringLength(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(sString.length()));
}

static Variable GetStringUpperCase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);

    // Transform

    // Execute
    return Variable::ofString(boost::to_upper_copy(sString, std::locale::classic()));
}

static Variable GetStringLowerCase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);

    // Transform

    // Execute
    return Variable::ofString(boost::to_lower_copy(sString, std::locale::classic()));
}

static Variable GetStringRight(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);
    auto nCount = getInt(args, 1);

    // Transform

    // Execute
    std::string right;
    if (sString.size() >= nCount) {
        right = sString.substr(sString.length() - nCount, nCount);
    }
    return Variable::ofString(std::move(right));
}

static Variable GetStringLeft(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);
    auto nCount = getInt(args, 1);

    // Transform

    // Execute
    std::string left;
    if (sString.size() >= nCount) {
        left = sString.substr(0, nCount);
    }
    return Variable::ofString(std::move(left));
}

static Variable InsertString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sDestination = getString(args, 0);
    auto sString = getString(args, 1);
    auto nPosition = getInt(args, 2);

    // Execute: inserted before the character at nPosition (0-based); a position
    // before the start inserts at the start, one past the end appends.
    auto position = static_cast<size_t>(std::clamp(nPosition, 0, static_cast<int>(sDestination.size())));
    return Variable::ofString(sDestination.substr(0, position) + sString + sDestination.substr(position));
}

static Variable GetSubString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);
    auto nStart = getInt(args, 1);
    auto nCount = getInt(args, 2);

    // Transform

    // Execute
    // nCount is a character count, not an end position. Out-of-range requests
    // yield the empty string the declaration documents for an error, the way
    // GetStringLeft and GetStringRight already handle theirs. Widened so that
    // extreme arguments cannot overflow the range check.
    std::string substring;
    if (nStart >= 0 && nCount >= 0 &&
        static_cast<int64_t>(nStart) + nCount <= static_cast<int64_t>(sString.size())) {
        substring = sString.substr(nStart, nCount);
    }
    return Variable::ofString(std::move(substring));
}

static Variable FindSubString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sString = getString(args, 0);
    auto sSubString = getString(args, 1);

    // Transform

    // Execute
    size_t pos = sString.find(sSubString);
    return Variable::ofInt(pos != std::string::npos ? static_cast<int>(pos) : -1);
}

// Script angles are in degrees. Out of an inverse function's domain, and for
// logarithms and roots of values that are not positive, the math routines
// answer 0. KotOR takes inverse functions and logarithms in single precision,
// TSL in double precision.
static constexpr float kDegreesPerRadian = 57.2957763671875f;

static double degreesToRadians(float degrees) {
    return static_cast<double>(degrees) * glm::radians(1.0f);
}

static float radiansToDegrees(float radians) {
    return radians * kDegreesPerRadian;
}

static Variable fabs(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
    return Variable::ofFloat(std::fabs(fValue));
<<<<<<< HEAD
=======
}

// fmod is exact, so folding a huge angle into one turn first is portable and
// keeps portable::sin and cos inside the range where they are accurate.
static float foldAngle(float angle) {
    constexpr double kTwoPi = 6.28318530717958647692;
    return std::fabs(angle) > 1.0e6f ? static_cast<float>(std::fmod(static_cast<double>(angle), kTwoPi)) : angle;
>>>>>>> coop/harness
}

static Variable cos(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    return Variable::ofFloat(static_cast<float>(std::cos(degreesToRadians(fValue))));
=======
    return Variable::ofFloat(portable::cosf(foldAngle(fValue)));
>>>>>>> coop/harness
}

static Variable sin(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    return Variable::ofFloat(static_cast<float>(std::sin(degreesToRadians(fValue))));
=======
    return Variable::ofFloat(portable::sinf(foldAngle(fValue)));
>>>>>>> coop/harness
}

static Variable tan(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    return Variable::ofFloat(static_cast<float>(std::tan(degreesToRadians(fValue))));
=======
    return Variable::ofFloat(portable::sinf(foldAngle(fValue)) / portable::cosf(foldAngle(fValue)));
>>>>>>> coop/harness
}

static Variable acos(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    if (!(std::fabs(fValue) <= 1.0f)) {
        return Variable::ofFloat(0.0f);
    }
    return Variable::ofFloat(radiansToDegrees(ctx.game.isTSL() ? static_cast<float>(std::acos(static_cast<double>(fValue))) : std::acos(fValue)));
=======
    // Zero outside [-1, 1], as documented, rather than NaN.
    return Variable::ofFloat(fValue > 1.0f || fValue < -1.0f ? 0.0f : portable::atan2f(std::sqrt(1.0f - fValue * fValue), fValue));
>>>>>>> coop/harness
}

static Variable asin(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    if (!(std::fabs(fValue) <= 1.0f)) {
        return Variable::ofFloat(0.0f);
    }
    return Variable::ofFloat(radiansToDegrees(ctx.game.isTSL() ? static_cast<float>(std::asin(static_cast<double>(fValue))) : std::asin(fValue)));
=======
    // Zero outside [-1, 1], as documented, rather than NaN.
    return Variable::ofFloat(fValue > 1.0f || fValue < -1.0f ? 0.0f : portable::atan2f(fValue, std::sqrt(1.0f - fValue * fValue)));
>>>>>>> coop/harness
}

static Variable atan(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    return Variable::ofFloat(radiansToDegrees(ctx.game.isTSL() ? static_cast<float>(std::atan(static_cast<double>(fValue))) : std::atan(fValue)));
=======
    return Variable::ofFloat(portable::atan2f(fValue, 1.0f));
>>>>>>> coop/harness
}

static Variable log(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    if (!(fValue > 0.0f)) {
        return Variable::ofFloat(0.0f);
    }
    return Variable::ofFloat(ctx.game.isTSL() ? static_cast<float>(std::log(static_cast<double>(fValue))) : std::log(fValue));
=======
    // The natural logarithm; zero for fValue <= 0, as documented.
    return Variable::ofFloat(fValue <= 0.0f ? 0.0f : std::log(fValue));
>>>>>>> coop/harness
}

static Variable pow(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);
    auto fExponent = getFloat(args, 1);

    // Transform

    // Execute
<<<<<<< HEAD
    // Zero has no negative power.
    if (fValue == 0.0f && !(fExponent >= 0.0f)) {
        return Variable::ofFloat(0.0f);
    }
    return Variable::ofFloat(static_cast<float>(std::pow(static_cast<double>(fValue), static_cast<double>(fExponent))));
=======
    // Zero where the result would be undefined (0 to a negative power), as documented.
    if (fValue == 0.0f && fExponent < 0.0f) {
        return Variable::ofFloat(0.0f);
    }
    return Variable::ofFloat(std::pow(fValue, fExponent));
>>>>>>> coop/harness
}

static Variable sqrt(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fValue = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    if (!(fValue > 0.0f)) {
        return Variable::ofFloat(0.0f);
    }
    return Variable::ofFloat(std::sqrt(fValue));
=======
    // Zero for a negative argument, as documented, rather than NaN.
    return Variable::ofFloat(fValue < 0.0f ? 0.0f : std::sqrt(fValue));
>>>>>>> coop/harness
}

static Variable abs(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nValue = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(std::abs(nValue));
}

static Variable GetPlayerRestrictMode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrCaller(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(ctx.game.module()->area()->playerRestrictMode()));
}

static Variable GetCasterLevel(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto object = getObjectOrNull(args, 0, ctx);
    if (!object) {
        return Variable::ofInt(0);
    }
    return Variable::ofInt(queryCasterLevel(*object));
=======
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

    // Execute: KotOR has no separate caster class level; a creature casts at its
    // character level. 0 for anything but a creature.
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature ? creature->attributes().getAggregateLevel() : 0);
>>>>>>> coop/harness
}

static Variable GetFirstEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, 0, ctx);
    return Variable::ofEffect(object ? object->getFirstEffect() : nullptr);
}

static Variable GetNextEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, 0, ctx);
    return Variable::ofEffect(object ? object->getNextEffect() : nullptr);
}

static Variable RemoveEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto object = getObjectOrNull(args, 0, ctx);
    auto effect = getEffect(args, 1);
    if (object)
        object->queueScriptEffectRemoval(ScriptEffectRemovalMatch::PackageId,
                                         effect->saveFacingInstance());
=======
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto eEffect = getEffect(args, 1);

    // Transform

    // Execute
    if (!oCreature || !eEffect) {
        return Variable::ofNull();
    }
    // A value read back from a save carries the applied instance's id; a
    // live value is the applied payload itself.
    if (auto saved = std::dynamic_pointer_cast<SavedEffectValue>(eEffect);
        saved && saved->instance().hasStableId()) {
        oCreature->removeEffectsById(saved->instance().id);
    } else {
        oCreature->removeEffect(eEffect);
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetIsEffectValid(const std::vector<Variable> &args, const RoutineContext &ctx) {
    bool valid;
    try {
        auto eEffect = getEffect(args, 0);
        valid = static_cast<bool>(eEffect);
    } catch (const RoutineArgumentException &ignored) {
        valid = false;
    }
    return Variable::ofInt(static_cast<int>(valid));
}

// The instance an effect value belongs to once applied, if it is applied to
// anything in the current area. An effect value that was never applied is in
// its un-applied form: instant, magical.
static const EffectInstance *findAppliedInstance(const Effect &effect, const RoutineContext &ctx) {
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        return nullptr;
    }
    for (const auto &object : area->objects()) {
        for (const EffectInstance &instance : object->effects()) {
            if (instance.effect.get() == &effect) {
                return &instance;
            }
        }
    }
    return nullptr;
}

static Variable GetEffectDurationType(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto record = getEffect(args, 0)->saveFacingInstance();
    return Variable::ofInt(static_cast<int>(record.durationType()));
}

static Variable GetEffectSubType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto record = getEffect(args, 0)->saveFacingInstance();
    return Variable::ofInt(static_cast<int>(record.category()));
}

static Variable GetEffectCreator(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto record = getEffect(args, 0)->saveFacingInstance();
    // An effect with no creator has none; one whose creator is gone keeps its id.
    if (record.creatorId == kSavedEffectInvalidObjectId) {
        return Variable::ofObject(kObjectInvalid);
    }
    return Variable::ofObject(record.creatorId);
=======
    // Load
    auto eEffect = getEffect(args, 0);

    // Execute
    DurationType type = DurationType::Instant;
    if (auto saved = std::dynamic_pointer_cast<SavedEffectValue>(eEffect)) {
        type = saved->instance().durationType();
    } else if (const EffectInstance *instance = findAppliedInstance(*eEffect, ctx)) {
        type = instance->durationType();
    }
    return Variable::ofInt(static_cast<int>(type));
}

static Variable GetEffectSubType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eEffect = getEffect(args, 0);

    // Execute: SUBTYPE_MAGICAL (8), SUBTYPE_SUPERNATURAL (16) or SUBTYPE_EXTRAORDINARY (24).
    uint16_t subType = eEffect->semanticSubType();
    if (const EffectInstance *instance = findAppliedInstance(*eEffect, ctx)) {
        subType = instance->semanticSubType();
    }
    return Variable::ofInt(subType);
}

static Variable GetEffectCreator(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eEffect = getEffect(args, 0);

    // Transform

    // Execute
    std::shared_ptr<Object> creator;
    if (auto saved = std::dynamic_pointer_cast<SavedEffectValue>(eEffect)) {
        creator = saved->instance().boundCreator();
    } else if (eEffect) {
        creator = eEffect->saveFacingCreator();
    }
    return Variable::ofObject(creator ? creator->id() : script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable IntToString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nInteger = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofString(std::to_string(nInteger));
}

struct ObjectsInArea : public EngineType {
    std::vector<uint32_t> objects;
    uint32_t area {script::kObjectInvalid};
    int objectFilter {0};
};

// An invalid area makes an area routine do nothing.
static std::shared_ptr<Area> getAreaOrNull(const std::vector<Variable> &args, int index, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, index, ctx);
    return object ? dyn_cast<Area>(object) : nullptr;
}

static std::shared_ptr<Area> getAreaOrCurrent(const std::vector<Variable> &args, int index, const RoutineContext &ctx) {
    auto module = ctx.game.module();
    auto currentArea = module ? module->area() : nullptr;
    if (index < 0 || index >= args.size()) {
        return currentArea;
    }
    if (args[index].type != VariableType::Object) {
        throw RoutineArgumentException("Expected object argument");
    }
    if (args[index].objectId == script::kObjectInvalid) {
        return currentArea;
    }

    return dyn_cast<Area>(getObject(args, index, ctx));
}

static bool matchesObjectFilter(const Object &object, int objectFilter) {
    return static_cast<int>(object.type()) & objectFilter;
}

static Variable GetFirstObjectInArea(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrCurrent(args, 0, ctx);
    auto nObjectFilter = getIntOrElse(args, 1, 1);

    // Transform

    // Execute
    if (!oArea) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    SmallVector<uint32_t, 16> foundObjects;
    for (auto it = oArea->objects().rbegin(), end = oArea->objects().rend(); it != end; ++it) {
        const std::shared_ptr<Object> &object = *it;
        if (!matchesObjectFilter(*object, nObjectFilter) || isCameoObject(*object)) {
            continue;
        }
        foundObjects.push_back(object->id());
    }

    if (foundObjects.empty()) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    uint32_t firstObject = foundObjects.back();
    foundObjects.resize(foundObjects.size() - 1);
    if (foundObjects.empty()) {
        return Variable::ofObject(firstObject);
    }

    auto objectsArg = std::make_shared<ObjectsInArea>();
    objectsArg->objects.reserve(foundObjects.size());
    for (uint32_t object : foundObjects) {
        objectsArg->objects.push_back(object);
    }
    objectsArg->area = oArea->id();
    objectsArg->objectFilter = nObjectFilter;

    ctx.execution.args.push_back(
        Argument(ArgKind::ObjectsInArea, Variable::ofCustom(objectsArg)));

    return Variable::ofObject(firstObject);
}

static Variable GetNextObjectInArea(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrCurrent(args, 0, ctx);
    auto nObjectFilter = getIntOrElse(args, 1, 1);

    // Transform

    // Execute
    if (!oArea) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    auto &scriptArgs = ctx.execution.args;
    for (auto it = scriptArgs.rbegin(), end = scriptArgs.rend(); it != end; ++it) {
        if (it->kind != ArgKind::ObjectsInArea) {
            continue;
        }
        assert(it->var.type == VariableType::Custom);

        auto objects = std::static_pointer_cast<ObjectsInArea>(it->var.engineType);
        if (objects->area != oArea->id() || objects->objectFilter != nObjectFilter) {
            continue;
        }

        if (objects->objects.empty()) {
            return Variable::ofObject(script::kObjectInvalid);
        }

        uint32_t nextObject = objects->objects.back();
        objects->objects.pop_back();
        return Variable::ofObject(nextObject);
    }

    return Variable::ofObject(script::kObjectInvalid);
}

static Variable d2(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 2);
    }
    return Variable::ofInt(total);
}

static Variable d3(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 3);
    }
    return Variable::ofInt(total);
}

static Variable d4(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 4);
    }
    return Variable::ofInt(total);
}

static Variable d6(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 6);
    }
    return Variable::ofInt(total);
}

static Variable d8(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 8);
    }
    return Variable::ofInt(total);
}

static Variable d10(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 10);
    }
    return Variable::ofInt(total);
}

static Variable d12(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 12);
    }
    return Variable::ofInt(total);
}

static Variable d20(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 20);
    }
    return Variable::ofInt(total);
}

static Variable d100(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNumDice = getIntOrElse(args, 0, 1);

    // Transform
    auto numDice = std::max(1, nNumDice);

    // Execute
    int total = 0;
    for (int i = 0; i < numDice; ++i) {
        total += reone::randomInt(1, 100);
    }
    return Variable::ofInt(total);
}

static Variable VectorMagnitude(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vVector = getVector(args, 0);

    // Transform

    // Execute
    return Variable::ofFloat(glm::length(vVector));
}

static Variable GetMetaMagicFeat(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto caller = ctx.execution.findArg(ArgKind::Caller);
    const auto object = caller ? ctx.game.getObjectById(caller->objectId) : nullptr;
    return Variable::ofInt(object ? object->spellCastContext().metaMagic : kNoMetaMagic);
=======
    // Execute: KotOR has no metamagic, so no cast ever carries a metamagic feat
    // (METAMAGIC_NONE).
    return Variable::ofInt(0);
>>>>>>> coop/harness
}

static Variable GetObjectType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(oTarget->type()));
}

static Variable GetRacialType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(static_cast<int>(creature->racialType()));
}

// A script's saving throw is reported to the saver and to the creature it is
// made against.
static SavingThrowResult rollReportedSavingThrow(const RoutineContext &ctx, const Creature &creature,
                                                 SavingThrow save, int dc, SavingThrowType subtype,
                                                 std::optional<std::reference_wrapper<const Object>> versus) {
    const auto breakdown = creature.getSavingThrowBreakdown(save, subtype, versus);
    const int roll = randomInt(1, 20);
    addSavingThrowFeedback(ctx.game, creature, versus, save, breakdown, roll, dc);
    return creature.getSavingThrowResult(roll + breakdown.total(), dc, subtype, versus);
}

static Variable rollScriptSavingThrow(
    SavingThrow save, const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto creature = getCreatureOrNull(args, 0, ctx);
    if (!creature) {
        return Variable::ofInt(0);
    }
    const int dc = getInt(args, 1);
    const auto subtype = static_cast<SavingThrowType>(getIntOrElse(args, 2, 0));
    auto versus = args.size() > 3 ? getObjectOrNull(args, 3, ctx) : getCaller(ctx);
    return Variable::ofInt(static_cast<int>(rollReportedSavingThrow(ctx, *creature, save, dc, subtype, getOptionalObject(versus))));
}

static Variable FortitudeSave(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return rollScriptSavingThrow(SavingThrow::Fortitude, args, ctx);
=======
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto nDC = getInt(args, 1);
    auto nSaveType = getIntOrElse(args, 2, 0);
    auto oSaveVersus = getObjectOrCaller(args, 3, ctx);

    // Transform
    auto creature = checkCreature(oCreature);
    auto saveType = static_cast<SavingThrowType>(nSaveType);

    // Execute: 1 if the save succeeds, 0 if it fails. Immunity to the save
    // type (return value 2) is not modelled yet.
    return Variable::ofInt(creature->rollSavingThrowVersus(1, nDC, saveType, asCreature(oSaveVersus).get()) ? 1 : 0);
>>>>>>> coop/harness
}
static Variable ReflexSave(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return rollScriptSavingThrow(SavingThrow::Reflex, args, ctx);
=======
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto nDC = getInt(args, 1);
    auto nSaveType = getIntOrElse(args, 2, 0);
    auto oSaveVersus = getObjectOrCaller(args, 3, ctx);

    // Transform
    auto creature = checkCreature(oCreature);
    auto saveType = static_cast<SavingThrowType>(nSaveType);

    // Execute: 1 if the save succeeds, 0 if it fails. Immunity to the save
    // type (return value 2) is not modelled yet.
    return Variable::ofInt(creature->rollSavingThrowVersus(2, nDC, saveType, asCreature(oSaveVersus).get()) ? 1 : 0);
>>>>>>> coop/harness
}
static Variable WillSave(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return rollScriptSavingThrow(SavingThrow::Will, args, ctx);
=======
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto nDC = getInt(args, 1);
    auto nSaveType = getIntOrElse(args, 2, 0);
    auto oSaveVersus = getObjectOrCaller(args, 3, ctx);

    // Transform
    auto creature = checkCreature(oCreature);
    auto saveType = static_cast<SavingThrowType>(nSaveType);

    // Execute: 1 if the save succeeds, 0 if it fails. Immunity to the save
    // type (return value 2) is not modelled yet.
    return Variable::ofInt(creature->rollSavingThrowVersus(3, nDC, saveType, asCreature(oSaveVersus).get()) ? 1 : 0);
>>>>>>> coop/harness
}

// K2 behaviour (eval/spec/k2_merge.md): the caster's save DC for the power it
// is casting: 5 + its character level + its Wisdom and Charisma modifiers,
// +5 for the Force Scream powers, +2/+3/+4 for Force Focus / Advanced /
// Mastery. Outside a cast, 14.
static Variable GetSpellSaveDC(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    constexpr int kInvalidCasterDC = 14;
    const Variable *caller = ctx.execution.findArg(ArgKind::Caller);
    if (!caller) {
        return Variable::ofInt(kInvalidCasterDC);
    }

    auto object = ctx.game.getObjectById(caller->objectId);
    // An area of effect answers with its creator's DC for its spell, or with
    // the DC it was given when the creator is gone.
    if (auto *areaOfEffect = object ? dyn_cast<AreaOfEffect>(object.get()) : nullptr) {
        auto creator = std::dynamic_pointer_cast<Creature>(areaOfEffect->creator());
        return Variable::ofInt(creator
                                   ? creator->getSpellSaveDC(static_cast<int>(areaOfEffect->effectSpellId()))
                                   : areaOfEffect->spellSaveDC());
    }
    auto *creature = object ? dyn_cast<Creature>(object.get()) : nullptr;
    const int spellId = object ? object->spellCastContext().spellId : -1;
    return Variable::ofInt(
        creature ? creature->getSpellSaveDC(spellId) : kInvalidCasterDC);
}

static Variable withEffectCategory(const std::vector<Variable> &args, EffectCategory category) {
    auto effect = getEffect(args, 0);
    effect->setCategory(category);
    return Variable::ofEffect(std::move(effect));
}

static Variable MagicalEffect(const std::vector<Variable> &args, const RoutineContext &) {
    return withEffectCategory(args, EffectCategory::Magical);
=======
    static constexpr int kNoCastDC = 14;
    auto caller = asCreature(ctx.execution.findArg(ArgKind::Caller)
                                 ? ctx.game.getObjectById(ctx.execution.findArg(ArgKind::Caller)->objectId)
                                 : nullptr);
    auto spell = ctx.execution.findArg(ArgKind::SpellId);
    if (!caller || !spell) {
        return Variable::ofInt(kNoCastDC);
    }
    const auto &attributes = caller->attributes();
    int dc = 5 + attributes.getAggregateLevel() +
             caller->getEffectiveAbilityModifier(Ability::Wisdom) +
             caller->getEffectiveAbilityModifier(Ability::Charisma);
    int spellId = spell->intValue;
    if (spellId >= 159 && spellId <= 161) {
        dc += 5;
    }
    if (caller->hasEffectiveFeat(static_cast<FeatType>(90))) {
        dc += 4;
    } else if (caller->hasEffectiveFeat(static_cast<FeatType>(89))) {
        dc += 3;
    } else if (caller->hasEffectiveFeat(static_cast<FeatType>(88))) {
        dc += 2;
    }
    return Variable::ofInt(dc);
}

static Variable MagicalEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eEffect = getEffect(args, 0);

    // Execute: the value is marked in place and handed back, so every copy of
    // the script variable sees the new subtype.
    eEffect->setSemanticSubType(8);
    return Variable::ofEffect(eEffect);
}

static Variable SupernaturalEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eEffect = getEffect(args, 0);

    // Execute: the value is marked in place and handed back, so every copy of
    // the script variable sees the new subtype.
    eEffect->setSemanticSubType(16);
    return Variable::ofEffect(eEffect);
>>>>>>> coop/harness
}

static Variable SupernaturalEffect(const std::vector<Variable> &args, const RoutineContext &) {
    return withEffectCategory(args, EffectCategory::Supernatural);
}

<<<<<<< HEAD
static Variable ExtraordinaryEffect(const std::vector<Variable> &args, const RoutineContext &) {
    return withEffectCategory(args, EffectCategory::Extraordinary);
}

static Variable GetAC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto object = getObjectOrNull(args, 0, ctx);
    if (!object) {
        return Variable::ofInt(-1);
    }
    if (const auto *creature = dyn_cast<Creature>(object.get())) {
        return Variable::ofInt(creature->getDefense());
    }
    switch (object->type()) {
    case ObjectType::Item:
    case ObjectType::Door:
    case ObjectType::Placeable:
        return Variable::ofInt(0);
    default:
        return Variable::ofInt(-1);
    }
=======
    // Execute: the value is marked in place and handed back, so every copy of
    // the script variable sees the new subtype.
    eEffect->setSemanticSubType(24);
    return Variable::ofEffect(eEffect);
}

static Variable GetAC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nForFutureUse = getIntOrElse(args, 1, 0);
    (void)nForFutureUse;

    // Execute: the creature's armour class (its defense), 0 for anything else.
    auto creature = asCreature(oObject);
    return Variable::ofInt(creature ? creature->getDefense() : 0);
>>>>>>> coop/harness
}

static Variable RoundsToSeconds(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nRounds = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofFloat(nRounds / 6.0f);
}

static Variable HoursToSeconds(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nHours = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(nHours * 3600);
}

static Variable TurnsToSeconds(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nTurns = getInt(args, 0);

    // Transform

    // Execute
    // A turn is always 60 seconds, as a round is always 6.
    return Variable::ofFloat(nTurns * 60.0f);
}

static Variable SoundObjectSetFixedVariance(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);
    auto fFixedVariance = getFloat(args, 1);

    // Transform
    auto sound = dyn_cast<Sound>(oSound);

    // Execute
    if (sound) {
        sound->setFixedVariance(fFixedVariance);
    }
    return Variable::ofNull();
}

static Variable GetGoodEvilValue(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);

    // Execute: anything but a creature reads -1.
=======
    auto oCreature = getObjectOrNull(args, 0, ctx);

    // Execute
    auto creature = asCreature(oCreature);
>>>>>>> coop/harness
    return Variable::ofInt(creature ? creature->goodEvil() : -1);
}

static Variable GetPartyMemberCount(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(ctx.game.party().getSize());
}

static Variable GetAlignmentGoodEvil(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto creature = getCreatureOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Execute: anything but a creature reads -1.
    return Variable::ofInt(creature ? static_cast<int>(creature->alignment()) : -1);
=======
    // Execute (K2 behaviour, eval/spec/k2_merge.md): the band of the
    // creature's GoodEvil: below 41 ALIGNMENT_DARK_SIDE, 60 and above
    // ALIGNMENT_LIGHT_SIDE, otherwise ALIGNMENT_NEUTRAL; -1 for anything
    // that is not a creature.
    auto creature = asCreature(oCreature);
    if (!creature) {
        return Variable::ofInt(-1);
    }
    return Variable::ofInt(prestige::alignmentConstant(prestige::alignmentBand(creature->goodEvil())));
>>>>>>> coop/harness
}

// Get{First,Next}ObjectInShape. Behaviour notes: eval/spec/c09_ai_combat.md,
// "Objects in a shape". The matching rules live in game/shapequery.h so the
// tests can pin them without a scene.

// The iteration a GetFirstObjectInShape started: every area object in
// ascending x (ties by id), and the index of the object last returned. Next
// tests the objects after it against its own arguments. There is one per
// script: a nested First (a helper scanning around each candidate) restarts
// it, and the outer Next then carries on after the inner scan's last result.
struct ObjectsInShape : public EngineType {
    std::vector<uint32_t> objects;
    size_t next {0}; // first index Next looks at: one past the last result
};

<<<<<<< HEAD
/** The radius of a spell cylinder about its axis. */
static constexpr float kSpellCylinderRadius = 1.5f;

static bool matchSphere(
    const glm::vec3 &position,
    const ShapeParams &params) {

    return glm::length2(params.target - position) <= params.sizeSquared;
}

static bool matchCube(
    const glm::vec3 &position,
    const ShapeParams &params) {

    glm::vec3 distance = glm::abs(params.target - position);
    return distance.x <= params.size &&
           distance.y <= params.size &&
           distance.z <= params.size;
}

static glm::vec3 getShapeDirection(
    const glm::vec3 &origin,
    const glm::vec3 &target) {
    return shape::normalize(target - origin);
}

static bool matchSpellCylinder(
    const glm::vec3 &position,
    const ShapeParams &params,
    const glm::vec3 &origin) {

    glm::vec3 relative = position - origin;
    if (glm::length2(relative) > params.sizeSquared) {
        return false;
    }

    glm::vec3 direction = getShapeDirection(origin, params.target);
    if (!(glm::dot(direction, shape::normalize(relative)) >= 0.0f)) {
        return false;
    }

    glm::vec3 projected = shape::project(origin, params.target, position);
    return glm::length2(position - projected) <= kSpellCylinderRadius * kSpellCylinderRadius;
}

static ShapeParams getShapeParams(
    float size,
    const std::shared_ptr<Location> &target) {

    ShapeParams params;
    params.size = size;
    params.sizeSquared = size * size;
    params.target = target->position();
    return params;
}

static glm::vec3 getShapeOrigin(
    Shape shape,
    const glm::vec3 &supplied,
    const RoutineContext &ctx) {

    switch (shape) {
    case Shape::SpellCylinder:
    case Shape::SpellCone: {
        return getCaller(ctx)->position();
    }
    case Shape::Cone:
        return supplied;
    case Shape::Sphere:
    case Shape::Cube:
        return glm::vec3(0.0f);
    }
    throw RoutineArgumentException("Invalid shape");
}

static bool matchesShape(
    Shape shape,
    const glm::vec3 &position,
    const ShapeParams &params,
    const glm::vec3 &origin) {

    switch (shape) {
    case Shape::Sphere:
        return matchSphere(position, params);
    case Shape::Cube:
        return matchCube(position, params);
    case Shape::SpellCylinder:
        return matchSpellCylinder(position, params, origin);
    case Shape::Cone:
        return shape::matchCone(position, params.target, origin, params.size);
    case Shape::SpellCone:
        return shape::matchSpellCone(position, params.target, origin, params.size);
    }
    throw RoutineArgumentException("Invalid shape");
}

static Variable getObjectInShape(
    const std::vector<Variable> &args, const RoutineContext &ctx, bool first) {
    int shapeValue = getInt(args, 0);
    float size = getFloat(args, 1);
    auto target = getLocationArgument(args, 2);
    int lineOfSight = getIntOrElse(args, 3, 0);
    int objectFilter = getIntOrElse(args, 4, 1);
    glm::vec3 suppliedOrigin = getVectorOrElse(args, 5, glm::vec3(0.0f));
    (void)lineOfSight; // The argument is accepted but does not affect filtering.

    // A shape number past the spell cone is tested as a sphere.
    auto shape = shapeValue >= static_cast<int>(Shape::SpellCylinder) && shapeValue <= static_cast<int>(Shape::SpellCone)
                     ? static_cast<Shape>(shapeValue)
                     : Shape::Sphere;
    ShapeParams params = getShapeParams(size, target);
    glm::vec3 origin = getShapeOrigin(shape, suppliedOrigin, ctx);
    auto area = ctx.game.module()->area();

    float minX = params.target.x - size;
    float maxX = params.target.x + size;
    if (shape == Shape::Cone || shape == Shape::SpellCone) {
        minX = std::min(origin.x, params.target.x) - size;
        maxX = std::max(origin.x, params.target.x) + size;
    } else if (shape == Shape::SpellCylinder) {
        glm::vec3 direction = shape::normalize(params.target - origin);
        params.target = origin + direction * size;
        const float sideX = -direction.y * kSpellCylinderRadius;
        const float corners[] = {origin.x + sideX, origin.x - sideX,
                                 params.target.x + sideX, params.target.x - sideX};
        minX = *std::min_element(std::begin(corners), std::end(corners));
        maxX = *std::max_element(std::begin(corners), std::end(corners));
    }

    // OBJECT_TYPE_ALL takes every object; any other filter takes the placed
    // object types it names, creature to sound.
    const int all = static_cast<int>(ObjectType::All);
    auto object = area->getObjectInShape(first, minX, maxX, [&](const Object &entry) {
        const int type = static_cast<int>(entry.type());
        const bool placedType = type >= static_cast<int>(ObjectType::Creature) && type <= static_cast<int>(ObjectType::Sound);
        return ((placedType && (type & objectFilter) != 0) || (objectFilter & all) == all) &&
               matchesShape(shape, entry.position(), params, origin);
    });
    return Variable::ofObject(object ? object->get().id() : script::kObjectInvalid);
}

static Variable GetFirstObjectInShape(
    const std::vector<Variable> &args, const RoutineContext &ctx) {
    return getObjectInShape(args, ctx, true);
}

static Variable GetNextObjectInShape(
    const std::vector<Variable> &args, const RoutineContext &ctx) {
    return getObjectInShape(args, ctx, false);
}

static Variable SignalEvent(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, 0, ctx);
    // An event for an object that does not exist is dropped and the script
    // goes on. A caller that no longer exists sends it as no one.
    if (object) {
        std::optional<std::reference_wrapper<const Object>> caller;
        if (auto callerObject = getCallerOrNull(ctx)) {
            caller = *callerObject;
        }
        ctx.game.queueScriptEvent(*object, caller, *getEvent(args, 1));
    }
=======
static bool checkShapeLineOfSight(const glm::vec3 &from, const Object &object, ISceneGraph &sceneGraph) {
    const float kLineOfSightHeight = 1.7f;
    glm::vec3 origin(from);
    origin.z += kLineOfSightHeight;
    glm::vec3 dest(object.position());
    dest.z += kLineOfSightHeight;
    if (glm::distance2(origin, dest) < 1e-6f) {
        return true;
    }
    Collision collision;
    if (sceneGraph.testLineOfSight(origin, dest, collision)) {
        return collision.user == &object ||
               glm::distance2(origin, dest) <= glm::distance2(origin, collision.intersection);
    }
    return true;
}

static ShapeQuery makeShapeQuery(const std::vector<Variable> &args, const RoutineContext &ctx) {
    ShapeQuery query;
    query.shape = getInt(args, 0);
    query.size = getFloat(args, 1);
    auto lTarget = getLocationArgument(args, 2);
    query.lineOfSight = getIntOrElse(args, 3, 0) != 0;
    query.objectFilter = getIntOrElse(args, 4, static_cast<int>(ObjectType::Creature));
    query.origin = getVectorOrElse(args, 5, glm::vec3(0.0f, 0.0f, 0.0f));
    query.target = lTarget ? lTarget->position() : glm::vec3(0.0f);
    // The spell shapes start at the caster, whatever vOrigin says.
    if (query.shape == static_cast<int>(Shape::SpellCylinder) ||
        query.shape == static_cast<int>(Shape::SpellCone)) {
        const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
        if (callerArg) {
            if (auto caller = ctx.game.getObjectById(callerArg->objectId)) {
                query.origin = caller->position();
            }
        }
    }
    prepareShapeQuery(query);
    return query;
}

// The first object at or after cursor that the query accepts; the cursor is
// left on it (or at the end).
static uint32_t nextObjectInShape(ObjectsInShape &state, const ShapeQuery &query, Area &area, const RoutineContext &ctx) {
    // Past the search range the scan stops without moving the cursor.
    for (size_t index = state.next; index < state.objects.size(); ++index) {
        auto object = ctx.game.getObjectById(state.objects[index]);
        if (!object) {
            continue;
        }
        const glm::vec3 &position = object->position();
        if (position.x > query.maxX) {
            break;
        }
        if (position.x < query.minX) {
            continue;
        }
        if (!shapeFilterAccepts(query.objectFilter, static_cast<int>(object->type()))) {
            continue;
        }
        if (!shapeContains(query, position)) {
            continue;
        }
        if (query.lineOfSight &&
            !checkShapeLineOfSight(shapeLineOfSightOrigin(query), *object, area.graph())) {
            continue;
        }
        state.next = index + 1;
        return object->id();
    }
    return script::kObjectInvalid;
}

static Variable
GetFirstObjectInShape(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto query = makeShapeQuery(args, ctx);

    // Execute
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    auto state = std::make_shared<ObjectsInShape>();
    std::vector<std::pair<float, uint32_t>> ordered;
    ordered.reserve(area->objects().size());
    for (const std::shared_ptr<Object> &object : area->objects()) {
        if (isCameoObject(*object)) {
            continue;
        }
        ordered.emplace_back(object->position().x, object->id());
    }
    std::sort(ordered.begin(), ordered.end());
    state->objects.reserve(ordered.size());
    for (const auto &entry : ordered) {
        state->objects.push_back(entry.second);
    }
    uint32_t first = nextObjectInShape(*state, query, *area, ctx);

    // Replace any earlier iteration: there is one per script, as the area
    // has one in the original.
    auto &scriptArgs = ctx.execution.args;
    scriptArgs.erase(
        std::remove_if(scriptArgs.begin(), scriptArgs.end(), [](const Argument &arg) {
            return arg.kind == ArgKind::ObjectsInShape;
        }),
        scriptArgs.end());
    scriptArgs.push_back(Argument(ArgKind::ObjectsInShape, Variable::ofCustom(state)));

    return Variable::ofObject(first);
}

static Variable GetNextObjectInShape(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto query = makeShapeQuery(args, ctx);

    // Execute
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        return Variable::ofObject(script::kObjectInvalid);
    }
    for (auto &arg : ctx.execution.args) {
        if (arg.kind != ArgKind::ObjectsInShape) {
            continue;
        }
        auto state = std::static_pointer_cast<ObjectsInShape>(arg.var.engineType);
        return Variable::ofObject(nextObjectInShape(*state, query, *area, ctx));
    }
    // No previous GetFirstObjectInShape.
    return Variable::ofObject(script::kObjectInvalid);
}

static Variable SignalEvent(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto evToRun = getEvent(args, 1);

    // Execute
    // K2 behaviour: the event is queued, due now, and runs on the next drain
    // of the script event queue, after the signalling script has finished.
    debug(str(boost::format("Event signalled: %s %s") % oObject->tag() % evToRun->number()), LogChannel::Script);
    uint32_t caller = kObjectInvalid;
    if (const Variable *self = ctx.execution.findArg(ArgKind::Caller)) {
        if (self->objectId != kObjectSelf && ctx.game.getObjectById(self->objectId)) {
            caller = self->objectId;
        }
    }
    ctx.game.scriptEvents().signal(oObject->id(), caller, evToRun);

>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable EventUserDefined(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return Variable::ofEvent(ctx.game.newEvent(static_cast<int>(SavedSignalEventType::UserDefined),
                                               std::vector<int32_t> {getInt(args, 0)}, std::vector<float> {},
                                               std::vector<std::string> {}, std::vector<std::shared_ptr<Object>> {}));
}

static Variable VectorNormalize(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vVector = getVector(args, 0);

    // Transform

    // Execute
    return Variable::ofVector(glm::normalize(vVector));
}

static Variable GetItemStackSize(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);

    // Transform
    auto item = std::dynamic_pointer_cast<Item>(oItem);

    // Execute
    // Anything but an item has no stack.
    return Variable::ofInt(item ? item->stackSize() : 0);
}

static Variable GetAbilityScore(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto nAbilityType = getInt(args, 1);

    // Transform
    auto creature = checkCreature(oCreature);
    auto ability = static_cast<Ability>(nAbilityType);

    // Execute
    return Variable::ofInt(creature->getEffectiveAbilityScore(ability));
}

// A creature counts as dead when it has died or, in the party, is down; any
// other object by its own death test; and no object at all counts as dead.
static Variable GetIsDead(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto object = getObjectOrNull(args, 0, ctx);

    // Execute
    if (!object) {
        return Variable::ofInt(1);
    }
    if (auto *creature = dyn_cast<Creature>(object.get())) {
        return Variable::ofInt(static_cast<int>(creature->isDead() || creature->isTemporarilyDead()));
    }
    return Variable::ofInt(static_cast<int>(object->isDead()));
}

static Variable PrintVector(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vVector = getVector(args, 0);
    auto bPrepend = getInt(args, 1);

    // Transform

    // Execute
    char text[160];
    std::snprintf(text, sizeof(text), "%s(%f, %f, %f)", bPrepend ? "PRINTVECTOR:" : "", vVector.x, vVector.y, vVector.z);
    info(text);
    return Variable::ofNull();
}

static Variable Vector(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto x = getFloatOrElse(args, 0, 0.0f);
    auto y = getFloatOrElse(args, 1, 0.0f);
    auto z = getFloatOrElse(args, 2, 0.0f);

    // Transform

    // Execute
    return Variable::ofVector(glm::vec3(x, y, z));
}

static Variable SetFacingPoint(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vTarget = getVector(args, 0);

    // Transform

    // Execute: a creature gives up any object it kept turning toward.
    auto caller = getCaller(ctx);
    if (auto creature = dyn_cast<Creature>(caller)) {
        creature->dropOrientationLock();
        creature->turnToward(vTarget);
    } else {
        caller->face(vTarget);
    }
    return Variable::ofNull();
}

static Variable AngleToVector(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fAngle = getFloat(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    const double radians = degreesToRadians(fAngle);
    auto vector = glm::vec3(static_cast<float>(std::cos(radians)), static_cast<float>(std::sin(radians)), 0.0f);
=======
    auto vector = glm::vec3(portable::cosf(fAngle), portable::sinf(fAngle), 0.0f);
>>>>>>> coop/harness
    return Variable::ofVector(std::move(vector));
}

static Variable VectorToAngle(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vVector = getVector(args, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    // The angle comes back as the arc cosine of the unit vector's x in
    // radians, taken from 360 when y is negative. A vector too short to have a
    // direction points along x.
    const float length = glm::length(vVector);
    const glm::vec3 direction = length < 1e-9f ? glm::vec3(1.0f, 0.0f, 0.0f) : vVector * (1.0f / length);
    const float angle = static_cast<float>(std::acos(static_cast<double>(direction.x)));
    return Variable::ofFloat(direction.y < 0.0f ? 360.0f - angle : angle);
}

static constexpr int kStrRefTouchAttack = 1405;
static constexpr int kStrRefTouchAttackRanged = 1410;
static constexpr int kStrRefTouchAttackMelee = 1411;
static constexpr int kStrRefTouchAttackHit = 1371;
static constexpr int kStrRefTouchAttackMiss = 1373;
static constexpr int kStrRefTouchAttackCritical = 1390;
static constexpr int kStrRefUnnamedTrigger = 1421;
static constexpr int kStrRefUnknownObjectTSL = 649;

// The name a feedback line shows for an object. A placeable without a name
// takes its appearance's, a trigger without one a generic name, and objects
// of other types have none, so the line shows the unknown-object text.
static std::string getFeedbackObjectName(const Object &object, const RoutineContext &ctx) {
    auto &strings = ctx.services.resource.strings;
    switch (object.type()) {
    case ObjectType::Creature:
    case ObjectType::Door:
    case ObjectType::Item:
        return object.name();
    case ObjectType::Placeable: {
        if (!object.name().empty()) {
            return object.name();
        }
        return strings.getText(static_cast<const Placeable &>(object).appearanceNameStrRef());
    }
    case ObjectType::Trigger:
        return object.name().empty() ? strings.getText(kStrRefUnnamedTrigger) : object.name();
    default:
        return strings.getText(ctx.game.isTSL() ? kStrRefUnknownObjectTSL : 0);
    }
}

// Returns 0 for a miss or a deflection, 1 for a hit and 2 for a critical hit.
// The roll starts no action and deals no damage. Doors and placeables are
// always hit.
static Variable touchAttack(const std::vector<Variable> &args, const RoutineContext &ctx, bool ranged) {
    auto target = getObjectOrNull(args, 0, ctx);
    const int displayFeedback = getIntOrElse(args, 1, 1);
    uint32_t callerId = kObjectInvalid;
    if (const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller)) {
        callerId = callerArg->objectId;
    }
    auto caller = ctx.game.getObjectById(callerId);
    if (!target || !caller) {
        return Variable::ofInt(0);
    }

    int result = 0;
    int attackBonus = 0;
    int roll = 0;
    auto deflection = AttackResultType::Invalid;
    auto *attacker = dyn_cast<Creature>(caller.get());
    auto *defender = dyn_cast<Creature>(target.get());
    if (attacker && !defender) {
        result = target->type() == ObjectType::Door || target->type() == ObjectType::Placeable ? 1 : 0;
        // The line reports the result as the bonus and 9 as the roll.
        attackBonus = result;
        roll = 9;
    } else if (attacker) {
        attackBonus = attacker->getTouchAttackBonus(ranged);
        const auto weapon = attacker->getEquippedItem(InventorySlots::rightWeapon);
        const int damageFlags = weapon ? weapon->damageFlags() : static_cast<int>(DamageType::Bludgeoning);
        const int defense = defender->getDefenseBreakdown(*attacker, damageFlags, true).total;
        roll = randomInt(1, 20);
        // Only while the caller's round record is a ranged one can the
        // target deflect, against that record's own last roll.
        deflection = attacker->resolveTouchDeflection(*defender);
        if (deflection == AttackResultType::Invalid && roll != 1 &&
            (roll + attackBonus >= defense || roll == 20)) {
            result = 1;
            // Only a natural 20 threatens.
            if (roll == 20 && randomInt(1, 20) + attackBonus >= defense) {
                result = 2;
            }
        }
    }
    if (displayFeedback != 1) {
        return Variable::ofInt(result);
    }

    // The line is sent to the caller and to the target; each shows it only
    // while it is the controlled creature.
    auto leader = ctx.game.party().getLeader();
    const int recipients = static_cast<int>(leader && leader == caller) + static_cast<int>(leader && leader == target);
    if (recipients == 0) {
        return Variable::ofInt(result);
    }
    // A deflection shows no result text.
    const std::string resultText = result == 2   ? ctx.game.getFeedbackText(kStrRefTouchAttackCritical)
                                   : result == 1 ? ctx.game.getFeedbackText(kStrRefTouchAttackHit)
                                   : deflection == AttackResultType::Invalid
                                       ? ctx.game.getFeedbackText(kStrRefTouchAttackMiss)
                                       : std::string();
    const std::string text = ctx.game.getFeedbackText(
        kStrRefTouchAttack,
        {
            {0, getFeedbackObjectName(*caller, ctx)},
            {1, ctx.game.getFeedbackText(ranged ? kStrRefTouchAttackRanged : kStrRefTouchAttackMelee)},
            {2, getFeedbackObjectName(*target, ctx)},
            {3, resultText},
            {4, std::to_string(roll)},
            {5, attackBonus < 0 ? "-" : "+"},
            {6, std::to_string(std::abs(attackBonus))},
            {7, std::to_string(roll + attackBonus)},
            {8, ""},
        });
    // The line is not highlighted; TSL writes it to the combat list.
    for (int i = 0; i < recipients; ++i)
        ctx.game.messageLog().add(MessageLog::kFeedbackMessageType, MessageLog::Style::Normal, text,
                                  MessageLog::Buffer::Combat);
    return Variable::ofInt(result);
}

static Variable TouchAttackMelee(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return touchAttack(args, ctx, false);
}

static Variable TouchAttackRanged(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return touchAttack(args, ctx, true);
=======
    // Degrees in [0, 360), counter-clockwise from the +X axis (east), the
    // inverse of the facing GetFacing reports.
    float angle = glm::degrees(portable::atan2f(vVector.y, vVector.x));
    if (angle < 0.0f) {
        angle += 360.0f;
    }
    return Variable::ofFloat(angle);
}

// A touch attack roll: d20 plus the attacker's attack bonus against the target's
// armour class without its body armour. A natural 1 misses and a natural 20
// hits; a hit on a natural 20 confirmed by a second roll is critical (2).
// Returns 0 miss, 1 hit, 2 critical hit. It does not use up the attacker's round.
static int touchAttack(const Creature &attacker, const Object &target, bool ranged) {
    (void)ranged;
    int defense = 10;
    if (auto *creature = dyn_cast<Creature>(&target)) {
        defense = creature->getDefense();
        if (auto armor = creature->getEquippedItem(InventorySlots::body)) {
            defense -= armor->baseDefense();
        }
    }
    int roll = randomInt(1, 20);
    int bonus = attacker.getAttackBonus();
    if (roll == 1) {
        return 0;
    }
    if (roll == 20) {
        return randomInt(1, 20) + bonus >= defense ? 2 : 1;
    }
    return roll + bonus >= defense ? 1 : 0;
}

static Variable TouchAttackMelee(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);
    auto bDisplayFeedback = getIntOrElse(args, 1, 1);
    (void)bDisplayFeedback;

    // Execute: 0 miss, 1 hit, 2 critical hit; 0 when the caller or target is missing.
    auto attacker = asCreature(callerOrNull(ctx));
    return Variable::ofInt(attacker && oTarget ? touchAttack(*attacker, *oTarget, false) : 0);
}

static Variable TouchAttackRanged(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);
    auto bDisplayFeedback = getIntOrElse(args, 1, 1);
    (void)bDisplayFeedback;

    // Execute: 0 miss, 1 hit, 2 critical hit; 0 when the caller or target is missing.
    auto attacker = asCreature(callerOrNull(ctx));
    return Variable::ofInt(attacker && oTarget ? touchAttack(*attacker, *oTarget, true) : 0);
>>>>>>> coop/harness
}

static Variable SetItemStackSize(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);
    auto nStackSize = getInt(args, 1);

    // Transform
    auto item = std::dynamic_pointer_cast<Item>(oItem);

    // Execute
    if (!item) {
        return Variable::ofNull();
    }
    // The size is kept within the base item's stack; an unchanged size does
    // nothing. An item that grows is reported as received, one that shrinks
    // as lost; TSL reports only a party member's items. The possessor, when
    // the player controls it, is told the item grew or shrank.
    static constexpr int kStackGrewStrRef = 1449;
    static constexpr int kStackShrankStrRef = 1450;
    const int size = std::max(1, std::min(nStackSize, item->maxStackSize()));
    const int previous = item->stackSize();
    if (size == previous) {
        return Variable::ofNull();
    }
    item->setStackSize(size);
    auto possessor = ctx.game.getObjectById(item->owner());
    if (!ctx.game.isTSL() || (possessor && ctx.game.party().isMember(*possessor))) {
        if (possessor && possessor == ctx.game.party().getLeader()) {
            ctx.game.addFeedbackMessage(size > previous ? kStackGrewStrRef : kStackShrankStrRef, {{0, item->localizedName()}});
        }
        if (size > previous) {
            ctx.game.submitStatusSummary(StatusSummaryCategory::ItemsReceived, 0, {item->localizedName()});
        } else {
            ctx.game.submitStatusSummary(StatusSummaryCategory::ItemsLost);
        }
    }
    return Variable::ofNull();
}

static Variable GetDistanceBetween(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObjectA = getObject(args, 0, ctx);
    auto oObjectB = getObject(args, 1, ctx);

    // Transform

    // Execute
    return Variable::ofFloat(oObjectA->getDistanceTo(*oObjectB));
}

static Variable SetReturnStrref(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bShow = getInt(args, 0);
    auto srStringRef = getIntOrElse(args, 1, 0);
    auto srReturnQueryStrRef = getIntOrElse(args, 2, 0);

    // Transform

    // Execute
    if (auto module = ctx.game.module()) {
        Module::ReturnOption option;
        option.show = bShow != 0;
        option.strref = srStringRef;
        option.queryStrref = srReturnQueryStrRef;
        module->setReturnOption(option);
    }
    return Variable::ofNull();
}

static Variable GetItemInSlot(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nInventorySlot = getInt(args, 0);
    auto oCreature = getObjectOrNull(args, 1, ctx);

    // Transform
    auto creature = std::dynamic_pointer_cast<Creature>(oCreature);

    // Execute
    // Only a creature has anything in a slot.
    auto item = creature ? creature->getEquippedItem(nInventorySlot) : nullptr;
    return Variable::ofObject(getObjectIdOrInvalid(item));
}

static Variable SetGlobalString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);
    auto sValue = getString(args, 1);

    // Transform

    // Execute
    ctx.game.setGlobalString(sIdentifier, sValue);
    return Variable::ofNull();
}

static Variable SetCommandable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bCommandable = getInt(args, 0);
    auto oTarget = getObjectOrCaller(args, 1, ctx);

    // Transform
    bool commandable = static_cast<bool>(bCommandable);

    // Execute
    oTarget->setCommandable(commandable);
    return Variable::ofNull();
}

static Variable GetCommandable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrCaller(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(oTarget->isCommandable()));
}

static Variable GetHitDice(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(creature->attributes().getAggregateLevel());
}

static Variable GetTag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofString(oObject->tag());
}

static constexpr int kStrRefForceResisted = 38598;
static constexpr int kStrRefForceResistanceRoll = 42019;

// A resisted power tells the caster and then the target, first that it was
// resisted and then how. Each shows the lines only while it is the controlled
// creature.
static void addForceResistedFeedback(const Object &caster, const Creature &target, int roll, int level,
                                     int resistance, const RoutineContext &ctx) {
    auto leader = ctx.game.party().getLeader();
    const int recipients = static_cast<int>(leader && leader.get() == &caster) +
                           static_cast<int>(leader && leader.get() == &target);
    if (recipients == 0) {
        return;
    }
    const std::string targetName = getFeedbackObjectName(target, ctx);
    const std::string resisted = ctx.game.getFeedbackText(kStrRefForceResisted, {{0, targetName}});
    const std::string reported = ctx.game.getFeedbackText(
        kStrRefForceResistanceRoll,
        {
            {0, getFeedbackObjectName(caster, ctx)},
            {1, std::to_string(roll)},
            {2, std::to_string(level)},
            {3, targetName},
            {4, std::to_string(resistance)},
        });
    for (const std::string *line : {&resisted, &reported}) {
        if (line->empty()) {
            continue;
        }
        for (int i = 0; i < recipients; ++i)
            ctx.game.messageLog().add(MessageLog::kFeedbackMessageType, MessageLog::Style::Normal, *line,
                                      MessageLog::Buffer::Combat);
    }
}

static Variable ResistForce(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto sourceObject = getObjectOrNull(args, 0, ctx);
    auto targetObject = getObjectOrNull(args, 1, ctx);
    auto *target = targetObject ? dyn_cast<Creature>(targetObject.get()) : nullptr;
    if (!sourceObject || !target) {
        return Variable::ofInt(0);
    }
    // The spell is the source's current one.
    const int spellId = sourceObject->spellCastContext().spellId;
    if (spellId < 0) {
        return Variable::ofInt(0);
    }
    const auto spellType = static_cast<SpellType>(spellId);
    auto spell = ctx.services.game.spells.get(spellType);
    if (!spell) {
        return Variable::ofInt(0);
    }
    // Spell immunity is selected by spell ID without source or versus
    // qualification, and is reported with the spell's name.
    for (const EffectInstance &effect : target->effects()) {
        if (effect.type() == EffectType::SpellImmunity &&
            (effect.integerParameter(0) == static_cast<int>(SpellType::All) ||
             effect.integerParameter(0) == spellId)) {
            addSpellImmunityFeedback(ctx.game, *target, *sourceObject, spell->name);
            return Variable::ofInt(2);
        }
    }
    // Run by an area of effect, the caster level is the one it took from its
    // creator when it was placed. A creature source uses the level an item
    // use set for its impact, else, for a power from a class, its total
    // level without drained levels. Anything else, a spell-like ability and
    // a power from no class use the power's innate level.
    const auto caller = getCallerOrNull(ctx);
    auto *source = dyn_cast<Creature>(sourceObject.get());
    const auto *areaOfEffect = caller ? dyn_cast<AreaOfEffect>(caller.get()) : nullptr;
    int level = 2 * spell->innateLevel - 1;
    if (areaOfEffect) {
        level = areaOfEffect->spellLevel();
    } else if (source) {
        const auto &levelOverride = source->spellScriptContext().levelOverride;
        if (levelOverride) {
            level = *levelOverride;
        } else if (castingSourceKind(source->spellCastContext().castingClass) == CastingSourceKind::Class) {
            level = source->getSpellLevel(false);
        }
    }
    const int resistance = target->forceResistance().value();
    int roll = 0;
    const int result = resolveForceResistance(spell->userType, ctx.game.isTSL(), resistance, level, [&roll] {
        roll = randomInt(1, 20);
        return roll;
    });
    if (result == 1) {
        addForceResistedFeedback(*sourceObject, *target, roll, level, resistance, ctx);
    }
    return Variable::ofInt(result);
=======
    // Load
    auto oSource = getObjectOrNull(args, 0, ctx);
    auto oTarget = getObjectOrNull(args, 1, ctx);

    // Transform
    auto source = oSource ? dyn_cast<Creature>(oSource.get()) : nullptr;
    auto target = oTarget ? dyn_cast<Creature>(oTarget.get()) : nullptr;
    if (!source || !target) {
        return Variable::ofInt(0);
    }

    // Execute: the source rolls d20 + its level against the target's Force
    // resistance; the power is resisted (TRUE) when the roll falls short.
    // No resistance, no roll (eval/spec/c08b_effects.md).
    int resistance = target->getForceResistance();
    if (resistance <= 0) {
        return Variable::ofInt(0);
    }
    int roll = randomInt(1, 20) + source->attributes().getAggregateLevel();
    return Variable::ofInt(roll < resistance ? 1 : 0);
>>>>>>> coop/harness
}

static Variable GetEffectType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto effect = getEffect(args, 0);
    // A linked pair has no script type of its own.
    if (effect->type() == EffectType::LinkEffects) {
        return Variable::ofInt(0);
    }
    return Variable::ofInt(effect->saveFacingInstance().scriptEffectType(ctx.game.isTSL()));
}

static Variable GetFactionEqual(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oFirstObject = getObject(args, 0, ctx);
    auto oSecondObject = getObjectOrCaller(args, 1, ctx);

    // Transform
    auto firstObject = checkCreature(oFirstObject);
    auto secondObject = checkCreature(oSecondObject);

    // Execute
    return Variable::ofInt(static_cast<int>(firstObject->faction() == secondObject->faction()));
}

static Variable ChangeFaction(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObjectToChangeFaction = getObject(args, 0, ctx);
    auto oMemberOfFactionToJoin = getObject(args, 1, ctx);

    // Transform
    auto target = checkCreature(oObjectToChangeFaction);
    auto source = checkCreature(oMemberOfFactionToJoin);

    // Execute
    target->setFaction(source->faction());
    return Variable::ofNull();
}

static Variable GetIsListening(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);

    // Execute
    return Variable::ofInt(oObject && oObject->isListening() ? 1 : 0);
}

static Variable SetListening(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto bValue = getInt(args, 1);

    // Execute
    if (oObject) {
        oObject->setListening(bValue != 0);
    }
    return Variable::ofNull();
}

static Variable SetListenPattern(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto sPattern = getString(args, 1);
    auto nNumber = getIntOrElse(args, 2, 0);

    // Execute
    if (oObject) {
        oObject->setListenPattern(sPattern, nNumber);
    }
    return Variable::ofNull();
}

// The substrings of the latest TestStringAgainstPattern, for GetMatchedSubstring.
static std::vector<std::string> g_matchedSubstrings;

static Variable TestStringAgainstPattern(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sPattern = getString(args, 0);
    auto sStringToTest = getString(args, 1);

<<<<<<< HEAD
    // Transform
    auto pattern = ListenPattern::parse(sPattern);

    // Execute
    return Variable::ofInt(pattern && pattern->match(sStringToTest) ? 1 : 0);
=======
    // Execute
    auto result = matchPattern(sPattern, sStringToTest);
    g_matchedSubstrings = result.matched ? std::move(result.substrings) : std::vector<std::string> {};
    return Variable::ofInt(result.matched ? 1 : 0);
>>>>>>> coop/harness
}

static Variable GetMatchedSubstring(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nString = getInt(args, 0);
<<<<<<< HEAD
    auto caller = getCallerOrNull(ctx);

    // Execute
    if (!caller || nString < 0 || static_cast<size_t>(nString) >= caller->matchedSubstrings().size()) {
        return Variable::ofString("");
    }
    return Variable::ofString(caller->matchedSubstrings()[nString]);
=======

    // Execute: "" for a number the latest match has no substring for.
    bool valid = nString >= 0 && nString < static_cast<int>(g_matchedSubstrings.size());
    return Variable::ofString(valid ? g_matchedSubstrings[nString] : std::string());
>>>>>>> coop/harness
}

static Variable GetMatchedSubstringsCount(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto caller = getCallerOrNull(ctx);

    // Execute
<<<<<<< HEAD
    return Variable::ofInt(caller ? static_cast<int>(caller->matchedSubstrings().size()) : 0);
=======
    return Variable::ofInt(static_cast<int>(g_matchedSubstrings.size()));
}

static std::optional<Faction> getObjectFaction(const Object &object);
static std::vector<std::shared_ptr<Creature>> collectFactionMembers(Faction faction, bool pcOnly, const RoutineContext &ctx);

// Picks the faction member that ranks first by `better` (strict, so ties keep
// the earlier member in area order). With bMustBeVisible the members must be
// visible to the calling creature.
static Variable pickFactionMember(const std::vector<Variable> &args, const RoutineContext &ctx,
                                  const std::function<bool(const Creature &, const Creature &)> &better) {
    // Load
    auto oFactionMember = getObjectOrNull(args, 0, ctx);
    auto bMustBeVisible = getIntOrElse(args, 1, 1);

    // Transform
    auto faction = oFactionMember ? getObjectFaction(*oFactionMember) : std::nullopt;
    if (!faction) {
        return Variable::ofObject(script::kObjectInvalid);
    }
    auto caller = asCreature(callerOrNull(ctx));

    // Execute
    std::shared_ptr<Creature> best;
    for (const auto &member : collectFactionMembers(*faction, false, ctx)) {
        if (bMustBeVisible && caller && member != caller && !caller->perception().sees(member->id())) {
            continue;
        }
        if (!best || better(*member, *best)) {
            best = member;
        }
    }
    return Variable::ofObject(best ? best->id() : script::kObjectInvalid);
}

static int damageTaken(const Creature &c) {
    return c.maxHitPoints() - c.currentHitPoints();
>>>>>>> coop/harness
}

// A faction query weighs every creature of the member's faction, the member
// among them, and keeps the first that beats the best so far: higher or lower
// than it, starting from initial. With bMustBeVisible, a creature counts only
// while the line from its position to the member's is clear. Damage queries
// pass over the dead and downed party members.
//
// A search for the lowest score starts from kFactionScoreCeiling, so a member
// scoring that or more is never chosen.
static constexpr int kFactionScoreCeiling = 999;

static Variable selectFactionMember(const std::vector<Variable> &args, const RoutineContext &ctx,
                                    int initial, bool higher, bool livingOnly,
                                    const std::function<int(const Creature &)> &score) {
    auto factionMember = getCreatureOrNull(args, 0, ctx);
    const bool mustBeVisible = getIntOrElse(args, 1, 1) != 0;
    if (!factionMember) {
        return Variable::ofObject(kObjectInvalid);
    }

    auto area = ctx.game.module()->area();
    const Faction faction = factionMember->faction();
    std::shared_ptr<Creature> selected;
    int best = initial;
    for (const auto &object : area->getObjectsByType(ObjectType::Creature)) {
        auto member = std::static_pointer_cast<Creature>(object);
        if (member->faction() != faction) {
            continue;
        }
        if (livingOnly && (member->isDead() || member->isTemporarilyDead())) {
            continue;
        }
        const int value = score(*member);
        if (higher ? value <= best : value >= best) {
            continue;
        }
        if (mustBeVisible &&
            !area->isEyeLineClear(member->position(), factionMember->position(), *member, *factionMember))
            continue;
        selected = member;
        best = value;
    }
    return Variable::ofObject(selected ? selected->id() : kObjectInvalid);
}

// Faction strength compares the members' levels with auto-balance and
// without drained levels.
static Variable GetFactionWeakestMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return selectFactionMember(args, ctx, kFactionScoreCeiling, false, false,
                               [](const Creature &member) { return member.getSpellLevel(false); });
}

static Variable GetFactionStrongestMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return selectFactionMember(args, ctx, 0, true, false,
                               [](const Creature &member) { return member.getSpellLevel(false); });
}

static Variable GetFactionMostDamagedMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return selectFactionMember(args, ctx, -1, true, true,
                               [](const Creature &member) { return member.maxHitPoints() - member.currentHitPoints(); });
}

static Variable GetFactionLeastDamagedMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return selectFactionMember(args, ctx, kFactionScoreCeiling, false, true,
                               [](const Creature &member) { return member.maxHitPoints() - member.currentHitPoints(); });
=======
    return pickFactionMember(args, ctx, [](const Creature &a, const Creature &b) { return a.challengeRating() < b.challengeRating(); });
}

static Variable GetFactionStrongestMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return pickFactionMember(args, ctx, [](const Creature &a, const Creature &b) { return a.challengeRating() > b.challengeRating(); });
}

static Variable GetFactionMostDamagedMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return pickFactionMember(args, ctx, [](const Creature &a, const Creature &b) { return damageTaken(a) > damageTaken(b); });
}

static Variable GetFactionLeastDamagedMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return pickFactionMember(args, ctx, [](const Creature &a, const Creature &b) { return damageTaken(a) < damageTaken(b); });
>>>>>>> coop/harness
}

// The creature an object argument names, when it stands in the current area.
// The faction summaries below answer -1 for anything else.
static std::shared_ptr<Creature> getResidentCreature(const std::vector<Variable> &args, int index, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, index, ctx);
    auto creature = object ? dyn_cast<Creature>(object) : nullptr;
    if (!creature || !ctx.game.module()->area()->isObjectResident(*creature)) {
        return nullptr;
    }
    return creature;
}

// The creatures of a creature's faction in the current area, the creature among
// them.
static std::vector<std::shared_ptr<Creature>> getFactionMembers(const Creature &creature, const RoutineContext &ctx) {
    std::vector<std::shared_ptr<Creature>> members;
    const Faction faction = creature.faction();
    for (const auto &object : ctx.game.module()->area()->getObjectsByType(ObjectType::Creature)) {
        auto member = std::static_pointer_cast<Creature>(object);
        if (member->faction() == faction) {
            members.push_back(std::move(member));
        }
    }
    return members;
}

// A faction holds no gold of its own.
static Variable GetFactionGold(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return Variable::ofInt(getResidentCreature(args, 0, ctx) ? 0 : -1);
=======
    // Load
    auto oFactionMember = getObjectOrNull(args, 0, ctx);

    // Transform
    auto faction = oFactionMember ? getObjectFaction(*oFactionMember) : std::nullopt;

    // Execute: the party's shared credits for the player's faction; creatures
    // of other factions carry no gold of their own.
    return Variable::ofInt(faction && *faction == Faction::Player ? ctx.game.party().gold() : 0);
>>>>>>> coop/harness
}

// How the target regards the members of the source's faction, averaged with
// truncation and kept within 0 to 100. A target that is not a creature regards
// every member at 0.
static Variable GetFactionAverageReputation(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto source = getResidentCreature(args, 0, ctx);
    if (!source) {
        return Variable::ofInt(-1);
    }
    auto targetObject = getObjectOrNull(args, 1, ctx);
    auto target = targetObject ? dyn_cast<Creature>(targetObject) : nullptr;
    const auto members = getFactionMembers(*source, ctx);
    int total = 0;
    if (target) {
        for (const auto &member : members) {
            total += getObjectReputation(*target, *member, ctx.game);
        }
    }
    return Variable::ofInt(std::clamp(total / static_cast<int>(members.size()), 0, 100));
=======
    // Load
    auto oSourceFactionMember = getObjectOrNull(args, 0, ctx);
    auto oTarget = getObjectOrNull(args, 1, ctx);

    // Transform
    auto source = asCreature(oSourceFactionMember);
    if (!source) {
        return Variable::ofInt(-1);
    }
    auto target = asCreature(oTarget);
    if (!target) {
        return Variable::ofInt(0);
    }

    // Execute: the members' average regard for the target. Our factions carry
    // no personal reputation, so every member regards it as the faction does.
    int reputation = ctx.services.game.reputes.getReputation(source->faction(), target->faction());
    return Variable::ofInt(std::clamp(reputation, 0, 100));
}

static std::optional<Faction> getObjectFaction(const Object &object);
static std::vector<std::shared_ptr<Creature>> collectFactionMembers(Faction faction, bool pcOnly, const RoutineContext &ctx);

static Variable factionAverage(const std::vector<Variable> &args, const RoutineContext &ctx, int (*value)(const Creature &)) {
    // Load
    auto oFactionMember = getObjectOrNull(args, 0, ctx);

    // Transform
    auto faction = oFactionMember ? getObjectFaction(*oFactionMember) : std::nullopt;
    if (!faction) {
        return Variable::ofInt(-1);
    }

    // Execute: the whole-number average over the faction's members, -1 for a
    // faction without any.
    auto members = collectFactionMembers(*faction, false, ctx);
    if (members.empty()) {
        return Variable::ofInt(-1);
    }
    int total = 0;
    for (const auto &member : members) {
        total += value(*member);
    }
    return Variable::ofInt(total / static_cast<int>(members.size()));
>>>>>>> coop/harness
}

// Each member counts as dark side (3) up to 40, neutral (1) from 41 to 59 and
// light side (2) from 60. A lone member gives its own alignment. Otherwise the
// truncated mean goes to whichever of light and dark side is nearer, dark side
// on a tie, so a mean of neutral reads as light side.
static Variable GetFactionAverageGoodEvilAlignment(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getResidentCreature(args, 0, ctx);
    if (!creature) {
        return Variable::ofInt(-1);
    }
    const auto members = getFactionMembers(*creature, ctx);
    int total = 0;
    for (const auto &member : members) {
        total += static_cast<int>(member->alignment());
    }
    if (members.size() == 1) {
        return Variable::ofInt(total);
    }
    const float mean = static_cast<float>(total / static_cast<int>(members.size()));
    const auto darkSide = static_cast<float>(Alignment::DarkSide);
    const auto lightSide = static_cast<float>(Alignment::LightSide);
    const auto nearer = std::fabs(mean - darkSide) <= std::fabs(mean - lightSide) ? Alignment::DarkSide : Alignment::LightSide;
    return Variable::ofInt(static_cast<int>(nearer));
=======
    return factionAverage(args, ctx, [](const Creature &c) { return c.goodEvil(); });
>>>>>>> coop/harness
}

static Variable SoundObjectGetFixedVariance(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);

    // Transform
    auto sound = dyn_cast<Sound>(oSound);

    // Execute
    // A non-sound object answers 0.
    return Variable::ofFloat(sound ? sound->fixedVariance() : 0);
}

// The mean of the members' levels, with auto-balance and without drained
// levels, truncated.
static Variable GetFactionAverageLevel(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getResidentCreature(args, 0, ctx);
    if (!creature) {
        return Variable::ofInt(-1);
    }
    const auto members = getFactionMembers(*creature, ctx);
    int total = 0;
    for (const auto &member : members) {
        total += member->getSpellLevel(false);
    }
    return Variable::ofInt(total / static_cast<int>(members.size()));
=======
    return factionAverage(args, ctx, [](const Creature &c) { return c.attributes().getAggregateLevel(); });
>>>>>>> coop/harness
}

// The mean of the members' experience, truncated.
static Variable GetFactionAverageXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getResidentCreature(args, 0, ctx);
    if (!creature) {
        return Variable::ofInt(-1);
    }
    const auto members = getFactionMembers(*creature, ctx);
    int total = 0;
    for (const auto &member : members) {
        total += member->xp();
    }
    return Variable::ofInt(total / static_cast<int>(members.size()));
=======
    return factionAverage(args, ctx, [](const Creature &c) { return c.xp(); });
>>>>>>> coop/harness
}

// The tally runs on across every class of every member without restarting, so
// each class taken in turn outscores the one before: the answer is the last
// class of the last member that has one, or 0 when none has.
static Variable GetFactionMostFrequentClass(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getResidentCreature(args, 0, ctx);
    if (!creature) {
        return Variable::ofInt(-1);
    }
    int result = 0;
    for (const auto &member : getFactionMembers(*creature, ctx)) {
        const auto &attributes = member->attributes();
        if (!attributes.classLevels().empty()) {
            result = static_cast<int>(attributes.getEffectiveClass());
        }
    }
    return Variable::ofInt(result);
}

static Variable GetFactionWorstAC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return selectFactionMember(args, ctx, kFactionScoreCeiling, false, false,
                               [](const Creature &member) { return member.getDefense(); });
}

static Variable GetFactionBestAC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return selectFactionMember(args, ctx, 0, true, false,
                               [](const Creature &member) { return member.getDefense(); });
=======
    // Load
    auto oFactionMember = getObjectOrNull(args, 0, ctx);

    // Transform
    auto faction = oFactionMember ? getObjectFaction(*oFactionMember) : std::nullopt;
    if (!faction) {
        return Variable::ofInt(-1);
    }

    // Execute: each member counts for its current (latest) class; ties go to
    // the lower class number, -1 for a faction without members.
    std::map<int, int> counts;
    for (const auto &member : collectFactionMembers(*faction, false, ctx)) {
        ++counts[static_cast<int>(member->attributes().getEffectiveClass())];
    }
    int best = -1;
    int bestCount = 0;
    for (const auto &[clazz, count] : counts) {
        if (count > bestCount) {
            best = clazz;
            bestCount = count;
        }
    }
    return Variable::ofInt(best);
}

static Variable GetFactionWorstAC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return pickFactionMember(args, ctx, [](const Creature &a, const Creature &b) { return a.getDefense() < b.getDefense(); });
}

static Variable GetFactionBestAC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return pickFactionMember(args, ctx, [](const Creature &a, const Creature &b) { return a.getDefense() > b.getDefense(); });
>>>>>>> coop/harness
}

static Variable GetGlobalString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);

    // Transform

    // Execute
    return Variable::ofString(ctx.game.getGlobalString(sIdentifier));
}

static Variable GetListenPatternNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto caller = getCallerOrNull(ctx);

    // Execute
    return Variable::ofInt(caller ? caller->listenPatternNumber() : 0);
}

static Variable GetWaypointByTag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sWaypointTag = getString(args, 0);

    // Transform
    auto waypointTag = boost::to_lower_copy(sWaypointTag);

    // Execute
    std::shared_ptr<Object> waypoint;
    for (auto &object : ctx.game.module()->area()->getObjectsByType(ObjectType::Waypoint)) {
        if (object->tag() == waypointTag) {
            waypoint = object;
            break;
        }
    }
    return Variable::ofObject(getObjectIdOrInvalid(waypoint));
}

static Variable GetTransitionTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTransition = getObjectOrNull(args, 0, ctx);

    // Execute: the waypoint a door or trigger leads to, named by its LinkedTo
    // tag. A transition into another module has no target in this area.
    std::string tag;
    if (auto door = oTransition ? dyn_cast<Door>(oTransition) : nullptr) {
        if (door->linkedToModule().empty()) {
            tag = door->linkedTo();
        }
    } else if (auto trigger = oTransition ? dyn_cast<Trigger>(oTransition) : nullptr) {
        if (trigger->linkedToModule().empty()) {
            tag = trigger->linkedTo();
        }
    }
    if (tag.empty()) {
        return Variable::ofObject(script::kObjectInvalid);
    }
    tag = boost::to_lower_copy(tag);
    for (auto &object : ctx.game.module()->area()->getObjectsByType(ObjectType::Waypoint)) {
        if (object->tag() == tag) {
            return Variable::ofObject(object->id());
        }
    }
    return Variable::ofObject(script::kObjectInvalid);
}

static Variable GetObjectByTag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sTag = getString(args, 0);
    auto nNth = getIntOrElse(args, 1, 0);

    // Transform
    auto tag = boost::to_lower_copy(sTag);

    // Execute
    std::shared_ptr<Object> object;
    if (!tag.empty()) {
        object = ctx.game.module()->area()->getObjectByTag(tag, nNth);
    } else {
        object = ctx.game.party().player();
    }
    return Variable::ofObject(getObjectIdOrInvalid(object));
}

// The good/evil value halfway between the dark and light sides.
static constexpr int kBalancedGoodEvil = 50;

// The good/evil change an alignment award makes: toward the dark or light
// side by the shift, or toward balance without passing it. Any other
// alignment changes nothing.
static int alignmentShift(int alignment, int shift, int current) {
    switch (static_cast<Alignment>(alignment)) {
    case Alignment::DarkSide:
        return -shift;
    case Alignment::LightSide:
        return shift;
    case Alignment::Neutral:
        return current > kBalancedGoodEvil ? std::max(kBalancedGoodEvil - current, -shift) : std::min(shift, kBalancedGoodEvil - current);
    default:
        return 0;
    }
}

// TSL keeps running totals of the player character's shifts for scripts. A
// total that reached 127 stays there; none goes above it.
static void addAlignmentTotal(Game &game, const std::string &name, int amount) {
    static constexpr int kMaxTotal = 127;
    const int total = game.getGlobalNumber(name);
    if (total == kMaxTotal) {
        return;
    }
    game.setGlobalNumber(name, std::min(total + amount, kMaxTotal));
}

static Variable AdjustAlignment(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
=======
    auto oSubject = getObjectOrNull(args, 0, ctx);
>>>>>>> coop/harness
    auto nAlignment = getInt(args, 1);
    auto nShift = getInt(args, 2);
    // TSL appends bDontModifyNPCs; it governs TSL companion influence, which
    // K1 content has none of, so it defaults and changes nothing here.
    auto bDontModifyNPCs = getIntOrElse(args, 3, 0);
    (void)bDontModifyNPCs;

    // Transform
<<<<<<< HEAD
    const bool dontModifyNPCs = ctx.game.isTSL() && bDontModifyNPCs != 0;

    // Execute
    if (!creature) {
        return Variable::ofNull();
    }
    static constexpr char kLightTotalGlobal[] = "G_PC_Light_Total";
    static constexpr char kDarkTotalGlobal[] = "G_PC_Dark_Total";
    static constexpr int kAlignmentShiftStrRef = 1471;
    static constexpr int kLargeShiftStrRef = 41921;
    static constexpr int kMediumShiftStrRef = 41922;
    static constexpr int kSmallShiftStrRef = 41923;
    static constexpr int kLightSideStrRef = 41924;
    static constexpr int kDarkSideStrRef = 41925;
    // An award above this size is large, and one below the other small.
    static constexpr int kLargestMediumShift = 9;
    static constexpr int kSmallestMediumShift = 5;
    const int current = creature->goodEvil();
    const int shift = alignmentShift(nAlignment, nShift, current);
    if (ctx.game.isTSL() && creature->isPlayerCreated() && !dontModifyNPCs) {
        switch (static_cast<Alignment>(nAlignment)) {
        case Alignment::LightSide:
            addAlignmentTotal(ctx.game, kLightTotalGlobal, nShift);
            break;
        case Alignment::DarkSide:
            addAlignmentTotal(ctx.game, kDarkTotalGlobal, nShift);
            break;
        case Alignment::Neutral:
            if (shift > 0) {
                addAlignmentTotal(ctx.game, kLightTotalGlobal, shift);
            }
            if (shift < 0) {
                addAlignmentTotal(ctx.game, kDarkTotalGlobal, -shift);
            }
            break;
        default:
            break;
        }
    }
    creature->modifyAlignment(shift, dontModifyNPCs);
    if (dontModifyNPCs) {
        return Variable::ofNull();
    }
    // The controlled creature is told the side and size of the award asked
    // for, not the change made. An award toward balance names the side it
    // moves toward.
    if (creature == ctx.game.party().getLeader()) {
        int side = nAlignment;
        int size = nShift;
        if (static_cast<Alignment>(nAlignment) == Alignment::Neutral) {
            side = static_cast<int>(current > kBalancedGoodEvil ? Alignment::DarkSide : Alignment::LightSide);
            size = std::abs(nShift);
        }
        const int sizeStrRef = size > kLargestMediumShift ? kLargeShiftStrRef : (size < kSmallestMediumShift ? kSmallShiftStrRef : kMediumShiftStrRef);
        const int sideStrRef = side == static_cast<int>(Alignment::LightSide) ? kLightSideStrRef : kDarkSideStrRef;
        ctx.game.addFeedbackMessage(kAlignmentShiftStrRef, {{0, ctx.game.getInterfaceText(sizeStrRef)},
                                                            {1, ctx.game.getInterfaceText(sideStrRef)}});
    }
    if (shift != 0 && ctx.game.party().isMember(*creature)) {
        ctx.game.submitStatusSummary(
            shift > 0 ? StatusSummaryCategory::LightSideShift : StatusSummaryCategory::DarkSideShift,
            std::abs(shift));
=======
    auto creature = asCreature(oSubject);
    if (!creature) {
        return Variable::ofNull();
    }

    // Execute (eval/spec/c03_stats.md, "AdjustAlignment")
    int delta = 0;
    switch (static_cast<Alignment>(nAlignment)) {
    case Alignment::LightSide:
        delta = nShift;
        break;
    case Alignment::DarkSide:
        delta = -nShift;
        break;
    case Alignment::Neutral: {
        // Towards 50 by nShift, and not beyond it.
        int value = creature->goodEvil();
        if (value <= 50) {
            delta = std::min(nShift, 50 - value);
        } else {
            delta = -std::min(nShift, value - 50);
        }
        break;
    }
    default:
        break;
    }
    creature->adjustGoodEvil(delta);
    // The player's shifts feed the status summary and the HUD flash
    // (eval/spec/p2_ui.md, "Alignment feedback").
    if (delta != 0 && creature == ctx.game.party().player()) {
        ctx.game.submitAlignmentShift(delta);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

// An area transition shows no picture of its own: the loading screen of a
// module is chosen by the module's name, so the picture chosen here, like the
// one a transition trigger or door chooses, is never shown.
static Variable SetAreaTransitionBMP(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return Variable::ofNull();
}

// An object regards an invalid object at the neutral reputation; it regards
// an enemy at most at the enemy reputation and a friend at least at the friend
// reputation.
static constexpr int kNeutralReputation = 50;
static constexpr int kEnemyReputation = 10;
static constexpr int kFriendReputation = 90;

// Faction ids are the rows of the reputation table.
static bool isKnownFaction(Faction faction, const RoutineContext &ctx) {
    const int id = static_cast<int>(faction);
    return id >= 0 && static_cast<size_t>(id) < ctx.services.game.reputes.state().factions.size();
}

static Variable GetReputation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto other = getObjectOrNull(args, 0, ctx);
    auto receiver = getObjectOrNull(args, 1, ctx);
    if (!receiver) {
        return Variable::ofInt(-1);
=======
    auto nPredefinedAreaTransition = getInt(args, 0);
    auto sCustomAreaTransitionBMP = getStringOrElse(args, 1, "");
    (void)nPredefinedAreaTransition;
    (void)sCustomAreaTransitionBMP;

    // Execute
    // intentionally stubbed: the loading-screen picture comes from module data; the engine models no per-transition override
    return Variable::ofNull();
}

// The faction member naming a reputation source need not be a creature --
// modules commonly place an inert object purely to stand in for its faction.
static std::optional<Faction> getObjectFaction(const Object &object) {
    switch (object.type()) {
    case ObjectType::Creature:
        return static_cast<const Creature &>(object).faction();
    case ObjectType::Door:
        return static_cast<const Door &>(object).faction();
    case ObjectType::Placeable:
        return static_cast<const Placeable &>(object).faction();
    default:
        return std::nullopt;
>>>>>>> coop/harness
    }
    return Variable::ofInt(other ? getObjectReputation(*receiver, *other, ctx.game) : kNeutralReputation);
}

// Faction members are the creatures of the current area that share a faction.
// Dead creatures count; pcOnly narrows them to the player and the party.
struct FactionMembers : public EngineType {
    std::vector<uint32_t> objects; // still to hand out, next one last
    Faction faction {Faction::Invalid};
    bool pcOnly {false};
};

static std::vector<std::shared_ptr<Creature>> collectFactionMembers(Faction faction, bool pcOnly, const RoutineContext &ctx) {
    std::vector<std::shared_ptr<Creature>> members;
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        return members;
    }
    for (const auto &object : area->objects()) {
        auto creature = dyn_cast<Creature>(object);
        if (!creature || creature->isCameo() || creature->faction() != faction) {
            continue;
        }
        if (pcOnly && creature != ctx.game.party().player() && !ctx.game.party().isMember(*creature)) {
            continue;
        }
        members.push_back(std::move(creature));
    }
    return members;
}

static Variable GetReputation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSource = getObjectOrNull(args, 0, ctx);
    auto oTarget = getObjectOrNull(args, 1, ctx);

    // Transform
    auto sourceFaction = oSource ? getObjectFaction(*oSource) : std::nullopt;
    if (!sourceFaction) {
        return Variable::ofInt(-1);
    }
    auto target = asCreature(oTarget);
    if (!target) {
        return Variable::ofInt(0);
    }

    // Execute: how the source's faction regards the target's, 0 to 100.
    int reputation = ctx.services.game.reputes.getReputation(*sourceFaction, target->faction());
    return Variable::ofInt(std::clamp(reputation, 0, 100));
}

static Variable AdjustReputation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto receiver = getObjectOrNull(args, 0, ctx);
    auto factionMember = getObjectOrNull(args, 1, ctx);
    auto adjustment = getInt(args, 2);
    if (!receiver || !factionMember) {
        return Variable::ofNull();
    }
    auto target = dyn_cast<Creature>(receiver);
    if (!target) {
        return Variable::ofNull();
    }
    if (auto creature = dyn_cast<Creature>(factionMember); creature && creature->plotFlag()) {
        return Variable::ofNull();
    }
    auto otherFaction = getObjectFaction(*factionMember);
    // A member of the player faction, or of none, changes nothing.
    if (!otherFaction || static_cast<int>(*otherFaction) <= static_cast<int>(Faction::Player)) {
        return Variable::ofNull();
    }

    const auto receiverFaction = target->faction();
    auto &reputes = ctx.services.game.reputes;
    // Read the other faction's attitude, but write the receiver's attitude.
    // Player relationships use the player-source cell for both operations.
    const int previous = receiverFaction == Faction::Player
                             ? reputes.getReputation(receiverFaction, *otherFaction)
                             : reputes.getReputation(*otherFaction, receiverFaction);
    const int updated = std::clamp(previous + adjustment, 0, 100);
    const int current = reputes.getReputation(receiverFaction, *otherFaction);
    reputes.adjustReputation(receiverFaction, *otherFaction, updated - current);
    return Variable::ofNull();
}

static Variable GetModuleFileName(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // The resref of the module being played (c11_data.md).
    auto module = ctx.game.module();
    return Variable::ofString(module ? module->name() : std::string());
}

static Variable GetGoingToBeAttackedBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    return Variable::ofObject(creature ? creature->getGoingToBeAttackedBy() : kObjectInvalid);
=======
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

    // Execute: the first living creature of the area (in area order) that is
    // about to attack the target, i.e. whose attempted attack target it is.
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (oTarget && area) {
        for (const auto &object : area->objects()) {
            auto creature = dyn_cast<Creature>(object);
            if (creature && !creature->isDead() && creature->id() != oTarget->id() &&
                creature->getAttemptedAttackTarget() == oTarget->id()) {
                return Variable::ofObject(creature->id());
            }
        }
    }
    return Variable::ofObject(script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofLocation(ctx.game.newLocation(oObject->position(), scriptFacingFromObject(oObject->getFacing())));
}

static Variable CreateLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vPosition = getVector(args, 0);
    auto fOrientation = getFloat(args, 1);

    // Transform
    auto orientation = glm::radians(fOrientation);

    // Execute
    return Variable::ofLocation(ctx.game.newLocation(std::move(vPosition), orientation));
}

static Variable ApplyEffectAtLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Any duration type but instant or temporary is permanent.
    auto nDurationType = getInt(args, 0);
    auto duration = nDurationType == static_cast<int>(DurationType::Instant)     ? DurationType::Instant
                    : nDurationType == static_cast<int>(DurationType::Temporary) ? DurationType::Temporary
                                                                                 : DurationType::Permanent;
    auto value = getEffect(args, 1);
    auto location = getLocationArgument(args, 2);
    float seconds = getFloatOrElse(args, 3, 0.0f);
    auto record = value->saveFacingInstance();
    record.effect = value;
    record.setDuration(duration, seconds);
    ctx.game.module()->area()->applyEffectAtLocation(std::move(record), *location);
    return Variable::ofNull();
}

/** The kind of object whose script is running (its Caller), for the co-op control policy. */
static coopcontrol::ScriptKind callerScriptKind(const RoutineContext &ctx) {
    auto caller = ctx.execution.findArg(script::ArgKind::Caller);
    auto self = caller ? ctx.game.getObjectById(caller->objectId) : nullptr;
    auto type = self ? self->type() : ObjectType::Invalid;
    return type == ObjectType::Door        ? coopcontrol::ScriptKind::Door
           : type == ObjectType::Trigger   ? coopcontrol::ScriptKind::Trigger
           : type == ObjectType::Placeable ? coopcontrol::ScriptKind::Placeable
           : type == ObjectType::Creature  ? coopcontrol::ScriptKind::Creature
                                           : coopcontrol::ScriptKind::Other;
}

/**
 * Co-op host: the party index of the guest's character that fired this door,
 * trigger or placeable script by its own act (a click, an open, a use) when
 * the policy reads it as the leader for it, else -1. Walking into a trigger
 * does not count: a trigger's "is member 0 Trask" test (end_trig02) asks
 * whether the single player is still on Trask, which a guest always is.
 * Read per call from this script's own event, so it lasts exactly as long as
 * the script and changes no party.
 */
static int scriptEventLeaderIndex(const RoutineContext &ctx) {
    auto *coop = ctx.game.coop();
    if (!coop || !coop->isHost()) {
        return -1;
    }
    auto kind = callerScriptKind(ctx);
    if (kind != coopcontrol::ScriptKind::Door && kind != coopcontrol::ScriptKind::Trigger &&
        kind != coopcontrol::ScriptKind::Placeable) {
        return -1;
    }
    for (auto arg : {script::ArgKind::ClickingObject, script::ArgKind::LastOpenedBy, script::ArgKind::LastUsedBy}) {
        auto event = ctx.execution.findArg(arg);
        auto creature = event ? ctx.game.getObjectById<Creature>(event->objectId) : nullptr;
        if (!creature) {
            continue;
        }
        if (!coopcontrol::scriptSeesAsLeader(coopcontrol::observe(ctx.game, *creature), coopcontrol::observeWorld(ctx.game), kind)) {
            return -1;
        }
        const auto &members = ctx.game.party().members();
        for (int i = 0; i < static_cast<int>(members.size()); ++i) {
            if (members[i].creature == creature) {
                return i;
            }
        }
        return -1;
    }
    return -1;
}

static Variable GetIsPC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

<<<<<<< HEAD
    // Execute: TSL reads the creature's own player-character flag; KotOR
    // asks whether it is the creature the player controls.
    const bool pc = ctx.game.isTSL() ? creature->isPC() : creature == ctx.game.party().getLeader();
=======
    // Execute. K1: the player-controlled character is whoever leads the
    // party, so a companion the player has switched to counts too. Retail
    // trigger scripts depend on it: tar02_openbase (k_ptar_openbase) opens
    // the Sith base for GetIsPC(entering) with tag "t3m4", and
    // k_ptar_sthchk_en tests GetIsPC with T3-M4 in the party. The player
    // character stays a PC while a companion leads.
    // Co-op host: to a door, trigger or placeable script a companion a guest
    // controls is that player's character, as a companion the host switches
    // to is (T3-M4 at tar02's Sith base). Creature scripts (the AI, perception,
    // conversations) keep one PC, as in single player. The rule is the
    // control policy's (coopcontrol::scriptSeesAsPC).
    bool pc = false;
    if (creature) {
        pc = coopcontrol::scriptSeesAsPC(coopcontrol::observe(ctx.game, *creature), coopcontrol::observeWorld(ctx.game), callerScriptKind(ctx));
    }
>>>>>>> coop/harness
    return Variable::ofInt(static_cast<int>(pc));
}

static Variable FeetToMeters(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fFeet = getFloat(args, 0);

    // Transform

    // Execute
    return Variable::ofFloat(fFeet * 0.3048f);
}

static Variable YardsToMeters(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fYards = getFloat(args, 0);

    // Transform

    // Execute
    return Variable::ofFloat(fYards * 0.9144f);
}

static Variable ApplyEffectToObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nDurationType = getInt(args, 0);
    auto eEffect = getEffect(args, 1);
    auto oTarget = getObject(args, 2, ctx);
    auto fDuration = getFloatOrElse(args, 3, 0.0f);

    // Transform
    // Any duration type but instant or temporary applies the effect permanently.
    auto durationType = nDurationType == static_cast<int>(DurationType::Instant)     ? DurationType::Instant
                        : nDurationType == static_cast<int>(DurationType::Temporary) ? DurationType::Temporary
                                                                                     : DurationType::Permanent;

    // Execute
<<<<<<< HEAD
    // Only objects placed in the world take effects; an area or the module
    // takes nothing.
    if (isa<Area>(oTarget) || isa<Module>(oTarget)) {
        return Variable::ofNull();
=======
    // A resisted or fizzled power marks the caster's last Force power as
    // unsuccessful (GetWasForcePowerSuccessful).
    if (eEffect->type() == EffectType::ForceResisted || eEffect->type() == EffectType::ForceFizzle) {
        if (auto caster = asCreature(getCaller(ctx))) {
            caster->setLastForcePowerFailed();
        }
>>>>>>> coop/harness
    }
    oTarget->applyEffect(eEffect, durationType, fDuration);
    return Variable::ofNull();
}

static Variable SpeakString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sStringToSpeak = getString(args, 0);
    auto nTalkVolume = getIntOrElse(args, 1, 0);
    auto caller = getCallerOrNull(ctx);

    // Execute
    // Only an object placed in an area is heard.
    if (auto area = caller ? caller->spatialArea() : std::nullopt) {
        area->get().broadcastDialog(*caller, sStringToSpeak, nTalkVolume);
    }
    return Variable::ofNull();
}

static Variable GetSpellTargetLocation(const std::vector<Variable> &, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    return Variable::ofLocation(caller && (isa<Creature>(caller) || isa<Placeable>(caller))
                                    ? caller->spellScriptContext().location()
                                    : nullptr);
}

static Variable GetPositionFromLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto lLocation = getLocationArgument(args, 0);

    // Transform

    // Execute
    return Variable::ofVector(lLocation->position());
}

static Variable GetFacingFromLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto lLocation = getLocationArgument(args, 0);

    // Transform

    // Execute
    return Variable::ofFloat(glm::degrees(lLocation->facing()));
}

static Variable GetNearestCreatureToLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto lLocation = getLocationArgument(args, 2);
    auto nNth = getIntOrElse(args, 3, 1);
<<<<<<< HEAD

    // Execute
    auto creature = ctx.game.module()->area()->getNearestCreatureToLocation(*lLocation, getCreatureSearchCriteria(args), nNth - 1);
    return Variable::ofObject(getObjectIdOrInvalid(creature));
}

// The object type argument is a mask of object types. A mask holding every
// type bit matches any object.
static bool matchesObjectTypeMask(const Object &object, int mask) {
    const int all = static_cast<int>(ObjectType::All);
    return (mask & static_cast<int>(object.type())) != 0 || (mask & all) == all;
=======
    auto nSecondCriteriaType = getIntOrElse(args, 4, -1);
    auto nSecondCriteriaValue = getIntOrElse(args, 5, -1);
    auto nThirdCriteriaType = getIntOrElse(args, 6, -1);
    auto nThirdCriteriaValue = getIntOrElse(args, 7, -1);

    // Transform
    auto firstCriteriaType = static_cast<CreatureType>(nFirstCriteriaType);
    auto secondCriteriaType = static_cast<CreatureType>(nSecondCriteriaType);
    auto thirdCriteriaType = static_cast<CreatureType>(nThirdCriteriaType);

    // Execute
    Area::SearchCriteriaList criterias;
    criterias.push_back(std::make_pair(firstCriteriaType, nFirstCriteriaValue));
    if (secondCriteriaType != CreatureType::Invalid) {
        criterias.push_back(std::make_pair(secondCriteriaType, nSecondCriteriaValue));
    }
    if (thirdCriteriaType != CreatureType::Invalid) {
        criterias.push_back(std::make_pair(thirdCriteriaType, nThirdCriteriaValue));
    }
    auto creature = ctx.game.module()->area()->getNearestCreatureToLocation(*lLocation, criterias, nNth - 1);
    return Variable::ofObject(getObjectIdOrInvalid(creature));
>>>>>>> coop/harness
}

static Variable GetNearestObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nObjectType = getIntOrElse(args, 0, static_cast<int>(ObjectType::All));
    auto oTarget = getObjectOrNull(args, 1, ctx);
    auto nNth = getIntOrElse(args, 2, 1);

    // Execute
    if (!oTarget) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto object = ctx.game.module()->area()->getNearestObject(*oTarget, nNth - 1, [nObjectType](const Object &object) {
        return matchesObjectTypeMask(object, nObjectType);
    });
    return Variable::ofObject(object ? object->get().id() : kObjectInvalid);
}

static Variable GetNearestObjectToLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nObjectType = getIntOrElse(args, 0, static_cast<int>(ObjectType::All));
    auto lLocation = getLocationArgument(args, 1);
    auto nNth = getIntOrElse(args, 2, 1);

<<<<<<< HEAD
    // Execute
    auto object = ctx.game.module()->area()->getNearestObjectToLocation(lLocation->position(), nNth - 1, [nObjectType](const Object &object) {
        return matchesObjectTypeMask(object, nObjectType);
    });
    return Variable::ofObject(object ? object->get().id() : kObjectInvalid);
=======
    // Transform
    auto objectType = static_cast<ObjectType>(nObjectType);

    // Execute
    auto object = ctx.game.module()->area()->getNearestObject(lLocation->position(), nNth - 1, [&objectType](auto &object) {
        return object->type() == objectType;
    });
    return Variable::ofObject(getObjectIdOrInvalid(object));
>>>>>>> coop/harness
}

static Variable GetNearestObjectByTag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sTag = getString(args, 0);
    auto oTarget = getObjectOrNull(args, 1, ctx);
    auto nNth = getIntOrElse(args, 2, 1);

    // Transform
    auto tag = boost::to_lower_copy(sTag);

    // Execute
    if (!oTarget) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto object = ctx.game.module()->area()->getNearestObject(*oTarget, nNth - 1, [&tag](const Object &object) {
        return object.tag() == tag;
    });
    return Variable::ofObject(object ? object->get().id() : kObjectInvalid);
}

static Variable IntToFloat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nInteger = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofFloat(static_cast<float>(nInteger));
}

static Variable FloatToInt(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fFloat = getFloat(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(fFloat));
}

static Variable StringToInt(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sNumber = getString(args, 0);

    // Transform

    // Execute
    int intValue = 0;
    if (!sNumber.empty()) {
        intValue = stoi(sNumber);
    }
    return Variable::ofInt(intValue);
}

static Variable StringToFloat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sNumber = getString(args, 0);

    // Transform

    // Execute
    // Like StringToInt: what does not read as a number is zero.
    std::istringstream stream(sNumber);
    stream.imbue(std::locale::classic());
    float value = 0.0f;
    if (!(stream >> value)) {
        value = 0.0f;
    }
    return Variable::ofFloat(value);
}

// How oTarget regards oSource, by default the caller. An invalid source is
// regarded at 50; an invalid target answers nothing.
static std::optional<int> getTargetRegardForSource(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto target = getObjectOrNull(args, 0, ctx);
    if (!target) {
        return std::nullopt;
    }
    auto source = args.size() > 1 ? getObjectOrNull(args, 1, ctx) : getCallerOrNull(ctx);
    return source ? getObjectReputation(*target, *source, ctx.game) : kNeutralReputation;
}

// oTarget is an enemy of oSource when it regards oSource at 10 or less. A
// placeable whose appearance is not hostile is no one's enemy.
static Variable GetIsEnemy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto target = getObjectOrNull(args, 0, ctx);
    if (auto *placeable = target ? dyn_cast<Placeable>(target.get()) : nullptr;
        placeable && !placeable->isHostileAppearance()) {
        return Variable::ofInt(0);
    }
    const auto regard = getTargetRegardForSource(args, ctx);
    return Variable::ofInt(regard && *regard <= kEnemyReputation ? 1 : 0);
}

// A friend regards oSource at 90 or more.
static Variable GetIsFriend(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto regard = getTargetRegardForSource(args, ctx);
    return Variable::ofInt(regard && *regard >= kFriendReputation ? 1 : 0);
}

// A neutral regards oSource at 11 to 89.
static Variable GetIsNeutral(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto regard = getTargetRegardForSource(args, ctx);
    return Variable::ofInt(regard && *regard > kEnemyReputation && *regard < kFriendReputation ? 1 : 0);
}

static Variable GetPCSpeaker(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // Co-op Free Mode: a terminal the host handed to a guest speaks as the
    // guest's character, so its skills make the checks.
    if (auto *coop = ctx.game.coop(); coop && coop->pcSpeaker()) {
        if (auto speaker = ctx.game.getObjectById(coop->pcSpeaker())) {
            return Variable::ofObject(speaker->id());
        }
    }
    auto player = ctx.game.party().player();
    return Variable::ofObject(getObjectIdOrInvalid(player));
}

static Variable GetStringByStrRef(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nStrRef = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofString(ctx.services.resource.strings.getText(nStrRef));
}

static Variable DestroyObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oDestroy = getObject(args, 0, ctx);
    auto fDelay = getFloatOrElse(args, 1, 0.0f);
    auto bNoFade = getIntOrElse(args, 2, 0);
    auto fDelayUntilFade = getFloatOrElse(args, 3, 0.0f);
    auto nHideFeedback = getIntOrElse(args, 4, 0);

    // Transform

    // Execute
    // The body's fade is set at once: none, or a wait of fDelayUntilFade
    // before it fades. The party's roster slot forgets the creature at once
    // too. The destroy event is delivered after the delay; delivery detaches
    // an item from its owner and removes the object, and an earlier event
    // wins. With nHideFeedback set, a creature takes the death fade instead.
    oDestroy->setDeleteNoFade(bNoFade != 0);
    oDestroy->setFadeOutTime(static_cast<uint32_t>(static_cast<int>(fDelayUntilFade * 1000.0f)));
    if (auto creature = dyn_cast<Creature>(oDestroy)) {
        // The creature leading hands the lead along the party to the first
        // place naming a creature, dead or alive, and then leaves the party.
        // A follower keeps its place, naming nothing, and stays listed with
        // the party, as a puppet stays listed with it.
        auto &party = ctx.game.party();
        if (party.getLeader() == creature) {
            for (int tries = party.getSize(); tries > 0; --tries) {
                party.switchLeader();
                if (party.getLeader()) {
                    break;
                }
            }
            party.removeMemberEntries(*creature);
        } else {
            party.vacateMemberEntries(*creature);
        }
        party.releaseRosterSlot(*creature);
    }
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto caller = callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr;
    ctx.game.postObjectDestruction(*oDestroy, getOptionalObject(caller), fDelay, nHideFeedback == 0);
    return Variable::ofNull();
}

static Variable GetModule(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofObject(getObjectIdOrInvalid(ctx.game.module()));
}

static Variable CreateObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nObjectType = getInt(args, 0);
    auto sTemplate = getString(args, 1);
    auto lLocation = getLocationArgument(args, 2);
    auto bUseAppearAnimation = getIntOrElse(args, 3, 0);

    // Transform
    auto objectType = static_cast<ObjectType>(nObjectType);
    auto tmplt = boost::to_lower_copy(sTemplate);

    // Execute
    auto object = ctx.game.module()->area()->createObject(objectType, tmplt, lLocation, bUseAppearAnimation != 0);
    return Variable::ofObject(getObjectIdOrInvalid(object));
}

static Variable EventSpellCastAt(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // The event keeps the caster whatever it names, an id no object has
    // included, and the harmful value as given.
    auto caster = getObjectOrNull(args, 0, ctx);
    const uint32_t casterId = args[0].objectId == kObjectSelf ? kObjectInvalid : args[0].objectId;
    return Variable::ofEvent(ctx.game.newEvent(static_cast<int>(SavedSignalEventType::SpellCastAt),
                                               std::vector<int32_t> {getInt(args, 1), getIntOrElse(args, 2, 1)},
                                               std::vector<float> {}, std::vector<std::string> {},
                                               std::vector<std::shared_ptr<Object>> {caster},
                                               std::vector<uint32_t> {casterId}));
}

static Variable GetLastSpellCaster(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    return Variable::ofObject(caller ? caller->getLastSpellCaster() : script::kObjectInvalid);
}

static Variable GetLastSpell(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    return Variable::ofInt(caller ? caller->getLastSpell() : -1);
=======
    // Load
    auto oCaster = getObjectOrNull(args, 0, ctx);
    auto nSpell = getInt(args, 1);
    auto bHarmful = getIntOrElse(args, 2, 1);

    // Execute
    std::vector<std::shared_ptr<Object>> objects {oCaster};
    auto event = ctx.game.newEvent(
        0,
        std::vector<int32_t> {nSpell, bHarmful ? 1 : 0},
        std::vector<float> {},
        std::vector<std::string> {},
        std::move(objects));
    event->setKind(EventKind::SpellCastAt);
    return Variable::ofEvent(std::move(event));
}

static Variable GetLastSpellCaster(const std::vector<Variable> &args, const RoutineContext &ctx) {
    if (const Variable *caster = ctx.execution.findArg(ArgKind::LastSpellCaster)) {
        return *caster;
    }
    return Variable::ofObject(kObjectInvalid);
}

static Variable GetLastSpell(const std::vector<Variable> &args, const RoutineContext &ctx) {
    if (const Variable *spell = ctx.execution.findArg(ArgKind::LastSpell)) {
        return *spell;
    }
    return Variable::ofInt(-1);
>>>>>>> coop/harness
}

static Variable GetUserDefinedEventNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *eventNum = ctx.execution.findArg(ArgKind::UserDefinedEventNumber)) {
        return *eventNum;
    }

    return Variable::ofInt(-1);
}

static Variable GetSpellId(const std::vector<Variable> &, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    return Variable::ofInt(caller && isa<Creature>(caller) ? caller->spellCastContext().spellId : -1);
}

static Variable RandomName(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // intentionally stubbed: no name tables ship with the game data for it to draw on; gives an empty name
    return Variable::ofString("");
}

static Variable GetLoadFromSaveGame(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(static_cast<int>(ctx.game.isLoadingFromSaveGame()));
}

static Variable GetName(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofString(oObject->name());
}

static Variable GetLastSpeaker(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto caller = getCallerOrNull(ctx);

    // Execute
    // Only a creature answers, though placeables and doors keep a last
    // speaker too.
    auto creature = caller ? dyn_cast<Creature>(caller) : nullptr;
    return Variable::ofObject(creature ? creature->lastSpeaker() : kObjectInvalid);
}

static Variable BeginConversation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sResRef = getStringOrElse(args, 0, "");
    auto oObjectToDialog = getObjectOrNull(args, 1, ctx);

    // Execute
    // OnDialog context: the caller owns the dialog; the other party is
    // oObjectToDialog or the last speaker.
    auto caller = getCaller(ctx);
    std::string resRef = sResRef.empty() ? caller->conversation() : sResRef;
    if (resRef.empty() || ctx.game.isConversationActive()) {
        return Variable::ofInt(0);
    }
    std::shared_ptr<Object> other = oObjectToDialog;
    if (!other) {
        if (const Variable *speaker = ctx.execution.findArg(ArgKind::LastSpeaker)) {
            other = ctx.game.getObjectById(speaker->objectId);
        }
    }
    debug(str(boost::format("BeginConversation: %s with %s") % resRef % (other ? other->tag() : std::string("(none)"))), LogChannel::Conversation);
    ctx.game.startDialog(caller, resRef);
    return Variable::ofInt(ctx.game.isConversationActive() ? 1 : 0);
}

// The perception routines read the caller's last perception change.
static std::shared_ptr<Creature> perceivingCaller(const RoutineContext &ctx) {
    const Variable *caller = ctx.execution.findArg(ArgKind::Caller);
    return caller ? ctx.game.getObjectById<Creature>(caller->objectId) : nullptr;
}

static Variable GetLastPerceived(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto creature = perceivingCaller(ctx);
    return Variable::ofObject(creature ? creature->lastPerceivedId() : kObjectInvalid);
}

static Variable lastPerception(const RoutineContext &ctx, PerceptionEvent event) {
    auto creature = perceivingCaller(ctx);
    return Variable::ofInt(creature && creature->lastPerception(event) ? 1 : 0);
}

static Variable GetLastPerceptionHeard(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return lastPerception(ctx, PerceptionEvent::Heard);
}

static Variable GetLastPerceptionInaudible(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return lastPerception(ctx, PerceptionEvent::Inaudible);
}

static Variable GetLastPerceptionSeen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return lastPerception(ctx, PerceptionEvent::Seen);
}

static Variable GetLastClosedBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *lastClosed = ctx.execution.findArg(ArgKind::LastClosedBy)) {
        return *lastClosed;
    }
    return Variable::ofObject(kObjectInvalid);
}

static Variable GetLastPerceptionVanished(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return lastPerception(ctx, PerceptionEvent::Vanished);
}

static Variable getInPersistentObject(const std::vector<Variable> &args, const RoutineContext &ctx, bool first) {
    auto oPersistentObject = getObjectOrCaller(args, 0, ctx);
    auto nResidentObjectType = getIntOrElse(args, 1, 1);
    auto nPersistentZone = static_cast<PersistentZone>(getIntOrElse(args, 2, 0));
    auto area = oPersistentObject->spatialArea();
    auto object = area
                      ? area->get().getObjectInPersistentObject(*oPersistentObject, first, nResidentObjectType, nPersistentZone)
                      : std::nullopt;
    return Variable::ofObject(object ? object->get().id() : kObjectInvalid);
}

static Variable GetFirstInPersistentObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return getInPersistentObject(args, ctx, true);
}

static Variable GetNextInPersistentObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return getInPersistentObject(args, ctx, false);
=======
    // Load
    auto oPersistentObject = getObjectOrCaller(args, 0, ctx);
    auto nResidentObjectType = getIntOrElse(args, 1, 1);
    auto nPersistentZone = getIntOrElse(args, 2, 0);

    // Transform
    // PERSISTENT_ZONE_FOLLOW "is no longer used" (nwscript.nss): every zone
    // reads as the active one.
    (void)nPersistentZone;
    auto trigger = dyn_cast<Trigger>(oPersistentObject);

    // Execute
    auto &scriptArgs = ctx.execution.args;
    if (oPersistentObject) {
        uint32_t ownerId = oPersistentObject->id();
        scriptArgs.erase(
            std::remove_if(scriptArgs.begin(), scriptArgs.end(), [&](const Argument &arg) {
                if (arg.kind != ArgKind::ObjectsInArea) {
                    return false;
                }
                auto objects = std::static_pointer_cast<ObjectsInArea>(arg.var.engineType);
                return objects->area == ownerId && objects->objectFilter == nResidentObjectType;
            }),
            scriptArgs.end());
    }
    if (!trigger) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    // Residents in object id order, so every run walks them the same way.
    // Stored reversed, so the next one is popped from the back.
    std::vector<uint32_t> residents;
    for (const auto &tenant : trigger->tenants()) {
        if (matchesObjectFilter(*tenant, nResidentObjectType)) {
            residents.push_back(tenant->id());
        }
    }
    std::sort(residents.begin(), residents.end(), std::greater<uint32_t>());
    if (residents.empty()) {
        return Variable::ofObject(script::kObjectInvalid);
    }
    uint32_t first = residents.back();
    residents.pop_back();

    auto objectsArg = std::make_shared<ObjectsInArea>();
    objectsArg->objects = std::move(residents);
    objectsArg->area = trigger->id();
    objectsArg->objectFilter = nResidentObjectType;
    scriptArgs.push_back(Argument(ArgKind::ObjectsInArea, Variable::ofCustom(objectsArg)));

    return Variable::ofObject(first);
}

static Variable GetNextInPersistentObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPersistentObject = getObjectOrCaller(args, 0, ctx);
    auto nResidentObjectType = getIntOrElse(args, 1, 1);
    auto nPersistentZone = getIntOrElse(args, 2, 0);

    // Transform
    (void)nPersistentZone;

    // Execute
    if (!oPersistentObject) {
        return Variable::ofObject(script::kObjectInvalid);
    }
    auto &scriptArgs = ctx.execution.args;
    for (auto it = scriptArgs.rbegin(), end = scriptArgs.rend(); it != end; ++it) {
        if (it->kind != ArgKind::ObjectsInArea) {
            continue;
        }
        auto objects = std::static_pointer_cast<ObjectsInArea>(it->var.engineType);
        if (objects->area != oPersistentObject->id() || objects->objectFilter != nResidentObjectType) {
            continue;
        }
        while (!objects->objects.empty()) {
            uint32_t next = objects->objects.back();
            objects->objects.pop_back();
            // A resident destroyed mid-iteration is skipped.
            if (ctx.game.getObjectById(next)) {
                return Variable::ofObject(next);
            }
        }
        return Variable::ofObject(script::kObjectInvalid);
    }
    return Variable::ofObject(script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetAreaOfEffectCreator(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oAreaOfEffectObject = getObjectOrCaller(args, 0, ctx);
<<<<<<< HEAD
    auto *areaOfEffect = dyn_cast<AreaOfEffect>(oAreaOfEffectObject.get());
    return Variable::ofObject(areaOfEffect ? getObjectIdOrInvalid(areaOfEffect->creator()) : kObjectInvalid);
=======
    (void)oAreaOfEffectObject;

    // Execute
    // intentionally stubbed: areas of effect keep no record of their caster
    return Variable::ofObject(script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable ShowLevelUpGUI(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the screen opens on the next tick when the player character
    // has a level pending (gui_screens.md, "Level-up").
    return Variable::ofInt(ctx.game.requestLevelUpScreen() ? 1 : 0);
}

static Variable SetItemNonEquippable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto object = getObjectOrNull(args, 0, ctx);
    auto item = object ? dyn_cast<Item>(object) : nullptr;
    auto bNonEquippable = getInt(args, 1);

    // Execute
=======
    auto oItem = getObjectOrNull(args, 0, ctx);
    auto bNonEquippable = getInt(args, 1);

    // Transform
    auto item = std::dynamic_pointer_cast<Item>(oItem);

    // Execute
    // Does nothing for a non-item. A worn item stays on (c11_data.md).
>>>>>>> coop/harness
    if (item) {
        item->setNonEquippable(bNonEquippable != 0);
    }
    return Variable::ofNull();
}

static Variable GetButtonMashCheck(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the flag SetButtonMashCheck stored on the module; off until set.
    auto module = ctx.game.module();
    return Variable::ofInt(module ? module->scriptSetting("ButtonMashCheck") : 0);
}

static Variable SetButtonMashCheck(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nCheck = getInt(args, 0);

    // Execute: stored for GetButtonMashCheck; no screen reads it yet.
    if (auto module = ctx.game.module()) {
        module->setScriptSetting("ButtonMashCheck", nCheck != 0 ? 1 : 0);
    }
    return Variable::ofNull();
}

static Variable GiveItem(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObject(args, 0, ctx);
    auto oGiveTo = getObject(args, 1, ctx);

    // Transform
    auto item = checkItem(oItem);

    // Execute
    // The script's caller is the giver; a caller-less run disturbs as no one.
    const Variable *caller = ctx.execution.findArg(ArgKind::Caller);
    transferItemAndSignalDisturbed(ctx.game, item, *oGiveTo, caller ? caller->objectId : kObjectInvalid);
    return Variable::ofNull();
}

static Variable ObjectToString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofString(str(boost::format("%x") % oObject->id()));
}

static Variable GetIsImmune(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto object = getObjectOrNull(args, 0, ctx);
    const int immunityType = getInt(args, 1);
    const auto versus = getObjectOrNull(args, 2, ctx);
    const auto *creature = object ? dyn_cast<Creature>(object.get()) : nullptr;
    // Only creatures have immunities, and only the types from 1 up name one.
    const bool immune = creature && immunityType > 0 &&
                        immunityType < immunityTypeCount(ctx.game.isTSL()) &&
                        creature->hasEffectImmunity(static_cast<ImmunityType>(immunityType), Creature::asCreature(versus));
    return Variable::ofInt(static_cast<int>(immune));
=======
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto nImmunityType = getInt(args, 1);
    auto oVersus = getObjectOrNull(args, 2, ctx);

    // Transform
    auto creature = dyn_cast<Creature>(oCreature);
    auto versus = oVersus ? dyn_cast<Creature>(oVersus) : nullptr;

    // Execute
    bool immune = creature && creature->hasEffectImmunity(
                                  static_cast<ImmunityType>(nImmunityType),
                                  versus.get());
    return Variable::ofInt(static_cast<int>(immune));
}

static std::shared_ptr<Encounter> encounterArgument(const std::vector<Variable> &args, int index, const RoutineContext &ctx) {
    std::shared_ptr<Object> object;
    if (static_cast<int>(args.size()) <= index || args[index].objectId == kObjectSelf) {
        const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
        object = callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr;
    } else {
        object = getObjectOrNull(args, index, ctx);
    }
    return object ? dyn_cast<Encounter>(object) : nullptr;
>>>>>>> coop/harness
}

static Variable GetEncounterActive(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 0, ctx));
=======
    auto encounter = encounterArgument(args, 0, ctx);
>>>>>>> coop/harness

    // Execute
    return Variable::ofInt(encounter && encounter->isActive() ? 1 : 0);
}

static Variable SetEncounterActive(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNewValue = getInt(args, 0);
<<<<<<< HEAD
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 1, ctx));

    // Execute
=======
    auto encounter = encounterArgument(args, 1, ctx);

    // Execute
    // Anything but an encounter (K1 scripts pass creatures and triggers too)
    // is left alone.
>>>>>>> coop/harness
    if (encounter) {
        encounter->setActive(nNewValue != 0);
    }
    return Variable::ofNull();
}

static Variable GetEncounterSpawnsMax(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 0, ctx));

    // Execute
    return Variable::ofInt(encounter ? encounter->respawns() : 0);
=======
    auto oEncounter = getObjectOrCaller(args, 0, ctx);

    // Execute: how many times the encounter may spawn (its Respawns; -1 for no limit).
    auto encounter = dyn_cast<Encounter>(oEncounter);
    return Variable::ofInt(encounter ? encounter->maxSpawns() : 0);
>>>>>>> coop/harness
}

static Variable SetEncounterSpawnsMax(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto nNewValue = getInt(args, 0);
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 1, ctx));

    // Execute
    if (encounter) {
        encounter->setRespawns(nNewValue);
=======
    auto nSpawnsMax = getInt(args, 0);
    auto oEncounter = getObjectOrCaller(args, 1, ctx);

    // Execute
    if (auto encounter = dyn_cast<Encounter>(oEncounter)) {
        encounter->setMaxSpawns(nSpawnsMax);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetEncounterSpawnsCurrent(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 0, ctx));

    // Execute
=======
    auto oEncounter = getObjectOrCaller(args, 0, ctx);

    // Execute: how many times the encounter has spawned (CurrentSpawns).
    auto encounter = dyn_cast<Encounter>(oEncounter);
>>>>>>> coop/harness
    return Variable::ofInt(encounter ? encounter->currentSpawns() : 0);
}

static Variable SetEncounterSpawnsCurrent(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto nNewValue = getInt(args, 0);
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 1, ctx));

    // Execute
    if (encounter) {
        encounter->setCurrentSpawns(nNewValue);
    }
    return Variable::ofNull();
=======
    auto nSpawnsCurrent = getInt(args, 0);
    auto oEncounter = getObjectOrCaller(args, 1, ctx);

    // Execute
    if (auto encounter = dyn_cast<Encounter>(oEncounter)) {
        encounter->setCurrentSpawns(nSpawnsCurrent);
    }
    return Variable::ofNull();
}

// An object the module stored when it last handled an event of some kind;
// OBJECT_INVALID with no module or before any such event.
static Variable moduleEventObject(const RoutineContext &ctx, uint32_t ModuleEventRecord::*field) {
    auto module = ctx.game.module();
    if (!module) {
        return Variable::ofObject(kObjectInvalid);
    }
    return Variable::ofObject(module->eventRecord().*field);
>>>>>>> coop/harness
}

static Variable GetModuleItemAcquired(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().acquired);
=======
    // The item of the module's last item-acquired event.
    return moduleEventObject(ctx, &ModuleEventRecord::itemAcquired);
>>>>>>> coop/harness
}

static Variable GetModuleItemAcquiredFrom(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().acquiredFrom);
=======
    // Where that item came from; OBJECT_INVALID for a created item.
    return moduleEventObject(ctx, &ModuleEventRecord::itemAcquiredFrom);
>>>>>>> coop/harness
}

static Variable SetCustomToken(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nCustomTokenNumber = getInt(args, 0);
    auto sTokenValue = getString(args, 1);

    // Transform

    // Execute
    if (nCustomTokenNumber <= Game::kLastReservedCustomToken) {
        return Variable::ofNull();
    }
    ctx.game.setCustomToken(nCustomTokenNumber, std::move(sTokenValue));
    return Variable::ofNull();
}

// Whether the creature has a use of the feat left; anything else has none.
static Variable GetHasFeat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto feat = static_cast<FeatType>(getInt(args, 0));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    return Variable::ofInt(creature && creature->featRemainingUses(feat) != 0);
}

static Variable GetHasSkill(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nSkill = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Transform
    auto skill = static_cast<SkillType>(nSkill);
    auto creature = checkCreature(oCreature);

    // Execute
    bool hasSkill = creature->attributes().hasSkill(skill);
    return Variable::ofInt(static_cast<int>(hasSkill));
}

// A source that is not a creature perceives nothing.
static Variable GetObjectSeen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto target = getObjectOrNull(args, 0, ctx);
    auto source = getCreatureOrNull(args, 1, ctx);

    // Execute
    return Variable::ofInt(source && target && source->perception().sees(target->id()) ? 1 : 0);
}

static Variable GetObjectHeard(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto target = getObjectOrNull(args, 0, ctx);
    auto source = getCreatureOrNull(args, 1, ctx);

    // Execute
    return Variable::ofInt(source && target && source->perception().hears(target->id()) ? 1 : 0);
=======
    auto oTarget = getObjectOrNull(args, 0, ctx);
    auto oSource = getObjectOrCaller(args, 1, ctx);

    // Execute: whether the source creature currently hears the target.
    auto source = asCreature(oSource);
    return Variable::ofInt(source && oTarget && source->perception().hears(oTarget->id()) ? 1 : 0);
>>>>>>> coop/harness
}

static Variable GetLastPlayerDied(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->lastPlayerDied());
=======
    // The party member of the module's last player-death event.
    return moduleEventObject(ctx, &ModuleEventRecord::lastPlayerDied);
>>>>>>> coop/harness
}

static Variable GetModuleItemLost(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().lost);
=======
    // The item of the module's last item-lost event.
    return moduleEventObject(ctx, &ModuleEventRecord::itemLost);
>>>>>>> coop/harness
}

static Variable GetModuleItemLostBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().lostBy);
}

static Variable EventConversation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    static constexpr int kConversationEvent = 7;
    return Variable::ofEvent(ctx.game.newEvent(kConversationEvent,
                                               std::vector<int32_t>(), std::vector<float>(), std::vector<std::string>(),
                                               std::vector<std::shared_ptr<Object>>()));
=======
    // The party member that lost it.
    return moduleEventObject(ctx, &ModuleEventRecord::itemLostBy);
}

static Variable EventConversation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: signalled to a creature, it runs the creature's OnDialogue script.
    auto event = ctx.game.newEvent(0);
    event->setKind(EventKind::Conversation);
    return Variable::ofEvent(std::move(event));
>>>>>>> coop/harness
}

static Variable SetEncounterDifficulty(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nEncounterDifficulty = getInt(args, 0);
<<<<<<< HEAD
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 1, ctx));

    // Execute
    if (encounter) {
=======
    auto oEncounter = getObjectOrCaller(args, 1, ctx);

    // Execute
    if (auto encounter = dyn_cast<Encounter>(oEncounter)) {
>>>>>>> coop/harness
        encounter->setDifficulty(nEncounterDifficulty);
    }
    return Variable::ofNull();
}

static Variable GetEncounterDifficulty(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto encounter = dyn_cast<Encounter>(getObjectOrCaller(args, 0, ctx));

    // Execute
=======
    auto oEncounter = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto encounter = dyn_cast<Encounter>(oEncounter);
>>>>>>> coop/harness
    return Variable::ofInt(encounter ? encounter->difficulty() : 0);
}

static Variable GetDistanceBetweenLocations(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto lLocationA = getLocationArgument(args, 0);
    auto lLocationB = getLocationArgument(args, 1);

    // Transform

    // Execute
<<<<<<< HEAD
=======
    // A location carries no area, so every pair is measured as one area.
>>>>>>> coop/harness
    return Variable::ofFloat(glm::distance(lLocationA->position(), lLocationB->position()));
}

static Variable GetReflexAdjustedDamage(const std::vector<Variable> &args, const RoutineContext &ctx) {
    static constexpr int kReflexSaveVisualEffect = 4000;

<<<<<<< HEAD
    int damage = getInt(args, 0);
    auto creature = getCreatureOrNull(args, 1, ctx);
    if (!creature) {
        return Variable::ofInt(damage);
    }
    const int dc = getInt(args, 2);
    const auto subtype = static_cast<SavingThrowType>(getIntOrElse(args, 3, 0));
    auto versus = args.size() > 4 ? getObjectOrNull(args, 4, ctx) : getCaller(ctx);

    // A Reflex save halves the damage, or with Evasion (TSL) avoids it, and
    // shows the dodge visual on the saver.
    if (rollReportedSavingThrow(ctx, *creature, SavingThrow::Reflex, dc, subtype, getOptionalObject(versus)) ==
        SavingThrowResult::Failed) {
        return Variable::ofInt(damage);
    }
    damage = ctx.game.isTSL() && creature->hasEffectiveFeat(FeatType::Evasion) ? 0 : damage / 2;
    auto visual = ctx.game.newEffect<VisualEffect>(kReflexSaveVisualEffect, false, ctx.services);
    visual->setSaveFacingCreator(versus);
    creature->applyEffect(std::move(visual), DurationType::Instant);
    return Variable::ofInt(damage);
=======
    // Transform
    auto creature = asCreature(oTarget);

    // Execute (K2 behaviour, eval/spec/k2_merge.md): the target makes a
    // Reflex save against nDC. A success halves the damage, or avoids it all
    // with Evasion (a K2 feat); a failure takes it all. A target that is not
    // a creature makes no save.
    if (!creature) {
        return Variable::ofInt(nDamage);
    }
    bool saved = creature->rollSavingThrowVersus(2, nDC, static_cast<SavingThrowType>(nSaveType), asCreature(oSaveVersus).get());
    bool evasion = k2feats::hasEvasion([&creature](FeatType feat) { return creature->hasEffectiveFeat(feat); });
    return Variable::ofInt(k2feats::reflexAdjustedDamage(nDamage, saved, evasion));
>>>>>>> coop/harness
}

static Variable PlayAnimation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nAnimation = getInt(args, 0);
    auto fSpeed = getFloatOrElse(args, 1, 1.0f);
    auto fSeconds = getFloatOrElse(args, 2, 0.0f);

    // Execute: it replaces the caller's actions.
    requestScriptAnimation(ctx.game, *getCaller(ctx), nAnimation, fSpeed, fSeconds, true);
    return Variable::ofNull();
}

// A talent argument that may be the invalid talent a failed search returns.
static std::shared_ptr<Talent> getTalentOrNull(const std::vector<Variable> &args, int index) {
    if (index >= static_cast<int>(args.size()) || args[index].type != VariableType::Talent) {
        return nullptr;
    }
    auto talent = std::static_pointer_cast<Talent>(args[index].engineType);
    return talent && talent->type() != TalentType::Invalid ? talent : nullptr;
}

static Variable creatureTalentResult(
    const RoutineContext &ctx,
    const std::shared_ptr<Object> &object,
    const TalentQuery &query) {

    auto creature = asCreature(object);
    std::optional<TalentChoice> choice;
    if (creature) {
        choice = findCreatureTalent(
            *creature, ctx.services.game.spells, ctx.services.game.feats, query,
            [](int min, int max) { return randomInt(min, max); });
    }
    if (Logger::instance.isChannelEnabled(LogChannel::Script)) {
        debug(str(boost::format("Talent search: %s %s 0x%04x -> %s %d") %
                  (object ? object->tag() : std::string("(invalid)")) %
                  (query.mode == TalentSearchMode::Best ? "best" : "random") % query.category %
                  (choice ? (choice->type == TalentType::Feat ? "feat" : (choice->item ? "item" : "force")) : "none") %
                  (choice ? choice->id : -1)),
              LogChannel::Script);
    }
    if (!choice) {
        return Variable::ofTalent(ctx.game.newTalent(TalentType::Invalid, -1));
    }
    uint32_t item = choice->item ? choice->item->id() : 0x7f000000;
    return Variable::ofTalent(ctx.game.newTalent(choice->type, choice->id, 0, item));
}

static Variable TalentSpell(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nSpell = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofTalent(ctx.game.newTalent(TalentType::Spell, nSpell));
}

static Variable TalentFeat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nFeat = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofTalent(ctx.game.newTalent(TalentType::Feat, nFeat));
}

static Variable TalentSkill(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nSkill = getInt(args, 0);

    // Execute
    return Variable::ofTalent(ctx.game.newTalent(TalentType::Skill, nSkill));
}

static Variable GetHasSpellEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    int spell = getInt(args, 0);
    auto object = getObjectOrCaller(args, 1, ctx);
    return Variable::ofInt(static_cast<int>(object->hasSpellEffect(spell)));
=======
    // Load
    auto nSpell = getInt(args, 0);
    auto oObject = getObjectOrCaller(args, 1, ctx);

    // Execute
    if (nSpell < 0 || !asCreature(oObject)) {
        return Variable::ofInt(0);
    }
    for (const EffectInstance &applied : oObject->effects()) {
        if (applied.spellId == static_cast<uint32_t>(nSpell)) {
            return Variable::ofInt(1);
        }
    }
    return Variable::ofInt(0);
>>>>>>> coop/harness
}

static Variable GetEffectSpellId(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eSpellEffect = getEffect(args, 0);

    uint32_t spellId = eSpellEffect->saveFacingInstance().spellId;
    return Variable::ofInt(static_cast<int32_t>(spellId));
}

static Variable GetCreatureHasTalent(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto talent = getTalent(args, 0);
    const auto object = getObjectOrCaller(args, 1, ctx);
    const auto *creature = dyn_cast<Creature>(object.get());
    return Variable::ofInt(creature && creature->hasTalent(talent->type(), talent->value()));
}

static Variable GetCreatureTalentRandom(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const int category = getInt(args, 0);
    const auto object = getObjectOrCaller(args, 1, ctx);
    const int inclusion = getIntOrElse(args, 2, 0);
    const auto *creature = dyn_cast<Creature>(object.get());
    return Variable::ofTalent(creature
                                  ? creature->selectTalent(category, -1, inclusion, -1, -1)
                                  : ctx.game.newTalent(Talent::kNoType, -1));
}

static Variable GetCreatureTalentBest(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const int category = getInt(args, 0);
    const int crMax = getInt(args, 1);
    const auto object = getObjectOrCaller(args, 2, ctx);
    const int inclusion = getIntOrElse(args, 3, 0);
    const int excludeType = getIntOrElse(args, 4, -1);
    const int excludeId = getIntOrElse(args, 5, -1);
    const auto *creature = dyn_cast<Creature>(object.get());
    return Variable::ofTalent(creature
                                  ? creature->selectTalent(category, crMax, inclusion, excludeType, excludeId)
                                  : ctx.game.newTalent(Talent::kNoType, -1));
=======
    // Load
    auto tTalent = getTalentOrNull(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Execute
    auto creature = asCreature(oCreature);
    if (!tTalent || !creature) {
        return Variable::ofInt(0);
    }
    return Variable::ofInt(creatureHasTalent(*creature, tTalent->type(), tTalent->value()) ? 1 : 0);
}

static Variable GetCreatureTalentRandom(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nCategory = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);
    auto nInclusion = getIntOrElse(args, 2, 0);

    // Execute
    TalentQuery query;
    query.category = static_cast<uint32_t>(nCategory);
    query.mode = TalentSearchMode::Random;
    query.inclusion = static_cast<uint32_t>(nInclusion);
    return creatureTalentResult(ctx, oCreature, query);
}

static Variable GetCreatureTalentBest(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nCategory = getInt(args, 0);
    auto nCRMax = getInt(args, 1);
    auto oCreature = getObjectOrCaller(args, 2, ctx);
    auto nInclusion = getIntOrElse(args, 3, 0);
    auto nExcludeType = getIntOrElse(args, 4, -1);
    auto nExcludeId = getIntOrElse(args, 5, -1);

    // Execute
    TalentQuery query;
    query.category = static_cast<uint32_t>(nCategory);
    query.mode = TalentSearchMode::Best;
    query.crMax = nCRMax;
    query.inclusion = static_cast<uint32_t>(nInclusion);
    query.excludeType = nExcludeType;
    query.excludeId = nExcludeId;
    return creatureTalentResult(ctx, oCreature, query);
>>>>>>> coop/harness
}

static Variable GetGoldPieceValue(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oGold = getObjectOrNull(args, 0, ctx);

    // Execute: a pile of credits is an item whose stack size is its value; 0 for anything else.
    auto item = dyn_cast<Item>(oGold);
    return Variable::ofInt(item ? item->stackSize() : 0);
}

static Variable GetIsPlayableRacialType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = std::dynamic_pointer_cast<Creature>(oCreature);

    // Execute
    // racialtypes.2da playerrace marks the races a player character may be.
    if (!creature) {
        return Variable::ofInt(0);
    }
    auto racialTypes = ctx.services.resource.twoDas.get("racialtypes");
    int row = static_cast<int>(creature->racialType());
    bool playable = racialTypes &&
                    row >= 0 && row < racialTypes->getRowCount() &&
                    racialTypes->getInt(row, "playerrace", 0) != 0;
    return Variable::ofInt(playable ? 1 : 0);
}

static Variable JumpToLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto lDestination = getLocationArgument(args, 0);

    // Transform

    // Execute: only a creature that can be commanded jumps.
    auto caller = std::dynamic_pointer_cast<Creature>(getCaller(ctx));
    if (!caller || !caller->isCommandable()) {
        return Variable::ofNull();
    }
    auto action = ctx.game.newAction<JumpToLocationAction>(std::move(lDestination));
    caller->addActionOnTop(std::move(action));
    return Variable::ofNull();
}

static Variable GetSkillRank(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto skill = static_cast<SkillType>(getInt(args, 0));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    return Variable::ofInt(creature ? creature->getUnopposedSkillRank(skill) : -1);
=======
    // Load
    auto nSkill = getInt(args, 0);
    auto oTarget = getObjectOrCaller(args, 1, ctx);

    // Transform
    auto skill = static_cast<SkillType>(nSkill);
    auto target = checkCreature(oTarget);

    // Execute
    return Variable::ofInt(target->getSkillValue(skill));
>>>>>>> coop/harness
}

static Variable GetAttackTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    auto target = creature->getAttackTarget();
    return Variable::ofObject(getObjectIdOrInvalid(target));
}

static Variable GetLastAttackType(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(creature ? creature->getLastAttackType() : 0);
}

static Variable GetLastAttackMode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto creature = getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(creature ? creature->getLastAttackMode() : AttackHistory::kScriptModeNone);
=======
    auto oCreature = getObjectOrCaller(args, 0, ctx);
    (void)oCreature;

    // Execute
    // intentionally stubbed: the engine keeps no attack type (special attack) per attack; answers 0
    return Variable::ofInt(0);
}

static Variable GetLastAttackMode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oCreature = getObjectOrCaller(args, 0, ctx);
    (void)oCreature;

    // Execute
    // intentionally stubbed: the engine keeps no attack mode per attack; answers 0
    return Variable::ofInt(0);
>>>>>>> coop/harness
}

static Variable GetDistanceBetween2D(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObjectA = getObject(args, 0, ctx);
    auto oObjectB = getObject(args, 1, ctx);

    // Transform

    // Execute
    float distance = oObjectA->getDistanceTo(glm::vec2(oObjectB->position()));
    return Variable::ofFloat(distance);
}

static Variable GetIsInCombat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);
    const bool onlyCountReal = ctx.game.isTSL() && getIntOrElse(args, 1, 0) != 0;

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
<<<<<<< HEAD
    return Variable::ofInt(creature->isInCombat() &&
                           (!onlyCountReal || creature->combatActivationType() == CombatActivation::Direct));
=======
    if (!creature->isInCombat()) {
        return Variable::ofInt(0);
    }
    // K2's bOnlyCountReal: only a creature that is fighting someone (it has
    // a target, or something hostile acted on it) counts, not one merely
    // left in combat mode.
    if (bOnlyCountReal) {
        bool real = creature->getAttackTarget() != nullptr ||
                    creature->getAttemptedAttackTarget() != kObjectInvalid ||
                    creature->getAttemptedSpellTarget() != kObjectInvalid ||
                    creature->getLastHostileActor() != kObjectInvalid;
        return Variable::ofInt(real ? 1 : 0);
    }
    return Variable::ofInt(1);
>>>>>>> coop/harness
}

static Variable GetLastAssociateCommand(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oAssociate = getObjectOrCaller(args, 0, ctx);
    (void)oAssociate;

    // Execute
    // intentionally stubbed: KotOR has no associate command set (companions are not commanded by shout); answers 0
    return Variable::ofInt(0);
}

// A positive amount of credits goes to a creature; a party member's go to the
// shared pool and are reported in the status summary.
static Variable GiveGoldToCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto creature = getCreatureOrNull(args, 0, ctx);
    auto nGP = getInt(args, 1);
<<<<<<< HEAD
    if (nGP <= 0 || !creature) {
        return Variable::ofNull();
    }
    ctx.game.party().addCreatureGold(*creature, nGP);
    if (ctx.game.party().isMember(*creature)) {
        ctx.game.submitStatusSummary(StatusSummaryCategory::Credits, nGP);
=======

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    if (creature && ctx.game.party().isMember(*creature)) {
        ctx.game.party().giveGold(nGP);
        // The party's credits row ("Credits Received: <CUSTOM0>").
        if (nGP > 0) {
            ctx.game.submitStatusSummary(StatusSummaryCategory::Credits, nGP);
        }
    } else {
        creature->giveGold(nGP);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable SetIsDestroyable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bDestroyable = getInt(args, 0);
    auto bRaiseable = getIntOrElse(args, 1, 1);
    auto bSelectableWhenDead = getIntOrElse(args, 2, 0);

    // Transform

    // Execute
<<<<<<< HEAD
    getCaller(ctx)->setDestroyability(bDestroyable != 0, bRaiseable != 0, bSelectableWhenDead != 0);
=======
    if (auto creature = asCreature(getCaller(ctx))) {
        creature->setDestroyable(bDestroyable != 0, bRaiseable != 0, bSelectableWhenDead != 0);
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SetLocked(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);
    auto bLocked = getInt(args, 1);

    // Transform
    bool locked = static_cast<bool>(bLocked);

    // Execute
    // Doors and placeables: tar03_box's puzzle, the tar_m09aa wall puzzle and
    // the Star Forge armour container lock and unlock placeables.
    if (oTarget && oTarget->type() == ObjectType::Placeable) {
        std::static_pointer_cast<Placeable>(oTarget)->setLocked(locked);
        return Variable::ofNull();
    }
    auto target = checkDoor(oTarget);
    target->setLocked(locked);
    return Variable::ofNull();
}

static Variable GetLocked(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);

    // Execute
    if (oTarget && oTarget->type() == ObjectType::Placeable) {
        return Variable::ofInt(static_cast<int>(std::static_pointer_cast<Placeable>(oTarget)->isLocked()));
    }
    auto target = checkDoor(oTarget);
    return Variable::ofInt(static_cast<int>(target->isLocked()));
}

static Variable GetClickingObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *object = ctx.execution.findArg(ArgKind::ClickingObject)) {
        return *object;
    }
    return Variable::ofObject(kObjectInvalid);
}

static Variable SetAssociateListenPatterns(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Execute
    // Does nothing in either game.
=======
    auto oTarget = getObjectOrCaller(args, 0, ctx);
    (void)oTarget;

    // Execute
    // intentionally stubbed: KotOR has no associate shouts for the patterns to listen to
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetLastWeaponUsed(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

<<<<<<< HEAD
    auto *creature = dyn_cast<Creature>(oCreature.get());
    return Variable::ofObject(creature ? creature->lastWeaponUsed() : kObjectInvalid);
=======
    // Execute: the weapon of the creature's latest attack, invalid when it
    // attacked unarmed or has not attacked.
    auto creature = asCreature(oCreature);
    return Variable::ofObject(creature ? creature->lastWeaponUsed() : script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetLastUsedBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *usedBy = ctx.execution.findArg(ArgKind::LastUsedBy)) {
        return *usedBy;
    }
    return Variable::ofObject(kObjectInvalid);
}

static Variable GetAbilityModifier(const std::vector<Variable> &args, const RoutineContext &ctx) {
    int abilityValue = getInt(args, 0);
    auto object = args.size() > 1
                      ? getObjectOrNull(args, 1, ctx)
                      : getCaller(ctx);
    auto creature = object ? dyn_cast<Creature>(object.get()) : nullptr;
    if (!creature || abilityValue < static_cast<int>(Ability::Strength) || abilityValue > static_cast<int>(Ability::Charisma)) {
        return Variable::ofInt(0);
    }

<<<<<<< HEAD
    return Variable::ofInt(creature->getEffectiveAbilityModifier(
        static_cast<Ability>(abilityValue)));
=======
    // Transform
    auto creature = checkCreature(oCreature);
    auto ability = static_cast<Ability>(nAbility);

    // Execute
    return Variable::ofInt(creature->getEffectiveAbilityModifier(ability));
>>>>>>> coop/harness
}

static Variable GetIdentified(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(checkItem(oItem)->isIdentified()));
}

static Variable SetIdentified(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObject(args, 0, ctx);
    auto bIdentified = getInt(args, 1);

    // Transform

    // Execute
    checkItem(oItem)->setIdentified(static_cast<bool>(bIdentified));
    return Variable::ofNull();
}

static Variable GetDistanceBetweenLocations2D(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto lLocationA = getLocationArgument(args, 0);
    auto lLocationB = getLocationArgument(args, 1);

    // Transform

    // Execute
    return Variable::ofFloat(glm::distance(glm::vec2(lLocationA->position()), glm::vec2(lLocationB->position())));
}

static Variable GetDistanceToObject2D(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    auto caller = getCaller(ctx);
    float result = caller->getDistanceTo(glm::vec2(oObject->position()));
    return Variable::ofFloat(result);
}

static Variable GetBlockingDoor(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the door of the calling creature's last blocked event. Validity
    // is left to GetIsObjectValid, as for any other object a script holds on to.
    const Variable *caller = ctx.execution.findArg(ArgKind::Caller);
    auto creature = caller ? ctx.game.getObjectById<Creature>(caller->objectId) : nullptr;
    return Variable::ofObject(creature ? creature->lastBlockingDoorId() : kObjectInvalid);
}

static Variable GetIsDoorActionPossible(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTargetDoor = getObject(args, 0, ctx);
    auto nDoorAction = getInt(args, 1);

    // Transform
    auto targetDoor = checkDoor(oTargetDoor);
    auto doorAction = static_cast<DoorAction>(nDoorAction);

    // Execute
    bool possible = false;
    switch (doorAction) {
    case DoorAction::Open:
        possible = !targetDoor->isLocked();
        break;
    case DoorAction::Bash: {
        auto caller = std::dynamic_pointer_cast<Creature>(getCaller(ctx));
        possible = caller && canBashDoor(*targetDoor);
        break;
    }
    default:
        // UNLOCK, IGNORE, and KNOCK are not implemented.
        debug(str(boost::format("Unsupported door action: %d") % nDoorAction), LogChannel::Script);
        break;
    }

    return Variable::ofInt(static_cast<int>(possible));
}

static Variable DoDoorAction(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTargetDoor = getObject(args, 0, ctx);
    auto nDoorAction = getInt(args, 1);

    // Transform
    auto targetDoor = checkDoor(oTargetDoor);
    auto doorAction = static_cast<DoorAction>(nDoorAction);
    auto caller = getCaller(ctx);

    // Execute
    switch (doorAction) {
    case DoorAction::Open:
        // Opening is immediate: the routine returns void and the door state,
        // animation, walkmesh swap and OnOpen event are the same ones a door
        // opened through OpenDoorAction goes through. Nothing is queued, so a
        // movement action that was blocked by this door stays in place and
        // resumes once the door stops obstructing.
        if (!targetDoor->isLocked()) {
<<<<<<< HEAD
            targetDoor->open(*caller);
=======
            targetDoor->open(caller.get());
>>>>>>> coop/harness
            targetDoor->onOpen(caller->id());
        }
        break;
    case DoorAction::Bash: {
        // Bashing is a sustained attack rather than an immediate state change,
        // so it goes on top of the queue: whatever the creature was doing stays
        // behind it instead of being discarded.
        auto creature = std::dynamic_pointer_cast<Creature>(caller);
        if (creature && canBashDoor(*targetDoor)) {
            creature->addActionOnTop(ctx.game.newAction<AttackObjectAction>(targetDoor));
        }
        break;
    }
    default:
        debug(str(boost::format("Unsupported door action: %d") % nDoorAction), LogChannel::Script);
        break;
    }

    return Variable::ofNull();
}

static Variable GetFirstItemInInventory(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrCaller(args, 0, ctx);

    // Transform

    // Execute
    auto item = oTarget->getFirstItem();
    return Variable::ofObject(getObjectIdOrInvalid(item));
}

static Variable GetNextItemInInventory(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrCaller(args, 0, ctx);

    // Transform

    // Execute
    auto item = oTarget->getNextItem();
    return Variable::ofObject(getObjectIdOrInvalid(item));
}

static Variable GetClassByPosition(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nClassPosition = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    auto clazz = creature->attributes().getClassByPosition(nClassPosition);
    return Variable::ofInt(static_cast<int>(clazz));
}

static Variable GetLevelByPosition(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nClassPosition = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    int level = creature->attributes().getLevelByPosition(nClassPosition);
    return Variable::ofInt(level);
}

static Variable GetLevelByClass(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nClassType = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Transform
    auto creature = checkCreature(oCreature);
    auto classType = static_cast<ClassType>(nClassType);

    // Execute
    int level = creature->attributes().getClassLevel(classType);
    return Variable::ofInt(level);
}

// The damage types the last damage can be asked for are the positive flags
// below sonic in KotOR and below the base-damage flag in TSL.
static constexpr int kDamageDealtTypeBoundK1 = 1024;
static constexpr int kDamageDealtTypeBoundTSL = 16384;

static Variable GetDamageDealtByType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nDamageType = getInt(args, 0);

<<<<<<< HEAD
    auto object = getCaller(ctx);

    // Execute
    if (nDamageType <= 0 || nDamageType >= (ctx.game.isTSL() ? kDamageDealtTypeBoundTSL : kDamageDealtTypeBoundK1)) {
        return Variable::ofInt(0);
    }
    switch (object->type()) {
    case ObjectType::Creature:
    case ObjectType::Door:
    case ObjectType::Placeable:
        return Variable::ofInt(object->getLastDamageAmountByType(nDamageType));
    default:
        return Variable::ofInt(0);
    }
}

static Variable GetTotalDamageDealt(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto object = getCaller(ctx);

    // Execute
    switch (object->type()) {
    case ObjectType::Creature:
    case ObjectType::Door:
    case ObjectType::Placeable:
        return Variable::ofInt(object->getTotalDamageDealt());
    default:
        return Variable::ofInt(0);
    }
=======
    // Execute: the part of the caller's last damage event of this one type
    // (k39_ud_terentate asks for DAMAGE_TYPE_SONIC).
    auto caller = asCreature(getCaller(ctx));
    return Variable::ofInt(caller ? caller->lastDamageOfType(nDamageType) : 0);
}

static Variable GetTotalDamageDealt(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto caller = asCreature(getCaller(ctx));
    return Variable::ofInt(caller ? caller->lastDamageTotal() : 0);
>>>>>>> coop/harness
}

static Variable GetLastDamager(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto object = getCaller(ctx);
    return Variable::ofObject(object->getLastDamager());
}

// Trap fields of a trapped trigger, door or placeable (eval/spec/c11_data.md).
static std::optional<TrapFields> getTrapFields(const std::shared_ptr<Object> &object) {
    if (auto trigger = std::dynamic_pointer_cast<Trigger>(object)) {
        if (trigger->isTrapTrigger()) {
            return trigger->trapFields();
        }
        return std::nullopt;
    }
    if (auto door = std::dynamic_pointer_cast<Door>(object)) {
        return door->trapFields();
    }
    if (auto placeable = std::dynamic_pointer_cast<Placeable>(object)) {
        return placeable->trapFields();
    }
    return std::nullopt;
}

static Variable GetLastDisarmed(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    if (const Variable *disarmed = ctx.execution.findArg(ArgKind::LastDisarmed)) {
        return *disarmed;
    }
    return Variable::ofObject(kObjectInvalid);
=======
    // The creature that disarmed the trap whose OnDisarm is running.
    auto trap = std::dynamic_pointer_cast<Trigger>(getCaller(ctx));
    return Variable::ofObject(trap ? trap->lastDisarmedBy() : kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetLastDisturbed(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *lastDisturbed = ctx.execution.findArg(ArgKind::LastDisturbed)) {
        return *lastDisturbed;
    }
    return Variable::ofObject(kObjectInvalid);
}

static Variable GetLastLocked(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: who last locked the calling door or placeable.
    auto caller = getCaller(ctx);
    return Variable::ofObject(caller ? caller->lastLockedBy() : script::kObjectInvalid);
}

static Variable GetLastUnlocked(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: who last unlocked the calling door or placeable.
    auto caller = getCaller(ctx);
    return Variable::ofObject(caller ? caller->lastUnlockedBy() : script::kObjectInvalid);
}

static Variable GetInventoryDisturbType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *disturbType = ctx.execution.findArg(ArgKind::InventoryDisturbType)) {
        return *disturbType;
    }
    return Variable::ofInt(0);
}

static Variable GetInventoryDisturbItem(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *disturbItem = ctx.execution.findArg(ArgKind::InventoryDisturbItem)) {
        return *disturbItem;
    }
    return Variable::ofObject(kObjectInvalid);
}

static Variable ShowUpgradeScreen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);
    auto oCharacter = getObjectOrNull(args, 1, ctx);
    auto nDisableItemCreation = getIntOrElse(args, 2, 0);
    auto nDisableUpgrade = getIntOrElse(args, 3, 0);
    auto sOverride2DA = getStringOrElse(args, 4, "");

    // Transform
    auto item = std::dynamic_pointer_cast<Item>(oItem);

    // Execute: the bench opens on the next tick, straight on the item when a
    // valid one is given. The K2-only arguments (character, disabled item
    // creation/upgrade, override table) have no K1 caller.
    (void)oCharacter;
    (void)nDisableItemCreation;
    (void)nDisableUpgrade;
    (void)sOverride2DA;
    ctx.game.requestUpgradeScreen(item);
    return Variable::ofNull();
}

static Variable VersusAlignmentEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eEffect = getEffect(args, 0);
    auto nLawChaos = getIntOrElse(args, 1, 0);
    auto nGoodEvil = getIntOrElse(args, 2, 0);

    if (eEffect && nLawChaos >= 0 && nLawChaos <= 3) {
        eEffect->setVersusAlignment(nLawChaos, nGoodEvil);
    }
    return Variable::ofEffect(std::move(eEffect));
}

static Variable VersusRacialTypeEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eEffect = getEffect(args, 0);
    auto nRacialType = getInt(args, 1);

    if (eEffect &&
        nRacialType >= static_cast<int>(RacialType::Unknown) &&
        nRacialType <= static_cast<int>(RacialType::All)) {
        eEffect->setVersusRacialType(nRacialType);
    }
    return Variable::ofEffect(std::move(eEffect));
}

static Variable VersusTrapEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Unlike the alignment and racial type qualifiers, the trap qualifier
    // leaves the effect unchanged.
    return Variable::ofEffect(getEffect(args, 0));
=======
    // Load
    auto eEffect = getEffect(args, 0);

    // Execute
    // K1 content never calls it; the effect is returned unchanged.
    return Variable::ofEffect(std::move(eEffect));
>>>>>>> coop/harness
}

static Variable GetGender(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(static_cast<int>(creature->gender()));
}

static Variable GetIsTalentValid(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto talent = getTalent(args, 0);
    return Variable::ofInt(talent->type() != Talent::kNoType);
}

static Variable GetAttemptedAttackTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto caller = checkCreature(getCaller(ctx));
    return Variable::ofObject(caller->getAttemptedAttackTarget());
}

static Variable GetTypeFromTalent(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto tTalent = getTalentOrNull(args, 0);
    // K2 behaviour: an invalid talent's type is -1.
    if (!tTalent || tTalent->type() == TalentType::Invalid) {
        return Variable::ofInt(-1);
    }
    return Variable::ofInt(static_cast<int>(tTalent->type()));
}

static Variable GetIdFromTalent(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Load
    auto tTalent = getTalent(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(tTalent->value());
=======
    auto tTalent = getTalentOrNull(args, 0);
    return Variable::ofInt(tTalent ? tTalent->value() : -1);
>>>>>>> coop/harness
}

static Variable PlayPazaak(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nOpponentPazaakDeck = getInt(args, 0);
    auto sEndScript = getString(args, 1);
    auto nMaxWager = getInt(args, 2);
    auto bShowTutorial = getIntOrElse(args, 3, 0);
    auto oOpponent = getObjectOrNull(args, 4, ctx);
    if (!oOpponent) {
        // K1's authored k_act_mispaz call omits the optional opponent. In
        // NWScript that argument defaults to OBJECT_INVALID; the script caller
        // is the only authored identity available.
        oOpponent = getCaller(ctx);
    }

    auto endScript = boost::to_lower_copy(sEndScript);

    // Execute
    ctx.game.playPazaak(
        nOpponentPazaakDeck,
        std::move(endScript),
        nMaxWager,
        bShowTutorial != 0,
        oOpponent);
    return Variable::ofNull();
}

static Variable GetLastPazaakResult(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto &result = ctx.game.lastPazaakResult();
    if (!result) {
        return Variable::ofInt(0);
    }
    // Shipped K1 scripts consume 1 as a player win and 0 as a player loss.
    // Forfeit follows the loss path.
    return Variable::ofInt(
        *result == PazaakCompletedResult::PlayerWon ? 1 : 0);
}

// The text floats over the object for a few seconds. A constant outside the
// table, a blank string reference or a string reference of 0 shows
// "BAD STRREF".
static Variable DisplayFeedBackText(const std::vector<Variable> &args, const RoutineContext &ctx) {
    static constexpr float kFeedbackTextSeconds = 5.0f;
    static constexpr char kBadStrRefText[] = "BAD STRREF";

<<<<<<< HEAD
    auto object = getObject(args, 0, ctx);
    int textConstant = getInt(args, 1);

    std::string text {kBadStrRefText};
    if (auto strRef = ctx.game.feedbackTextStrRef(textConstant)) {
        if (*strRef != 0) {
            text = ctx.services.resource.strings.getText(*strRef);
        }
    }
    object->setFeedbackText(std::move(text), kFeedbackTextSeconds);
=======
    // Execute: feedback text is presentation only (feedbacktext.2da); the
    // message log does not show it yet, and nothing in the game state moves.
    debug(str(boost::format("DisplayFeedBackText: %d") % nTextConstant), LogChannel::Script);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable AddJournalQuestEntry(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto szPlotID = getString(args, 0);
    auto nState = getInt(args, 1);
    auto bAllowOverrideHigher = getIntOrElse(args, 2, 0);

    // Transform
    auto allowOverrideHigher = static_cast<bool>(bAllowOverrideHigher);

    // Execute
    ctx.game.journal().addEntry(szPlotID, nState, allowOverrideHigher);
    return Variable::ofNull();
}

static Variable RemoveJournalQuestEntry(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto szPlotID = getString(args, 0);

    // Execute
    ctx.game.journal().removeEntry(szPlotID);
    return Variable::ofNull();
}

static Variable GetJournalEntry(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto szPlotID = getString(args, 0);

    // Execute
    return Variable::ofInt(ctx.game.journal().getEntryState(szPlotID));
}

static Variable PlayRumblePattern(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPattern = getInt(args, 0);

    // Transform

    // Execute
    // Controller rumble. We drive no rumble device; retail hands the pattern
    // to the input layer, and no K1 script reads the result.
    return Variable::ofInt(0);
}

static Variable StopRumblePattern(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPattern = getInt(args, 0);
    (void)nPattern;

    // Execute
    // intentionally stubbed: the engine has no controller rumble to stop; reports no pattern was playing
    return Variable::ofInt(0);
}

// An empty text adds no line to the message list.
static void addScriptFloatingText(std::string text, const RoutineContext &ctx) {
    if (text.empty()) {
        return;
    }
    ctx.game.messageLog().add(MessageLog::kFeedbackMessageType, MessageLog::Style::Normal, std::move(text));
}

// The text reaches the message list only when the creature is the controlled
// one.
static Variable SendMessageToPC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPlayer = getObjectOrNull(args, 0, ctx);
    auto szMessage = getString(args, 1);

<<<<<<< HEAD
    // Execute
    if (oPlayer && oPlayer == ctx.game.party().getLeader()) {
        addScriptFloatingText(szMessage, ctx);
=======
    // Execute: a line of feedback in the console for the player; other objects get nothing.
    if (asCreature(oPlayer) && !szMessage.empty()) {
        ctx.game.console().printLine(szMessage);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetAttemptedSpellTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = dyn_cast<Creature>(getCaller(ctx));
    auto target = creature ? creature->attemptedSpellTarget() : nullptr;
    return Variable::ofObject(target ? target->id() : kObjectInvalid);
=======
    auto caller = asCreature(getCaller(ctx));
    return Variable::ofObject(caller ? caller->getAttemptedSpellTarget() : kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetLastOpenedBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *opened = ctx.execution.findArg(ArgKind::LastOpenedBy)) {
        return *opened;
    }
    return Variable::ofObject(kObjectInvalid);
}

// Whether a class of the creature knows the power and the creature can meet
// its Force point cost; anything else has no powers.
static Variable GetHasSpell(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto spell = ctx.services.game.spells.get(static_cast<SpellType>(getInt(args, 0)));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    return Variable::ofInt(creature && spell && creature->hasAffordableSpell(*spell));
}

static Variable OpenStore(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oStore = getObjectOrNull(args, 0, ctx);
    auto oPC = getObjectOrNull(args, 1, ctx);
    auto nBonusMarkUp = getIntOrElse(args, 2, 0);
    auto nBonusMarkDown = getIntOrElse(args, 3, 0);

    // Transform
    auto store = std::dynamic_pointer_cast<Store>(oStore);
    auto customer = std::dynamic_pointer_cast<Creature>(oPC);

    // Execute: the store screen opens on the next tick, once the calling
    // conversation has ended (gui_screens.md, "Store").
    if (store) {
        ctx.game.requestOpenStore(store, customer, nBonusMarkUp, nBonusMarkDown);
    }
    return Variable::ofNull();
}

// Any object with a faction names the faction to step through; only
// creatures are its members. bPCOnly picks player characters when 1 and every
// other creature when 0; any other value picks no one.
static Variable stepFactionMembers(const std::vector<Variable> &args, const RoutineContext &ctx, bool first) {
    auto memberOfFaction = getObjectOrNull(args, 0, ctx);
    const int pc = getIntOrElse(args, 1, 1);
    if (!memberOfFaction) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto faction = getObjectFaction(*memberOfFaction);
    if (!faction || !isKnownFaction(*faction, ctx)) {
        return Variable::ofObject(kObjectInvalid);
    }

    auto area = ctx.game.module()->area();
    auto member = first ? area->getFirstFactionMember(*faction, pc) : area->getNextFactionMember(*faction, pc);
    return Variable::ofObject(member ? member->id() : kObjectInvalid);
}

static Variable GetFirstFactionMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return stepFactionMembers(args, ctx, true);
}

static Variable GetNextFactionMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return stepFactionMembers(args, ctx, false);
=======
    // Load
    auto oMemberOfFaction = getObjectOrNull(args, 0, ctx);
    auto bPCOnly = getIntOrElse(args, 1, 1);

    // Transform
    auto faction = oMemberOfFaction ? getObjectFaction(*oMemberOfFaction) : std::nullopt;
    if (!faction) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    // Execute
    auto members = collectFactionMembers(*faction, bPCOnly != 0, ctx);
    if (members.empty()) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    auto state = std::make_shared<FactionMembers>();
    state->faction = *faction;
    state->pcOnly = bPCOnly != 0;
    for (auto it = members.rbegin(); it != members.rend(); ++it) {
        state->objects.push_back((*it)->id());
    }
    uint32_t first = state->objects.back();
    state->objects.pop_back();
    ctx.execution.args.push_back(Argument(ArgKind::FactionMembers, Variable::ofCustom(state)));
    return Variable::ofObject(first);
}

static Variable GetNextFactionMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oMemberOfFaction = getObjectOrNull(args, 0, ctx);
    auto bPCOnly = getIntOrElse(args, 1, 1);

    // Transform
    auto faction = oMemberOfFaction ? getObjectFaction(*oMemberOfFaction) : std::nullopt;
    if (!faction) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    // Execute: continues the latest cycle started for this faction and filter.
    auto &scriptArgs = ctx.execution.args;
    for (auto it = scriptArgs.rbegin(), end = scriptArgs.rend(); it != end; ++it) {
        if (it->kind != ArgKind::FactionMembers) {
            continue;
        }
        auto state = std::static_pointer_cast<FactionMembers>(it->var.engineType);
        if (state->faction != *faction || state->pcOnly != (bPCOnly != 0)) {
            continue;
        }
        if (state->objects.empty()) {
            break;
        }
        uint32_t next = state->objects.back();
        state->objects.pop_back();
        return Variable::ofObject(next);
    }
    return Variable::ofObject(script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetJournalQuestExperience(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto szPlotID = getString(args, 0);

    // Execute
    return Variable::ofInt(ctx.game.getPlotXP(szPlotID));
}

static Variable JumpToObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oToJumpTo = getObject(args, 0, ctx);
    auto nWalkStraightLineToPoint = getIntOrElse(args, 1, 1);

    // Transform
    auto walkStraightLineToPoint = static_cast<bool>(nWalkStraightLineToPoint);

    // Execute: only a creature that can be commanded jumps.
    auto caller = std::dynamic_pointer_cast<Creature>(getCaller(ctx));
    if (!caller || !caller->isCommandable()) {
        return Variable::ofNull();
    }
    auto action = ctx.game.newAction<JumpToObjectAction>(std::move(oToJumpTo), walkStraightLineToPoint);
    caller->addActionOnTop(std::move(action));
    return Variable::ofNull();
}

static Variable SetMapPinEnabled(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oMapPin = getObjectOrNull(args, 0, ctx);
    auto nEnabled = getInt(args, 1);

    // Transform
    auto waypoint = std::dynamic_pointer_cast<Waypoint>(oMapPin);

    // Execute: a map pin is a waypoint's map note.
    if (waypoint) {
        waypoint->setMapNoteEnabled(nEnabled != 0);
    }
    return Variable::ofNull();
}

static Variable PopUpGUIPanel(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oPC = getObject(args, 0, ctx);
    auto nGUIPanel = getInt(args, 1);
    (void)oPC;
    (void)nGUIPanel;

    // Execute
    // intentionally stubbed: the GUI_PANEL_* ids are not documented, so no panel can be chosen
    return Variable::ofNull();
}

static Variable AddMultiClass(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nClassType = getInt(args, 0);
    auto oSource = getObjectOrNull(args, 1, ctx);

    // Transform
<<<<<<< HEAD
    auto *creature = dyn_cast<Creature>(oSource.get());

    // Execute: the creature gains the class at level 0 and the experience it
    // lacks for its next level, which is the new class's first. The party
    // shares that award, except that a TSL companion takes it alone and adds
    // it to its joining experience.
    if (!creature) {
        return Variable::ofNull();
    }
    const int needed = creature->experienceToNextLevel();
    creature->addClass(*ctx.services.game.classes.get(static_cast<ClassType>(nClassType & 0xff)));
    if (!ctx.game.isTSL() || creature->isPlayerCreated()) {
        ctx.game.party().awardXP(needed, XPSource::Script);
    } else {
        creature->giveXP(needed);
        creature->setJoiningXP(creature->joiningXP() + needed);
    }
    return Variable::ofNull();
=======
    auto creature = asCreature(oSource);
    if (!creature || nClassType < 0) {
        return Variable::ofNull();
    }

    // Execute: k_pdan_makejedi (danm13) makes the PC a Jedi this way; the new
    // class arrives at level 0 and the pending level-up goes into it.
    creature->addMultiClass(static_cast<ClassType>(nClassType));
    return Variable::ofNull();
}

// The immunity that stops an effect of this type landing, as the effects'
// own application checks decide it; None for effects no immunity stops.
static ImmunityType immunityAgainst(EffectType type) {
    switch (type) {
    case EffectType::Stunned:
    case EffectType::DroidStun:
        return ImmunityType::Stun;
    case EffectType::Paralyze:
        return ImmunityType::Paralysis;
    case EffectType::Sleep:
        return ImmunityType::Sleep;
    case EffectType::Entangle:
        return ImmunityType::Entangle;
    case EffectType::Knockdown:
    case EffectType::ForcePushed:
        return ImmunityType::Knockdown;
    case EffectType::Frightened:
    case EffectType::Horrified:
        return ImmunityType::Fear;
    case EffectType::Confused:
        return ImmunityType::Confused;
    case EffectType::Poison:
        return ImmunityType::Poison;
    case EffectType::Disease:
        return ImmunityType::Disease;
    case EffectType::Slow:
        return ImmunityType::Slow;
    case EffectType::Charmed:
        return ImmunityType::Charm;
    case EffectType::Dominated:
        return ImmunityType::Dominate;
    case EffectType::Dazed:
        return ImmunityType::Dazed;
    case EffectType::Blindness:
        return ImmunityType::Blindness;
    case EffectType::Deaf:
        return ImmunityType::Deafness;
    case EffectType::Silence:
        return ImmunityType::Silence;
    case EffectType::AbilityDecrease:
        return ImmunityType::AbilityDecrease;
    case EffectType::AttackDecrease:
        return ImmunityType::AttackDecrease;
    case EffectType::DamageDecrease:
        return ImmunityType::DamageDecrease;
    case EffectType::DamageImmunityDecrease:
        return ImmunityType::DamageImmunityDecrease;
    case EffectType::ACDecrease:
        return ImmunityType::AcDecrease;
    case EffectType::MovementSpeedDecrease:
        return ImmunityType::MovementSpeedDecrease;
    case EffectType::SavingThrowDecrease:
        return ImmunityType::SavingThrowDecrease;
    case EffectType::ForceResistanceDecrease:
        return ImmunityType::ForceResistanceDecrease;
    case EffectType::SkillDecrease:
        return ImmunityType::SkillDecrease;
    case EffectType::NegativeLevel:
        return ImmunityType::NegativeLevel;
    default:
        return ImmunityType::None;
    }
}

static bool isLinkImmune(const Creature &target, const Effect &effect, const Creature *versus) {
    if (effect.type() == EffectType::LinkEffects) {
        const auto &link = static_cast<const LinkEffectsEffect &>(effect);
        return (link.childEffect() && isLinkImmune(target, *link.childEffect(), versus)) ||
               (link.parentEffect() && isLinkImmune(target, *link.parentEffect(), versus));
    }
    auto immunity = immunityAgainst(effect.type());
    return immunity != ImmunityType::None && target.hasEffectImmunity(immunity, versus);
>>>>>>> coop/harness
}

static Variable GetIsLinkImmune(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);
    auto eEffect = getEffect(args, 1);

<<<<<<< HEAD
    auto *creature = dyn_cast<Creature>(oTarget.get());
    return Variable::ofInt(creature && creature->isEffectLinkImmune(*eEffect) ? 1 : 0);
=======
    // Transform
    auto target = dyn_cast<Creature>(oTarget);
    std::shared_ptr<Creature> versus;
    if (const Variable *caller = ctx.execution.findArg(script::ArgKind::Caller)) {
        versus = dyn_cast<Creature>(ctx.game.getObjectById(caller->objectId));
    }

    // Execute: TRUE when an immunity of the target stops any effect in the
    // link (grenade scripts test this before applying their stun/entangle).
    bool immune = target && eEffect && isLinkImmune(*target, *eEffect, versus.get());
    return Variable::ofInt(static_cast<int>(immune));
>>>>>>> coop/harness
}

static Variable GiveXPToCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto nXpAmount = getInt(args, 1);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute: the party receives the award whichever creature is named; only
    // a party member's award reaches the status summary.
    if (nXpAmount <= 0) {
        return Variable::ofNull();
    }
    ctx.game.party().awardXP(nXpAmount, ctx.game.party().isMember(*creature) ? XPSource::Plot : XPSource::Script);
    return Variable::ofNull();
}

static Variable SetXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto nXpAmount = getInt(args, 1);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute: only the named creature changes, and a script cannot lower
    // its experience.
    if (nXpAmount >= creature->xp()) {
        creature->setXP(nXpAmount);
    }
    return Variable::ofNull();
}

static Variable GetXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(creature->xp());
}

static Variable IntToHexString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nInteger = getInt(args, 0);

    // Execute: "0x" and eight lower-case digits, e.g. 123 -> "0x0000007b"
    // (negative numbers show their two's complement bits).
    return Variable::ofString(str(boost::format("0x%08x") % static_cast<uint32_t>(nInteger)));
}

static Variable GetBaseItemType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObject(args, 0, ctx);

    // Transform
    auto item = checkItem(oItem);

    // Execute
    return Variable::ofInt(item->baseItemType());
}

static Variable GetItemHasItemProperty(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);
    auto nProperty = getInt(args, 1);

<<<<<<< HEAD
    // Transform
    auto item = oItem ? dyn_cast<Item>(oItem) : nullptr;

    // Execute: only the property type is compared. A use property counts only
    // when its upgrade is installed; any other property counts regardless.
    if (item) {
        for (const auto &property : item->properties()) {
            if (property.propertyName != nProperty) {
                continue;
            }
            if (!Item::isUseProperty(property.propertyName) || item->isPropertyActive(property)) {
=======
    // Execute: whether an active property of that type (ITEM_PROPERTY_*) is on the item.
    auto item = dyn_cast<Item>(oItem);
    if (item) {
        for (const auto &property : item->properties()) {
            if (item->isPropertyActive(property) && property.propertyName == nProperty) {
>>>>>>> coop/harness
                return Variable::ofInt(1);
            }
        }
    }
    return Variable::ofInt(0);
}

static Variable GetItemACValue(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Transform
    auto item = oItem ? dyn_cast<Item>(oItem) : nullptr;

    // Execute: every armour class bonus counts, installed upgrade or not.
    return Variable::ofInt(item ? item->armorValue(false) : 0);
=======
    // Execute: the item's base defense plus its unconditional AC bonus
    // properties (those not tied to an alignment, damage type or race); 0 for
    // anything but an item.
    auto item = dyn_cast<Item>(oItem);
    if (!item) {
        return Variable::ofInt(0);
    }
    int value = item->baseDefense();
    auto costs = ctx.services.resource.twoDas.get("iprp_bonuscost");
    for (const auto &property : item->properties()) {
        if (item->isPropertyActive(property) && property.propertyName == static_cast<int>(ItemProperty::AcBonus) && costs) {
            value += costs->getInt(property.costValue, "value", 0);
        }
    }
    return Variable::ofInt(value);
>>>>>>> coop/harness
}

static Variable ExploreAreaForPlayer(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getObjectOrNull(args, 0, ctx);
    auto oPlayer = getObjectOrNull(args, 1, ctx);
    (void)oPlayer; // one explored map for the party

    // Execute: marks the whole map of that area explored.
    if (auto area = dyn_cast<Area>(oArea)) {
        area->mapExploration().revealAll();
    }
    return Variable::ofNull();
}

static Variable GetIsDay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(currentDayState(ctx).day ? 1 : 0);
}

static Variable GetIsNight(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(currentDayState(ctx).night ? 1 : 0);
}

static Variable GetIsDawn(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(currentDayState(ctx).dawn ? 1 : 0);
}

static Variable GetIsDusk(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(currentDayState(ctx).dusk ? 1 : 0);
}

static Variable GetIsEncounterCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

    // Transform
<<<<<<< HEAD
    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(creature->isEncounterCreature() ? 1 : 0);
=======
    auto creature = dyn_cast<Creature>(oCreature);

    // Execute
    // True for a creature an encounter (UTE) spawned.
    return Variable::ofInt(creature && creature->encounterId() != kObjectInvalid ? 1 : 0);
>>>>>>> coop/harness
}

// Nothing in either game ever notes a dying player.
static Variable GetLastPlayerDying(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(kObjectInvalid);
=======
    // The party member of the module's last player-dying event.
    return moduleEventObject(ctx, &ModuleEventRecord::lastPlayerDying);
>>>>>>> coop/harness
}

static Variable GetStartingLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the module's entry position and facing (Mod_Entry_X/Y/Z and direction).
    auto module = ctx.game.module();
    if (!module) {
        return Variable::ofLocation(std::make_shared<Location>(glm::vec3(0.0f), 0.0f));
    }
    const auto &info = module->info();
    return Variable::ofLocation(std::make_shared<Location>(info.entryPosition, info.entryFacing));
}

static Variable ChangeToStandardFaction(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreatureToChange = getObjectOrNull(args, 0, ctx);
    auto nStandardFaction = getInt(args, 1);

<<<<<<< HEAD
    // Execute: only an NPC faction is taken, and a player character keeps
    // its own. A placeable, and in TSL a trigger, takes the faction directly.
    const size_t factionCount = ctx.game.services().game.reputes.state().factions.size();
    if (!oCreatureToChange || nStandardFaction < 1 || static_cast<size_t>(nStandardFaction) >= factionCount) {
        return Variable::ofNull();
    }
    const auto faction = static_cast<Faction>(nStandardFaction);
    if (auto creature = dyn_cast<Creature>(oCreatureToChange)) {
        if (!creature->isPC()) {
            creature->setFaction(faction);
        }
    } else if (auto placeable = dyn_cast<Placeable>(oCreatureToChange)) {
        placeable->setFaction(faction);
    } else if (auto trigger = dyn_cast<Trigger>(oCreatureToChange); trigger && ctx.game.isTSL()) {
        trigger->setFaction(faction);
    }
=======
    // Execute: only a standard (NPC) faction is taken, and a player character keeps its own;
    // anything else is ignored rather than stopping the script.
    auto creature = dyn_cast<Creature>(oCreatureToChange);
    if (!creature || nStandardFaction <= (int)Faction::Invalid || nStandardFaction >= (int)Faction::Last ||
        creature->isPC()) {
        return Variable::ofNull();
    }
    creature->setFaction((Faction)nStandardFaction);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SoundObjectPlay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);

    // Transform
    auto sound = checkSound(oSound);

    // Execute
    sound->setActive(true);
    return Variable::ofNull();
}

static Variable SoundObjectStop(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);

    // Transform
    auto sound = checkSound(oSound);

    // Execute
    sound->setActive(false);
    return Variable::ofNull();
}

static Variable SoundObjectSetVolume(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);
    auto nVolume = getInt(args, 1);

    // Transform
    auto sound = dyn_cast<Sound>(oSound);

    // Execute
    if (sound) {
        sound->setVolume(nVolume);
    }
    return Variable::ofNull();
}

static Variable SoundObjectSetPosition(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObjectOrNull(args, 0, ctx);
    auto vPosition = getVector(args, 1);

    // Execute
    if (auto sound = dyn_cast<Sound>(oSound)) {
        sound->setPosition(vPosition);
    }
    return Variable::ofNull();
}

static Variable SpeakOneLinerConversation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sDialogResRef = getStringOrElse(args, 0, "");
    auto oTokenTarget = getObjectOrNull(args, 1, ctx);
    (void)oTokenTarget;

    // Execute: the first line of the dialog as a bark; nothing for a missing dialog or an empty line.
    if (sDialogResRef.empty()) {
        return Variable::ofNull();
    }
    std::shared_ptr<resource::Dialog> dialog;
    try {
        dialog = ctx.services.resource.dialogs.get(sDialogResRef);
    } catch (const std::exception &) {
        dialog.reset();
    }
    if (!dialog || dialog->startEntries.empty()) {
        return Variable::ofNull();
    }
    int index = dialog->startEntries.front().index;
    if (index < 0 || index >= static_cast<int>(dialog->entries.size())) {
        return Variable::ofNull();
    }
    const std::string &text = dialog->entries[index].text;
    if (!text.empty()) {
        ctx.game.setBarkBubbleText(text, barkDuration(text));
    }
    return Variable::ofNull();
}

static Variable GetGold(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrCaller(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oTarget);

    // Execute
    // Credits are a single party-shared pool in KOTOR; party members (incl. the
    // PC speaker / leader) report the party total.
    if (creature && ctx.game.party().isMember(*creature)) {
        return Variable::ofInt(ctx.game.party().gold());
    }
    return Variable::ofInt(creature->gold());
}

static Variable GetLastRespawnButtonPresser(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // The player of the module's last respawn-button event.
    return moduleEventObject(ctx, &ModuleEventRecord::lastRespawnButtonPresser);
}

static Variable SetLightsaberPowered(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto creature = getCreatureOrNull(args, 0, ctx);
    auto bOverride = getInt(args, 1);
    auto bPowered = getIntOrElse(args, 2, 1);
    auto bShowTransition = getIntOrElse(args, 3, 0);

    // Execute
<<<<<<< HEAD
    // Anything but a creature is ignored. Both hand items are powered on or
    // off, with the power-up or power-down clip and sound only when the
    // transition is shown.
    if (creature) {
        creature->overrideLightsabers(bOverride, bPowered != 0, bShowTransition != 0);
=======
    if (auto creature = asCreature(oCreature)) {
        creature->setLightsaberPowerOverride(bOverride != 0, bPowered != 0, bShowTransition != 0);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetIsWeaponEffective(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oVersus = getObjectOrNull(args, 0, ctx);
    auto bOffHand = getIntOrElse(args, 1, 0);
    (void)bOffHand;

<<<<<<< HEAD
    // A caller other than a creature has no weapon to test.
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto caller = ctx.game.getObjectById<Creature>(callerArg ? callerArg->objectId : kObjectInvalid);
    if (!caller) {
        return Variable::ofInt(0);
    }
    std::optional<std::reference_wrapper<Object>> versus;
    if (oVersus) {
        versus = std::ref(*oVersus);
    }
    return Variable::ofInt(caller->isWeaponEffective(versus, bOffHand != 0) ? 1 : 0);
}

static Variable GetLastSpellHarmful(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    return Variable::ofInt(caller ? caller->getLastSpellHarmful() : 0);
=======
    // Execute: no KotOR weapon is ever barred from hurting a target (there is no
    // damage-immune-to-nonmagic rule), so a weapon is effective against any live target.
    return Variable::ofInt(oVersus && !oVersus->isDead() ? 1 : 0);
}

static Variable GetLastSpellHarmful(const std::vector<Variable> &args, const RoutineContext &ctx) {
    if (const Variable *harmful = ctx.execution.findArg(ArgKind::LastSpellHarmful)) {
        return *harmful;
    }
    return Variable::ofInt(0);
>>>>>>> coop/harness
}

static Variable EventActivateItem(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);
    auto lTarget = getLocationArgument(args, 1);
    auto oTarget = getObjectOrNull(args, 2, ctx);

<<<<<<< HEAD
    // Transform: the script caller activates; the location keeps only its
    // position. An item or caller that doesn't exist is carried as none.
    auto caller = getCallerOrNull(ctx);
    const glm::vec3 &position = lTarget->position();

    // Execute
    return Variable::ofEvent(ctx.game.newEvent(static_cast<int>(SavedSignalEventType::ItemActivated),
                                               std::vector<int32_t> {}, std::vector<float> {position.x, position.y, position.z},
                                               std::vector<std::string> {},
                                               std::vector<std::shared_ptr<Object>> {oItem, caller, nullptr, oTarget}));
=======
    // Execute: signalled to a creature, it runs the module's OnActivateItem script
    // with that creature as the activator (the target location is not carried).
    (void)lTarget;
    std::vector<std::shared_ptr<Object>> objects {oItem, oTarget};
    auto event = ctx.game.newEvent(0, std::vector<int32_t> {}, std::vector<float> {}, std::vector<std::string> {}, std::move(objects));
    event->setKind(EventKind::ActivateItem);
    return Variable::ofEvent(std::move(event));
>>>>>>> coop/harness
}

static Variable MusicBackgroundPlay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    if (oArea) {
        oArea->playMusic(true);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setBackgroundPlaying(true);
        if (auto module = ctx.game.module(); module && module->area() == area) {
            ctx.game.refreshAreaMusic();
        }
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBackgroundStop(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    if (oArea) {
        oArea->playMusic(false);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setBackgroundPlaying(false);
        if (auto module = ctx.game.module(); module && module->area() == area) {
            ctx.game.refreshAreaMusic();
        }
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBackgroundSetDelay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nDelay = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setMusicDelay(nDelay);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setDelay(nDelay);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBackgroundChangeDay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nTrack = getInt(args, 1);
    // TSL also says whether the music plays on through a movie.
    auto nStreamingMusic = getIntOrElse(args, 2, 0);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setMusicDayTrack(nTrack, nStreamingMusic != 0);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    // The third argument selects streamed music in K2; K1 music always
    // streams, so it changes nothing.
    static_cast<void>(nStreamingMusic);
    if (area) {
        area->changeMusic(Area::MusicSlot::Day, nTrack);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBackgroundChangeNight(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nTrack = getInt(args, 1);
    // TSL also says whether the music plays on through a movie.
    auto nStreamingMusic = getIntOrElse(args, 2, 0);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setMusicNightTrack(nTrack, nStreamingMusic != 0);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    // Heard in night areas only (K1 has none). The third argument selects
    // streamed music in K2; K1 music always streams.
    static_cast<void>(nStreamingMusic);
    if (area) {
        area->changeMusic(Area::MusicSlot::Night, nTrack);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBattlePlay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    if (oArea) {
        oArea->playBattleMusic(true);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setBattlePlaying(true);
        if (auto module = ctx.game.module(); module && module->area() == area) {
            ctx.game.refreshAreaMusic();
        }
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBattleStop(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    if (oArea) {
        oArea->playBattleMusic(false);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setBattlePlaying(false);
        if (auto module = ctx.game.module(); module && module->area() == area) {
            ctx.game.refreshAreaMusic();
        }
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBattleChange(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nTrack = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setBattleMusicTrack(nTrack);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->changeMusic(Area::MusicSlot::Battle, nTrack);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable AmbientSoundPlay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    if (oArea) {
        oArea->playAmbientSound(true);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setAmbientPlaying(true);
        area->refreshMusic();
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable AmbientSoundStop(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    if (oArea) {
        oArea->playAmbientSound(false);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setAmbientPlaying(false);
        area->refreshMusic();
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable AmbientSoundChangeDay(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nTrack = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setAmbientSoundDayTrack(nTrack);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->changeAmbient(true, nTrack);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable AmbientSoundChangeNight(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nTrack = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setAmbientSoundNightTrack(nTrack);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->changeAmbient(false, nTrack);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

<<<<<<< HEAD
static Variable GetLastKiller(const std::vector<Variable> &, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    return Variable::ofObject(caller ? caller->getLastKiller() : script::kObjectInvalid);
}

static Variable GetSpellCastItem(const std::vector<Variable> &, const RoutineContext &ctx) {
    const auto caller = getCallerOrNull(ctx);
    const auto item = caller && isa<Creature>(caller) ? caller->spellScriptContext().item() : nullptr;
    return Variable::ofObject(item ? item->id() : script::kObjectInvalid);
=======
static Variable GetLastKiller(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto caller = asCreature(getCaller(ctx));
    return Variable::ofObject(caller ? caller->lastKiller() : kObjectInvalid);
}

static Variable GetSpellCastItem(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // Set by CastSpellAtObjectAction for the impact script of a spell cast from an item.
    if (const Variable *item = ctx.execution.findArg(ArgKind::SpellCastItem)) {
        return *item;
    }
    return Variable::ofObject(script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetItemActivated(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().activated);
=======
    // Event data of the module's OnActivateItem script.
    if (const Variable *item = ctx.execution.findArg(ArgKind::ItemActivated)) {
        return *item;
    }
    return Variable::ofObject(script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetItemActivator(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().activator);
}

static Variable GetItemActivatedTargetLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the facing points from the activator to the stored position.
    const auto &events = ctx.game.module()->itemEvents();
    glm::vec3 orientation {0.0f};
    auto activator = ctx.game.getObjectById<Creature>(events.activator);
    if (activator && activator->position() != events.activatedPosition) {
        orientation = glm::normalize(events.activatedPosition - activator->position());
    }
    return Variable::ofLocation(ctx.game.newLocation(events.activatedPosition, orientation));
=======
    if (const Variable *activator = ctx.execution.findArg(ArgKind::ItemActivator)) {
        return *activator;
    }
    return Variable::ofObject(script::kObjectInvalid);
}

static Variable GetItemActivatedTargetLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // The module keeps the last activation; before any, the origin.
    auto module = ctx.game.module();
    if (!module) {
        return Variable::ofLocation(ctx.game.newLocation(glm::vec3(0.0f), 0.0f));
    }
    const ItemActivation &activation = module->itemActivation();
    return Variable::ofLocation(ctx.game.newLocation(activation.targetPosition, activation.targetFacing));
>>>>>>> coop/harness
}

static Variable GetItemActivatedTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofObject(ctx.game.module()->itemEvents().activatedTarget);
=======
    auto module = ctx.game.module();
    return Variable::ofObject(module ? module->itemActivation().target : script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetIsOpen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(oObject->isOpen()));
}

// The caller takes up to the creature's credits: a creature caller keeps them,
// a placeable caller with an inventory holds them as a stack of credits, unless
// they are destroyed. A party member's loss is reported in the status summary.
static Variable TakeGoldFromCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto nAmount = getInt(args, 0);
    auto creatureToTakeFrom = getCreatureOrNull(args, 1, ctx);
    auto bDestroy = getIntOrElse(args, 2, 0);
    if (nAmount <= 0 || !creatureToTakeFrom) {
        return Variable::ofNull();
    }

    auto &party = ctx.game.party();
    const int amount = std::min(nAmount, party.creatureGold(*creatureToTakeFrom));
    auto caller = getCaller(ctx);
    // Neither an area nor the module takes gold.
    if (amount <= 0 || caller->type() == ObjectType::Area || caller->type() == ObjectType::Module) {
        return Variable::ofNull();
    }

    party.removeCreatureGold(*creatureToTakeFrom, amount);
    if (!bDestroy) {
        if (auto *creature = dyn_cast<Creature>(caller.get())) {
            party.addCreatureGold(*creature, amount);
        } else if (auto *placeable = dyn_cast<Placeable>(caller.get()); placeable && placeable->hasInventory()) {
            placeable->addItem(Item::kCreditsResRef, amount);
        } else if (auto *item = dyn_cast<Item>(caller.get()); item && item->isContainer()) {
            item->addItem(Item::kCreditsResRef, amount);
        }
    }
    if (party.isMember(*creatureToTakeFrom)) {
        ctx.game.submitStatusSummary(StatusSummaryCategory::Credits, -amount);
    }
    return Variable::ofNull();
}

static Variable GetIsInConversation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    // Execute
    return Variable::ofInt(oObject->isInConversation());
}

static Variable GetPlotFlag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrCaller(args, 0, ctx);

    // Transform

    // Execute
    bool plotFlag = oTarget->plotFlag();
    return Variable::ofInt(static_cast<int>(plotFlag));
}

static Variable SetPlotFlag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);
    auto nPlotFlag = getInt(args, 1);

    // Transform
    bool plotFlag = static_cast<bool>(nPlotFlag);

    // Execute
    oTarget->setPlotFlag(plotFlag);
    return Variable::ofNull();
}

static Variable SetDialogPlaceableCamera(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nCameraId = getInt(args, 0);

    // Transform

    // Execute
    ctx.game.setDialogPlaceableCamera(nCameraId);
    return Variable::ofNull();
}

static Variable GetSoloMode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    bool solo = ctx.game.party().isSoloMode();
    return Variable::ofInt(static_cast<int>(solo));
}

static Variable GetMaxStealthXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofInt(ctx.game.module()->area()->maxStealthXP());
=======
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    return Variable::ofInt(area ? area->maxStealthXP() : 0);
>>>>>>> coop/harness
}

static Variable SetMaxStealthXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nMax = getInt(args, 0);

    // Transform

    // Execute
    ctx.game.module()->area()->setMaxStealthXP(nMax);
    return Variable::ofNull();
}

static Variable GetCurrentStealthXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    int xp = ctx.game.module()->area()->currentStealthXP();
    return Variable::ofInt(xp);
}

static Variable GetNumStackedItems(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    if (args.empty() || args[0].type != VariableType::Object) {
        return Variable::ofInt(-1);
    }

    // Transform
    uint32_t objectId = args[0].objectId;
    if (objectId == kObjectSelf) {
        if (const Variable *caller = ctx.execution.findArg(ArgKind::Caller)) {
            objectId = caller->objectId;
        } else {
            objectId = kObjectInvalid;
        }
    }
    auto object = ctx.game.getObjectById(objectId);
    if (!object || object->type() != ObjectType::Item) {
        return Variable::ofInt(-1);
    }
    auto item = std::static_pointer_cast<Item>(object);

    // Execute
    return Variable::ofInt(item->stackSize());
}

<<<<<<< HEAD
// Only a creature other than a player character can surrender.
static void surrenderCaller(const RoutineContext &ctx, bool retainOwnEffects) {
    auto caller = dyn_cast<Creature>(getCaller(ctx));
    if (caller && !caller->isPC()) {
        caller->surrenderToEnemies(retainOwnEffects);
=======
static Variable SurrenderToEnemies(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute

    // K2 behaviour: the caller and every creature it is hostile to within
    // 250 m stop fighting (eval/spec/c08_effects.md).
    if (auto caller = dyn_cast<Creature>(getCaller(ctx))) {
        caller->surrender(/*retainOwnEffects=*/false);
>>>>>>> coop/harness
    }
}

static Variable SurrenderToEnemies(const std::vector<Variable> &args, const RoutineContext &ctx) {
    surrenderCaller(ctx, false);
    return Variable::ofNull();
}

static Variable SetCurrentStealthXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nCurrent = getInt(args, 0);

    // Transform

    // Execute
    ctx.game.module()->area()->setCurrentStealthXP(nCurrent);
    return Variable::ofNull();
}

static Variable GetCreatureSize(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto object = getObjectOrNull(args, 0, ctx);
    auto creature = object ? dyn_cast<Creature>(object.get()) : nullptr;
    return Variable::ofInt(static_cast<int>(
        creature ? creature->size() : CreatureSize::Invalid));
=======
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Execute: CREATURE_SIZE_* (appearance.2da sizecategory); 0 (invalid)
    // for anything that is not a creature.
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature ? static_cast<int>(creature->size()) : 0);
>>>>>>> coop/harness
}

static Variable AwardStealthXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Execute: a creature's area pays out its stealth experience once, and
    // stealth experience is then off there.
    auto area = ctx.game.module()->area();
    if (!oTarget || !isa<Creature>(oTarget)) {
        return Variable::ofNull();
    }
    if (!area->isStealthXPEnabled() || area->currentStealthXP() == 0) {
        return Variable::ofNull();
    }
    ctx.game.party().awardXP(area->currentStealthXP(), XPSource::Stealth);
    area->setCurrentStealthXP(0);
    area->setStealthXPEnabled(false);
=======
    // Transform

    // Execute
    // Only a creature target counts. The area's pool goes to the party once.
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (asCreature(oTarget) && area) {
        int amount = area->awardStealthXP();
        if (amount > 0) {
            ctx.game.party().awardXP(amount, XPSource::Stealth);
        }
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetStealthXPEnabled(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofInt(ctx.game.module()->area()->isStealthXPEnabled() ? 1 : 0);
=======
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    return Variable::ofInt(area && area->isStealthXPEnabled() ? 1 : 0);
>>>>>>> coop/harness
}

static Variable SetStealthXPEnabled(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bEnabled = getInt(args, 0);

    // Transform
    bool enabled = static_cast<bool>(bEnabled);

    // Execute
    ctx.game.module()->area()->setStealthXPEnabled(enabled);
    return Variable::ofNull();
}

// Trap routines answer for triggers, doors and placeables; any other object
// or an invalid one gets the routine's default.
template <class Visit>
static Variable visitTrap(const std::shared_ptr<Object> &object, Variable fallback, Visit visit) {
    if (!object) {
        return fallback;
    }
    if (auto *trigger = dyn_cast<Trigger>(object.get())) {
        return visit(*trigger);
    }
    if (auto *door = dyn_cast<Door>(object.get())) {
        return visit(*door);
    }
    if (auto *placeable = dyn_cast<Placeable>(object.get())) {
        return visit(*placeable);
    }
    return fallback;
}

// The object id an argument names, unresolved: OBJECT_SELF names the caller,
// and a missing argument names no object.
static uint32_t getObjectIdArgument(const std::vector<Variable> &args, int index, const RoutineContext &ctx) {
    if (index >= static_cast<int>(args.size()) || args[index].type != VariableType::Object) {
        return kObjectInvalid;
    }
    uint32_t id = args[index].objectId;
    if (id == kObjectSelf) {
        const Variable *caller = ctx.execution.findArg(ArgKind::Caller);
        id = caller ? caller->objectId : kObjectInvalid;
    }
    return id;
}

static Variable GetLastTrapDetected(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Nothing records the last detected trap.
    return Variable::ofObject(kObjectInvalid);
=======
    // Load
    auto oTarget = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto area = ctx.game.module() ? ctx.game.module()->area() : nullptr;
    if (!area || !oTarget) {
        return Variable::ofObject(kObjectInvalid);
    }
    uint32_t trapId = area->lastTrapDetected(oTarget->id());
    return Variable::ofObject(getObjectIdOrInvalid(ctx.game.getObjectById(trapId)));
>>>>>>> coop/harness
}

static Variable GetNearestTrapToObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);
    auto nTrapDetected = getIntOrElse(args, 1, 1);

    // Execute
<<<<<<< HEAD
    if (!oTarget) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto area = ctx.game.module()->area();
    std::shared_ptr<Object> nearest;
    float nearestDistance2 = 1e8f;
    for (const auto &object : area->objects()) {
        // A request for detected traps takes any trigger, door or placeable
        // the target has found. Any other request takes every object, so the
        // target itself, standing where it stands, is the nearest.
        if (nTrapDetected == 1) {
            const auto candidate = visitTrap(object, Variable::ofInt(0), [&oTarget](auto &trap) {
                return Variable::ofInt(trap.trapDetection().isDetectedBy(oTarget->id()) ? 1 : 0);
            });
            if (candidate.intValue == 0) {
                continue;
            }
        }
        const float distance2 = oTarget->getSquareDistanceTo(*object);
        if (distance2 < nearestDistance2) {
            nearestDistance2 = distance2;
            nearest = object;
        }
    }
    return Variable::ofObject(nearest ? nearest->id() : kObjectInvalid);
}

static Variable GetAttemptedMovementTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto caller = dyn_cast<Creature>(getCaller(ctx).get());
    return Variable::ofObject(caller ? caller->attemptedMovementTarget() : kObjectInvalid);
=======
    auto area = ctx.game.module() ? ctx.game.module()->area() : nullptr;
    if (!area || !oTarget) {
        return Variable::ofObject(kObjectInvalid);
    }
    std::shared_ptr<Trigger> nearest;
    float nearestDistance2 = std::numeric_limits<float>::max();
    for (const auto &object : area->getObjectsByType(ObjectType::Trigger)) {
        auto trap = std::static_pointer_cast<Trigger>(object);
        if (!trap->isTrap() || (nTrapDetected && !trap->isTrapDetectedBy(*oTarget))) {
            continue;
        }
        float distance2 = oTarget->getSquareDistanceTo(trap->trapCenter());
        if (distance2 < nearestDistance2) {
            nearestDistance2 = distance2;
            nearest = trap;
        }
    }
    return Variable::ofObject(getObjectIdOrInvalid(nearest));
}

static Variable GetAttemptedMovementTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // The object the caller is currently walking to, if any.
    auto caller = getCaller(ctx);
    if (!caller->actions().empty()) {
        if (auto move = dyn_cast<MoveToObjectAction>(caller->actions().front().get())) {
            if (move->target() && ctx.game.isRuntimeObjectLive(*move->target())) {
                return Variable::ofObject(move->target()->id());
            }
        }
    }
    return Variable::ofObject(kObjectInvalid);
>>>>>>> coop/harness
}

// The creature a walking creature last walked into and planned a way round.
// Any other object answers OBJECT_INVALID.
static Variable GetBlockingCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Transform
    auto creature = dyn_cast<Creature>(oTarget.get());

    // Execute
    return Variable::ofObject(creature ? creature->blockingCreature() : kObjectInvalid);
}

// Creatures answer with their current save; doors and placeables with the
// fixed save from their template. Any other object answers 0.
static Variable getScriptSavingThrow(
    SavingThrow save, const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto object = getObjectOrNull(args, 0, ctx);
    if (!object) {
        return Variable::ofInt(0);
    }
    if (const auto creature = dyn_cast<Creature>(object)) {
        return Variable::ofInt(creature->getSavingThrow(save));
    }
    if (const auto door = dyn_cast<Door>(object)) {
        return Variable::ofInt(door->savingThrow(save));
    }
    if (const auto placeable = dyn_cast<Placeable>(object)) {
        return Variable::ofInt(placeable->savingThrow(save));
    }
    return Variable::ofInt(0);
}

static Variable GetFortitudeSavingThrow(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return getScriptSavingThrow(SavingThrow::Fortitude, args, ctx);
=======
    // Execute
    auto creature = asCreature(oTarget);
    return Variable::ofObject(creature ? creature->blockingCreature() : kObjectInvalid);
}

static Variable GetFortitudeSavingThrow(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

    // Execute: the creature's base saving throw bonus, 0 for anything else.
    auto creature = asCreature(oTarget);
    return Variable::ofInt(creature ? creature->getSavingThrow(1) : 0);
>>>>>>> coop/harness
}
static Variable GetWillSavingThrow(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return getScriptSavingThrow(SavingThrow::Will, args, ctx);
=======
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

    // Execute: the creature's base saving throw bonus, 0 for anything else.
    auto creature = asCreature(oTarget);
    return Variable::ofInt(creature ? creature->getSavingThrow(3) : 0);
>>>>>>> coop/harness
}
static Variable GetReflexSavingThrow(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    return getScriptSavingThrow(SavingThrow::Reflex, args, ctx);
=======
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

    // Execute: the creature's base saving throw bonus, 0 for anything else.
    auto creature = asCreature(oTarget);
    return Variable::ofInt(creature ? creature->getSavingThrow(2) : 0);
>>>>>>> coop/harness
}

static Variable GetChallengeRating(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);
<<<<<<< HEAD

    // Transform
    auto creature = oCreature ? dyn_cast<Creature>(oCreature) : nullptr;

    // Execute
=======

    // Execute
    auto creature = asCreature(oCreature);
>>>>>>> coop/harness
    return Variable::ofFloat(creature ? creature->challengeRating() : 0.0f);
}

// The last hostile creature a walking creature found blocking it or standing
// on its way round. Any other object answers OBJECT_INVALID.
static Variable GetFoundEnemyCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Transform
    auto creature = dyn_cast<Creature>(oTarget.get());

    // Execute
=======
    // Execute
    auto creature = asCreature(oTarget);
>>>>>>> coop/harness
    return Variable::ofObject(creature ? creature->foundEnemyCreature() : kObjectInvalid);
}

static Variable GetMovementRate(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Execute
    auto creature = dyn_cast<Creature>(oCreature.get());
    return Variable::ofInt(creature ? creature->movementRateRow() : 0);
=======
    // Execute: MOVEMENT_SPEED_* (immobile 1, very slow 2, slow 3, normal 4, fast 5,
    // very fast 6) from the creature's speed factor; 4 for anything but a creature.
    auto creature = asCreature(oCreature);
    if (!creature) {
        return Variable::ofInt(4);
    }
    float factor = creature->getMovementSpeedFactor();
    int rate = factor <= 0.0f ? 1 : factor < 0.5f ? 2 : factor < 1.0f ? 3 : factor <= 1.0f ? 4 : factor <= 1.5f ? 5 : 6;
    return Variable::ofInt(rate);
>>>>>>> coop/harness
}

static Variable GetSubRace(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(static_cast<int>(creature->subrace()));
}

static Variable GetStealthXPDecrement(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    return Variable::ofInt(area ? area->stealthXPDecrement() : 0);
}

static Variable SetStealthXPDecrement(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nDecrement = getInt(args, 0);

    // Execute
    ctx.game.module()->area()->setStealthXPDecrement(nDecrement);
    return Variable::ofNull();
}

static Variable DuplicateHeadAppearance(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oidCreatureToChange = getObject(args, 0, ctx);
    auto oidCreatureToMatch = getObject(args, 1, ctx);

    // Transform
    auto target = dyn_cast<Creature>(oidCreatureToChange);
    auto source = dyn_cast<Creature>(oidCreatureToMatch);

    // Execute
    // The first creature shows the second creature's head (heads.2da row).
    if (target && source) {
        int head = source->headRow();
        if (head >= 0) {
            target->setHeadOverride(head);
        }
    }
    return Variable::ofNull();
}

static Variable CutsceneAttack(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);
    auto nAnimation = getInt(args, 1);
    auto nAttackResult = getInt(args, 2);
    auto nDamage = getInt(args, 3);

    // Transform
    const struct CutsceneAttack cutscene {
        nAnimation, nAttackResult, nDamage
    };

    // Execute
    // An ordinary attack on the caller's round, with its swing, result and
    // damage forced. A caller that is not a creature does nothing.
    auto caller = std::dynamic_pointer_cast<Creature>(getCaller(ctx));
    if (caller) {
        ctx.game.combat().scheduleAttack(*caller, oTarget, FeatType::Invalid, cutscene);
    }
    return Variable::ofNull();
}

static Variable SetCameraMode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oPlayer = getObject(args, 0, ctx);
    auto nCameraMode = getInt(args, 1);
    (void)oPlayer;
    (void)nCameraMode;

    // Execute
    // intentionally stubbed: camera modes are chosen by the engine's own camera logic; a script cannot force one
    return Variable::ofNull();
}

static Variable SetLockOrientationInDialog(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nValue = getInt(args, 1);

<<<<<<< HEAD
    // Execute: 1 locks, anything else unlocks.
    if (oObject) {
        ctx.game.setDialogOrientationLocked(oObject->id(), nValue == 1);
=======
    // Transform

    // Execute
    if (oObject && oObject->type() == ObjectType::Creature) {
        DialogLocks::set(ctx.game.dialogLocks().orientation, oObject->id(), nValue != 0);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable SetLockHeadFollowInDialog(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nValue = getInt(args, 1);

<<<<<<< HEAD
    // Execute: 1 locks and ends any head look, anything else unlocks.
    if (!oObject) {
        return Variable::ofNull();
    }
    ctx.game.setDialogHeadFollowLocked(oObject->id(), nValue == 1);
    if (nValue == 1) {
        if (auto *creature = dyn_cast<Creature>(oObject.get())) {
            creature->lookAt(nullptr, 0.0f);
        }
=======
    // Transform

    // Execute
    if (oObject && oObject->type() == ObjectType::Creature) {
        DialogLocks::set(ctx.game.dialogLocks().headFollow, oObject->id(), nValue != 0);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

// The caller moves, to the object if it is still there when the move is
// taken, else to the point.
static Variable CutsceneMove(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto vPosition = getVector(args, 1);
    auto nRun = getInt(args, 2);

<<<<<<< HEAD
    // Execute
    // Only a creature moves.
    auto caller = std::dynamic_pointer_cast<Creature>(getCaller(ctx));
    if (!caller) {
        return Variable::ofNull();
    }
    ctx.game.combat().scheduleCutsceneMove(*caller, oObject, vPosition, nRun != 0);
=======
    // Execute: the creature walks or runs to the point, as ActionMoveToLocation does.
    if (auto creature = asCreature(oObject)) {
        auto action = ctx.game.newAction<MoveToLocationAction>(std::make_shared<Location>(vPosition, 0.0f), nRun != 0);
        creature->addAction(std::move(action));
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable EnableVideoEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nEffectType = getInt(args, 0);

<<<<<<< HEAD
    // Execute
    ctx.game.enableScriptVideoEffect(nEffectType);
=======
    // Execute: presentation only (videoeffects.2da row), sticky until disabled.
    ctx.game.enableVideoEffect(nEffectType);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable StartNewModule(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sModuleName = getString(args, 0);
    auto sWayPoint = getStringOrElse(args, 1, "");
    auto sMovie1 = getStringOrElse(args, 2, "");
    auto sMovie2 = getStringOrElse(args, 3, "");
    auto sMovie3 = getStringOrElse(args, 4, "");
    auto sMovie4 = getStringOrElse(args, 5, "");
    auto sMovie5 = getStringOrElse(args, 6, "");
    auto sMovie6 = getStringOrElse(args, 7, "");

    // Transform
    auto moduleName = boost::to_lower_copy(sModuleName);
    auto waypoint = boost::to_lower_copy(sWayPoint);
    std::vector<std::string> movies;
    auto addMovie = [&movies](const std::string &movie) {
        if (!movie.empty()) {
            movies.push_back(boost::to_lower_copy(movie));
        }
    };
    addMovie(sMovie1);
    addMovie(sMovie2);
    addMovie(sMovie3);
    addMovie(sMovie4);
    addMovie(sMovie5);
    addMovie(sMovie6);

    // Execute
    if (movies.empty()) {
        ctx.game.scheduleModuleTransition(moduleName, waypoint);
    } else {
        ctx.game.scheduleModuleTransitionWithMovies(moduleName, waypoint, std::move(movies));
    }
    return Variable::ofNull();
}

static Variable DisableVideoEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    ctx.game.disableScriptVideoEffect();
=======
    ctx.game.disableVideoEffect();
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetWeaponRanged(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oItem = getObjectOrNull(args, 0, ctx);

    // Execute
<<<<<<< HEAD
    // Anything but an item is not a ranged weapon.
=======
>>>>>>> coop/harness
    auto item = oItem ? dyn_cast<Item>(oItem) : nullptr;
    return Variable::ofInt(item && item->isRanged() ? 1 : 0);
}

static Variable DoSinglePlayerAutoSave(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    ctx.game.requestAutoSave();
    return Variable::ofNull();
}

static Variable GetGameDifficulty(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    // TSL scripts read the difficulty chosen in the gameplay options; KotOR
    // scripts always read the normal difficulty.
    return Variable::ofInt(ctx.game.isTSL()
                               ? ctx.game.options().game.clientDifficulty
                               : static_cast<int>(GameDifficulty::Normal));
=======
    // The player's difficulty option (difficultyopt.2da row: 0 Easy, 1 Normal,
    // 2 Difficult), as the game returns it.
    return Variable::ofInt(static_cast<int>(ctx.game.options().game.clientDifficulty));
>>>>>>> coop/harness
}

static Variable GetUserActionsPending(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto caller = checkCreature(getCaller(ctx));
    return Variable::ofInt(static_cast<int>(caller->hasUserActionsPending()));
}

static Variable RevealMap(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vPoint = getVectorOrElse(args, 0, glm::vec3(0.0f, 0.0f, 0.0f));
    auto nRadius = getIntOrElse(args, 1, -1);

    // Transform

    // Execute
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (area) {
        if (nRadius < 0) {
            area->mapExploration().revealAll();
        } else {
            area->mapExploration().reveal(area->worldToMapPoint(glm::vec2(vPoint)), nRadius);
        }
    }
    return Variable::ofNull();
}

static Variable SetTutorialWindowsEnabled(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bEnabled = getInt(args, 0);

<<<<<<< HEAD
    // Transform

    // Execute: the configuration is not written.
=======
    // Execute
>>>>>>> coop/harness
    ctx.game.setTutorialWindowsEnabled(bEnabled != 0);
    return Variable::ofNull();
}

static Variable ShowTutorialWindow(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nWindow = getInt(args, 0);

    // Transform: KotOR scripts name three windows by their own numbers, 0 to
    // 2; any other number shows nothing.
    static constexpr std::array<int, 3> kKotorScriptTutorialWindows {9, 40, 42};
    int id = nWindow;
    if (!ctx.game.isTSL()) {
        if (nWindow < 0 || nWindow >= static_cast<int>(kKotorScriptTutorialWindows.size())) {
            return Variable::ofNull();
        }
        id = kKotorScriptTutorialWindows[nWindow];
    }

    // Execute
<<<<<<< HEAD
    ctx.game.requestTutorialWindow(id);
=======
    ctx.game.showTutorialWindow(nWindow);
>>>>>>> coop/harness
    return Variable::ofNull();
}

// The optional second argument names the music played with the credits. The
// sequel's routine does nothing.
static Variable StartCreditSequence(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bTransparentBackground = getInt(args, 0);
<<<<<<< HEAD
    auto sMusic = getStringOrElse(args, 1, "");

    // Execute
    if (!ctx.game.isTSL()) {
        ctx.game.startCreditSequence(bTransparentBackground != 0, sMusic);
    }
=======

    // Execute
    ctx.game.startCreditSequence(bTransparentBackground != 0);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable IsCreditSequenceInProgress(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(ctx.game.isCreditSequenceInProgress() ? 1 : 0);
<<<<<<< HEAD
=======
}

// Actions that first walk the actor up to a target, then act on it.
static bool isApproachAction(ActionType type) {
    switch (type) {
    case ActionType::OpenDoor:
    case ActionType::CloseDoor:
    case ActionType::OpenLock:
    case ActionType::UseObject:
    case ActionType::PickUpItem:
    case ActionType::DisableTrap:
    case ActionType::RecoverTrap:
    case ActionType::FlagTrap:
    case ActionType::ExamineTrap:
    case ActionType::OpenContainer:
    case ActionType::UseSkill:
    case ActionType::InteractObject:
    case ActionType::StartConversation:
        return true;
    default:
        return false;
    }
>>>>>>> coop/harness
}

static Variable GetCurrentAction(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = args.empty() ? getCaller(ctx) : getObjectOrNull(args, 0, ctx);

    // Execute
<<<<<<< HEAD
    // An object that does not exist, or has no action queue, reports
    // ACTION_INVALID.
    if (!oObject || oObject->type() == ObjectType::Area || oObject->type() == ObjectType::Module) {
        return Variable::ofInt(static_cast<int>(ActionType::Invalid));
    }
    return Variable::ofInt(oObject->currentScriptAction());
=======
    auto action = oObject->getCurrentAction();
    if (!action) {
        return Variable::ofInt(static_cast<int>(ActionType::QueueEmpty));
    }
    // Retail walks a creature to its target as a move-to-point step at the
    // front of its queue, so while it is still on the way the current action
    // reads ACTION_MOVETOPOINT. The party heartbeat relies on this: it leaves a
    // companion that is walking somewhere alone and resets anyone else to
    // follow the leader, which otherwise drops an order the player gave (a
    // companion sent to pick a lock).
    if (isApproachAction(action->type())) {
        if (auto creature = dyn_cast<Creature>(oObject.get());
            creature && creature->movementType() != Creature::MovementType::None) {
            return Variable::ofInt(static_cast<int>(ActionType::MoveToPoint));
        }
    }
    return Variable::ofInt(static_cast<int>(action->type()));
>>>>>>> coop/harness
}

// The multiplier of the chosen difficulty (difficultyopt.2da MULTIPLIER).
static Variable GetDifficultyModifier(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    const int difficulty = ctx.game.options().game.clientDifficulty;
    return Variable::ofFloat(ctx.services.game.difficultyOptions.get(difficulty).damageMultiplier);
=======
    // The difficultyopt.2da multiplier of the player's difficulty option.
    return Variable::ofFloat(ctx.services.game.difficultyOptions
                                 .get(static_cast<int>(ctx.game.options().game.clientDifficulty))
                                 .damageMultiplier);
>>>>>>> coop/harness
}

static Variable GetAppearanceType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, 0, ctx);
    auto creature = object ? dyn_cast<Creature>(object.get()) : nullptr;
    return Variable::ofInt(creature ? creature->appearance() : 0);
}

<<<<<<< HEAD
// Script floating text is shown as a feedback line, and only when it is not
// broadcast and floats above the controlled creature.
static bool isScriptFloatingTextShown(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto object = getObjectOrNull(args, 1, ctx);
    auto creature = object ? dyn_cast<Creature>(object.get()) : nullptr;
    if (!creature || getIntOrElse(args, 2, 1) != 0) {
        return false;
    }
    auto leader = ctx.game.party().getLeader();
    return leader && leader->id() == creature->id();
}

static Variable FloatingTextStrRefOnCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    if (isScriptFloatingTextShown(args, ctx)) {
        addScriptFloatingText(ctx.game.getFeedbackText(getInt(args, 0)), ctx);
=======
    // Execute: the appearance.2da row; 0 when not a creature.
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature ? creature->appearance() : 0);
}

static Variable FloatingTextStrRefOnCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nStrRefToDisplay = getInt(args, 0);
    auto oCreatureToFloatAbove = getObjectOrNull(args, 1, ctx);
    auto bBroadcastToFaction = getIntOrElse(args, 2, 1);
    (void)bBroadcastToFaction; // one local player: nobody else to broadcast to

    // Execute
    if (asCreature(oCreatureToFloatAbove)) {
        ctx.game.floatingText().addMessage(*oCreatureToFloatAbove, ctx.services.resource.strings.getText(nStrRefToDisplay));
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable FloatingTextStringOnCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    if (isScriptFloatingTextShown(args, ctx)) {
        addScriptFloatingText(getString(args, 0), ctx);
=======
    // Load
    auto sStringToDisplay = getString(args, 0);
    auto oCreatureToFloatAbove = getObjectOrNull(args, 1, ctx);
    auto bBroadcastToFaction = getIntOrElse(args, 2, 1);
    (void)bBroadcastToFaction; // one local player: nobody else to broadcast to

    // Execute
    if (asCreature(oCreatureToFloatAbove)) {
        ctx.game.floatingText().addMessage(*oCreatureToFloatAbove, sStringToDisplay);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetTrapDisarmable(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.trapDisarmable() ? 1 : 0); });
}

static Variable GetTrapDetectable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.trapDetectable() ? 1 : 0); });
=======
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto fields = getTrapFields(oTrapObject);
    return Variable::ofInt(fields && fields->disarmable ? 1 : 0);
}

static Variable GetTrapDetectable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto fields = getTrapFields(oTrapObject);
    return Variable::ofInt(fields && fields->detectable ? 1 : 0);
>>>>>>> coop/harness
}

static Variable GetTrapDetectedBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
<<<<<<< HEAD
    // The creature is matched by id and need not exist.
    const uint32_t creatureId = getObjectIdArgument(args, 1, ctx);

    // Execute
    return visitTrap(oTrapObject, Variable::ofInt(0), [creatureId](auto &trap) {
        return Variable::ofInt(trap.trapDetection().isDetectedBy(creatureId) ? 1 : 0);
    });
}

static Variable GetTrapFlagged(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.trapDetection().flagged ? 1 : 0); });
}

static Variable GetTrapBaseType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofInt(-1), [](auto &trap) { return Variable::ofInt(trap.trapBaseType()); });
}

static Variable GetTrapOneShot(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.trapOneShot() ? 1 : 0); });
}

static Variable GetTrapCreator(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Only a trigger has a creator; it is reported without checking it still exists.
    auto trigger = std::dynamic_pointer_cast<Trigger>(getObjectOrNull(args, 0, ctx));
    return Variable::ofObject(trigger ? trigger->trapCreatorId() : kObjectInvalid);
}

static Variable GetTrapKeyTag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofString(""), [](auto &trap) { return Variable::ofString(trap.trapKeyTag()); });
}

static Variable GetTrapDisarmDC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.trapDisarmDC()); });
}

static Variable GetTrapDetectDC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oTrapObject = getObjectOrNull(args, 0, ctx);
    return visitTrap(oTrapObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.trapDetectDC()); });
=======
    auto oCreature = getObjectOrNull(args, 1, ctx);

    // Execute
    auto trap = std::dynamic_pointer_cast<Trigger>(oTrapObject);
    return Variable::ofInt(trap && oCreature && trap->isTrapDetectedBy(*oCreature) ? 1 : 0);
}

static Variable GetTrapFlagged(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto trap = std::dynamic_pointer_cast<Trigger>(oTrapObject);
    return Variable::ofInt(trap && trap->isTrapFlagged() ? 1 : 0);
}

static Variable GetTrapBaseType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto fields = getTrapFields(oTrapObject);
    return Variable::ofInt(fields ? fields->baseType : -1);
}

static Variable GetTrapOneShot(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto fields = getTrapFields(oTrapObject);
    return Variable::ofInt(fields && fields->oneShot ? 1 : 0);
}

static Variable GetTrapCreator(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto trap = std::dynamic_pointer_cast<Trigger>(oTrapObject);
    if (!trap) {
        return Variable::ofObject(kObjectInvalid);
    }
    return Variable::ofObject(getObjectIdOrInvalid(ctx.game.getObjectById(trap->trapCreatorId())));
}

static Variable GetTrapKeyTag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto fields = getTrapFields(oTrapObject);
    return Variable::ofString(fields ? fields->keyTag : "");
}

static Variable GetTrapDisarmDC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto fields = getTrapFields(oTrapObject);
    return Variable::ofInt(fields ? fields->disarmDC : 0);
}

static Variable GetTrapDetectDC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrapObject = getObjectOrNull(args, 0, ctx);

    // Execute
    auto fields = getTrapFields(oTrapObject);
    return Variable::ofInt(fields ? fields->detectDC : 0);
>>>>>>> coop/harness
}

static Variable GetLockKeyRequired(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    if (auto door = std::dynamic_pointer_cast<Door>(oObject)) {
        return Variable::ofInt(static_cast<int>(door->isKeyRequired()));
    }
    if (auto placeable = std::dynamic_pointer_cast<Placeable>(oObject)) {
        return Variable::ofInt(static_cast<int>(placeable->isKeyRequired()));
    }
    return Variable::ofInt(0);
}

static Variable GetLockKeyTag(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    if (auto door = std::dynamic_pointer_cast<Door>(oObject)) {
        return Variable::ofString(door->keyName());
    }
    if (auto placeable = std::dynamic_pointer_cast<Placeable>(oObject)) {
        return Variable::ofString(placeable->keyName());
    }
    return Variable::ofString("");
}

static Variable GetLockLockable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    if (auto door = std::dynamic_pointer_cast<Door>(oObject)) {
        return Variable::ofInt(static_cast<int>(door->isLockable()));
    }
    if (auto placeable = std::dynamic_pointer_cast<Placeable>(oObject)) {
        return Variable::ofInt(static_cast<int>(placeable->isLockable()));
    }
    return Variable::ofInt(0);
}

static Variable GetLockUnlockDC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    if (auto door = std::dynamic_pointer_cast<Door>(oObject)) {
        return Variable::ofInt(door->openLockDC());
    }
    if (auto placeable = std::dynamic_pointer_cast<Placeable>(oObject)) {
        return Variable::ofInt(placeable->openLockDC());
    }
    return Variable::ofInt(0);
}

static Variable GetLockLockDC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    if (auto door = std::dynamic_pointer_cast<Door>(oObject)) {
        return Variable::ofInt(door->closeLockDC());
    }
    if (auto placeable = std::dynamic_pointer_cast<Placeable>(oObject)) {
        return Variable::ofInt(placeable->closeLockDC());
    }
    return Variable::ofInt(0);
}

static Variable GetPCLevellingUp(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the member the level-up screen is open for, invalid otherwise.
    auto member = ctx.game.levelUpInProgress();
    return Variable::ofObject(member ? member->id() : script::kObjectInvalid);
}

static Variable GetHasFeatEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto feat = ctx.services.game.feats.get(
        static_cast<FeatType>(getInt(args, 0)));
    const auto object = getObjectOrNull(args, 1, ctx);
    // A feat's effects are the effects of the spell it names.
    if (!feat || !feat->spellId || !object) {
        return Variable::ofInt(0);
    }
    const uint32_t spellId = static_cast<uint32_t>(*feat->spellId);
    const bool hasEffect = std::any_of(
        object->effects().begin(), object->effects().end(),
        [spellId](const EffectInstance &applied) { return applied.spellId == spellId; });
    return Variable::ofInt(static_cast<int>(hasEffect));
=======
    // Load
    auto nFeat = getInt(args, 0);
    auto oObject = getObjectOrCaller(args, 1, ctx);

    // Execute: whether the creature is in the combat mode that feat starts.
    auto creature = asCreature(oObject);
    return Variable::ofInt(creature && static_cast<int>(creature->activeCombatFeat()) == nFeat ? 1 : 0);
>>>>>>> coop/harness
}

static Variable SetPlaceableIllumination(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPlaceable = getObjectOrCaller(args, 0, ctx);
    auto bIlluminate = getIntOrElse(args, 1, 1);

    // Execute: switches the placeable's light state on or off.
    if (auto placeable = dyn_cast<Placeable>(oPlaceable)) {
        placeable->setIlluminated(bIlluminate != 0);
    }
    return Variable::ofNull();
}

static Variable GetPlaceableIllumination(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPlaceable = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto placeable = dyn_cast<Placeable>(oPlaceable);
    return Variable::ofInt(placeable && placeable->isIlluminated() ? 1 : 0);
}

static Variable GetIsPlaceableObjectActionPossible(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPlaceable = getObjectOrNull(args, 0, ctx);
    auto nPlaceableAction = getInt(args, 1);

    // Execute: PLACEABLE_ACTION_USE (0) when it can be used, UNLOCK (1) and KNOCK (3)
    // when it is locked, BASH (2) when it is locked and can be damaged.
    auto placeable = dyn_cast<Placeable>(oPlaceable);
    if (!placeable || placeable->isDead()) {
        return Variable::ofInt(0);
    }
    bool possible = false;
    switch (nPlaceableAction) {
    case 0:
        possible = placeable->isUsable() && !placeable->isLocked();
        break;
    case 1:
    case 3:
        possible = placeable->isUsable() && placeable->isLocked();
        break;
    case 2:
        possible = placeable->isLocked() && !placeable->plotFlag() && !placeable->isNotBlastable();
        break;
    default:
        break;
    }
    return Variable::ofInt(possible ? 1 : 0);
}

static Variable DoPlaceableObjectAction(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPlaceable = getObjectOrNull(args, 0, ctx);
    auto nPlaceableAction = getInt(args, 1);

    // Execute: the caller queues the action on the placeable: USE (0) interacts with
    // it, UNLOCK (1) picks the lock then uses it, BASH (2) attacks it, KNOCK (3)
    // unlocks it outright.
    auto placeable = dyn_cast<Placeable>(oPlaceable);
    auto caller = asCreature(getCaller(ctx));
    if (!placeable || !caller) {
        return Variable::ofNull();
    }
    switch (nPlaceableAction) {
    case 0:
        caller->addAction(ctx.game.newAction<InteractObjectAction>(placeable));
        break;
    case 1:
        caller->addAction(ctx.game.newAction<UseSkillAction>(SkillType::Security, oPlaceable, 0, nullptr));
        caller->addAction(ctx.game.newAction<InteractObjectAction>(placeable));
        break;
    case 2:
        caller->addAction(ctx.game.newAction<AttackObjectAction>(oPlaceable, false));
        break;
    case 3:
        caller->addAction(ctx.game.newAction<UnlockObjectAction>(oPlaceable));
        break;
    default:
        break;
    }
    return Variable::ofNull();
}

static Variable GetFirstPC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto player = ctx.game.party().player();
    return Variable::ofObject(getObjectIdOrInvalid(player));
}

static Variable GetNextPC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofObject(kObjectInvalid);
}

static Variable SetTrapDetectedBy(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrap = getObjectOrNull(args, 0, ctx);
<<<<<<< HEAD
    auto oDetector = std::dynamic_pointer_cast<Creature>(getObjectOrNull(args, 1, ctx));

    // Execute: only the detector is added, with no party expansion or feedback.
    if (!oDetector) {
        return Variable::ofInt(0);
    }
    return visitTrap(oTrap, Variable::ofInt(0), [&oDetector](auto &trap) {
        trap.trapDetection().addDetectedBy(oDetector->id());
        return Variable::ofInt(1);
    });
=======
    auto oDetector = getObjectOrNull(args, 1, ctx);

    // Execute
    auto trap = std::dynamic_pointer_cast<Trigger>(oTrap);
    if (!trap || !oDetector) {
        return Variable::ofInt(0);
    }
    trap->setTrapDetectedBy(oDetector->id(), ctx.game.party().isMember(*oDetector));
    return Variable::ofInt(1);
>>>>>>> coop/harness
}

static Variable GetIsTrapped(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);

    // Execute
<<<<<<< HEAD
    return visitTrap(oObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.isTrapped() ? 1 : 0); });
}

static Variable SetEffectIcon(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto effect = getEffect(args, 0);
    auto icon = ctx.game.newEffect<EffectIconMarkerEffect>(getInt(args, 1));
    auto link = ctx.game.newEffect<LinkEffectsEffect>(icon, effect);
    // The link keeps the effect's identity, category and spell and is created
    // by the caller.
    link->setSaveFacingId(effect->scriptValueId());
    link->Effect::setCategory(effect->category());
    link->setSaveFacingSpellId(static_cast<int32_t>(effect->saveFacingInstance().spellId));
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    link->setCreatorFromCaller(callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr);
    return Variable::ofEffect(link);
=======
    auto fields = getTrapFields(oObject);
    return Variable::ofInt(fields && fields->trapped ? 1 : 0);
}

static Variable SetEffectIcon(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto eEffect = getEffect(args, 0);
    auto nIcon = getInt(args, 1);

    // Transform

    // Execute
    // The icon (an effecticon.2da row) travels with the effect value; the
    // portrait/character-sheet display of it is not implemented yet.
    if (eEffect) {
        eEffect->setEffectIcon(nIcon);
    }
    return Variable::ofEffect(eEffect);
>>>>>>> coop/harness
}

static Variable FaceObjectAwayFromObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oFacer = getObject(args, 0, ctx);
    auto oObjectToFaceAwayFrom = getObject(args, 1, ctx);

    // Transform

    // Execute
    if (auto creature = dyn_cast<Creature>(oFacer)) {
        creature->turnAwayFrom(*oObjectToFaceAwayFrom);
    } else {
        oFacer->faceAwayFrom(*oObjectToFaceAwayFrom);
    }
    return Variable::ofNull();
}

// The death panel request is discarded when it arrives, so nothing shows.
static Variable PopUpDeathGUIPanel(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Execute
=======
    auto oPC = getObject(args, 0, ctx);
    (void)oPC;

    // Execute
    // intentionally stubbed: the death panel is the engine's own game-over flow, with no per-call button set
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SetTrapDisabled(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTrap = getObjectOrNull(args, 0, ctx);
<<<<<<< HEAD
    auto caller = getCaller(ctx);

    // Execute: the trap is disarmed by the caller; a mine is also removed.
    if (auto trigger = std::dynamic_pointer_cast<Trigger>(oTrap); trigger && trigger->isTrap()) {
        trigger->disarmTrap(*caller);
        ctx.game.module()->area()->destroyObject(*trigger);
    } else if (auto door = std::dynamic_pointer_cast<Door>(oTrap); door && door->isTrapped()) {
        door->disarmTrap(*caller);
    } else if (auto placeable = std::dynamic_pointer_cast<Placeable>(oTrap); placeable && placeable->isTrapped()) {
        placeable->disarmTrap(*caller);
=======

    // Execute
    if (auto trap = std::dynamic_pointer_cast<Trigger>(oTrap)) {
        trap->disableTrap();
    } else if (auto door = std::dynamic_pointer_cast<Door>(oTrap)) {
        door->disableTrap();
    } else if (auto placeable = std::dynamic_pointer_cast<Placeable>(oTrap)) {
        placeable->disableTrap();
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetLastHostileActor(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oVictim = getObjectOrCaller(args, 0, ctx);

    // Execute: a plot victim reports no one and forgets its stored actor.
    if (oVictim->plotFlag()) {
        if (oVictim->getLastHostileActor() != script::kObjectInvalid) {
            oVictim->setLastHostileActor(script::kObjectInvalid, true);
        }
        return Variable::ofObject(script::kObjectInvalid);
    }
    uint32_t actorId = oVictim->getLastHostileActor();
    if (actorId != script::kObjectInvalid) {
        auto object = ctx.game.getObjectById(actorId);
        // An area of effect reports its creator.
        if (object && object->type() == ObjectType::AreaOfEffect) {
            object = object->effectSource();
        }
        auto actor = std::dynamic_pointer_cast<Creature>(object);
        if (!actor || actor->isDead() || actor->isTemporarilyDead()) {
            actorId = script::kObjectInvalid;
            oVictim->setLastHostileActor(actorId, true);
        } else {
            actorId = actor->id();
        }
    }
    return Variable::ofObject(actorId);
}

static Variable ExportAllCharacters(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // intentionally stubbed: exports party characters to the multiplayer vault, which this engine has none of
    return Variable::ofNull();
}

static Variable MusicBackgroundGetDayTrack(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    return Variable::ofInt(oArea ? oArea->ambientAudio().musicDay : 0);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    return Variable::ofInt(area ? area->musicState().day().row : 0);
>>>>>>> coop/harness
}

static Variable MusicBackgroundGetNightTrack(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    return Variable::ofInt(oArea ? oArea->ambientAudio().musicNight : 0);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    return Variable::ofInt(area ? area->musicState().night().row : 0);
>>>>>>> coop/harness
}

static Variable WriteTimestampedLogEntry(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sLogEntry = getString(args, 0);

    // Execute: the engine log stamps every line itself.
    info(sLogEntry, LogChannel::Script);
    return Variable::ofNull();
}

static Variable GetModuleName(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // The module's authored Mod_Name, not its resource name: shipped scripts
    // compare the result case-sensitively and take substrings of it. Scripts do
    // not run without a module, so the empty string here is only defensive.
    auto module = ctx.game.module();
    return Variable::ofString(module ? module->localizedName() : "");
}

// The leader of an NPC faction is its member of the highest challenge rating
// above zero, the first of equals; the player faction is led by the player
// character.
static Variable GetFactionLeader(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto memberOfFaction = getCreatureOrNull(args, 0, ctx);
    if (!memberOfFaction) {
        return Variable::ofObject(kObjectInvalid);
    }
    const Faction faction = memberOfFaction->faction();
    if (!isKnownFaction(faction, ctx)) {
        return Variable::ofObject(kObjectInvalid);
    }

    const bool npcFaction = faction != Faction::Player;
    std::shared_ptr<Creature> leader;
    float bestRating = 0.0f;
    for (const auto &object : ctx.game.module()->area()->getObjectsByType(ObjectType::Creature)) {
        auto member = std::static_pointer_cast<Creature>(object);
        if (member->faction() != faction) {
            continue;
        }
        if (!npcFaction) {
            if (member->isPC()) {
                return Variable::ofObject(member->id());
            }
            continue;
        }
        if (member->challengeRating() > bestRating) {
            leader = member;
            bestRating = member->challengeRating();
        }
    }
    return Variable::ofObject(leader ? leader->id() : kObjectInvalid);
=======
    // Load
    auto oFactionMember = getObjectOrNull(args, 0, ctx);

    // Transform
    auto faction = oFactionMember ? getObjectFaction(*oFactionMember) : std::nullopt;
    if (!faction) {
        return Variable::ofObject(script::kObjectInvalid);
    }

    // Execute: the party leader for the player's faction, else the first
    // member in area order.
    if (*faction == Faction::Player) {
        if (auto leader = ctx.game.party().getLeader()) {
            return Variable::ofObject(leader->id());
        }
    }
    auto members = collectFactionMembers(*faction, false, ctx);
    return Variable::ofObject(members.empty() ? script::kObjectInvalid : members.front()->id());
>>>>>>> coop/harness
}

static Variable EndGame(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nShowEndGameGui = getIntOrElse(args, 0, 1);

    // Execute
<<<<<<< HEAD
    ctx.game.endGame(nShowEndGameGui != 0);
=======
    // Ends the running game and returns to the start screen. K1 has no death
    // screen to show, so the flag changes nothing.
    ctx.game.requestEndGame();
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetRunScriptVar(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    if (const Variable *var = ctx.execution.findArg(ArgKind::ScriptVar)) {
        return *var;
    }
    return Variable::ofInt(-1);
}

// The creaturespeed.2da row of a creature that cannot move.
static constexpr int kImmobileMovementRateRow = 1;

static Variable GetCreatureMovmentType(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto object = getObjectOrNull(args, 0, ctx);
    auto creature = object ? dyn_cast<Creature>(object.get()) : nullptr;
    // Anything that is not a creature reads as the Immobile movement rate.
    return Variable::ofInt(creature ? creature->movementRateRow() : kImmobileMovementRateRow);
=======
    // Load
    auto oidCreature = getObject(args, 0, ctx);

    // Execute: the creature's MOVEMENT_SPEED_* rate (its template's
    // MovementRate); MOVEMENT_SPEED_IMMOBILE (1) when not a creature.
    static constexpr int kMovementSpeedImmobile = 1;
    auto creature = asCreature(oidCreature);
    return Variable::ofInt(creature ? creature->walkRate() : kMovementSpeedImmobile);
>>>>>>> coop/harness
}

static Variable AmbientSoundSetDayVolume(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nVolume = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setAmbientSoundDayVolume(nVolume);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setAmbientDayVolume(nVolume);
        area->refreshMusic();
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable AmbientSoundSetNightVolume(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getAreaOrNull(args, 0, ctx);
    auto nVolume = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    if (oArea) {
        oArea->setAmbientSoundNightVolume(nVolume);
=======
    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    if (area) {
        area->musicState().setAmbientNightVolume(nVolume);
        area->refreshMusic();
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable MusicBackgroundGetBattleTrack(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oArea = getAreaOrNull(args, 0, ctx);

    // Execute
    return Variable::ofInt(oArea ? oArea->ambientAudio().musicBattle : 0);
=======
    auto oArea = getObject(args, 0, ctx);

    // Transform
    auto area = dyn_cast<Area>(oArea);

    // Execute
    return Variable::ofInt(area ? area->musicState().battleTrack().row : 0);
>>>>>>> coop/harness
}

static Variable GetHasInventory(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrCaller(args, 0, ctx);

    // Execute: creatures, stores, and placeables authored with an inventory.
    bool has = false;
    if (oObject) {
        if (auto placeable = dyn_cast<Placeable>(oObject)) {
            has = placeable->hasInventory();
        } else {
            has = oObject->type() == ObjectType::Creature || oObject->type() == ObjectType::Store;
        }
    }
    return Variable::ofInt(has ? 1 : 0);
}

static Variable GetStrRefSoundDuration(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nStrRef = getInt(args, 0);

    // Execute: the length in seconds of the sound a string reference names; 0 when it has none.
    auto sound = ctx.services.resource.strings.getSound(nStrRef);
    if (sound.empty()) {
        return Variable::ofFloat(0.0f);
    }
    auto clip = ctx.services.resource.audioClips.get(sound);
    return Variable::ofFloat(clip ? clip->duration() : 0.0f);
}

// AddToParty/RemoveFromParty act on the party of networked players, not on
// the companion party (eval/spec/c03_stats.md, "Party routines"). A creature
// counts only if a player controls it: here, the one local player character.
static bool isPlayerControlled(const std::shared_ptr<Creature> &creature, const RoutineContext &ctx) {
    return creature && creature == ctx.game.party().actualPlayer();
}

static Variable AddToParty(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPC = getObjectOrNull(args, 0, ctx);
    auto oPartyLeader = getObjectOrNull(args, 1, ctx);

    // Transform
    auto pc = asCreature(oPC);
    auto leader = asCreature(oPartyLeader);

    // Execute: joining takes two different players. With one local player
    // (Janice's droids on Taris are creatures, not players) the companion
    // party stays as it is.
    if (isPlayerControlled(pc, ctx) && isPlayerControlled(leader, ctx) && pc != leader) {
        debug("AddToParty: both players already share the local party");
    }
    return Variable::ofNull();
}

static Variable RemoveFromParty(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPC = getObjectOrNull(args, 0, ctx);

    // Transform
    auto pc = asCreature(oPC);

    // Execute: the lone local player leaves a one-player party, which changes
    // no companion membership (k_psta_partyleav destroys the companions
    // itself).
    if (isPlayerControlled(pc, ctx)) {
        debug("RemoveFromParty: the local player remains the only player");
    }
    return Variable::ofNull();
}

static Variable AddPartyMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto oCreature = getObject(args, 1, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    bool added = ctx.game.party().addMember(nNPC, creature);
    // A companion joining the party takes up the alignment its influence gives.
    if (added && nNPC >= 0) {
        creature->recomputeInfluenceAlignment();
    }
    return Variable::ofInt(static_cast<int>(added));
}

static Variable RemovePartyMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform

    // Execute
    bool removed = ctx.game.party().removeMember(nNPC);
    return Variable::ofInt(static_cast<int>(removed));
}

static Variable IsObjectPartyMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    bool member = ctx.game.party().isMember(*creature);
    return Variable::ofInt(static_cast<int>(member));
}

static Variable GetPartyMemberByIndex(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nIndex = getInt(args, 0);

    // Transform

    // Execute. Co-op: a guest's character that fired this door, trigger or
    // placeable script leads for it (end_m01aa's first door opens for party
    // member 0 being end_trask), its index and 0 swapping.
    auto member = ctx.game.party().getMember(coopcontrol::scriptPartyIndex(nIndex, scriptEventLeaderIndex(ctx)));
    // Auto-combat (P1 item 10): the generic AI skips party member 0, so while
    // it decides the leader's round, index 0 reads as the next member.
    if (nIndex == 0 && member && ctx.game.autoCombatScriptCaller() == member->id()) {
        member = ctx.game.party().getMember(1);
    }
    return Variable::ofObject(getObjectIdOrInvalid(member));
}

static Variable GetGlobalBoolean(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);

    // Transform

    // Execute
    bool value = ctx.game.getGlobalBoolean(sIdentifier);
    return Variable::ofInt(static_cast<int>(value));
}

static Variable SetGlobalBoolean(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);
    auto nValue = getInt(args, 1);

    // Transform

    // Execute
    ctx.game.setGlobalBoolean(sIdentifier, nValue);
    return Variable::ofNull();
}

static Variable GetGlobalNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);

    // Transform

    // Execute
    int value = ctx.game.getGlobalNumber(sIdentifier);
    return Variable::ofInt(value);
}

static Variable SetGlobalNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);
    auto nValue = getInt(args, 1);

    // Transform

    // Execute
    ctx.game.setGlobalNumber(sIdentifier, nValue);
    return Variable::ofNull();
}

static Variable AurPostString(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    (void)getString(args, 0);
    (void)getInt(args, 1);
    (void)getInt(args, 2);
    (void)getFloat(args, 3);
=======
    // Load
    auto sString = getString(args, 0);
    auto nX = getInt(args, 1);
    auto nY = getInt(args, 2);
    auto fLife = getFloat(args, 3);

    // Execute
    // A debug overlay in retail. Reone has no free-positioned screen text, so
    // the text goes to the log and the console, where the harness sees it.
    std::string line = str(boost::format("AurPostString(%d,%d,%.1f): %s") % nX % nY % fLife % sString);
    info(line, LogChannel::Script);
    ctx.game.console().printLine(line);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable AddJournalWorldEntry(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nIndex = getInt(args, 0);
    auto szEntry = getString(args, 1);
    auto szTitle = getStringOrElse(args, 2, "World Entry");

    // Execute: kept in the journal's world notes, replacing the entry with that index.
    Journal::WorldEntry entry;
    entry.index = nIndex;
    entry.text = szEntry;
    entry.title = szTitle;
    ctx.game.journal().addWorldEntry(std::move(entry));
    return Variable::ofNull();
}

static Variable AddJournalWorldEntryStrref(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto strref = getInt(args, 0);
    auto strrefTitle = getInt(args, 1);

    // Execute: the strings are resolved when added; the entry's index is its text's string reference.
    Journal::WorldEntry entry;
    entry.index = strref;
    entry.strref = strref;
    entry.titleStrref = strrefTitle;
    entry.text = ctx.services.resource.strings.getText(strref);
    entry.title = ctx.services.resource.strings.getText(strrefTitle);
    ctx.game.journal().addWorldEntry(std::move(entry));
    return Variable::ofNull();
}

static Variable BarkString(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);
    auto strRef = getInt(args, 1);
    // TSL only: bubble position, not modelled.
    auto nBarkX = getIntOrElse(args, 2, -1);
    auto nBarkY = getIntOrElse(args, 3, -1);

    // Execute
    std::string text = ctx.services.resource.strings.getText(strRef);
    if (text.empty()) {
        return Variable::ofNull();
    }
    float duration = barkDuration(text);
    info(str(boost::format("BarkString: %s: %s") % (oCreature ? oCreature->tag() : std::string("(general)")) % text));
    ctx.game.setBarkBubbleText(text, duration);
    return Variable::ofNull();
}

static Variable DeleteJournalWorldAllEntries(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    ctx.game.journal().clearWorldEntries();
    return Variable::ofNull();
}

static Variable DeleteJournalWorldEntry(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nIndex = getInt(args, 0);

    // Execute
    ctx.game.journal().removeWorldEntry(nIndex);
    return Variable::ofNull();
}

static Variable DeleteJournalWorldEntryStrref(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto strref = getInt(args, 0);

    // Execute
    ctx.game.journal().removeWorldEntryByStrref(strref);
    return Variable::ofNull();
}

static Variable PlayVisualAreaEffect(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nEffectID = getInt(args, 0);
    auto lTarget = getLocationArgument(args, 1);

<<<<<<< HEAD
    // Execute: the visual plays once at the point, in the controlled
    // creature's area.
    auto leader = ctx.game.party().getLeader();
    auto area = leader ? leader->spatialArea() : std::nullopt;
    if (area) {
        area->get().presentVisualAt(nEffectID, lTarget->position());
=======
    // Transform
    auto module = ctx.game.module();

    // Execute
    // The visual effect plays once at the location, like an instant visual
    // effect applied at a location.
    if (module && module->area()) {
        auto effect = ctx.game.newEffect<VisualEffect>(nEffectID, false, ctx.services);
        effect->setLocation(lTarget->position());
        float duration = effect->duration();
        module->area()->applyEffect(
            effect,
            duration > 0.0f ? DurationType::Temporary : DurationType::Instant,
            duration);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable SetJournalQuestEntryPicture(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto szPlotID = getString(args, 0);
    auto oObject = getObjectOrNull(args, 1, ctx);
    auto nPictureIndex = getInt(args, 2);
    auto bAllPartyMemebers = getIntOrElse(args, 3, 1);
    auto bAllPlayers = getIntOrElse(args, 4, 0);
    (void)oObject;
    (void)bAllPartyMemebers;
    (void)bAllPlayers; // one journal for the whole party

    // Execute: remembers the picture index for the quest; the journal screens show no pictures.
    ctx.game.journal().setEntryPicture(szPlotID, nPictureIndex);
    return Variable::ofNull();
}

static Variable GetLocalBoolean(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto nIndex = getInt(args, 1);

    // Transform

    // Execute
    bool value = oObject->getLocalBoolean(nIndex);
    return Variable::ofInt(static_cast<int>(value));
}

static Variable SetLocalBoolean(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto nIndex = getInt(args, 1);
    auto nValue = getInt(args, 2);

    // Transform

    // Execute
    oObject->setLocalBoolean(nIndex, nValue);
    return Variable::ofNull();
}

static Variable GetLocalNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto nIndex = getInt(args, 1);

    // Transform

    // Execute
    return Variable::ofInt(oObject->getLocalNumber(nIndex));
}

static Variable SetLocalNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto nIndex = getInt(args, 1);
    auto nValue = getInt(args, 2);

    // Transform

    // Execute
    oObject->setLocalNumber(nIndex, nValue);
    return Variable::ofNull();
}

static Variable SoundObjectGetPitchVariance(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);

    // Transform
    auto sound = dyn_cast<Sound>(oSound);

    // Execute
    // A non-sound object answers 0.
    return Variable::ofFloat(sound ? sound->pitchVariation() : 0);
}

static Variable SoundObjectSetPitchVariance(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);
    auto fVariance = getFloat(args, 1);

    // Transform
    auto sound = dyn_cast<Sound>(oSound);

    // Execute
    if (sound) {
        sound->setPitchVariation(fVariance);
    }
    return Variable::ofNull();
}

static Variable SoundObjectGetVolume(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);

    // Transform
    auto sound = dyn_cast<Sound>(oSound);

    // Execute
    // A non-sound object answers 0.
    return Variable::ofInt(sound ? sound->volume() : 0);
}

static Variable GetGlobalLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);

    // Transform

    // Execute
    return Variable::ofLocation(ctx.game.getGlobalLocation(sIdentifier));
}

static Variable SetGlobalLocation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);
    auto lValue = getLocationArgument(args, 1);

    // Transform

    // Execute
    ctx.game.setGlobalLocation(sIdentifier, lValue);
    return Variable::ofNull();
}

static Variable AddAvailableNPCByObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto oCreature = getObject(args, 1, ctx);

    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(ctx.game.party().addAvailableRosterRecord(
        {RosterKind::Npc, nNPC}, creature));
}

static Variable RemoveAvailableNPC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform

    // Execute
    bool removed = ctx.game.party().removeAvailableMember(nNPC);
    return Variable::ofInt(static_cast<int>(removed));
}

static Variable IsAvailableCreature(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform

    // Execute
    bool available = ctx.game.party().isMemberAvailable(nNPC);
    return Variable::ofInt(static_cast<int>(available));
}

static Variable AddAvailableNPCByTemplate(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto sTemplate = getString(args, 1);

    // Transform
    auto tmplt = boost::to_lower_copy(sTemplate);

    // Execute
    bool added = ctx.game.party().addAvailableMember(nNPC, tmplt);
    return Variable::ofInt(static_cast<int>(added));
}

static Variable SpawnAvailableNPC(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto lPosition = getLocationArgument(args, 1);

    // Execute
    auto member = ctx.game.party().getAvailableMember(nNPC, true);
    if (!member) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        return Variable::ofObject(kObjectInvalid);
    }
    ctx.game.party().catchUpExperience(nNPC, *member);
    ctx.game.party().spawnIntoPlayerFaction(*member);
    // A spawned member drops its actions, commandable or not.
    member->clearAllActions(true, true);
    member->setPosition(area->partySpawnPosition(lPosition->position(), *member));
    member->setFacing(objectFacingFromScript(lPosition->facing()));
    area->landObject(*member);
    const bool alreadyResident = std::find(
        area->objects().begin(), area->objects().end(), member) !=
        area->objects().end();
    if (!alreadyResident) {
        area->add(member);
    } else if (!member->isDead()) {
        // One already standing here leaves the area and comes back, which
        // the area hears as an exit.
        area->signalExited(*member);
    }
    // A spawned companion takes up the alignment its influence gives.
    member->recomputeInfluenceAlignment();
    return Variable::ofObject(member->id());
}

static Variable IsNPCPartyMember(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform

    // Execute: a follower is a member, even one whose creature was destroyed;
    // in TSL so is the companion index under control, which is -1 while the
    // player character is.
    const Party &party = ctx.game.party();
    bool member = party.isFollower(nNPC) || (ctx.game.isTSL() && party.controlledNpc() == nNPC);
    return Variable::ofInt(static_cast<int>(member));
}

static Variable GetIsConversationActive(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: a conversation counts from its request, through the walk to
    // the one talked to, until it ends.
    bool active = ctx.game.isDialogUnderWay();
    return Variable::ofInt(active);
}

static Variable GetPartyAIStyle(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Execute
=======
>>>>>>> coop/harness
    return Variable::ofInt(ctx.game.party().aiStyle());
}

// A creature's combat style; 0 for anything else.
static Variable GetNPCAIStyle(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto creature = getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(creature ? static_cast<int>(creature->aiStyle()) : 0);
}

static Variable SetPartyAIStyle(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nStyle = getInt(args, 0);

    // Execute
    ctx.game.party().setAIStyle(nStyle);
    return Variable::ofNull();
}

// Sets a creature's combat style; anything else is left alone.
static Variable SetNPCAIStyle(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto creature = getCreatureOrNull(args, 0, ctx);
    const auto style = static_cast<NPCAIStyle>(getInt(args, 1));
    if (creature) {
        creature->setAIStyle(style);
    }
    return Variable::ofNull();
}

static Variable SetNPCSelectability(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto nSelectability = getInt(args, 1);

    // Execute
    ctx.game.party().setRosterSelectable(
        {RosterKind::Npc, nNPC}, nSelectability != 0);
    return Variable::ofNull();
}

static Variable GetNPCSelectability(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Execute
    const RosterIdentity identity {RosterKind::Npc, nNPC};
    if (!ctx.game.party().isRosterAvailable(identity)) {
        return Variable::ofInt(-1);
    }
    return Variable::ofInt(ctx.game.party().isRosterSelectable(identity));
}

static Variable ClearAllEffects(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    auto caller = getCaller(ctx);
    caller->clearAllEffects();
    return Variable::ofNull();
}

static Variable GetLastConversation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the resource name of the dialog started most recently.
    return Variable::ofString(ctx.game.lastConversation());
}

static Variable ShowPartySelectionGUI(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sExitScript = getStringOrElse(args, 0, "");
    auto nForceNPC1 = getIntOrElse(args, 1, -1);
    auto nForceNPC2 = getIntOrElse(args, 2, -1);
    auto nAllowCancel = getIntOrElse(args, 3, 0);

    // Transform
    auto exitScript = boost::to_lower_copy(sExitScript);

    // Execute
    PartySelectionContext partyCtx;
    partyCtx.exitScript = exitScript;
    partyCtx.forceNpc1 = nForceNPC1;
    partyCtx.forceNpc2 = nForceNPC2;
    ctx.game.openPartySelection(partyCtx);
    return Variable::ofNull();
}

static Variable GetStandardFaction(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oObject);

    // Execute
    return Variable::ofInt(static_cast<int>(creature->faction()));
}

static Variable GivePlotXP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sPlotName = getString(args, 0);
    auto nPercentage = getInt(args, 1);

    // Execute
    ctx.game.awardPlotXP(sPlotName, nPercentage);
    return Variable::ofNull();
}

static Variable GetMinOneHP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Transform

    // Execute
    return Variable::ofInt(static_cast<int>(oObject->isMinOneHP()));
}

static Variable SetMinOneHP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto nMinOneHP = getInt(args, 1);

    // Transform
    auto minOneHP = static_cast<bool>(nMinOneHP);

    // Execute
    oObject->setMinOneHP(minOneHP);
    return Variable::ofNull();
}

static Variable SetGlobalFadeIn(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fWait = getFloatOrElse(args, 0, 0.0f);
    auto fLength = getFloatOrElse(args, 1, 0.0f);
    auto fR = getFloatOrElse(args, 2, 0.0f);
    auto fG = getFloatOrElse(args, 3, 0.0f);
    auto fB = getFloatOrElse(args, 4, 0.0f);

    // Transform

    // Execute
    ctx.game.globalFade().request(GlobalFade::Direction::In, fWait, fLength,
                                  {fR, fG, fB}, GlobalFade::Source::Script);
    return Variable::ofNull();
}

static Variable SetGlobalFadeOut(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fWait = getFloatOrElse(args, 0, 0.0f);
    auto fLength = getFloatOrElse(args, 1, 0.0f);
    auto fR = getFloatOrElse(args, 2, 0.0f);
    auto fG = getFloatOrElse(args, 3, 0.0f);
    auto fB = getFloatOrElse(args, 4, 0.0f);

    // Transform

    // Execute
    ctx.game.globalFade().request(GlobalFade::Direction::Out, fWait, fLength,
                                  {fR, fG, fB}, GlobalFade::Source::Script);
    return Variable::ofNull();
}

static Variable GetLastHostileTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto attacker = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    return Variable::ofObject(attacker ? attacker->getLastHostileTarget() : kObjectInvalid);
}

static Variable GetLastAttackAction(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto attacker = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(attacker ? attacker->getLastAttackAction() : 0);
}

static Variable GetLastForcePowerUsed(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto attacker = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(attacker ? attacker->lastForcePowerUsed() : 0);
=======
    // Load
    auto oAttacker = getObjectOrCaller(args, 0, ctx);

    // Execute: the action of the attacker's last round, -1 when it had none; 0 for a non-creature.
    auto attacker = dyn_cast<Creature>(oAttacker);
    if (!attacker) {
        return Variable::ofInt(0);
    }
    auto action = attacker->getLastAttackAction();
    return Variable::ofInt(action == ActionType::QueueEmpty ? -1 : static_cast<int>(action));
}

static Variable GetLastForcePowerUsed(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oAttacker = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto attacker = asCreature(oAttacker);
    return Variable::ofInt(attacker ? attacker->getLastForcePower() : -1);
>>>>>>> coop/harness
}

static Variable GetLastCombatFeatUsed(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto attacker = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(attacker ? static_cast<int>(attacker->getLastCombatFeat()) : 0);
}

static Variable GetLastAttackResult(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto attacker = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(attacker ? static_cast<int>(attacker->getLastAttackResult()) : 0);
}

static Variable GetWasForcePowerSuccessful(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // No power ever records an outcome, so every creature answers -1.
    auto attacker = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(attacker ? -1 : 0);
=======
    // Load
    auto oAttacker = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto attacker = asCreature(oAttacker);
    return Variable::ofInt(attacker && attacker->wasLastForcePowerSuccessful() ? 1 : 0);
>>>>>>> coop/harness
}


// GetFirstAttacker / GetNextAttacker walk this per-victim list of the creatures
// whose attempted attack target is the victim, in area order.
static std::map<uint32_t, std::vector<uint32_t>> g_pendingAttackers;

static Variable GetFirstAttacker(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    if (creature) {
        creature->getFirstAttacker();
    }
    // The walk over the creature's attackers advances, but the answer is
    // always OBJECT_INVALID.
    return Variable::ofObject(kObjectInvalid);
}

static Variable GetNextAttacker(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto creature = args.empty() ? dyn_cast<Creature>(getCaller(ctx)) : getCreatureOrNull(args, 0, ctx);
    if (creature) {
        creature->getNextAttacker();
    }
    // The walk over the creature's attackers advances, but the answer is
    // always OBJECT_INVALID.
    return Variable::ofObject(kObjectInvalid);
=======
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto &pending = g_pendingAttackers[oCreature ? oCreature->id() : script::kObjectInvalid];
    pending.clear();
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (oCreature && area) {
        for (const auto &object : area->objects()) {
            auto creature = dyn_cast<Creature>(object);
            if (creature && !creature->isDead() && creature->id() != oCreature->id() &&
                creature->getAttemptedAttackTarget() == oCreature->id()) {
                pending.push_back(creature->id());
            }
        }
    }
    std::reverse(pending.begin(), pending.end());
    if (pending.empty()) {
        return Variable::ofObject(script::kObjectInvalid);
    }
    uint32_t first = pending.back();
    pending.pop_back();
    return Variable::ofObject(first);
}

static Variable GetNextAttacker(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto found = g_pendingAttackers.find(oCreature ? oCreature->id() : script::kObjectInvalid);
    if (found == g_pendingAttackers.end() || found->second.empty()) {
        return Variable::ofObject(script::kObjectInvalid);
    }
    uint32_t next = found->second.back();
    found->second.pop_back();
    return Variable::ofObject(next);
>>>>>>> coop/harness
}

static Variable SetFormation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oAnchor = getObject(args, 0, ctx);
    auto oCreature = getObject(args, 1, ctx);
    auto nFormationPattern = getInt(args, 2);
    auto nPosition = getInt(args, 3);

    // Execute
    // The creature walks to its formations.2da slot around the anchor.
    auto slot = formationSlot(ctx.services.resource.twoDas, nFormationPattern, nPosition,
                              oAnchor->position(), oAnchor->getFacing());
    if (slot) {
        auto destination = std::make_shared<Location>(*slot, oAnchor->getFacing());
        oCreature->addAction(ctx.game.newAction<MoveToLocationAction>(std::move(destination), true));
    }
    return Variable::ofNull();
}

static Variable SetForcePowerUnsuccessful(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // The command takes its result where an object belongs and refuses the
    // integer it is given: it records nothing and stops the calling script.
    throw std::runtime_error("SetForcePowerUnsuccessful refuses its integer result");
=======
    // Load
    auto nResult = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Execute: the reason (FORCE_POWER_RESULT_*) is kept on the creature; the
    // engine shows no failure feedback of its own to attach it to.
    if (oCreature) {
        oCreature->setScriptSetting("ForcePowerUnsuccessful", nResult);
    }
    return Variable::ofNull();
>>>>>>> coop/harness
}

static Variable GetIsDebilitated(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

    // Transform
    auto creature = checkCreature(oCreature);

    // Execute
    return Variable::ofInt(static_cast<int>(creature->isDebilitated()));
}

static Variable PlayMovie(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sMovie = getString(args, 0);
    auto nStreamingMusic = getIntOrElse(args, 1, 0);

    // Transform
    auto movie = boost::to_lower_copy(sMovie);

    // Execute
    ctx.game.playVideo(movie, nStreamingMusic != 0);
    return Variable::ofNull();
}

static Variable SaveNPCState(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform

    // Execute
    ctx.game.saveNpcState(nNPC);

    return Variable::ofNull();
}

static Variable GetCategoryFromTalent(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto tTalent = getTalentOrNull(args, 0);
    if (!tTalent) {
        return Variable::ofInt(0);
    }
    uint32_t category = getTalentCategory(
        ctx.services.game.spells, ctx.services.game.feats, tTalent->type(), tTalent->value());
    return Variable::ofInt(static_cast<int>(category));
}

<<<<<<< HEAD
    // Transform

    // Execute
    // Spells and feats carry a category; skills have none.
    switch (tTalent->type()) {
    case TalentType::Spell: {
        auto spell = ctx.services.game.spells.get(static_cast<SpellType>(tTalent->value()));
        return Variable::ofInt(spell ? static_cast<int>(spell->category) : 0);
    }
    case TalentType::Feat: {
        auto feat = ctx.services.game.feats.get(static_cast<FeatType>(tTalent->value()));
        return Variable::ofInt(feat ? feat->category : 0);
    }
    default:
        return Variable::ofInt(0);
    }
}

// Every creature of the caller's area in the first faction joins the second.
// A surrendering creature leaves combat, drops its actions and is left alone by
// those that targeted it; otherwise it perceives everything afresh. A caller
// outside any area changes nothing.
static void changeFactionByFaction(const std::vector<Variable> &args, const RoutineContext &ctx, bool surrender) {
    const auto factionFrom = static_cast<Faction>(getInt(args, 0));
    const auto factionTo = static_cast<Faction>(getInt(args, 1));
    auto caller = getCaller(ctx);
    std::optional<std::reference_wrapper<Area>> area = caller->type() == ObjectType::Area ? static_cast<Area &>(*caller) : caller->spatialArea();
    if (!area) {
        return;
    }

    const ObjectList creatures = area->get().getObjectsByType(ObjectType::Creature);
    for (const auto &object : creatures) {
        auto &creature = static_cast<Creature &>(*object);
        if (creature.faction() != factionFrom) {
            continue;
        }
        creature.setFaction(factionTo);
        if (surrender) {
            creature.setCombatState(false);
            creature.clearAllActions(true);
            creature.pacify();
        } else {
            // It forgets what it perceived, silently, and looks around anew;
            // its notices follow with the next update.
            creature.perceiveAfresh();
=======
// Every creature in the current area of faction `from` joins faction `to`;
// a surrender also clears its actions and takes it out of combat.
static void changeAreaFaction(int from, int to, bool surrender, const RoutineContext &ctx) {
    if (to <= static_cast<int>(Faction::Invalid) || to >= static_cast<int>(Faction::Last)) {
        return;
    }
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        return;
    }
    std::vector<std::shared_ptr<Creature>> members;
    for (const auto &object : area->objects()) {
        auto creature = asCreature(object);
        if (creature && static_cast<int>(creature->faction()) == from) {
            members.push_back(std::move(creature));
        }
    }
    for (const auto &creature : members) {
        creature->setFaction(static_cast<Faction>(to));
        if (surrender) {
            creature->clearAllActions();
            creature->cancelCombat();
>>>>>>> coop/harness
        }
    }
}

static Variable SurrenderByFaction(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    changeFactionByFaction(args, ctx, true);
=======
    // Load
    auto nFactionFrom = getInt(args, 0);
    auto nFactionTo = getInt(args, 1);

    // Execute
    changeAreaFaction(nFactionFrom, nFactionTo, /*surrender=*/true, ctx);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable ChangeFactionByFaction(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    changeFactionByFaction(args, ctx, false);
=======
    // Load
    auto nFactionFrom = getInt(args, 0);
    auto nFactionTo = getInt(args, 1);

    // Execute
    changeAreaFaction(nFactionFrom, nFactionTo, /*surrender=*/false, ctx);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable PlayRoomAnimation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sRoom = getString(args, 0);
    auto nAnimation = getInt(args, 1);

    // Transform
    auto module = ctx.game.module();

    // Execute
    // Loops the room model's "scriptloopNN" animation in the current area.
    // Room models step in the fixed tick with every other model root.
    if (module && module->area()) {
        module->area()->playRoomAnimation(sRoom, nAnimation);
    }
    return Variable::ofNull();
}

static Variable ShowGalaxyMap(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPlanet = getInt(args, 0);

    // Transform

    // Execute
    ctx.game.openGalaxyMap(nPlanet);
    return {};
}

static Variable SetPlanetSelectable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPlanet = getInt(args, 0);
    auto bSelectable = getInt(args, 1);

    // Transform

    // Execute
    ctx.game.party().galaxyMap().setSelectable(nPlanet, bSelectable != 0);
    return {};
}

static Variable GetPlanetSelectable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPlanet = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(ctx.game.party().galaxyMap().selectable(nPlanet) ? 1 : 0);
}

static Variable SetPlanetAvailable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPlanet = getInt(args, 0);
    auto bAvailable = getInt(args, 1);

    // Transform

    // Execute
    ctx.game.party().galaxyMap().setAvailable(nPlanet, bAvailable != 0);
    return {};
}

static Variable GetPlanetAvailable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPlanet = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(ctx.game.party().galaxyMap().available(nPlanet) ? 1 : 0);
}

static Variable GetSelectedPlanet(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(ctx.game.party().galaxyMap().selectedPlanet());
}

static Variable SoundObjectFadeAndStop(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oSound = getObject(args, 0, ctx);
    auto fSeconds = getFloat(args, 1);

    // Transform
    auto sound = dyn_cast<Sound>(oSound);

    // Execute
    if (sound) {
        sound->fadeAndStop(fSeconds);
    }
    return Variable::ofNull();
}

static Variable SetAreaFogColor(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oArea = getObject(args, 0, ctx);
    auto fRed = getFloat(args, 1);
    auto fGreen = getFloat(args, 2);
    auto fBlue = getFloat(args, 3);

    // Execute: colour components run 0.0 to 1.0.
    if (auto area = dyn_cast<Area>(oArea)) {
        area->setFogColor(glm::clamp(glm::vec3(fRed, fGreen, fBlue), 0.0f, 1.0f));
    }
    return Variable::ofNull();
}

static Variable ChangeItemCost(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sItem = getString(args, 0);
    auto fCostMultiplier = getFloat(args, 1);

<<<<<<< HEAD
    // Execute
    // The multiplier belongs to the template's base item, so it applies to
    // every item of that kind.
    auto uti = ctx.services.resource.gffs.get(sItem, resource::ResType::Uti);
    if (uti) {
        ctx.game.setBaseItemCostMultiplier(uti->getInt("BaseItem"), fCostMultiplier);
=======
    // Transform
    auto resRef = boost::to_lower_copy(sItem);

    // Execute
    // sItem is an item template: its base item's price multiplier is set,
    // for every item of that base item (K2 behaviour, c11_data.md).
    std::shared_ptr<resource::Gff> uti;
    try {
        uti = ctx.services.resource.gffs.get(resRef, resource::ResType::Uti);
    } catch (const std::exception &) {
        uti.reset();
    }
    if (uti) {
        ctx.game.party().setItemCostMultiplier(uti->getInt("BaseItem", -1), fCostMultiplier);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetIsLiveContentAvailable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPkg = getInt(args, 0);

    // Transform

    // Execute
    // The PC release has no downloadable content packages (c11_data.md).
    return Variable::ofInt(0);
}

static Variable ResetDialogState(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // Back to "no dialog": a world fade-in held for a conversation that the
    // OnDialog script chose not to start is released.
    ctx.game.resetDialogState();
    return Variable::ofNull();
}

// The good/evil value runs from 0, the dark side, to 100, the light side.
static constexpr int kMinGoodEvil = 0;
static constexpr int kMaxGoodEvil = 100;

static Variable SetGoodEvilValue(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    auto nAlignment = getInt(args, 1);

    // Execute: TSL writes the value alone; KotOR moves the alignment to it,
    // Pure Good or Evil powers following.
    if (!creature) {
        return Variable::ofNull();
    }
    if (ctx.game.isTSL()) {
        creature->setGoodEvil(std::clamp(nAlignment, kMinGoodEvil, kMaxGoodEvil));
    } else {
        creature->modifyAlignment(nAlignment - creature->goodEvil(), false);
=======
    auto oCreature = getObjectOrNull(args, 0, ctx);
    auto nAlignment = getInt(args, 1);

    // Execute: 0 (dark) to 100 (light); the creature clamps anything outside.
    if (auto creature = asCreature(oCreature)) {
        creature->setGoodEvil(nAlignment);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetIsPoisoned(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto object = getObject(args, 0, ctx);
    const auto *creature = dyn_cast<Creature>(object.get());
    return Variable::ofInt(creature && creature->activePoisonEffectId() != kUnassignedEffectId);
}

static Variable GetSpellTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto object = getObjectOrNull(args, 0, ctx);
    const auto target = object && isa<Creature>(object) ? object->spellScriptContext().activeTarget() : nullptr;
    return Variable::ofObject(target ? target->id() : script::kObjectInvalid);
=======
    // Load
    auto oObject = getObject(args, 0, ctx);

    // Execute: TRUE while a poison effect is on the object.
    return Variable::ofInt(oObject && oObject->hasEffect(EffectType::Poison) ? 1 : 0);
}

static Variable GetSpellTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto creature = asCreature(oCreature);
    return Variable::ofObject(creature ? creature->getAttemptedSpellTarget() : kObjectInvalid);
>>>>>>> coop/harness
}

static Variable SetSoloMode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto bActivate = getInt(args, 0);

    // Transform
    auto activate = static_cast<bool>(bActivate);

    // Execute
    ctx.game.party().setSoloMode(activate);
    if (!activate) {
        // TLK 37892: leaving solo mode takes the leader out of Stealth Mode.
        if (auto leader = ctx.game.party().getLeader()) {
            ctx.game.endStealth(*leader);
        }
    }
    return Variable::ofNull();
}

static Variable CancelPostDialogCharacterSwitch(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    ctx.game.cancelPostDialogCharacterSwitch();
=======
    // The PC keeps control after the conversation (K2 behaviour,
    // c11_data.md). Harmless when no switch back is pending.
    ctx.game.party().setPostDialogSwitchBack(0);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SetMaxHitPoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObject(args, 0, ctx);
    auto nMaxHP = getInt(args, 1);

    // Transform

    // Execute: the base maximum and the current hit points both become the
    // amount.
    oObject->setMaxHitPoints(nMaxHP);
    oObject->setCurrentHitPoints(nMaxHP);
    return Variable::ofNull();
}

static Variable NoClicksFor(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fDuration = getFloat(args, 0);

    // Execute
<<<<<<< HEAD
    if (fDuration > 0.0f) {
        ctx.game.markNoClickEvent(static_cast<uint32_t>(fDuration * 1000.0f));
    }
=======
    ctx.game.blockClicksFor(fDuration);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable HoldWorldFadeInForDialog(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    ctx.game.globalFade().holdForDialog();
    return Variable::ofNull();
}

static Variable ShipBuild(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(static_cast<int>(kShipBuild));
}

static Variable SurrenderRetainBuffs(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    surrenderCaller(ctx, true);
=======
    // Execute
    // As SurrenderToEnemies, keeping the effects the creatures made themselves.
    if (auto caller = dyn_cast<Creature>(getCaller(ctx))) {
        caller->surrender(/*retainOwnEffects=*/true);
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

// The next reports to the status summary, as many as given, are swallowed.
static Variable SuppressStatusSummaryEntry(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    ctx.game.statusSummary().suppress(getIntOrElse(args, 0, 1));
=======
    // Load
    auto nNumEntries = getIntOrElse(args, 0, 1);
    (void)nNumEntries;

    // Execute
    // intentionally stubbed: the engine shows no status-summary list whose entries could be hidden
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetCheatCode(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nCode = getInt(args, 0);

    // Transform

    // Execute
    return Variable::ofInt(0);
}

static Variable SetMusicVolume(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto fVolume = getFloatOrElse(args, 0, 1.0f);

    // Execute
    // Clamped to 0.0-1.0; scales the music from now on.
    ctx.game.setMusicVolume(fVolume);
    return Variable::ofNull();
}

static Variable CreateItemOnFloor(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sTemplate = getString(args, 0);
    auto lLocation = getLocationArgument(args, 1);
    auto bUseAppearAnimation = getIntOrElse(args, 2, 0);

    // Transform
    auto tmplt = boost::to_lower_copy(sTemplate);

    // Execute
    // An item lying in the current area at the location (c11_data.md).
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!area) {
        return Variable::ofObject(kObjectInvalid);
    }
    auto object = area->createObject(ObjectType::Item, tmplt, lLocation);
    return Variable::ofObject(getObjectIdOrInvalid(object));
}

static Variable SetAvailableNPCId(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto oidNPC = getObjectOrNull(args, 1, ctx);

    // Execute
    const RosterIdentity identity {RosterKind::Npc, nNPC};
    if (!oidNPC) {
        if (args[1].objectId == kObjectInvalid &&
            ctx.game.party().isRosterAvailable(identity)) {
            ctx.game.party().clearRosterCreature(identity);
        }
    } else {
        ctx.game.party().bindRosterCreature(identity, checkCreature(oidNPC));
    }
    return Variable::ofNull();
}

static Variable GetScriptParameter(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nIndex = getInt(args, 0);

    // Transform
    const Variable *param = nullptr;
    switch (nIndex) {
    case 1:
        param = ctx.execution.findArg(ArgKind::ScriptParam1);
        break;
    case 2:
        param = ctx.execution.findArg(ArgKind::ScriptParam2);
        break;
    case 3:
        param = ctx.execution.findArg(ArgKind::ScriptParam3);
        break;
    case 4:
        param = ctx.execution.findArg(ArgKind::ScriptParam4);
        break;
    case 5:
        param = ctx.execution.findArg(ArgKind::ScriptParam5);
        break;
    default:
        break;
    }

    // Execute
    return Variable::ofInt(param ? param->intValue : 0);
}

static Variable SetFadeUntilScript(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    ctx.game.globalFade().lockUntilScript();
    return Variable::ofNull();
}

static Variable GetItemComponent(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the party's pieces of crafting components.
    return Variable::ofInt(static_cast<int>(ctx.game.party().persistedState().itemComponent));
}

static Variable GetItemComponentPieceValue(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the credit value one piece stands for; the workbench counts one
    // piece per 20 credits of an item's cost (crafting::materialValue).
    return Variable::ofInt(20);
}

static Variable ShowChemicalUpgradeScreen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oCharacter = getObject(args, 0, ctx);
    (void)oCharacter;

    // Execute
    // intentionally stubbed: the chemical workbench screen is not wired to scripts
    return Variable::ofNull();
}

static Variable GetChemicals(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: the party's pieces of chemicals.
    return Variable::ofInt(static_cast<int>(ctx.game.party().persistedState().itemChemical));
}

static Variable GetChemicalPieceValue(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: as for components, one piece per 20 credits.
    return Variable::ofInt(20);
}

// K2: the Force points the power being cast cost its caster (the cost rule of
// c03_stats.md), as recorded when the cast began. 0 outside a cast, and for a
// cast that costs nothing.
static Variable GetSpellForcePointCost(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto caller = ctx.execution.findArg(ArgKind::Caller);
    const auto object = caller ? ctx.game.getObjectById(caller->objectId) : nullptr;
    return Variable::ofInt(object ? object->spellCastContext().forcePointCost : 0);
=======
    auto callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto spellArg = ctx.execution.findArg(ArgKind::SpellId);
    if (!callerArg || !spellArg) {
        return Variable::ofInt(0);
    }
    auto caller = asCreature(ctx.game.getObjectById(callerArg->objectId));
    auto spell = ctx.services.game.spells.get(static_cast<SpellType>(spellArg->intValue));
    if (!caller || !spell) {
        return Variable::ofInt(0);
    }
    // The cost recorded as the cast began; a cast this session did not see
    // begin (one loaded from a save) works it out again.
    return Variable::ofInt(caller->recordedSpellForcePointCost(spell->type).value_or(caller->forcePowerCost(*spell)));
>>>>>>> coop/harness
}

// Whether the creature owns the feat, learned or granted by an effect,
// whatever uses it has left.
static Variable GetFeatAcquired(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto feat = static_cast<FeatType>(getInt(args, 0));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    return Variable::ofInt(creature && creature->hasEffectiveFeat(feat));
=======
    // Load
    auto nFeat = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Execute (K2): the creature owns the feat, whether or not it has uses
    // left today.
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature && creature->attributes().hasFeat(static_cast<FeatType>(nFeat)) ? 1 : 0);
>>>>>>> coop/harness
}

// Whether any of the creature's classes knows the power, whatever it costs.
static Variable GetSpellAcquired(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto spell = static_cast<SpellType>(getInt(args, 0));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    return Variable::ofInt(creature && creature->attributes().hasSpell(spell));
=======
    // Load
    auto nSpell = getInt(args, 0);
    auto oCreature = getObjectOrCaller(args, 1, ctx);

    // Execute (K2): the creature knows the power, even if it cannot afford
    // it right now.
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature && creature->attributes().hasSpell(static_cast<SpellType>(nSpell)) ? 1 : 0);
>>>>>>> coop/harness
}

static Variable ShowSwoopUpgradeScreen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    // intentionally stubbed: the swoop upgrade screen is not wired to scripts
    return Variable::ofNull();
}

// Adds an existing feat to the creature's feats.
static Variable GrantFeat(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto feat = static_cast<FeatType>(getInt(args, 0));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    if (creature && ctx.services.game.feats.get(feat)) {
        creature->attributes().addFeat(feat);
=======
    // Load
    auto nFeat = getInt(args, 0);
    auto oCreature = getObjectOrNull(args, 1, ctx);

    // Execute: adds the feat to the creature outright, as a level-up pick would.
    if (auto creature = asCreature(oCreature)) {
        creature->attributes().addFeat(static_cast<FeatType>(nFeat));
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

// Teaches an existing power to the creature's last class. A player
// character learns it only when that class is a Jedi class.
static Variable GrantSpell(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto spell = static_cast<SpellType>(getInt(args, 0));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    if (!creature) {
        return Variable::ofNull();
    }
    auto &attributes = creature->attributes();
    const ClassType lastClass = attributes.getEffectiveClass();
    if (lastClass == ClassType::Invalid || !creature->canLearnPower(spell, lastClass)) {
        return Variable::ofNull();
    }
    attributes.addSpell(spell, lastClass);
=======
    // Load
    auto nSpell = getInt(args, 0);
    auto oCreature = getObjectOrNull(args, 1, ctx);

    // Execute: adds the Force power to the creature outright.
    if (auto creature = asCreature(oCreature)) {
        creature->attributes().addSpell(static_cast<SpellType>(nSpell));
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SpawnMine(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nMineType = getInt(args, 0);
    auto lPoint = getLocationArgument(args, 1);
    auto nDetectDCBase = getInt(args, 2);
    auto nDisarmDCBase = getInt(args, 3);
    auto oCreator = getObjectOrNull(args, 4, ctx);

<<<<<<< HEAD
    // Execute: the mine takes its creator's side, or is hostile without one.
    Faction faction = Faction::Hostile1;
    int ownerSkill = 0;
    if (auto creature = std::dynamic_pointer_cast<Creature>(oCreator)) {
        faction = creature->faction();
        ownerSkill = creature->getUnopposedSkillRank(SkillType::Demolitions);
    } else if (auto placeable = std::dynamic_pointer_cast<Placeable>(oCreator)) {
        faction = placeable->faction();
    }
    // A blank modifier adds nothing to the DC.
    const auto &row = ctx.game.trapType(nMineType);
    ctx.game.module()->area()->spawnMine(
        nMineType,
        lPoint->position(),
        oCreator,
        faction,
        row.detectDCMod.value_or(0) + nDetectDCBase,
        row.disarmDCMod.value_or(0) + nDisarmDCBase,
        ownerSkill);
=======
    // Execute: lays the mine of that traps.2da row at the location with the given DCs.
    auto creator = asCreature(oCreator);
    spawnMine(ctx.game, ctx.services, nMineType, lPoint->position(), creator ? creator->faction() : Faction::Hostile1,
              oCreator ? oCreator->id() : script::kObjectInvalid, nDetectDCBase, nDisarmDCBase);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SetFakeCombatState(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    const auto enable = getInt(args, 1);
    if (creature) {
        if (enable) {
            // Do not replace active real combat with a held indirect state.
            if (!creature->isInCombat() || creature->combatActivationType() != CombatActivation::Direct) {
                creature->setCombatState(true, CombatActivation::Indirect, true);
            }
        } else if (creature->combatActivationType() == CombatActivation::Indirect) {
            creature->setCombatState(false, CombatActivation::Indirect, false);
        }
=======
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nEnable = getInt(args, 1);

    // Execute: remembered on the object; nothing draws the combat stance from it yet.
    if (oObject) {
        oObject->setScriptSetting("FakeCombatState", nEnable != 0 ? 1 : 0);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetOwnerDemolitionsSkill(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Execute
    return visitTrap(oObject, Variable::ofInt(0), [](auto &trap) { return Variable::ofInt(trap.ownerDemolitionsSkill()); });
=======
    // Execute: the Demolitions skill of the creature that laid a mine or trap;
    // of the creature itself when given one; 0 when there is no such creature.
    std::shared_ptr<Creature> owner = asCreature(oObject);
    if (auto trigger = dyn_cast<Trigger>(oObject)) {
        owner = asCreature(ctx.game.getObjectById(trigger->trapCreatorId()));
    }
    return Variable::ofInt(owner ? owner->attributes().demolitions() : 0);
>>>>>>> coop/harness
}

static Variable SetOrientOnClick(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrCaller(args, 0, ctx);
    auto nState = getIntOrElse(args, 1, 1);

    // Execute: remembered on the creature; clicking it does not turn the player to face it yet.
    if (oCreature) {
        oCreature->setScriptSetting("OrientOnClick", nState != 0 ? 1 : 0);
    }
    return Variable::ofNull();
}

static Variable GetInfluence(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

<<<<<<< HEAD
    // Execute: an NPC outside the party's reads 0, and one whose influence
    // was never set reads -1.
    static constexpr int kNeverSetInfluence = -1;
    if (!Party::isNpcSlot(nNPC)) {
        return Variable::ofInt(0);
    }
    return Variable::ofInt(ctx.game.party().influence(nNPC).value_or(kNeverSetInfluence));
}

// Influence runs from 0 to 100.
static constexpr int kMinInfluence = 0;
static constexpr int kMaxInfluence = 100;

// A changed influence is reported on the status summary, and the companion,
// if it has a creature, takes up the alignment the influence gives.
static void reportInfluenceChange(const RoutineContext &ctx, int npc, bool gained) {
    ctx.game.submitStatusSummary(
        gained ? StatusSummaryCategory::InfluenceGained : StatusSummaryCategory::InfluenceLost, npc);
    if (auto companion = ctx.game.party().getAvailableMember(npc)) {
        companion->recomputeInfluenceAlignment();
    }
=======
    // Execute: the companion's influence over the player, 0-100; 0 for an unknown companion.
    return Variable::ofInt(ctx.game.party().influence(nNPC));
>>>>>>> coop/harness
}

static Variable SetInfluence(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto nInfluence = getInt(args, 1);

<<<<<<< HEAD
    // Transform
    const int influence = std::clamp(nInfluence, kMinInfluence, kMaxInfluence);

    // Execute: an NPC outside the party's reads 0 and keeps nothing, but a
    // change from 0 is still reported.
    Party &party = ctx.game.party();
    const bool slot = Party::isNpcSlot(nNPC);
    const auto previous = slot ? party.influence(nNPC) : std::optional<int>(0);
    if (slot) {
        party.setInfluence(nNPC, influence);
    }
    if (previous != influence) {
        reportInfluenceChange(ctx, nNPC, previous < influence);
    }
=======
    // Execute: clamped to 0-100.
    ctx.game.party().setInfluence(nNPC, nInfluence);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable ModifyInfluence(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto nModifier = getInt(args, 1);

<<<<<<< HEAD
    // Execute: influence never set starts from 50. An NPC outside the
    // party's reads 0 and keeps nothing, but a change from 0 is still
    // reported.
    static constexpr int kStartingInfluence = 50;
    Party &party = ctx.game.party();
    const bool slot = Party::isNpcSlot(nNPC);
    const int previous = slot ? party.influence(nNPC).value_or(kStartingInfluence) : 0;
    const int influence = std::clamp(previous + nModifier, kMinInfluence, kMaxInfluence);
    if (slot) {
        party.setInfluence(nNPC, influence);
    }
    if (previous != influence) {
        reportInfluenceChange(ctx, nNPC, nModifier > 0);
    }
=======
    // Execute: adds to the current influence, the total clamped to 0-100.
    ctx.game.party().setInfluence(nNPC, ctx.game.party().influence(nNPC) + nModifier);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetRacialSubType(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObjectOrNull(args, 0, ctx);

    // Execute: the creature's subrace (the value GetSubRace reports); 0 for anything else.
    auto creature = asCreature(oTarget);
    return Variable::ofInt(creature ? static_cast<int>(creature->subrace()) : 0);
}

// Number globals are signed 8-bit values. IncrementGlobalNumber and
// DecrementGlobalNumber are documented as failing with a warning when the
// resulting amount would leave that domain, so a rejected call leaves the stored
// value alone: it neither wraps nor clamps to the bound.
static constexpr int kMinGlobalNumber = -128;
static constexpr int kMaxGlobalNumber = 127;

// Add a signed delta to a named number global, rejecting a result outside the
// domain. Widened to 64-bit so that an extreme amount cannot overflow before the
// bounds check decides the call.
static void applyGlobalNumberDelta(
    const RoutineContext &ctx,
    const std::string &identifier,
    int64_t delta) {

    int64_t result = static_cast<int64_t>(ctx.game.getGlobalNumber(identifier)) + delta;
    if (result < kMinGlobalNumber || result > kMaxGlobalNumber) {
        debug(str(boost::format("Global number out of range: %s %d") % identifier % result),
              LogChannel::Script);
        return;
    }
    ctx.game.setGlobalNumber(identifier, static_cast<int>(result));
}

static Variable IncrementGlobalNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);
    auto nAmount = getInt(args, 1);

    // Transform

    // Execute
    applyGlobalNumberDelta(ctx, sIdentifier, nAmount);
    return Variable::ofNull();
}

static Variable DecrementGlobalNumber(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sIdentifier = getString(args, 0);
    auto nAmount = getInt(args, 1);

    // Transform

    // Execute
    // Negated as 64-bit: the amount may be the most negative int, which has no
    // positive counterpart in its own width.
    applyGlobalNumberDelta(ctx, sIdentifier, -static_cast<int64_t>(nAmount));
    return Variable::ofNull();
}

// A change to the player-made character's bonus Force points is reported in the
// status summary as maximum Force points gained or lost, with the new bonus.
static Variable SetBonusForcePoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    const int bonus = getInt(args, 1);
    if (!creature) {
        return Variable::ofNull();
    }
    const int previous = creature->bonusForcePoints();
    if (creature->isPlayerCreated() && previous != bonus) {
        ctx.game.submitStatusSummary(
            previous < bonus ? StatusSummaryCategory::MaxForcePointsGained : StatusSummaryCategory::MaxForcePointsLost,
            bonus);
    }
    creature->setBonusForcePoints(bonus);
=======
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);
    auto nBonusFP = getInt(args, 1);

    // Execute: the creature's bonus Force points, never below 0. They are kept
    // for GetBonusForcePoints and do not raise the maximum.
    if (oCreature) {
        oCreature->setScriptSetting("BonusForcePoints", std::max(0, nBonusFP));
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

// Added bonus Force points of the player-made character are reported in the status
// summary as maximum Force points gained, or lost for a negative amount.
static Variable AddBonusForcePoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    const int amount = getInt(args, 1);
    if (!creature) {
        return Variable::ofNull();
    }
    creature->setBonusForcePoints(creature->bonusForcePoints() + amount);
    if (creature->isPlayerCreated()) {
        ctx.game.submitStatusSummary(
            amount >= 0 ? StatusSummaryCategory::MaxForcePointsGained : StatusSummaryCategory::MaxForcePointsLost,
            amount);
=======
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);
    auto nBonusFP = getInt(args, 1);

    // Execute
    if (oCreature) {
        oCreature->setScriptSetting("BonusForcePoints", std::max(0, oCreature->scriptSetting("BonusForcePoints") + nBonusFP));
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetBonusForcePoints(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(creature ? creature->bonusForcePoints() : 0);
=======
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);

    // Execute: declared void in the game's script header yet read as a number by scripts, so the value is returned.
    return Variable::ofInt(oCreature ? oCreature->scriptSetting("BonusForcePoints") : 0);
>>>>>>> coop/harness
}

static Variable IsMoviePlaying(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    return Variable::ofInt(ctx.game.isMoviePlaying() ? 1 : 0);
}

static Variable QueueMovie(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto sMovie = getString(args, 0);
    auto nSkippable = getIntOrElse(args, 1, 1);

    // Execute
    ctx.game.queueMovie(boost::to_lower_copy(sMovie), nSkippable != 0);
    return Variable::ofNull();
}

static Variable PlayMovieQueue(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nAllowSkips = getIntOrElse(args, 0, 1);

    // Execute
    ctx.game.playMovieQueue(nAllowSkips != 0);
    return Variable::ofNull();
}

static Variable YavinHackDoorClose(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oDoor = getObjectOrNull(args, 0, ctx);

    // Transform
    auto door = std::dynamic_pointer_cast<Door>(oDoor);

    // Execute
    // Snaps the door shut with no close action or events (K2 behaviour,
    // c11_data.md); anything that is not a door is ignored.
    if (door) {
        door->snapClosed();
    }
    return Variable::ofNull();
}

static Variable IsStealthed(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oCreature = getObject(args, 0, ctx);

<<<<<<< HEAD
    // Transform

    // Execute
    const auto creature = dyn_cast<Creature>(oCreature);
    return Variable::ofInt(creature && creature->isStealthed());
=======
    // Execute: 1 while the creature is in Stealth Mode; 0 for anything that
    // is not a creature (eval/spec/stealth.md).
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature && creature->isStealthed() ? 1 : 0);
>>>>>>> coop/harness
}

static Variable IsMeditating(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oCreature = getObject(args, 0, ctx);
<<<<<<< HEAD

    // Transform
    auto creature = dyn_cast<Creature>(oCreature);

    // Execute
    return Variable::ofInt(static_cast<int>(
        creature && creature->combatStance() == CombatStance::Meditative));
=======
    (void)oCreature;

    // Execute
    // intentionally stubbed: the engine has no meditation stance for a creature to be in; always FALSE
    return Variable::ofInt(0);
>>>>>>> coop/harness
}

static Variable IsInTotalDefense(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oCreature = getObject(args, 0, ctx);
<<<<<<< HEAD

    // Transform
    auto creature = dyn_cast<Creature>(oCreature);

    // Execute
    return Variable::ofInt(static_cast<int>(creature && creature->isInTotalDefense()));
=======
    (void)oCreature;

    // Execute
    // intentionally stubbed: the engine has no total-defense stance for a creature to be in; always FALSE
    return Variable::ofInt(0);
>>>>>>> coop/harness
}

static Variable SetHealTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oidHealer = getObjectOrNull(args, 0, ctx);
    auto oidTarget = getObjectOrNull(args, 1, ctx);

<<<<<<< HEAD
    // Transform
    auto healer = oidHealer ? dyn_cast<Creature>(oidHealer) : nullptr;

    // Execute
    if (healer) {
        healer->setHealTarget(getObjectIdOrInvalid(oidTarget));
=======
    // Execute: remembers whom the healer is set to heal; no healer AI reads it yet.
    if (oidHealer) {
        oidHealer->setScriptSetting("HealTarget", static_cast<int>(oidTarget ? oidTarget->id() : script::kObjectInvalid));
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable GetHealTarget(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oidHealer = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Transform
    auto healer = oidHealer ? dyn_cast<Creature>(oidHealer) : nullptr;

    // Execute
    return Variable::ofObject(healer ? healer->healTarget() : kObjectInvalid);
=======
    // Execute: the object SetHealTarget set, invalid when it is gone or was never set.
    uint32_t id = oidHealer ? static_cast<uint32_t>(oidHealer->scriptSetting("HealTarget", static_cast<int>(script::kObjectInvalid)))
                            : script::kObjectInvalid;
    return Variable::ofObject(ctx.game.getObjectById(id) ? id : script::kObjectInvalid);
>>>>>>> coop/harness
}

static Variable GetRandomDestination(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);
    auto rangeLimit = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    auto creature = dyn_cast<Creature>(oCreature.get());
    auto area = ctx.game.module()->area();
    if (!creature || !area->isObjectResident(*creature)) {
        return Variable::ofVector(glm::vec3(0.0f));
    }
    // With a range of nothing the creature stays where it is.
    if (rangeLimit == 0) {
        return Variable::ofVector(creature->position());
    }
    return Variable::ofVector(area->randomDestination(*creature, rangeLimit));
=======
    // Execute: a walkable point within rangeLimit of the creature (a few tries),
    // the creature's own position when none is found.
    auto creature = asCreature(oCreature);
    if (!creature) {
        return Variable::ofVector(glm::vec3(0.0f));
    }
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (area && rangeLimit > 0) {
        for (int attempt = 0; attempt < 8; ++attempt) {
            float angle = randomFloat(0.0f, 6.28318531f);
            float distance = randomFloat(0.0f, static_cast<float>(rangeLimit));
            glm::vec3 candidate(creature->position() + glm::vec3(portable::cosf(angle) * distance, portable::sinf(angle) * distance, 0.0f));
            if (auto landed = area->walkablePointAt(candidate)) {
                return Variable::ofVector(*landed);
            }
        }
    }
    return Variable::ofVector(creature->position());
>>>>>>> coop/harness
}

static Variable IsFormActive(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto creature = getCreatureOrNull(args, 0, ctx);
    auto nFormID = getInt(args, 1);

<<<<<<< HEAD
    // Transform
    auto form = static_cast<CombatForm>(nFormID);

    // Execute
    if (!creature || creature->currentForm() != form) {
        return Variable::ofInt(0);
    }
    if (!isSaberForm(form)) {
        return Variable::ofInt(1);
    }

    auto weapon = creature->getEquippedItem(InventorySlots::rightWeapon);
    return Variable::ofInt(
        static_cast<int>(weapon && weapon->isLightsaber()));
=======
    // Execute (K2): the creature's active form is nFormID, and for a
    // lightsaber form it wields a lightsaber.
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature && forms::isInEffect(creature->activeForm(), nFormID, creature->wieldsLightsaber()) ? 1 : 0);
>>>>>>> coop/harness
}

static Variable GetSpellFormMask(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nSpellID = getInt(args, 0);

<<<<<<< HEAD
    // Transform
    auto spell = ctx.services.game.spells.get(
        static_cast<SpellType>(nSpellID));

    // Execute
    return Variable::ofInt(spell ? static_cast<int>(spell->formMask) : 0);
}

static Variable GetSpellBaseForcePointCost(const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto spell = ctx.services.game.spells.get(static_cast<SpellType>(getInt(args, 0)));
    return Variable::ofInt(spell ? spell->forcePointCost : 0);
=======
    // Execute (K2): spells.2da formmask, the forms a power works with.
    auto spells = ctx.services.resource.twoDas.get("spells");
    if (!spells || nSpellID < 0 || nSpellID >= spells->getRowCount()) {
        return Variable::ofInt(0);
    }
    return Variable::ofInt(static_cast<int>(spells->getHexInt(nSpellID, "formmask", 0)));
}

static Variable GetSpellBaseForcePointCost(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nSpellID = getInt(args, 0);

    // Execute (K2): spells.2da forcepoints, before any modifier.
    auto spell = ctx.services.game.spells.get(static_cast<SpellType>(nSpellID));
    return Variable::ofInt(spell ? spell->forcePoints : 0);
>>>>>>> coop/harness
}

static Variable SetKeepStealthInDialog(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nStealthState = getInt(args, 0);

<<<<<<< HEAD
    // Transform

    // Execute
    ctx.game.setKeepStealthInDialog(nStealthState != 0);
=======
    // Execute: kept on the module, read when a conversation starts
    // (Game::endStealthForConversation). Not saved, as the routine says.
    if (auto module = ctx.game.module()) {
        module->setScriptSetting("KeepStealthInDialog", nStealthState);
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable HasLineOfSight(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto vSource = getVector(args, 0);
    auto vTarget = getVector(args, 1);
    auto oSource = getObjectOrNull(args, 2, ctx);
    auto oTarget = getObjectOrNull(args, 3, ctx);

<<<<<<< HEAD
    // Execute
    // The line is tested in the caller's area, so only an area, a creature, a
    // door or a placeable can ask. The source and target never block it.
    const Variable *callerArg = ctx.execution.findArg(ArgKind::Caller);
    auto caller = callerArg ? ctx.game.getObjectById(callerArg->objectId) : nullptr;
    if (!caller || !(isa<Area>(caller) || isa<Creature>(caller) || isa<Door>(caller) || isa<Placeable>(caller))) {
        return Variable::ofInt(0);
    }
    bool clear = ctx.game.module()->area()->isEyeLineClear(vSource, vTarget, getOptionalObject(oSource), getOptionalObject(oTarget));
    return Variable::ofInt(static_cast<int>(clear));
=======
    // Execute: whether anything but the two given objects blocks the line between the points.
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    return Variable::ofInt(!area || area->hasLineOfSightBetween(vSource, vTarget, oSource.get(), oTarget.get()) ? 1 : 0);
>>>>>>> coop/harness
}

static Variable ShowDemoScreen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto sTexture = getString(args, 0);
    auto nTimeout = getInt(args, 1);
    auto nDisplayString = getInt(args, 2);
    auto nDisplayX = getInt(args, 3);
    auto nDisplayY = getInt(args, 4);
    (void)sTexture;
    (void)nTimeout;
    (void)nDisplayString;
    (void)nDisplayX;
    (void)nDisplayY;

    // Execute
    // intentionally stubbed: there is no demo/attract screen; reports it was not shown (0)
    return Variable::ofInt(0);
}

static Variable ForceHeartbeat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Execute
    if (auto creature = std::dynamic_pointer_cast<Creature>(oCreature)) {
        creature->forceHeartbeat();
=======
    // Execute: runs the object's OnHeartbeat script now, off the regular beat.
    if (oCreature && !oCreature->getOnHeartbeat().empty()) {
        ctx.game.scriptRunner().run(oCreature->getOnHeartbeat(), oCreature->id());
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable IsRunning(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);

    // Execute
    return Variable::ofInt(creature && creature->isRunning());
=======
    auto oCreature = getObjectOrNull(args, 0, ctx);

    // Execute
    auto creature = asCreature(oCreature);
    return Variable::ofInt(creature && creature->movementType() == Creature::MovementType::Run ? 1 : 0);
>>>>>>> coop/harness
}

static Variable SetForfeitConditions(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nForfeitFlags = getInt(args, 0);

<<<<<<< HEAD
    // Execute
    ctx.game.party().setForfeitConditions(nForfeitFlags);
=======
    // Execute: kept on the module; the engine's duels do not check forfeit rules yet.
    if (auto module = ctx.game.module()) {
        module->setScriptSetting("ForfeitConditions", nForfeitFlags);
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetLastForfeitViolation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    return Variable::ofInt(ctx.game.party().lastForfeitViolation());
}

static Variable modifySavingThrowBonus(
    SavingThrow save, const std::vector<Variable> &args, const RoutineContext &ctx) {
    const auto creature = getCreatureOrNull(args, 0, ctx);
    const int delta = getInt(args, 1);
    if (creature) {
        creature->modifySavingThrowBonus(save, delta);
    }
    return Variable::ofNull();
}

static Variable ModifyReflexSavingThrowBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return modifySavingThrowBonus(SavingThrow::Reflex, args, ctx);
}

static Variable ModifyFortitudeSavingThrowBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return modifySavingThrowBonus(SavingThrow::Fortitude, args, ctx);
}

static Variable ModifyWillSavingThrowBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    return modifySavingThrowBonus(SavingThrow::Will, args, ctx);
=======
    // intentionally stubbed: no duel checks the forfeit conditions, so none is ever violated; answers 0
    return Variable::ofInt(0);
}

static Variable ModifyReflexSavingThrowBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto aObject = getObjectOrNull(args, 0, ctx);
    auto aModValue = getInt(args, 1);

    // Execute: changes the creature's base reflex save (never below 0); it adds to the saves its classes grant.
    if (auto creature = asCreature(aObject)) {
        creature->attributes().modifyBaseSavingThrow(1, aModValue);
    }
    return Variable::ofNull();
}

static Variable ModifyFortitudeSavingThrowBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto aObject = getObjectOrNull(args, 0, ctx);
    auto aModValue = getInt(args, 1);

    // Execute: changes the creature's base fortitude save (never below 0); it adds to the saves its classes grant.
    if (auto creature = asCreature(aObject)) {
        creature->attributes().modifyBaseSavingThrow(0, aModValue);
    }
    return Variable::ofNull();
}

static Variable ModifyWillSavingThrowBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto aObject = getObjectOrNull(args, 0, ctx);
    auto aModValue = getInt(args, 1);

    // Execute: changes the creature's base will save (never below 0); it adds to the saves its classes grant.
    if (auto creature = asCreature(aObject)) {
        creature->attributes().modifyBaseSavingThrow(2, aModValue);
    }
    return Variable::ofNull();
>>>>>>> coop/harness
}

static Variable GetScriptStringParameter(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    const Variable *param = ctx.execution.findArg(ArgKind::ScriptStringParam);
    return Variable::ofString(param ? param->strValue : "");
}

static Variable GetObjectPersonalSpace(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto aObject = getObjectOrNull(args, 0, ctx);

    // Execute: a creature's personal space (appearance.2da) in metres; 0 for anything else.
    auto creature = asCreature(aObject);
    return Variable::ofFloat(creature ? creature->creaturePersonalSpace() : 0.0f);
}

static Variable AdjustCreatureAttributes(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    auto nAttribute = getInt(args, 1);
    auto nAmount = getInt(args, 2);

    // Execute
    // Only creatures and the six abilities are adjusted; anything else is ignored.
    if (!creature || nAttribute < static_cast<int>(Ability::Strength) || nAttribute > static_cast<int>(Ability::Charisma)) {
        return Variable::ofNull();
    }
    creature->adjustBaseAbilityScore(static_cast<Ability>(nAttribute), nAmount);
=======
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nAttribute = getInt(args, 1);
    auto nAmount = getInt(args, 2);

    // Execute: changes an ability score (ABILITY_*) by nAmount, keeping it between 1 and 255.
    auto creature = asCreature(oObject);
    if (creature && nAttribute >= 0 && nAttribute < 6) {
        auto ability = static_cast<Ability>(nAttribute);
        creature->attributes().setAbilityScore(ability, std::clamp(creature->attributes().getAbilityScore(ability) + nAmount, 1, 255));
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SetCreatureAILevel(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);
    auto nPriority = getInt(args, 1);

    // Execute
    if (creature) {
        creature->setScriptAILevel(nPriority);
=======
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nPriority = getInt(args, 1);

    // Execute: kept on the creature; the AI does not consult a script-set level yet.
    if (oObject) {
        oObject->setScriptSetting("AILevel", nPriority);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable ResetCreatureAILevel(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto creature = getCreatureOrNull(args, 0, ctx);

    // Execute
    if (creature) {
        creature->resetScriptAILevel();
=======
    auto oObject = getObjectOrNull(args, 0, ctx);

    // Execute: back to no script-set level (-1).
    if (oObject) {
        oObject->setScriptSetting("AILevel", -1);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable AddAvailablePUPByTemplate(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPUP = getInt(args, 0);
    auto sTemplate = getString(args, 1);

    auto tmplt = boost::to_lower_copy(sTemplate);

    // Execute
    return Variable::ofInt(ctx.game.party().addAvailableRosterRecord(
        {RosterKind::Puppet, nPUP}, tmplt));
}

static Variable AddAvailablePUPByObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPUP = getInt(args, 0);
    auto oPuppet = getObject(args, 1, ctx);

    auto creature = checkCreature(oPuppet);

    // Execute
    return Variable::ofInt(ctx.game.party().addAvailableRosterRecord(
        {RosterKind::Puppet, nPUP}, creature));
}

static Variable AssignPUP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPUP = getInt(args, 0);
    auto nNPC = getInt(args, 1);

    // Execute
    return Variable::ofInt(ctx.game.party().assignPuppet(nPUP, nNPC));
}

static Variable SpawnAvailablePUP(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPUP = getInt(args, 0);
    auto lLocation = getLocationArgument(args, 1);

    // Execute
    auto puppet = ctx.game.party().getAvailablePuppet(nPUP, true);
    auto module = ctx.game.module();
    auto area = module ? module->area() : nullptr;
    if (!puppet || !area) {
        return Variable::ofObject(kObjectInvalid);
    }
    puppet->setPuppet(true);
    // A spawned puppet drops its actions, commandable or not.
    puppet->clearAllActions(true, true);
    puppet->setPosition(area->partySpawnPosition(lLocation->position(), *puppet));
    puppet->setFacing(objectFacingFromScript(lLocation->facing()));
    area->landObject(*puppet);
    const bool alreadyResident = std::find(
        area->objects().begin(), area->objects().end(), puppet) !=
        area->objects().end();
    if (!alreadyResident) {
        area->add(puppet);
    } else if (!puppet->isDead()) {
        // One already standing here leaves the area and comes back, which
        // the area hears as an exit.
        area->signalExited(*puppet);
    }
    return Variable::ofObject(puppet->id());
}

static Variable AddPartyPuppet(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPUP = getInt(args, 0);
    auto oidCreature = getObject(args, 1, ctx);

    auto creature = checkCreature(oidCreature);

    // Execute
    return Variable::ofInt(ctx.game.party().addPuppet(nPUP, creature));
}

static Variable GetPUPOwner(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPUP = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto creature = dyn_cast<Creature>(oPUP);
    auto owner = creature ? ctx.game.party().puppetOwner(*creature) : nullptr;
    return Variable::ofObject(getObjectIdOrInvalid(owner));
}

static Variable GetIsPuppet(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPUP = getObjectOrCaller(args, 0, ctx);

    // Execute
    auto creature = dyn_cast<Creature>(oPUP);
    return Variable::ofInt(creature && creature->isPuppet());
}

static Variable GetIsPartyLeader(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
<<<<<<< HEAD
    auto oCharacter = getObjectOrNull(args, 0, ctx);

    // Execute
    // Anything but the creature under the player's control, the party's
    // first member, is not the leader.
    return Variable::ofInt(oCharacter && oCharacter == ctx.game.party().getLeader() ? 1 : 0);
=======
    auto oCharacter = getObjectOrCaller(args, 0, ctx);

    // Execute (co-op: as GetPartyMemberByIndex(0))
    auto leader = ctx.game.party().getMember(coopcontrol::scriptPartyIndex(0, scriptEventLeaderIndex(ctx)));
    return Variable::ofInt(oCharacter && leader && leader->id() == oCharacter->id() ? 1 : 0);
>>>>>>> coop/harness
}

static Variable GetPartyLeader(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute (co-op: as GetPartyMemberByIndex(0))
    auto leader = ctx.game.party().getMember(coopcontrol::scriptPartyIndex(0, scriptEventLeaderIndex(ctx)));
    return Variable::ofObject(getObjectIdOrInvalid(leader));
}

static Variable RemoveNPCFromPartyToBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);

    // Transform
    if (nNPC < 0 || nNPC >= static_cast<int>(Party::kK2NpcCount)) {
        return Variable::ofInt(0);
    }

    // Execute
    Party &party = ctx.game.party();
    const bool wasControlled = party.controlledNpc() == nNPC;
    // The companion leaves the party as RemovePartyMember removes it, then
    // its creature is taken out of the world, unless it is still travelling
    // with the party as a follower. Nothing else follows: a controlled
    // companion taken out this way leaves no one under control.
    party.removeMember(nNPC);
    if (!wasControlled && party.isFollower(nNPC)) {
        return Variable::ofInt(0);
    }
    return Variable::ofInt(static_cast<int>(ctx.game.killRosterCreature({RosterKind::Npc, nNPC})));
}

static Variable CreatureFlourishWeapon(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oObject = getObject(args, 0, ctx);
<<<<<<< HEAD

    // Execute
    if (auto creature = dyn_cast<Creature>(oObject)) {
        creature->flourishWeapons(false);
    }

=======
    (void)oObject;

    // Execute
    // intentionally stubbed: the flourish animation is not documented and no animation set names it
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable ChangeObjectAppearance(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObjectToChange = getObjectOrNull(args, 0, ctx);
    auto nAppearance = getInt(args, 1);

<<<<<<< HEAD
    // Execute
    if (auto creature = dyn_cast<Creature>(oObjectToChange)) {
        creature->changeAppearance(nAppearance);
    }

=======
    // Execute: a creature takes the appearance.2da row and rebuilds its model; other objects keep theirs.
    if (auto creature = asCreature(oObjectToChange)) {
        creature->setAppearance(nAppearance);
        creature->loadAppearance();
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable GetIsXBox(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute: this engine runs on PCs only.
    return Variable::ofInt(0);
}

static Variable PlayOverlayAnimation(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oTarget = getObject(args, 0, ctx);
    auto nAnimation = getInt(args, 1);

    // Transform
    auto target = checkCreature(oTarget);
    auto animation = static_cast<AnimationType>(nAnimation);

    // Execute
    // As nwscript describes it: plays on the creature even while it is moving,
    // and places no action on the queue.
    target->playOverlayAnimation(animation);
    return Variable::ofNull();
}

// Every song of the main menu's music list becomes available, in the
// configuration rather than the saved game.
static Variable UnlockAllSongs(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
<<<<<<< HEAD
    saveUnlockedPlanetSongs(ctx.game.options().game.configurationPath, kAllPlanetSongs);
=======
    // intentionally stubbed: the engine keeps no list of unlocked songs to fill
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable DisableMap(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nFlag = getIntOrElse(args, 0, 0);

    // Execute: the party's PT_DISABLEMAP flag.
    ctx.game.party().setMapDisabled(nFlag != 0);
    return Variable::ofNull();
}

static Variable DetonateMine(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oMine = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Execute: the mine is removed without running any script.
    if (auto trigger = std::dynamic_pointer_cast<Trigger>(oMine)) {
        ctx.game.module()->area()->destroyObject(*trigger);
=======
    // Execute: sets the mine off with no victim, so its trap script runs once; a one-shot mine is spent.
    if (auto trigger = dyn_cast<Trigger>(oMine)) {
        trigger->fireTrap(script::kObjectInvalid);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable DisableHealthRegen(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nFlag = getIntOrElse(args, 0, 0);

<<<<<<< HEAD
    // Transform

    ctx.game.party().setHealthRegenerationDisabled(nFlag != 0);
=======
    // Execute: PT_DISABLEREGEN (eval/spec/regeneration.md)
    ctx.game.party().setRegenerationDisabled(nFlag != 0);
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable SetCurrentForm(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto creature = getCreatureOrNull(args, 0, ctx);
    auto nFormID = getInt(args, 1);

<<<<<<< HEAD
    // Transform
    auto formSpell = static_cast<SpellType>(nFormID);

    // Execute
    if (creature && creature->attributes().hasSpell(formSpell)) {
        creature->setCurrentForm(static_cast<CombatForm>(nFormID));
=======
    // Execute (K2): a form the creature knows becomes its active form.
    auto creature = asCreature(oCreature);
    if (creature && forms::isForm(nFormID) && creature->attributes().hasSpell(static_cast<SpellType>(nFormID))) {
        creature->setActiveForm(nFormID);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable SetDisableTransit(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nFlag = getIntOrElse(args, 0, 0);

    // Execute: kept on the module; the engine's area transitions do not consult it yet.
    if (auto module = ctx.game.module()) {
        module->setScriptSetting("DisableTransit", nFlag != 0 ? 1 : 0);
    }
    return Variable::ofNull();
}

static Variable SetInputClass(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto nClass = getInt(args, 0);
    (void)nClass;

    // Execute
    // intentionally stubbed: the engine has one input scheme (no controller or mouse input classes to switch between)
    return Variable::ofNull();
}

static Variable SetForceAlwaysUpdate(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nFlag = getInt(args, 1);

<<<<<<< HEAD
    oObject->setForceAlwaysUpdate(nFlag);
=======
    // Execute: kept on the object; the engine updates every object of the area every tick anyway.
    if (oObject) {
        oObject->setScriptSetting("ForceAlwaysUpdate", nFlag != 0 ? 1 : 0);
    }
>>>>>>> coop/harness
    return Variable::ofNull();
}

static Variable EnableRain(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nFlag = getInt(args, 0);

    // Execute: kept on the area; the renderer draws no rain yet.
    auto module = ctx.game.module();
    if (auto area = module ? module->area() : nullptr) {
        area->setScriptSetting("RainEnabled", nFlag != 0 ? 1 : 0);
    }
    return Variable::ofNull();
}

static Variable DisplayMessageBox(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nStrRef = getInt(args, 0);
    auto sIcon = getStringOrElse(args, 1, "");
    (void)sIcon; // the popup has no icon slot

    // Execute: the string in a popup the player confirms.
    ctx.game.showMessageBox(ctx.services.resource.strings.getText(nStrRef));
    return Variable::ofNull();
}

static Variable DisplayDatapad(const std::vector<Variable> &args, const RoutineContext &ctx) {
    auto oDatapad = getObject(args, 0, ctx);
    (void)oDatapad;

    // Execute
    // intentionally stubbed: the engine has no datapad reader screen
    return Variable::ofNull();
}

static Variable RemoveHeartbeat(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oPlaceable = getObject(args, 0, ctx);

    // Transform

    // Execute
    // Only a placeable's heartbeat script is dropped, and it stays dropped: no
    // routine can assign an event script back. A heartbeat that removes its
    // own script still runs to completion.
    if (isa<Placeable>(oPlaceable.get())) {
        oPlaceable->clearOnHeartbeat();
    }
    return Variable::ofNull();
}

static Variable RemoveEffectByID(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto object = getObjectOrNull(args, 0, ctx);
    EffectInstance selector;
    selector.setIntegerParameter(0, getInt(args, 1));
    if (object) {
        object->queueScriptEffectRemoval(ScriptEffectRemovalMatch::Integer0, selector);
=======
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);
    auto nEffectID = getInt(args, 1);

    // Execute: removes the effects carrying that exposed effect id (the id an
    // effect value read back from a save or the effect list reports).
    if (oCreature && nEffectID > 0) {
        oCreature->removeEffectsById(static_cast<EffectId>(nEffectID));
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable RemoveEffectByExactMatch(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    auto object = getObjectOrNull(args, 0, ctx);
    const auto value = getEffect(args, 1)->saveFacingInstance();
    if (object) {
        object->queueScriptEffectRemoval(ScriptEffectRemovalMatch::TypeAndFirstTwoIntegers, value);
=======
    // Load
    auto oCreature = getObject(args, 0, ctx);
    auto eEffect = getEffect(args, 1);

    // Execute: an effect value is the applied instance itself, so the exact
    // match is that instance; same as RemoveEffect.
    if (!oCreature || !eEffect) {
        return Variable::ofNull();
    }
    if (auto saved = std::dynamic_pointer_cast<SavedEffectValue>(eEffect);
        saved && saved->instance().hasStableId()) {
        oCreature->removeEffectsById(saved->instance().id);
    } else {
        oCreature->removeEffect(eEffect);
>>>>>>> coop/harness
    }
    return Variable::ofNull();
}

static Variable AdjustCreatureSkills(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto nSkill = getInt(args, 1);
    auto nAmount = getInt(args, 2);

    // Execute: changes the ranks in a skill (SKILL_*) by nAmount, never below 0.
    auto creature = asCreature(oObject);
    if (creature && nSkill >= 0 && nSkill < 8) {
        auto skill = static_cast<SkillType>(nSkill);
        creature->attributes().setSkillRank(skill, std::max(0, creature->attributes().getSkillRank(skill) + nAmount));
    }
    return Variable::ofNull();
}

static Variable GetSkillRankBase(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    const auto skill = static_cast<SkillType>(getInt(args, 0));
    const auto creature = getCreatureOrNull(args, 1, ctx);
    return Variable::ofInt(creature ? creature->getUnopposedSkillRank(skill, true) : -1);
=======
    // Load
    auto nSkill = getInt(args, 0);
    auto oObject = getObjectOrCaller(args, 1, ctx);

    // Execute: the ranks the creature has bought, without ability modifier or effects; 0 for anything else.
    auto creature = asCreature(oObject);
    return Variable::ofInt(creature ? creature->attributes().getSkillRank(static_cast<SkillType>(nSkill)) : 0);
>>>>>>> coop/harness
}

static Variable EnableRendering(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oObject = getObjectOrNull(args, 0, ctx);
    auto bEnable = getInt(args, 1);

    // Execute: shows or hides the object's model.
    if (oObject) {
        oObject->setVisible(bEnable != 0);
    }
    return Variable::ofNull();
}

static Variable GetCombatActionsPending(const std::vector<Variable> &args, const RoutineContext &ctx) {
<<<<<<< HEAD
    // Only creatures have combat actions; anything else answers 0.
    auto creature = getCreatureOrNull(args, 0, ctx);
    return Variable::ofInt(creature && creature->hasOrdinaryActionsPending() ? 1 : 0);
=======
    // Load
    auto oCreature = getObjectOrNull(args, 0, ctx);

    // Execute: how many attack and spell actions wait in the creature's queue, the one running included.
    int pending = 0;
    if (oCreature) {
        for (const auto &action : oCreature->actions()) {
            if (action->type() == ActionType::AttackObject || action->type() == ActionType::CastSpell ||
                action->type() == ActionType::ItemCastSpell) {
                ++pending;
            }
        }
    }
    return Variable::ofInt(pending);
>>>>>>> coop/harness
}

static Variable SaveNPCByObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nNPC = getInt(args, 0);
    auto oidCharacter = getObject(args, 1, ctx);

    auto creature = checkCreature(oidCharacter);

    // Execute
    creature->clearAllActions();
    ctx.game.saveRosterState({RosterKind::Npc, nNPC}, *creature);
    return Variable::ofNull();
}

static Variable SavePUPByObject(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto nPUP = getInt(args, 0);
    auto oidPuppet = getObject(args, 1, ctx);

    auto creature = checkCreature(oidPuppet);

    // Execute
    creature->clearAllActions();
    ctx.game.saveRosterState({RosterKind::Puppet, nPUP}, *creature);
    return Variable::ofNull();
}

static Variable GetIsPlayerMadeCharacter(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Load
    auto oidCharacter = getObjectOrNull(args, 0, ctx);

<<<<<<< HEAD
    // Execute
    // Anything but a creature reads as not player-made.
    auto creature = std::dynamic_pointer_cast<Creature>(oidCharacter);
    return Variable::ofInt(creature && creature->isPlayerCreated() ? 1 : 0);
=======
    // Execute: the player character, the one the player built; companions are authored.
    auto player = ctx.game.party().player();
    return Variable::ofInt(oidCharacter && player && player->id() == oidCharacter->id() ? 1 : 0);
>>>>>>> coop/harness
}

static Variable RebuildPartyTable(const std::vector<Variable> &args, const RoutineContext &ctx) {
    // Execute
    const auto &area = *ctx.game.module()->area();

    // Each available companion slot takes the creature standing in the area
    // with the companion's tag, and the puppet slot the one tagged "remote".
    auto &party = ctx.game.party();
    for (int slot = 0; slot < static_cast<int>(Party::kK2NpcCount); ++slot) {
        if (party.isMemberAvailable(slot)) {
            party.bindPlacedCompanion(slot, area);
        }
    }
    if (party.isRosterAvailable({RosterKind::Puppet, 0})) {
        for (const auto &object : area.objects()) {
            if (object->type() == ObjectType::Creature && boost::iequals(object->tag(), "remote")) {
                party.bindRosterCreature({RosterKind::Puppet, 0}, std::static_pointer_cast<Creature>(object));
                break;
            }
        }
    }
    return Variable::ofNull();
}

void Routines::registerMainKotorRoutines() {
    insert(0, "Random", R_INT, {R_INT}, &Random);
    insert(1, "PrintString", R_VOID, {R_STRING}, &PrintString);
    insert(2, "PrintFloat", R_VOID, {R_FLOAT, R_INT, R_INT}, &PrintFloat);
    insert(3, "FloatToString", R_STRING, {R_FLOAT, R_INT, R_INT}, &FloatToString);
    insert(4, "PrintInteger", R_VOID, {R_INT}, &PrintInteger);
    insert(5, "PrintObject", R_VOID, {R_OBJECT}, &PrintObject);
    insert(6, "AssignCommand", R_VOID, {R_OBJECT, R_ACTION}, &AssignCommand);
    insert(7, "DelayCommand", R_VOID, {R_FLOAT, R_ACTION}, &DelayCommand);
    insert(8, "ExecuteScript", R_VOID, {R_STRING, R_OBJECT, R_INT}, &ExecuteScript);
    insert(9, "ClearAllActions", R_VOID, {}, &ClearAllActions);
    insert(10, "SetFacing", R_VOID, {R_FLOAT}, &SetFacing);
    insert(11, "SwitchPlayerCharacter", R_INT, {R_INT}, &SwitchPlayerCharacter);
    insert(12, "SetTime", R_VOID, {R_INT, R_INT, R_INT, R_INT}, &SetTime);
    insert(13, "SetPartyLeader", R_INT, {R_INT}, &SetPartyLeader);
    insert(14, "SetAreaUnescapable", R_VOID, {R_INT}, &SetAreaUnescapable);
    insert(15, "GetAreaUnescapable", R_INT, {}, &GetAreaUnescapable);
    insert(16, "GetTimeHour", R_INT, {}, &GetTimeHour);
    insert(17, "GetTimeMinute", R_INT, {}, &GetTimeMinute);
    insert(18, "GetTimeSecond", R_INT, {}, &GetTimeSecond);
    insert(19, "GetTimeMillisecond", R_INT, {}, &GetTimeMillisecond);
    insert(24, "GetArea", R_OBJECT, {R_OBJECT}, &GetArea);
    insert(25, "GetEnteringObject", R_OBJECT, {}, &GetEnteringObject);
    insert(26, "GetExitingObject", R_OBJECT, {}, &GetExitingObject);
    insert(27, "GetPosition", R_VECTOR, {R_OBJECT}, &GetPosition);
    insert(28, "GetFacing", R_FLOAT, {R_OBJECT}, &GetFacing);
    insert(29, "GetItemPossessor", R_OBJECT, {R_OBJECT}, &GetItemPossessor);
    insert(30, "GetItemPossessedBy", R_OBJECT, {R_OBJECT, R_STRING}, &GetItemPossessedBy);
    insert(31, "CreateItemOnObject", R_OBJECT, {R_STRING, R_OBJECT, R_INT}, &CreateItemOnObject);
    insert(36, "GetLastAttacker", R_OBJECT, {R_OBJECT}, &GetLastAttacker);
    insert(38, "GetNearestCreature", R_OBJECT, {R_INT, R_INT, R_OBJECT, R_INT, R_INT, R_INT, R_INT, R_INT}, &GetNearestCreature);
    insert(41, "GetDistanceToObject", R_FLOAT, {R_OBJECT}, &GetDistanceToObject);
    insert(42, "GetIsObjectValid", R_INT, {R_OBJECT}, &GetIsObjectValid);
    insert(45, "SetCameraFacing", R_VOID, {R_FLOAT}, &SetCameraFacing);
    insert(46, "PlaySound", R_VOID, {R_STRING}, &PlaySound);
    insert(47, "GetSpellTargetObject", R_OBJECT, {}, &GetSpellTargetObject);
    insert(49, "GetCurrentHitPoints", R_INT, {R_OBJECT}, &GetCurrentHitPoints);
    insert(50, "GetMaxHitPoints", R_INT, {R_OBJECT}, &GetMaxHitPoints);
    insert(52, "GetLastItemEquipped", R_OBJECT, {}, &GetLastItemEquipped);
    insert(53, "GetSubScreenID", R_INT, {}, &GetSubScreenID);
    insert(54, "CancelCombat", R_VOID, {R_OBJECT, R_INT}, &CancelCombat);
    insert(55, "GetCurrentForcePoints", R_INT, {R_OBJECT}, &GetCurrentForcePoints);
    insert(56, "GetMaxForcePoints", R_INT, {R_OBJECT}, &GetMaxForcePoints);
    insert(57, "PauseGame", R_VOID, {R_INT}, &PauseGame);
    insert(58, "SetPlayerRestrictMode", R_VOID, {R_INT}, &SetPlayerRestrictMode);
    insert(59, "GetStringLength", R_INT, {R_STRING}, &GetStringLength);
    insert(60, "GetStringUpperCase", R_STRING, {R_STRING}, &GetStringUpperCase);
    insert(61, "GetStringLowerCase", R_STRING, {R_STRING}, &GetStringLowerCase);
    insert(62, "GetStringRight", R_STRING, {R_STRING, R_INT}, &GetStringRight);
    insert(63, "GetStringLeft", R_STRING, {R_STRING, R_INT}, &GetStringLeft);
    insert(64, "InsertString", R_STRING, {R_STRING, R_STRING, R_INT}, &InsertString);
    insert(65, "GetSubString", R_STRING, {R_STRING, R_INT, R_INT}, &GetSubString);
    insert(66, "FindSubString", R_INT, {R_STRING, R_STRING}, &FindSubString);
    insert(67, "fabs", R_FLOAT, {R_FLOAT}, &fabs);
    insert(68, "cos", R_FLOAT, {R_FLOAT}, &cos);
    insert(69, "sin", R_FLOAT, {R_FLOAT}, &sin);
    insert(70, "tan", R_FLOAT, {R_FLOAT}, &tan);
    insert(71, "acos", R_FLOAT, {R_FLOAT}, &acos);
    insert(72, "asin", R_FLOAT, {R_FLOAT}, &asin);
    insert(73, "atan", R_FLOAT, {R_FLOAT}, &atan);
    insert(74, "log", R_FLOAT, {R_FLOAT}, &log);
    insert(75, "pow", R_FLOAT, {R_FLOAT, R_FLOAT}, &pow);
    insert(76, "sqrt", R_FLOAT, {R_FLOAT}, &sqrt);
    insert(77, "abs", R_INT, {R_INT}, &abs);
    insert(83, "GetPlayerRestrictMode", R_INT, {R_OBJECT}, &GetPlayerRestrictMode);
    insert(84, "GetCasterLevel", R_INT, {R_OBJECT}, &GetCasterLevel);
    insert(85, "GetFirstEffect", R_EFFECT, {R_OBJECT}, &GetFirstEffect);
    insert(86, "GetNextEffect", R_EFFECT, {R_OBJECT}, &GetNextEffect);
    insert(87, "RemoveEffect", R_VOID, {R_OBJECT, R_EFFECT}, &RemoveEffect);
    insert(88, "GetIsEffectValid", R_INT, {R_EFFECT}, &GetIsEffectValid);
    insert(89, "GetEffectDurationType", R_INT, {R_EFFECT}, &GetEffectDurationType);
    insert(90, "GetEffectSubType", R_INT, {R_EFFECT}, &GetEffectSubType);
    insert(91, "GetEffectCreator", R_OBJECT, {R_EFFECT}, &GetEffectCreator);
    insert(92, "IntToString", R_STRING, {R_INT}, &IntToString);
    insert(93, "GetFirstObjectInArea", R_OBJECT, {R_OBJECT, R_INT}, &GetFirstObjectInArea);
    insert(94, "GetNextObjectInArea", R_OBJECT, {R_OBJECT, R_INT}, &GetNextObjectInArea);
    insert(95, "d2", R_INT, {R_INT}, &d2);
    insert(96, "d3", R_INT, {R_INT}, &d3);
    insert(97, "d4", R_INT, {R_INT}, &d4);
    insert(98, "d6", R_INT, {R_INT}, &d6);
    insert(99, "d8", R_INT, {R_INT}, &d8);
    insert(100, "d10", R_INT, {R_INT}, &d10);
    insert(101, "d12", R_INT, {R_INT}, &d12);
    insert(102, "d20", R_INT, {R_INT}, &d20);
    insert(103, "d100", R_INT, {R_INT}, &d100);
    insert(104, "VectorMagnitude", R_FLOAT, {R_VECTOR}, &VectorMagnitude);
    insert(105, "GetMetaMagicFeat", R_INT, {}, &GetMetaMagicFeat);
    insert(106, "GetObjectType", R_INT, {R_OBJECT}, &GetObjectType);
    insert(107, "GetRacialType", R_INT, {R_OBJECT}, &GetRacialType);
    insert(108, "FortitudeSave", R_INT, {R_OBJECT, R_INT, R_INT, R_OBJECT}, &FortitudeSave);
    insert(109, "ReflexSave", R_INT, {R_OBJECT, R_INT, R_INT, R_OBJECT}, &ReflexSave);
    insert(110, "WillSave", R_INT, {R_OBJECT, R_INT, R_INT, R_OBJECT}, &WillSave);
    insert(111, "GetSpellSaveDC", R_INT, {}, &GetSpellSaveDC);
    insert(112, "MagicalEffect", R_EFFECT, {R_EFFECT}, &MagicalEffect);
    insert(113, "SupernaturalEffect", R_EFFECT, {R_EFFECT}, &SupernaturalEffect);
    insert(114, "ExtraordinaryEffect", R_EFFECT, {R_EFFECT}, &ExtraordinaryEffect);
    insert(116, "GetAC", R_INT, {R_OBJECT, R_INT}, &GetAC);
    insert(121, "RoundsToSeconds", R_FLOAT, {R_INT}, &RoundsToSeconds);
    insert(122, "HoursToSeconds", R_FLOAT, {R_INT}, &HoursToSeconds);
    insert(123, "TurnsToSeconds", R_FLOAT, {R_INT}, &TurnsToSeconds);
    insert(124, "SoundObjectSetFixedVariance", R_VOID, {R_OBJECT, R_FLOAT}, &SoundObjectSetFixedVariance);
    insert(125, "GetGoodEvilValue", R_INT, {R_OBJECT}, &GetGoodEvilValue);
    insert(126, "GetPartyMemberCount", R_INT, {}, &GetPartyMemberCount);
    insert(127, "GetAlignmentGoodEvil", R_INT, {R_OBJECT}, &GetAlignmentGoodEvil);
    insert(128, "GetFirstObjectInShape", R_OBJECT, {R_INT, R_FLOAT, R_LOCATION, R_INT, R_INT, R_VECTOR}, &GetFirstObjectInShape);
    insert(129, "GetNextObjectInShape", R_OBJECT, {R_INT, R_FLOAT, R_LOCATION, R_INT, R_INT, R_VECTOR}, &GetNextObjectInShape);
    insert(131, "SignalEvent", R_VOID, {R_OBJECT, R_EVENT}, &SignalEvent);
    insert(132, "EventUserDefined", R_EVENT, {R_INT}, &EventUserDefined);
    insert(137, "VectorNormalize", R_VECTOR, {R_VECTOR}, &VectorNormalize);
    insert(138, "GetItemStackSize", R_INT, {R_OBJECT}, &GetItemStackSize);
    insert(139, "GetAbilityScore", R_INT, {R_OBJECT, R_INT}, &GetAbilityScore);
    insert(140, "GetIsDead", R_INT, {R_OBJECT}, &GetIsDead);
    insert(141, "PrintVector", R_VOID, {R_VECTOR, R_INT}, &PrintVector);
    insert(142, "Vector", R_VECTOR, {R_FLOAT, R_FLOAT, R_FLOAT}, &Vector);
    insert(143, "SetFacingPoint", R_VOID, {R_VECTOR}, &SetFacingPoint);
    insert(144, "AngleToVector", R_VECTOR, {R_FLOAT}, &AngleToVector);
    insert(145, "VectorToAngle", R_FLOAT, {R_VECTOR}, &VectorToAngle);
    insert(146, "TouchAttackMelee", R_INT, {R_OBJECT, R_INT}, &TouchAttackMelee);
    insert(147, "TouchAttackRanged", R_INT, {R_OBJECT, R_INT}, &TouchAttackRanged);
    insert(150, "SetItemStackSize", R_VOID, {R_OBJECT, R_INT}, &SetItemStackSize);
    insert(151, "GetDistanceBetween", R_FLOAT, {R_OBJECT, R_OBJECT}, &GetDistanceBetween);
    insert(152, "SetReturnStrref", R_VOID, {R_INT, R_INT, R_INT}, &SetReturnStrref);
    insert(155, "GetItemInSlot", R_OBJECT, {R_INT, R_OBJECT}, &GetItemInSlot);
    insert(160, "SetGlobalString", R_VOID, {R_STRING, R_STRING}, &SetGlobalString);
    insert(162, "SetCommandable", R_VOID, {R_INT, R_OBJECT}, &SetCommandable);
    insert(163, "GetCommandable", R_INT, {R_OBJECT}, &GetCommandable);
    insert(166, "GetHitDice", R_INT, {R_OBJECT}, &GetHitDice);
    insert(168, "GetTag", R_STRING, {R_OBJECT}, &GetTag);
    insert(169, "ResistForce", R_INT, {R_OBJECT, R_OBJECT}, &ResistForce);
    insert(170, "GetEffectType", R_INT, {R_EFFECT}, &GetEffectType);
    insert(172, "GetFactionEqual", R_INT, {R_OBJECT, R_OBJECT}, &GetFactionEqual);
    insert(173, "ChangeFaction", R_VOID, {R_OBJECT, R_OBJECT}, &ChangeFaction);
    insert(174, "GetIsListening", R_INT, {R_OBJECT}, &GetIsListening);
    insert(175, "SetListening", R_VOID, {R_OBJECT, R_INT}, &SetListening);
    insert(176, "SetListenPattern", R_VOID, {R_OBJECT, R_STRING, R_INT}, &SetListenPattern);
    insert(177, "TestStringAgainstPattern", R_INT, {R_STRING, R_STRING}, &TestStringAgainstPattern);
    insert(178, "GetMatchedSubstring", R_STRING, {R_INT}, &GetMatchedSubstring);
    insert(179, "GetMatchedSubstringsCount", R_INT, {}, &GetMatchedSubstringsCount);
    insert(181, "GetFactionWeakestMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionWeakestMember);
    insert(182, "GetFactionStrongestMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionStrongestMember);
    insert(183, "GetFactionMostDamagedMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionMostDamagedMember);
    insert(184, "GetFactionLeastDamagedMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionLeastDamagedMember);
    insert(185, "GetFactionGold", R_INT, {R_OBJECT}, &GetFactionGold);
    insert(186, "GetFactionAverageReputation", R_INT, {R_OBJECT, R_OBJECT}, &GetFactionAverageReputation);
    insert(187, "GetFactionAverageGoodEvilAlignment", R_INT, {R_OBJECT}, &GetFactionAverageGoodEvilAlignment);
    insert(188, "SoundObjectGetFixedVariance", R_FLOAT, {R_OBJECT}, &SoundObjectGetFixedVariance);
    insert(189, "GetFactionAverageLevel", R_INT, {R_OBJECT}, &GetFactionAverageLevel);
    insert(190, "GetFactionAverageXP", R_INT, {R_OBJECT}, &GetFactionAverageXP);
    insert(191, "GetFactionMostFrequentClass", R_INT, {R_OBJECT}, &GetFactionMostFrequentClass);
    insert(192, "GetFactionWorstAC", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionWorstAC);
    insert(193, "GetFactionBestAC", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionBestAC);
    insert(194, "GetGlobalString", R_STRING, {R_STRING}, &GetGlobalString);
    insert(195, "GetListenPatternNumber", R_INT, {}, &GetListenPatternNumber);
    insert(197, "GetWaypointByTag", R_OBJECT, {R_STRING}, &GetWaypointByTag);
    insert(198, "GetTransitionTarget", R_OBJECT, {R_OBJECT}, &GetTransitionTarget);
    insert(200, "GetObjectByTag", R_OBJECT, {R_STRING, R_INT}, &GetObjectByTag);
    insert(201, "AdjustAlignment", R_VOID, {R_OBJECT, R_INT, R_INT}, &AdjustAlignment);
    insert(203, "SetAreaTransitionBMP", R_VOID, {R_INT, R_STRING}, &SetAreaTransitionBMP);
    insert(208, "GetReputation", R_INT, {R_OBJECT, R_OBJECT}, &GetReputation);
    insert(209, "AdjustReputation", R_VOID, {R_OBJECT, R_OBJECT, R_INT}, &AdjustReputation);
    insert(210, "GetModuleFileName", R_STRING, {}, &GetModuleFileName);
    insert(211, "GetGoingToBeAttackedBy", R_OBJECT, {R_OBJECT}, &GetGoingToBeAttackedBy);
    insert(213, "GetLocation", R_LOCATION, {R_OBJECT}, &GetLocation);
    insert(215, "Location", R_LOCATION, {R_VECTOR, R_FLOAT}, &CreateLocation);
    insert(216, "ApplyEffectAtLocation", R_VOID, {R_INT, R_EFFECT, R_LOCATION, R_FLOAT}, &ApplyEffectAtLocation);
    insert(217, "GetIsPC", R_INT, {R_OBJECT}, &GetIsPC);
    insert(218, "FeetToMeters", R_FLOAT, {R_FLOAT}, &FeetToMeters);
    insert(219, "YardsToMeters", R_FLOAT, {R_FLOAT}, &YardsToMeters);
    insert(220, "ApplyEffectToObject", R_VOID, {R_INT, R_EFFECT, R_OBJECT, R_FLOAT}, &ApplyEffectToObject);
    insert(221, "SpeakString", R_VOID, {R_STRING, R_INT}, &SpeakString);
    insert(222, "GetSpellTargetLocation", R_LOCATION, {}, &GetSpellTargetLocation);
    insert(223, "GetPositionFromLocation", R_VECTOR, {R_LOCATION}, &GetPositionFromLocation);
    insert(225, "GetFacingFromLocation", R_FLOAT, {R_LOCATION}, &GetFacingFromLocation);
    insert(226, "GetNearestCreatureToLocation", R_OBJECT, {R_INT, R_INT, R_LOCATION, R_INT, R_INT, R_INT, R_INT, R_INT}, &GetNearestCreatureToLocation);
    insert(227, "GetNearestObject", R_OBJECT, {R_INT, R_OBJECT, R_INT}, &GetNearestObject);
    insert(228, "GetNearestObjectToLocation", R_OBJECT, {R_INT, R_LOCATION, R_INT}, &GetNearestObjectToLocation);
    insert(229, "GetNearestObjectByTag", R_OBJECT, {R_STRING, R_OBJECT, R_INT}, &GetNearestObjectByTag);
    insert(230, "IntToFloat", R_FLOAT, {R_INT}, &IntToFloat);
    insert(231, "FloatToInt", R_INT, {R_FLOAT}, &FloatToInt);
    insert(232, "StringToInt", R_INT, {R_STRING}, &StringToInt);
    insert(233, "StringToFloat", R_FLOAT, {R_STRING}, &StringToFloat);
    insert(235, "GetIsEnemy", R_INT, {R_OBJECT, R_OBJECT}, &GetIsEnemy);
    insert(236, "GetIsFriend", R_INT, {R_OBJECT, R_OBJECT}, &GetIsFriend);
    insert(237, "GetIsNeutral", R_INT, {R_OBJECT, R_OBJECT}, &GetIsNeutral);
    insert(238, "GetPCSpeaker", R_OBJECT, {}, &GetPCSpeaker);
    insert(239, "GetStringByStrRef", R_STRING, {R_INT}, &GetStringByStrRef);
    insert(241, "DestroyObject", R_VOID, {R_OBJECT, R_FLOAT, R_INT, R_FLOAT}, &DestroyObject);
    insert(242, "GetModule", R_OBJECT, {}, &GetModule);
    insert(243, "CreateObject", R_OBJECT, {R_INT, R_STRING, R_LOCATION, R_INT}, &CreateObject);
    insert(244, "EventSpellCastAt", R_EVENT, {R_OBJECT, R_INT, R_INT}, &EventSpellCastAt);
    insert(245, "GetLastSpellCaster", R_OBJECT, {}, &GetLastSpellCaster);
    insert(246, "GetLastSpell", R_INT, {}, &GetLastSpell);
    insert(247, "GetUserDefinedEventNumber", R_INT, {}, &GetUserDefinedEventNumber);
    insert(248, "GetSpellId", R_INT, {}, &GetSpellId);
    insert(249, "RandomName", R_STRING, {}, &RandomName);
    insert(251, "GetLoadFromSaveGame", R_INT, {}, &GetLoadFromSaveGame);
    insert(253, "GetName", R_STRING, {R_OBJECT}, &GetName);
    insert(254, "GetLastSpeaker", R_OBJECT, {}, &GetLastSpeaker);
    insert(255, "BeginConversation", R_INT, {R_STRING, R_OBJECT}, &BeginConversation);
    insert(256, "GetLastPerceived", R_OBJECT, {}, &GetLastPerceived);
    insert(257, "GetLastPerceptionHeard", R_INT, {}, &GetLastPerceptionHeard);
    insert(258, "GetLastPerceptionInaudible", R_INT, {}, &GetLastPerceptionInaudible);
    insert(259, "GetLastPerceptionSeen", R_INT, {}, &GetLastPerceptionSeen);
    insert(260, "GetLastClosedBy", R_OBJECT, {}, &GetLastClosedBy);
    insert(261, "GetLastPerceptionVanished", R_INT, {}, &GetLastPerceptionVanished);
    insert(262, "GetFirstInPersistentObject", R_OBJECT, {R_OBJECT, R_INT, R_INT}, &GetFirstInPersistentObject);
    insert(263, "GetNextInPersistentObject", R_OBJECT, {R_OBJECT, R_INT, R_INT}, &GetNextInPersistentObject);
    insert(264, "GetAreaOfEffectCreator", R_OBJECT, {R_OBJECT}, &GetAreaOfEffectCreator);
    insert(265, "ShowLevelUpGUI", R_INT, {}, &ShowLevelUpGUI);
    insert(266, "SetItemNonEquippable", R_VOID, {R_OBJECT, R_INT}, &SetItemNonEquippable);
    insert(267, "GetButtonMashCheck", R_INT, {}, &GetButtonMashCheck);
    insert(268, "SetButtonMashCheck", R_VOID, {R_INT}, &SetButtonMashCheck);
    insert(271, "GiveItem", R_VOID, {R_OBJECT, R_OBJECT}, &GiveItem);
    insert(272, "ObjectToString", R_STRING, {R_OBJECT}, &ObjectToString);
    insert(274, "GetIsImmune", R_INT, {R_OBJECT, R_INT, R_OBJECT}, &GetIsImmune);
    insert(276, "GetEncounterActive", R_INT, {R_OBJECT}, &GetEncounterActive);
    insert(277, "SetEncounterActive", R_VOID, {R_INT, R_OBJECT}, &SetEncounterActive);
    insert(278, "GetEncounterSpawnsMax", R_INT, {R_OBJECT}, &GetEncounterSpawnsMax);
    insert(279, "SetEncounterSpawnsMax", R_VOID, {R_INT, R_OBJECT}, &SetEncounterSpawnsMax);
    insert(280, "GetEncounterSpawnsCurrent", R_INT, {R_OBJECT}, &GetEncounterSpawnsCurrent);
    insert(281, "SetEncounterSpawnsCurrent", R_VOID, {R_INT, R_OBJECT}, &SetEncounterSpawnsCurrent);
    insert(282, "GetModuleItemAcquired", R_OBJECT, {}, &GetModuleItemAcquired);
    insert(283, "GetModuleItemAcquiredFrom", R_OBJECT, {}, &GetModuleItemAcquiredFrom);
    insert(284, "SetCustomToken", R_VOID, {R_INT, R_STRING}, &SetCustomToken);
    insert(285, "GetHasFeat", R_INT, {R_INT, R_OBJECT}, &GetHasFeat);
    insert(286, "GetHasSkill", R_INT, {R_INT, R_OBJECT}, &GetHasSkill);
    insert(289, "GetObjectSeen", R_INT, {R_OBJECT, R_OBJECT}, &GetObjectSeen);
    insert(290, "GetObjectHeard", R_INT, {R_OBJECT, R_OBJECT}, &GetObjectHeard);
    insert(291, "GetLastPlayerDied", R_OBJECT, {}, &GetLastPlayerDied);
    insert(292, "GetModuleItemLost", R_OBJECT, {}, &GetModuleItemLost);
    insert(293, "GetModuleItemLostBy", R_OBJECT, {}, &GetModuleItemLostBy);
    insert(295, "EventConversation", R_EVENT, {}, &EventConversation);
    insert(296, "SetEncounterDifficulty", R_VOID, {R_INT, R_OBJECT}, &SetEncounterDifficulty);
    insert(297, "GetEncounterDifficulty", R_INT, {R_OBJECT}, &GetEncounterDifficulty);
    insert(298, "GetDistanceBetweenLocations", R_FLOAT, {R_LOCATION, R_LOCATION}, &GetDistanceBetweenLocations);
    insert(299, "GetReflexAdjustedDamage", R_INT, {R_INT, R_OBJECT, R_INT, R_INT, R_OBJECT}, &GetReflexAdjustedDamage);
    insert(300, "PlayAnimation", R_VOID, {R_INT, R_FLOAT, R_FLOAT}, &PlayAnimation);
    insert(301, "TalentSpell", R_TALENT, {R_INT}, &TalentSpell);
    insert(302, "TalentFeat", R_TALENT, {R_INT}, &TalentFeat);
    insert(303, "TalentSkill", R_TALENT, {R_INT}, &TalentSkill);
    insert(304, "GetHasSpellEffect", R_INT, {R_INT, R_OBJECT}, &GetHasSpellEffect);
    insert(305, "GetEffectSpellId", R_INT, {R_EFFECT}, &GetEffectSpellId);
    insert(306, "GetCreatureHasTalent", R_INT, {R_TALENT, R_OBJECT}, &GetCreatureHasTalent);
    insert(307, "GetCreatureTalentRandom", R_TALENT, {R_INT, R_OBJECT, R_INT}, &GetCreatureTalentRandom);
    insert(308, "GetCreatureTalentBest", R_TALENT, {R_INT, R_INT, R_OBJECT, R_INT, R_INT, R_INT}, &GetCreatureTalentBest);
    insert(311, "GetGoldPieceValue", R_INT, {R_OBJECT}, &GetGoldPieceValue);
    insert(312, "GetIsPlayableRacialType", R_INT, {R_OBJECT}, &GetIsPlayableRacialType);
    insert(313, "JumpToLocation", R_VOID, {R_LOCATION}, &JumpToLocation);
    insert(315, "GetSkillRank", R_INT, {R_INT, R_OBJECT}, &GetSkillRank);
    insert(316, "GetAttackTarget", R_OBJECT, {R_OBJECT}, &GetAttackTarget);
    insert(317, "GetLastAttackType", R_INT, {R_OBJECT}, &GetLastAttackType);
    insert(318, "GetLastAttackMode", R_INT, {R_OBJECT}, &GetLastAttackMode);
    insert(319, "GetDistanceBetween2D", R_FLOAT, {R_OBJECT, R_OBJECT}, &GetDistanceBetween2D);
    insert(320, "GetIsInCombat", R_INT, {R_OBJECT}, &GetIsInCombat);
    insert(321, "GetLastAssociateCommand", R_INT, {R_OBJECT}, &GetLastAssociateCommand);
    insert(322, "GiveGoldToCreature", R_VOID, {R_OBJECT, R_INT}, &GiveGoldToCreature);
    insert(323, "SetIsDestroyable", R_VOID, {R_INT, R_INT, R_INT}, &SetIsDestroyable);
    insert(324, "SetLocked", R_VOID, {R_OBJECT, R_INT}, &SetLocked);
    insert(325, "GetLocked", R_INT, {R_OBJECT}, &GetLocked);
    insert(326, "GetClickingObject", R_OBJECT, {}, &GetClickingObject);
    insert(327, "SetAssociateListenPatterns", R_VOID, {R_OBJECT}, &SetAssociateListenPatterns);
    insert(328, "GetLastWeaponUsed", R_OBJECT, {R_OBJECT}, &GetLastWeaponUsed);
    insert(330, "GetLastUsedBy", R_OBJECT, {}, &GetLastUsedBy);
    insert(331, "GetAbilityModifier", R_INT, {R_INT, R_OBJECT}, &GetAbilityModifier);
    insert(332, "GetIdentified", R_INT, {R_OBJECT}, &GetIdentified);
    insert(333, "SetIdentified", R_VOID, {R_OBJECT, R_INT}, &SetIdentified);
    insert(334, "GetDistanceBetweenLocations2D", R_FLOAT, {R_LOCATION, R_LOCATION}, &GetDistanceBetweenLocations2D);
    insert(335, "GetDistanceToObject2D", R_FLOAT, {R_OBJECT}, &GetDistanceToObject2D);
    insert(336, "GetBlockingDoor", R_OBJECT, {}, &GetBlockingDoor);
    insert(337, "GetIsDoorActionPossible", R_INT, {R_OBJECT, R_INT}, &GetIsDoorActionPossible);
    insert(338, "DoDoorAction", R_VOID, {R_OBJECT, R_INT}, &DoDoorAction);
    insert(339, "GetFirstItemInInventory", R_OBJECT, {R_OBJECT}, &GetFirstItemInInventory);
    insert(340, "GetNextItemInInventory", R_OBJECT, {R_OBJECT}, &GetNextItemInInventory);
    insert(341, "GetClassByPosition", R_INT, {R_INT, R_OBJECT}, &GetClassByPosition);
    insert(342, "GetLevelByPosition", R_INT, {R_INT, R_OBJECT}, &GetLevelByPosition);
    insert(343, "GetLevelByClass", R_INT, {R_INT, R_OBJECT}, &GetLevelByClass);
    insert(344, "GetDamageDealtByType", R_INT, {R_INT}, &GetDamageDealtByType);
    insert(345, "GetTotalDamageDealt", R_INT, {}, &GetTotalDamageDealt);
    insert(346, "GetLastDamager", R_OBJECT, {}, &GetLastDamager);
    insert(347, "GetLastDisarmed", R_OBJECT, {}, &GetLastDisarmed);
    insert(348, "GetLastDisturbed", R_OBJECT, {}, &GetLastDisturbed);
    insert(349, "GetLastLocked", R_OBJECT, {}, &GetLastLocked);
    insert(350, "GetLastUnlocked", R_OBJECT, {}, &GetLastUnlocked);
    insert(352, "GetInventoryDisturbType", R_INT, {}, &GetInventoryDisturbType);
    insert(353, "GetInventoryDisturbItem", R_OBJECT, {}, &GetInventoryDisturbItem);
    insert(354, "ShowUpgradeScreen", R_VOID, {R_OBJECT}, &ShowUpgradeScreen);
    insert(355, "VersusAlignmentEffect", R_EFFECT, {R_EFFECT, R_INT, R_INT}, &VersusAlignmentEffect);
    insert(356, "VersusRacialTypeEffect", R_EFFECT, {R_EFFECT, R_INT}, &VersusRacialTypeEffect);
    insert(357, "VersusTrapEffect", R_EFFECT, {R_EFFECT}, &VersusTrapEffect);
    insert(358, "GetGender", R_INT, {R_OBJECT}, &GetGender);
    insert(359, "GetIsTalentValid", R_INT, {R_TALENT}, &GetIsTalentValid);
    insert(361, "GetAttemptedAttackTarget", R_OBJECT, {}, &GetAttemptedAttackTarget);
    insert(362, "GetTypeFromTalent", R_INT, {R_TALENT}, &GetTypeFromTalent);
    insert(363, "GetIdFromTalent", R_INT, {R_TALENT}, &GetIdFromTalent);
    insert(364, "PlayPazaak", R_VOID, {R_INT, R_STRING, R_INT, R_INT, R_OBJECT}, &PlayPazaak);
    insert(365, "GetLastPazaakResult", R_INT, {}, &GetLastPazaakResult);
    insert(366, "DisplayFeedBackText", R_VOID, {R_OBJECT, R_INT}, &DisplayFeedBackText);
    insert(367, "AddJournalQuestEntry", R_VOID, {R_STRING, R_INT, R_INT}, &AddJournalQuestEntry);
    insert(368, "RemoveJournalQuestEntry", R_VOID, {R_STRING}, &RemoveJournalQuestEntry);
    insert(369, "GetJournalEntry", R_INT, {R_STRING}, &GetJournalEntry);
    insert(370, "PlayRumblePattern", R_INT, {R_INT}, &PlayRumblePattern);
    insert(371, "StopRumblePattern", R_INT, {R_INT}, &StopRumblePattern);
    insert(374, "SendMessageToPC", R_VOID, {R_OBJECT, R_STRING}, &SendMessageToPC);
    insert(375, "GetAttemptedSpellTarget", R_OBJECT, {}, &GetAttemptedSpellTarget);
    insert(376, "GetLastOpenedBy", R_OBJECT, {}, &GetLastOpenedBy);
    insert(377, "GetHasSpell", R_INT, {R_INT, R_OBJECT}, &GetHasSpell);
    insert(378, "OpenStore", R_VOID, {R_OBJECT, R_OBJECT, R_INT, R_INT}, &OpenStore);
    insert(380, "GetFirstFactionMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFirstFactionMember);
    insert(381, "GetNextFactionMember", R_OBJECT, {R_OBJECT, R_INT}, &GetNextFactionMember);
    insert(384, "GetJournalQuestExperience", R_INT, {R_STRING}, &GetJournalQuestExperience);
    insert(385, "JumpToObject", R_VOID, {R_OBJECT, R_INT}, &JumpToObject);
    insert(386, "SetMapPinEnabled", R_VOID, {R_OBJECT, R_INT}, &SetMapPinEnabled);
    insert(388, "PopUpGUIPanel", R_VOID, {R_OBJECT, R_INT}, &PopUpGUIPanel);
    insert(389, "AddMultiClass", R_VOID, {R_INT, R_OBJECT}, &AddMultiClass);
    insert(390, "GetIsLinkImmune", R_INT, {R_OBJECT, R_EFFECT}, &GetIsLinkImmune);
    insert(393, "GiveXPToCreature", R_VOID, {R_OBJECT, R_INT}, &GiveXPToCreature);
    insert(394, "SetXP", R_VOID, {R_OBJECT, R_INT}, &SetXP);
    insert(395, "GetXP", R_INT, {R_OBJECT}, &GetXP);
    insert(396, "IntToHexString", R_STRING, {R_INT}, &IntToHexString);
    insert(397, "GetBaseItemType", R_INT, {R_OBJECT}, &GetBaseItemType);
    insert(398, "GetItemHasItemProperty", R_INT, {R_OBJECT, R_INT}, &GetItemHasItemProperty);
    insert(401, "GetItemACValue", R_INT, {R_OBJECT}, &GetItemACValue);
    insert(403, "ExploreAreaForPlayer", R_VOID, {R_OBJECT, R_OBJECT}, &ExploreAreaForPlayer);
    insert(405, "GetIsDay", R_INT, {}, &GetIsDay);
    insert(406, "GetIsNight", R_INT, {}, &GetIsNight);
    insert(407, "GetIsDawn", R_INT, {}, &GetIsDawn);
    insert(408, "GetIsDusk", R_INT, {}, &GetIsDusk);
    insert(409, "GetIsEncounterCreature", R_INT, {R_OBJECT}, &GetIsEncounterCreature);
    insert(410, "GetLastPlayerDying", R_OBJECT, {}, &GetLastPlayerDying);
    insert(411, "GetStartingLocation", R_LOCATION, {}, &GetStartingLocation);
    insert(412, "ChangeToStandardFaction", R_VOID, {R_OBJECT, R_INT}, &ChangeToStandardFaction);
    insert(413, "SoundObjectPlay", R_VOID, {R_OBJECT}, &SoundObjectPlay);
    insert(414, "SoundObjectStop", R_VOID, {R_OBJECT}, &SoundObjectStop);
    insert(415, "SoundObjectSetVolume", R_VOID, {R_OBJECT, R_INT}, &SoundObjectSetVolume);
    insert(416, "SoundObjectSetPosition", R_VOID, {R_OBJECT, R_VECTOR}, &SoundObjectSetPosition);
    insert(417, "SpeakOneLinerConversation", R_VOID, {R_STRING, R_OBJECT}, &SpeakOneLinerConversation);
    insert(418, "GetGold", R_INT, {R_OBJECT}, &GetGold);
    insert(419, "GetLastRespawnButtonPresser", R_OBJECT, {}, &GetLastRespawnButtonPresser);
    insert(421, "SetLightsaberPowered", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT}, &SetLightsaberPowered);
    insert(422, "GetIsWeaponEffective", R_INT, {R_OBJECT, R_INT}, &GetIsWeaponEffective);
    insert(423, "GetLastSpellHarmful", R_INT, {}, &GetLastSpellHarmful);
    insert(424, "EventActivateItem", R_EVENT, {R_OBJECT, R_LOCATION, R_OBJECT}, &EventActivateItem);
    insert(425, "MusicBackgroundPlay", R_VOID, {R_OBJECT}, &MusicBackgroundPlay);
    insert(426, "MusicBackgroundStop", R_VOID, {R_OBJECT}, &MusicBackgroundStop);
    insert(427, "MusicBackgroundSetDelay", R_VOID, {R_OBJECT, R_INT}, &MusicBackgroundSetDelay);
    insert(428, "MusicBackgroundChangeDay", R_VOID, {R_OBJECT, R_INT}, &MusicBackgroundChangeDay);
    insert(429, "MusicBackgroundChangeNight", R_VOID, {R_OBJECT, R_INT}, &MusicBackgroundChangeNight);
    insert(430, "MusicBattlePlay", R_VOID, {R_OBJECT}, &MusicBattlePlay);
    insert(431, "MusicBattleStop", R_VOID, {R_OBJECT}, &MusicBattleStop);
    insert(432, "MusicBattleChange", R_VOID, {R_OBJECT, R_INT}, &MusicBattleChange);
    insert(433, "AmbientSoundPlay", R_VOID, {R_OBJECT}, &AmbientSoundPlay);
    insert(434, "AmbientSoundStop", R_VOID, {R_OBJECT}, &AmbientSoundStop);
    insert(435, "AmbientSoundChangeDay", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundChangeDay);
    insert(436, "AmbientSoundChangeNight", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundChangeNight);
    insert(437, "GetLastKiller", R_OBJECT, {}, &GetLastKiller);
    insert(438, "GetSpellCastItem", R_OBJECT, {}, &GetSpellCastItem);
    insert(439, "GetItemActivated", R_OBJECT, {}, &GetItemActivated);
    insert(440, "GetItemActivator", R_OBJECT, {}, &GetItemActivator);
    insert(441, "GetItemActivatedTargetLocation", R_LOCATION, {}, &GetItemActivatedTargetLocation);
    insert(442, "GetItemActivatedTarget", R_OBJECT, {}, &GetItemActivatedTarget);
    insert(443, "GetIsOpen", R_INT, {R_OBJECT}, &GetIsOpen);
    insert(444, "TakeGoldFromCreature", R_VOID, {R_INT, R_OBJECT, R_INT}, &TakeGoldFromCreature);
    insert(445, "GetIsInConversation", R_INT, {R_OBJECT}, &GetIsInConversation);
    insert(455, "GetPlotFlag", R_INT, {R_OBJECT}, &GetPlotFlag);
    insert(456, "SetPlotFlag", R_VOID, {R_OBJECT, R_INT}, &SetPlotFlag);
    insert(461, "SetDialogPlaceableCamera", R_VOID, {R_INT}, &SetDialogPlaceableCamera);
    insert(462, "GetSoloMode", R_INT, {}, &GetSoloMode);
    insert(464, "GetMaxStealthXP", R_INT, {}, &GetMaxStealthXP);
    insert(468, "SetMaxStealthXP", R_VOID, {R_INT}, &SetMaxStealthXP);
    insert(474, "GetCurrentStealthXP", R_INT, {}, &GetCurrentStealthXP);
    insert(475, "GetNumStackedItems", R_INT, {R_OBJECT}, &GetNumStackedItems);
    insert(476, "SurrenderToEnemies", R_VOID, {}, &SurrenderToEnemies);
    insert(478, "SetCurrentStealthXP", R_VOID, {R_INT}, &SetCurrentStealthXP);
    insert(479, "GetCreatureSize", R_INT, {R_OBJECT}, &GetCreatureSize);
    insert(480, "AwardStealthXP", R_VOID, {R_OBJECT}, &AwardStealthXP);
    insert(481, "GetStealthXPEnabled", R_INT, {}, &GetStealthXPEnabled);
    insert(482, "SetStealthXPEnabled", R_VOID, {R_INT}, &SetStealthXPEnabled);
    insert(486, "GetLastTrapDetected", R_OBJECT, {R_OBJECT}, &GetLastTrapDetected);
    insert(488, "GetNearestTrapToObject", R_OBJECT, {R_OBJECT, R_INT}, &GetNearestTrapToObject);
    insert(489, "GetAttemptedMovementTarget", R_OBJECT, {}, &GetAttemptedMovementTarget);
    insert(490, "GetBlockingCreature", R_OBJECT, {R_OBJECT}, &GetBlockingCreature);
    insert(491, "GetFortitudeSavingThrow", R_INT, {R_OBJECT}, &GetFortitudeSavingThrow);
    insert(492, "GetWillSavingThrow", R_INT, {R_OBJECT}, &GetWillSavingThrow);
    insert(493, "GetReflexSavingThrow", R_INT, {R_OBJECT}, &GetReflexSavingThrow);
    insert(494, "GetChallengeRating", R_FLOAT, {R_OBJECT}, &GetChallengeRating);
    insert(495, "GetFoundEnemyCreature", R_OBJECT, {R_OBJECT}, &GetFoundEnemyCreature);
    insert(496, "GetMovementRate", R_INT, {R_OBJECT}, &GetMovementRate);
    insert(497, "GetSubRace", R_INT, {R_OBJECT}, &GetSubRace);
    insert(498, "GetStealthXPDecrement", R_INT, {}, &GetStealthXPDecrement);
    insert(499, "SetStealthXPDecrement", R_VOID, {R_INT}, &SetStealthXPDecrement);
    insert(500, "DuplicateHeadAppearance", R_VOID, {R_OBJECT, R_OBJECT}, &DuplicateHeadAppearance);
    insert(503, "CutsceneAttack", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT}, &CutsceneAttack);
    insert(504, "SetCameraMode", R_VOID, {R_OBJECT, R_INT}, &SetCameraMode);
    insert(505, "SetLockOrientationInDialog", R_VOID, {R_OBJECT, R_INT}, &SetLockOrientationInDialog);
    insert(506, "SetLockHeadFollowInDialog", R_VOID, {R_OBJECT, R_INT}, &SetLockHeadFollowInDialog);
    insert(507, "CutsceneMove", R_VOID, {R_OBJECT, R_VECTOR, R_INT}, &CutsceneMove);
    insert(508, "EnableVideoEffect", R_VOID, {R_INT}, &EnableVideoEffect);
    insert(509, "StartNewModule", R_VOID, {R_STRING, R_STRING, R_STRING, R_STRING, R_STRING, R_STRING, R_STRING, R_STRING}, &StartNewModule);
    insert(510, "DisableVideoEffect", R_VOID, {}, &DisableVideoEffect);
    insert(511, "GetWeaponRanged", R_INT, {R_OBJECT}, &GetWeaponRanged);
    insert(512, "DoSinglePlayerAutoSave", R_VOID, {}, &DoSinglePlayerAutoSave);
    insert(513, "GetGameDifficulty", R_INT, {}, &GetGameDifficulty);
    insert(514, "GetUserActionsPending", R_INT, {}, &GetUserActionsPending);
    insert(515, "RevealMap", R_VOID, {R_VECTOR, R_INT}, &RevealMap);
    insert(516, "SetTutorialWindowsEnabled", R_VOID, {R_INT}, &SetTutorialWindowsEnabled);
    insert(517, "ShowTutorialWindow", R_VOID, {R_INT}, &ShowTutorialWindow);
    insert(518, "StartCreditSequence", R_VOID, {R_INT, R_STRING}, &StartCreditSequence);
    insert(519, "IsCreditSequenceInProgress", R_INT, {}, &IsCreditSequenceInProgress);
    insert(522, "GetCurrentAction", R_INT, {R_OBJECT}, &GetCurrentAction);
    insert(523, "GetDifficultyModifier", R_FLOAT, {}, &GetDifficultyModifier);
    insert(524, "GetAppearanceType", R_INT, {R_OBJECT}, &GetAppearanceType);
    insert(525, "FloatingTextStrRefOnCreature", R_VOID, {R_INT, R_OBJECT, R_INT}, &FloatingTextStrRefOnCreature);
    insert(526, "FloatingTextStringOnCreature", R_VOID, {R_STRING, R_OBJECT, R_INT}, &FloatingTextStringOnCreature);
    insert(527, "GetTrapDisarmable", R_INT, {R_OBJECT}, &GetTrapDisarmable);
    insert(528, "GetTrapDetectable", R_INT, {R_OBJECT}, &GetTrapDetectable);
    insert(529, "GetTrapDetectedBy", R_INT, {R_OBJECT, R_OBJECT}, &GetTrapDetectedBy);
    insert(530, "GetTrapFlagged", R_INT, {R_OBJECT}, &GetTrapFlagged);
    insert(531, "GetTrapBaseType", R_INT, {R_OBJECT}, &GetTrapBaseType);
    insert(532, "GetTrapOneShot", R_INT, {R_OBJECT}, &GetTrapOneShot);
    insert(533, "GetTrapCreator", R_OBJECT, {R_OBJECT}, &GetTrapCreator);
    insert(534, "GetTrapKeyTag", R_STRING, {R_OBJECT}, &GetTrapKeyTag);
    insert(535, "GetTrapDisarmDC", R_INT, {R_OBJECT}, &GetTrapDisarmDC);
    insert(536, "GetTrapDetectDC", R_INT, {R_OBJECT}, &GetTrapDetectDC);
    insert(537, "GetLockKeyRequired", R_INT, {R_OBJECT}, &GetLockKeyRequired);
    insert(538, "GetLockKeyTag", R_STRING, {R_OBJECT}, &GetLockKeyTag);
    insert(539, "GetLockLockable", R_INT, {R_OBJECT}, &GetLockLockable);
    insert(540, "GetLockUnlockDC", R_INT, {R_OBJECT}, &GetLockUnlockDC);
    insert(541, "GetLockLockDC", R_INT, {R_OBJECT}, &GetLockLockDC);
    insert(542, "GetPCLevellingUp", R_OBJECT, {}, &GetPCLevellingUp);
    insert(543, "GetHasFeatEffect", R_INT, {R_INT, R_OBJECT}, &GetHasFeatEffect);
    insert(544, "SetPlaceableIllumination", R_VOID, {R_OBJECT, R_INT}, &SetPlaceableIllumination);
    insert(545, "GetPlaceableIllumination", R_INT, {R_OBJECT}, &GetPlaceableIllumination);
    insert(546, "GetIsPlaceableObjectActionPossible", R_INT, {R_OBJECT, R_INT}, &GetIsPlaceableObjectActionPossible);
    insert(547, "DoPlaceableObjectAction", R_VOID, {R_OBJECT, R_INT}, &DoPlaceableObjectAction);
    insert(548, "GetFirstPC", R_OBJECT, {}, &GetFirstPC);
    insert(549, "GetNextPC", R_OBJECT, {}, &GetNextPC);
    insert(550, "SetTrapDetectedBy", R_INT, {R_OBJECT, R_OBJECT}, &SetTrapDetectedBy);
    insert(551, "GetIsTrapped", R_INT, {R_OBJECT}, &GetIsTrapped);
    insert(552, "SetEffectIcon", R_EFFECT, {R_EFFECT, R_INT}, &SetEffectIcon);
    insert(553, "FaceObjectAwayFromObject", R_VOID, {R_OBJECT, R_OBJECT}, &FaceObjectAwayFromObject);
    insert(554, "PopUpDeathGUIPanel", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT, R_STRING}, &PopUpDeathGUIPanel);
    insert(555, "SetTrapDisabled", R_VOID, {R_OBJECT}, &SetTrapDisabled);
    insert(556, "GetLastHostileActor", R_OBJECT, {R_OBJECT}, &GetLastHostileActor);
    insert(557, "ExportAllCharacters", R_VOID, {}, &ExportAllCharacters);
    insert(558, "MusicBackgroundGetDayTrack", R_INT, {R_OBJECT}, &MusicBackgroundGetDayTrack);
    insert(559, "MusicBackgroundGetNightTrack", R_INT, {R_OBJECT}, &MusicBackgroundGetNightTrack);
    insert(560, "WriteTimestampedLogEntry", R_VOID, {R_STRING}, &WriteTimestampedLogEntry);
    insert(561, "GetModuleName", R_STRING, {}, &GetModuleName);
    insert(562, "GetFactionLeader", R_OBJECT, {R_OBJECT}, &GetFactionLeader);
    insert(564, "EndGame", R_VOID, {R_INT}, &EndGame);
    insert(565, "GetRunScriptVar", R_INT, {}, &GetRunScriptVar);
    insert(566, "GetCreatureMovmentType", R_INT, {R_OBJECT}, &GetCreatureMovmentType);
    insert(567, "AmbientSoundSetDayVolume", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundSetDayVolume);
    insert(568, "AmbientSoundSetNightVolume", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundSetNightVolume);
    insert(569, "MusicBackgroundGetBattleTrack", R_INT, {R_OBJECT}, &MusicBackgroundGetBattleTrack);
    insert(570, "GetHasInventory", R_INT, {R_OBJECT}, &GetHasInventory);
    insert(571, "GetStrRefSoundDuration", R_FLOAT, {R_INT}, &GetStrRefSoundDuration);
    insert(572, "AddToParty", R_VOID, {R_OBJECT, R_OBJECT}, &AddToParty);
    insert(573, "RemoveFromParty", R_VOID, {R_OBJECT}, &RemoveFromParty);
    insert(574, "AddPartyMember", R_INT, {R_INT, R_OBJECT}, &AddPartyMember);
    insert(575, "RemovePartyMember", R_INT, {R_INT}, &RemovePartyMember);
    insert(576, "IsObjectPartyMember", R_INT, {R_OBJECT}, &IsObjectPartyMember);
    insert(577, "GetPartyMemberByIndex", R_OBJECT, {R_INT}, &GetPartyMemberByIndex);
    insert(578, "GetGlobalBoolean", R_INT, {R_STRING}, &GetGlobalBoolean);
    insert(579, "SetGlobalBoolean", R_VOID, {R_STRING, R_INT}, &SetGlobalBoolean);
    insert(580, "GetGlobalNumber", R_INT, {R_STRING}, &GetGlobalNumber);
    insert(581, "SetGlobalNumber", R_VOID, {R_STRING, R_INT}, &SetGlobalNumber);
    insert(582, "AurPostString", R_VOID, {R_STRING, R_INT, R_INT, R_FLOAT}, &AurPostString);
    insert(669, "AddJournalWorldEntry", R_VOID, {R_INT, R_STRING, R_STRING}, &AddJournalWorldEntry);
    insert(670, "AddJournalWorldEntryStrref", R_VOID, {R_INT, R_INT}, &AddJournalWorldEntryStrref);
    insert(671, "BarkString", R_VOID, {R_OBJECT, R_INT}, &BarkString);
    insert(672, "DeleteJournalWorldAllEntries", R_VOID, {}, &DeleteJournalWorldAllEntries);
    insert(673, "DeleteJournalWorldEntry", R_VOID, {R_INT}, &DeleteJournalWorldEntry);
    insert(674, "DeleteJournalWorldEntryStrref", R_VOID, {R_INT}, &DeleteJournalWorldEntryStrref);
    insert(677, "PlayVisualAreaEffect", R_VOID, {R_INT, R_LOCATION}, &PlayVisualAreaEffect);
    insert(678, "SetJournalQuestEntryPicture", R_VOID, {R_STRING, R_OBJECT, R_INT, R_INT, R_INT}, &SetJournalQuestEntryPicture);
    insert(679, "GetLocalBoolean", R_INT, {R_OBJECT, R_INT}, &GetLocalBoolean);
    insert(680, "SetLocalBoolean", R_VOID, {R_OBJECT, R_INT, R_INT}, &SetLocalBoolean);
    insert(681, "GetLocalNumber", R_INT, {R_OBJECT, R_INT}, &GetLocalNumber);
    insert(682, "SetLocalNumber", R_VOID, {R_OBJECT, R_INT, R_INT}, &SetLocalNumber);
    insert(689, "SoundObjectGetPitchVariance", R_FLOAT, {R_OBJECT}, &SoundObjectGetPitchVariance);
    insert(690, "SoundObjectSetPitchVariance", R_VOID, {R_OBJECT, R_FLOAT}, &SoundObjectSetPitchVariance);
    insert(691, "SoundObjectGetVolume", R_INT, {R_OBJECT}, &SoundObjectGetVolume);
    insert(692, "GetGlobalLocation", R_LOCATION, {R_STRING}, &GetGlobalLocation);
    insert(693, "SetGlobalLocation", R_VOID, {R_STRING, R_LOCATION}, &SetGlobalLocation);
    insert(694, "AddAvailableNPCByObject", R_INT, {R_INT, R_OBJECT}, &AddAvailableNPCByObject);
    insert(695, "RemoveAvailableNPC", R_INT, {R_INT}, &RemoveAvailableNPC);
    insert(696, "IsAvailableCreature", R_INT, {R_INT}, &IsAvailableCreature);
    insert(697, "AddAvailableNPCByTemplate", R_INT, {R_INT, R_STRING}, &AddAvailableNPCByTemplate);
    insert(698, "SpawnAvailableNPC", R_OBJECT, {R_INT, R_LOCATION}, &SpawnAvailableNPC);
    insert(699, "IsNPCPartyMember", R_INT, {R_INT}, &IsNPCPartyMember);
    insert(701, "GetIsConversationActive", R_INT, {}, &GetIsConversationActive);
    insert(704, "GetPartyAIStyle", R_INT, {}, &GetPartyAIStyle);
    insert(705, "GetNPCAIStyle", R_INT, {R_OBJECT}, &GetNPCAIStyle);
    insert(706, "SetPartyAIStyle", R_VOID, {R_INT}, &SetPartyAIStyle);
    insert(707, "SetNPCAIStyle", R_VOID, {R_OBJECT, R_INT}, &SetNPCAIStyle);
    insert(708, "SetNPCSelectability", R_VOID, {R_INT, R_INT}, &SetNPCSelectability);
    insert(709, "GetNPCSelectability", R_INT, {R_INT}, &GetNPCSelectability);
    insert(710, "ClearAllEffects", R_VOID, {}, &ClearAllEffects);
    insert(711, "GetLastConversation", R_STRING, {}, &GetLastConversation);
    insert(712, "ShowPartySelectionGUI", R_VOID, {R_STRING, R_INT, R_INT}, &ShowPartySelectionGUI);
    insert(713, "GetStandardFaction", R_INT, {R_OBJECT}, &GetStandardFaction);
    insert(714, "GivePlotXP", R_VOID, {R_STRING, R_INT}, &GivePlotXP);
    insert(715, "GetMinOneHP", R_INT, {R_OBJECT}, &GetMinOneHP);
    insert(716, "SetMinOneHP", R_VOID, {R_OBJECT, R_INT}, &SetMinOneHP);
    insert(719, "SetGlobalFadeIn", R_VOID, {R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT}, &SetGlobalFadeIn);
    insert(720, "SetGlobalFadeOut", R_VOID, {R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT}, &SetGlobalFadeOut);
    insert(721, "GetLastHostileTarget", R_OBJECT, {R_OBJECT}, &GetLastHostileTarget);
    insert(722, "GetLastAttackAction", R_INT, {R_OBJECT}, &GetLastAttackAction);
    insert(723, "GetLastForcePowerUsed", R_INT, {R_OBJECT}, &GetLastForcePowerUsed);
    insert(724, "GetLastCombatFeatUsed", R_INT, {R_OBJECT}, &GetLastCombatFeatUsed);
    insert(725, "GetLastAttackResult", R_INT, {R_OBJECT}, &GetLastAttackResult);
    insert(726, "GetWasForcePowerSuccessful", R_INT, {R_OBJECT}, &GetWasForcePowerSuccessful);
    insert(727, "GetFirstAttacker", R_OBJECT, {R_OBJECT}, &GetFirstAttacker);
    insert(728, "GetNextAttacker", R_OBJECT, {R_OBJECT}, &GetNextAttacker);
    insert(729, "SetFormation", R_VOID, {R_OBJECT, R_OBJECT, R_INT, R_INT}, &SetFormation);
    insert(731, "SetForcePowerUnsuccessful", R_VOID, {R_INT, R_OBJECT}, &SetForcePowerUnsuccessful);
    insert(732, "GetIsDebilitated", R_INT, {R_OBJECT}, &GetIsDebilitated);
    insert(733, "PlayMovie", R_VOID, {R_STRING}, &PlayMovie);
    insert(734, "SaveNPCState", R_VOID, {R_INT}, &SaveNPCState);
    insert(735, "GetCategoryFromTalent", R_INT, {R_TALENT}, &GetCategoryFromTalent);
    insert(736, "SurrenderByFaction", R_VOID, {R_INT, R_INT}, &SurrenderByFaction);
    insert(737, "ChangeFactionByFaction", R_VOID, {R_INT, R_INT}, &ChangeFactionByFaction);
    insert(738, "PlayRoomAnimation", R_VOID, {R_STRING, R_INT}, &PlayRoomAnimation);
    insert(739, "ShowGalaxyMap", R_VOID, {R_INT}, &ShowGalaxyMap);
    insert(740, "SetPlanetSelectable", R_VOID, {R_INT, R_INT}, &SetPlanetSelectable);
    insert(741, "GetPlanetSelectable", R_INT, {R_INT}, &GetPlanetSelectable);
    insert(742, "SetPlanetAvailable", R_VOID, {R_INT, R_INT}, &SetPlanetAvailable);
    insert(743, "GetPlanetAvailable", R_INT, {R_INT}, &GetPlanetAvailable);
    insert(744, "GetSelectedPlanet", R_INT, {}, &GetSelectedPlanet);
    insert(745, "SoundObjectFadeAndStop", R_VOID, {R_OBJECT, R_FLOAT}, &SoundObjectFadeAndStop);
    insert(746, "SetAreaFogColor", R_VOID, {R_OBJECT, R_FLOAT, R_FLOAT, R_FLOAT}, &SetAreaFogColor);
    insert(747, "ChangeItemCost", R_VOID, {R_STRING, R_FLOAT}, &ChangeItemCost);
    insert(748, "GetIsLiveContentAvailable", R_INT, {R_INT}, &GetIsLiveContentAvailable);
    insert(749, "ResetDialogState", R_VOID, {}, &ResetDialogState);
    insert(750, "SetGoodEvilValue", R_VOID, {R_OBJECT, R_INT}, &SetGoodEvilValue);
    insert(751, "GetIsPoisoned", R_INT, {R_OBJECT}, &GetIsPoisoned);
    insert(752, "GetSpellTarget", R_OBJECT, {R_OBJECT}, &GetSpellTarget);
    insert(753, "SetSoloMode", R_VOID, {R_INT}, &SetSoloMode);
    insert(757, "CancelPostDialogCharacterSwitch", R_VOID, {}, &CancelPostDialogCharacterSwitch);
    insert(758, "SetMaxHitPoints", R_VOID, {R_OBJECT, R_INT}, &SetMaxHitPoints);
    insert(759, "NoClicksFor", R_VOID, {R_FLOAT}, &NoClicksFor);
    insert(760, "HoldWorldFadeInForDialog", R_VOID, {}, &HoldWorldFadeInForDialog);
    insert(761, "ShipBuild", R_INT, {}, &ShipBuild);
    insert(762, "SurrenderRetainBuffs", R_VOID, {}, &SurrenderRetainBuffs);
    insert(763, "SuppressStatusSummaryEntry", R_VOID, {R_INT}, &SuppressStatusSummaryEntry);
    insert(764, "GetCheatCode", R_INT, {R_INT}, &GetCheatCode);
    insert(765, "SetMusicVolume", R_VOID, {R_FLOAT}, &SetMusicVolume);
    insert(766, "CreateItemOnFloor", R_OBJECT, {R_STRING, R_LOCATION, R_INT}, &CreateItemOnFloor);
    insert(767, "SetAvailableNPCId", R_VOID, {R_INT, R_OBJECT}, &SetAvailableNPCId);
    insert(768, "IsMoviePlaying", R_INT, {}, &IsMoviePlaying);
    insert(769, "QueueMovie", R_VOID, {R_STRING, R_INT}, &QueueMovie);
    insert(770, "PlayMovieQueue", R_VOID, {R_INT}, &PlayMovieQueue);
    insert(771, "YavinHackCloseDoor", R_VOID, {R_OBJECT}, &YavinHackDoorClose);
}

void Routines::registerMainTslRoutines() {
    insert(0, "Random", R_INT, {R_INT}, &Random);
    insert(1, "PrintString", R_VOID, {R_STRING}, &PrintString);
    insert(2, "PrintFloat", R_VOID, {R_FLOAT, R_INT, R_INT}, &PrintFloat);
    insert(3, "FloatToString", R_STRING, {R_FLOAT, R_INT, R_INT}, &FloatToString);
    insert(4, "PrintInteger", R_VOID, {R_INT}, &PrintInteger);
    insert(5, "PrintObject", R_VOID, {R_OBJECT}, &PrintObject);
    insert(6, "AssignCommand", R_VOID, {R_OBJECT, R_ACTION}, &AssignCommand);
    insert(7, "DelayCommand", R_VOID, {R_FLOAT, R_ACTION}, &DelayCommand);
    insert(8, "ExecuteScript", R_VOID, {R_STRING, R_OBJECT, R_INT}, &ExecuteScript);
    insert(9, "ClearAllActions", R_VOID, {}, &ClearAllActions);
    insert(10, "SetFacing", R_VOID, {R_FLOAT}, &SetFacing);
    insert(11, "SwitchPlayerCharacter", R_INT, {R_INT}, &SwitchPlayerCharacter);
    insert(12, "SetTime", R_VOID, {R_INT, R_INT, R_INT, R_INT}, &SetTime);
    insert(13, "SetPartyLeader", R_INT, {R_INT}, &SetPartyLeader);
    insert(14, "SetAreaUnescapable", R_VOID, {R_INT}, &SetAreaUnescapable);
    insert(15, "GetAreaUnescapable", R_INT, {}, &GetAreaUnescapable);
    insert(16, "GetTimeHour", R_INT, {}, &GetTimeHour);
    insert(17, "GetTimeMinute", R_INT, {}, &GetTimeMinute);
    insert(18, "GetTimeSecond", R_INT, {}, &GetTimeSecond);
    insert(19, "GetTimeMillisecond", R_INT, {}, &GetTimeMillisecond);
    insert(24, "GetArea", R_OBJECT, {R_OBJECT}, &GetArea);
    insert(25, "GetEnteringObject", R_OBJECT, {}, &GetEnteringObject);
    insert(26, "GetExitingObject", R_OBJECT, {}, &GetExitingObject);
    insert(27, "GetPosition", R_VECTOR, {R_OBJECT}, &GetPosition);
    insert(28, "GetFacing", R_FLOAT, {R_OBJECT}, &GetFacing);
    insert(29, "GetItemPossessor", R_OBJECT, {R_OBJECT}, &GetItemPossessor);
    insert(30, "GetItemPossessedBy", R_OBJECT, {R_OBJECT, R_STRING}, &GetItemPossessedBy);
    insert(31, "CreateItemOnObject", R_OBJECT, {R_STRING, R_OBJECT, R_INT, R_INT}, &CreateItemOnObject);
    insert(36, "GetLastAttacker", R_OBJECT, {R_OBJECT}, &GetLastAttacker);
    insert(38, "GetNearestCreature", R_OBJECT, {R_INT, R_INT, R_OBJECT, R_INT, R_INT, R_INT, R_INT, R_INT}, &GetNearestCreature);
    insert(41, "GetDistanceToObject", R_FLOAT, {R_OBJECT}, &GetDistanceToObject);
    insert(42, "GetIsObjectValid", R_INT, {R_OBJECT}, &GetIsObjectValid);
    insert(45, "SetCameraFacing", R_VOID, {R_FLOAT}, &SetCameraFacing);
    insert(46, "PlaySound", R_VOID, {R_STRING}, &PlaySound);
    insert(47, "GetSpellTargetObject", R_OBJECT, {}, &GetSpellTargetObject);
    insert(49, "GetCurrentHitPoints", R_INT, {R_OBJECT}, &GetCurrentHitPoints);
    insert(50, "GetMaxHitPoints", R_INT, {R_OBJECT}, &GetMaxHitPoints);
    insert(52, "GetLastItemEquipped", R_OBJECT, {}, &GetLastItemEquipped);
    insert(53, "GetSubScreenID", R_INT, {}, &GetSubScreenID);
    insert(54, "CancelCombat", R_VOID, {R_OBJECT, R_INT}, &CancelCombat);
    insert(55, "GetCurrentForcePoints", R_INT, {R_OBJECT}, &GetCurrentForcePoints);
    insert(56, "GetMaxForcePoints", R_INT, {R_OBJECT}, &GetMaxForcePoints);
    insert(57, "PauseGame", R_VOID, {R_INT}, &PauseGame);
    insert(58, "SetPlayerRestrictMode", R_VOID, {R_INT}, &SetPlayerRestrictMode);
    insert(59, "GetStringLength", R_INT, {R_STRING}, &GetStringLength);
    insert(60, "GetStringUpperCase", R_STRING, {R_STRING}, &GetStringUpperCase);
    insert(61, "GetStringLowerCase", R_STRING, {R_STRING}, &GetStringLowerCase);
    insert(62, "GetStringRight", R_STRING, {R_STRING, R_INT}, &GetStringRight);
    insert(63, "GetStringLeft", R_STRING, {R_STRING, R_INT}, &GetStringLeft);
    insert(64, "InsertString", R_STRING, {R_STRING, R_STRING, R_INT}, &InsertString);
    insert(65, "GetSubString", R_STRING, {R_STRING, R_INT, R_INT}, &GetSubString);
    insert(66, "FindSubString", R_INT, {R_STRING, R_STRING}, &FindSubString);
    insert(67, "fabs", R_FLOAT, {R_FLOAT}, &fabs);
    insert(68, "cos", R_FLOAT, {R_FLOAT}, &cos);
    insert(69, "sin", R_FLOAT, {R_FLOAT}, &sin);
    insert(70, "tan", R_FLOAT, {R_FLOAT}, &tan);
    insert(71, "acos", R_FLOAT, {R_FLOAT}, &acos);
    insert(72, "asin", R_FLOAT, {R_FLOAT}, &asin);
    insert(73, "atan", R_FLOAT, {R_FLOAT}, &atan);
    insert(74, "log", R_FLOAT, {R_FLOAT}, &log);
    insert(75, "pow", R_FLOAT, {R_FLOAT, R_FLOAT}, &pow);
    insert(76, "sqrt", R_FLOAT, {R_FLOAT}, &sqrt);
    insert(77, "abs", R_INT, {R_INT}, &abs);
    insert(83, "GetPlayerRestrictMode", R_INT, {R_OBJECT}, &GetPlayerRestrictMode);
    insert(84, "GetCasterLevel", R_INT, {R_OBJECT}, &GetCasterLevel);
    insert(85, "GetFirstEffect", R_EFFECT, {R_OBJECT}, &GetFirstEffect);
    insert(86, "GetNextEffect", R_EFFECT, {R_OBJECT}, &GetNextEffect);
    insert(87, "RemoveEffect", R_VOID, {R_OBJECT, R_EFFECT}, &RemoveEffect);
    insert(88, "GetIsEffectValid", R_INT, {R_EFFECT}, &GetIsEffectValid);
    insert(89, "GetEffectDurationType", R_INT, {R_EFFECT}, &GetEffectDurationType);
    insert(90, "GetEffectSubType", R_INT, {R_EFFECT}, &GetEffectSubType);
    insert(91, "GetEffectCreator", R_OBJECT, {R_EFFECT}, &GetEffectCreator);
    insert(92, "IntToString", R_STRING, {R_INT}, &IntToString);
    insert(93, "GetFirstObjectInArea", R_OBJECT, {R_OBJECT, R_INT}, &GetFirstObjectInArea);
    insert(94, "GetNextObjectInArea", R_OBJECT, {R_OBJECT, R_INT}, &GetNextObjectInArea);
    insert(95, "d2", R_INT, {R_INT}, &d2);
    insert(96, "d3", R_INT, {R_INT}, &d3);
    insert(97, "d4", R_INT, {R_INT}, &d4);
    insert(98, "d6", R_INT, {R_INT}, &d6);
    insert(99, "d8", R_INT, {R_INT}, &d8);
    insert(100, "d10", R_INT, {R_INT}, &d10);
    insert(101, "d12", R_INT, {R_INT}, &d12);
    insert(102, "d20", R_INT, {R_INT}, &d20);
    insert(103, "d100", R_INT, {R_INT}, &d100);
    insert(104, "VectorMagnitude", R_FLOAT, {R_VECTOR}, &VectorMagnitude);
    insert(105, "GetMetaMagicFeat", R_INT, {}, &GetMetaMagicFeat);
    insert(106, "GetObjectType", R_INT, {R_OBJECT}, &GetObjectType);
    insert(107, "GetRacialType", R_INT, {R_OBJECT}, &GetRacialType);
    insert(108, "FortitudeSave", R_INT, {R_OBJECT, R_INT, R_INT, R_OBJECT}, &FortitudeSave);
    insert(109, "ReflexSave", R_INT, {R_OBJECT, R_INT, R_INT, R_OBJECT}, &ReflexSave);
    insert(110, "WillSave", R_INT, {R_OBJECT, R_INT, R_INT, R_OBJECT}, &WillSave);
    insert(111, "GetSpellSaveDC", R_INT, {}, &GetSpellSaveDC);
    insert(112, "MagicalEffect", R_EFFECT, {R_EFFECT}, &MagicalEffect);
    insert(113, "SupernaturalEffect", R_EFFECT, {R_EFFECT}, &SupernaturalEffect);
    insert(114, "ExtraordinaryEffect", R_EFFECT, {R_EFFECT}, &ExtraordinaryEffect);
    insert(116, "GetAC", R_INT, {R_OBJECT, R_INT}, &GetAC);
    insert(121, "RoundsToSeconds", R_FLOAT, {R_INT}, &RoundsToSeconds);
    insert(122, "HoursToSeconds", R_FLOAT, {R_INT}, &HoursToSeconds);
    insert(123, "TurnsToSeconds", R_FLOAT, {R_INT}, &TurnsToSeconds);
    insert(124, "SoundObjectSetFixedVariance", R_VOID, {R_OBJECT, R_FLOAT}, &SoundObjectSetFixedVariance);
    insert(125, "GetGoodEvilValue", R_INT, {R_OBJECT}, &GetGoodEvilValue);
    insert(126, "GetPartyMemberCount", R_INT, {}, &GetPartyMemberCount);
    insert(127, "GetAlignmentGoodEvil", R_INT, {R_OBJECT}, &GetAlignmentGoodEvil);
    insert(128, "GetFirstObjectInShape", R_OBJECT, {R_INT, R_FLOAT, R_LOCATION, R_INT, R_INT, R_VECTOR}, &GetFirstObjectInShape);
    insert(129, "GetNextObjectInShape", R_OBJECT, {R_INT, R_FLOAT, R_LOCATION, R_INT, R_INT, R_VECTOR}, &GetNextObjectInShape);
    insert(131, "SignalEvent", R_VOID, {R_OBJECT, R_EVENT}, &SignalEvent);
    insert(132, "EventUserDefined", R_EVENT, {R_INT}, &EventUserDefined);
    insert(137, "VectorNormalize", R_VECTOR, {R_VECTOR}, &VectorNormalize);
    insert(138, "GetItemStackSize", R_INT, {R_OBJECT}, &GetItemStackSize);
    insert(139, "GetAbilityScore", R_INT, {R_OBJECT, R_INT}, &GetAbilityScore);
    insert(140, "GetIsDead", R_INT, {R_OBJECT}, &GetIsDead);
    insert(141, "PrintVector", R_VOID, {R_VECTOR, R_INT}, &PrintVector);
    insert(142, "Vector", R_VECTOR, {R_FLOAT, R_FLOAT, R_FLOAT}, &Vector);
    insert(143, "SetFacingPoint", R_VOID, {R_VECTOR}, &SetFacingPoint);
    insert(144, "AngleToVector", R_VECTOR, {R_FLOAT}, &AngleToVector);
    insert(145, "VectorToAngle", R_FLOAT, {R_VECTOR}, &VectorToAngle);
    insert(146, "TouchAttackMelee", R_INT, {R_OBJECT, R_INT}, &TouchAttackMelee);
    insert(147, "TouchAttackRanged", R_INT, {R_OBJECT, R_INT}, &TouchAttackRanged);
    insert(150, "SetItemStackSize", R_VOID, {R_OBJECT, R_INT}, &SetItemStackSize);
    insert(151, "GetDistanceBetween", R_FLOAT, {R_OBJECT, R_OBJECT}, &GetDistanceBetween);
    insert(152, "SetReturnStrref", R_VOID, {R_INT, R_INT, R_INT}, &SetReturnStrref);
    insert(155, "GetItemInSlot", R_OBJECT, {R_INT, R_OBJECT}, &GetItemInSlot);
    insert(160, "SetGlobalString", R_VOID, {R_STRING, R_STRING}, &SetGlobalString);
    insert(162, "SetCommandable", R_VOID, {R_INT, R_OBJECT}, &SetCommandable);
    insert(163, "GetCommandable", R_INT, {R_OBJECT}, &GetCommandable);
    insert(166, "GetHitDice", R_INT, {R_OBJECT}, &GetHitDice);
    insert(168, "GetTag", R_STRING, {R_OBJECT}, &GetTag);
    insert(169, "ResistForce", R_INT, {R_OBJECT, R_OBJECT}, &ResistForce);
    insert(170, "GetEffectType", R_INT, {R_EFFECT}, &GetEffectType);
    insert(172, "GetFactionEqual", R_INT, {R_OBJECT, R_OBJECT}, &GetFactionEqual);
    insert(173, "ChangeFaction", R_VOID, {R_OBJECT, R_OBJECT}, &ChangeFaction);
    insert(174, "GetIsListening", R_INT, {R_OBJECT}, &GetIsListening);
    insert(175, "SetListening", R_VOID, {R_OBJECT, R_INT}, &SetListening);
    insert(176, "SetListenPattern", R_VOID, {R_OBJECT, R_STRING, R_INT}, &SetListenPattern);
    insert(177, "TestStringAgainstPattern", R_INT, {R_STRING, R_STRING}, &TestStringAgainstPattern);
    insert(178, "GetMatchedSubstring", R_STRING, {R_INT}, &GetMatchedSubstring);
    insert(179, "GetMatchedSubstringsCount", R_INT, {}, &GetMatchedSubstringsCount);
    insert(181, "GetFactionWeakestMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionWeakestMember);
    insert(182, "GetFactionStrongestMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionStrongestMember);
    insert(183, "GetFactionMostDamagedMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionMostDamagedMember);
    insert(184, "GetFactionLeastDamagedMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionLeastDamagedMember);
    insert(185, "GetFactionGold", R_INT, {R_OBJECT}, &GetFactionGold);
    insert(186, "GetFactionAverageReputation", R_INT, {R_OBJECT, R_OBJECT}, &GetFactionAverageReputation);
    insert(187, "GetFactionAverageGoodEvilAlignment", R_INT, {R_OBJECT}, &GetFactionAverageGoodEvilAlignment);
    insert(188, "SoundObjectGetFixedVariance", R_FLOAT, {R_OBJECT}, &SoundObjectGetFixedVariance);
    insert(189, "GetFactionAverageLevel", R_INT, {R_OBJECT}, &GetFactionAverageLevel);
    insert(190, "GetFactionAverageXP", R_INT, {R_OBJECT}, &GetFactionAverageXP);
    insert(191, "GetFactionMostFrequentClass", R_INT, {R_OBJECT}, &GetFactionMostFrequentClass);
    insert(192, "GetFactionWorstAC", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionWorstAC);
    insert(193, "GetFactionBestAC", R_OBJECT, {R_OBJECT, R_INT}, &GetFactionBestAC);
    insert(194, "GetGlobalString", R_STRING, {R_STRING}, &GetGlobalString);
    insert(195, "GetListenPatternNumber", R_INT, {}, &GetListenPatternNumber);
    insert(197, "GetWaypointByTag", R_OBJECT, {R_STRING}, &GetWaypointByTag);
    insert(198, "GetTransitionTarget", R_OBJECT, {R_OBJECT}, &GetTransitionTarget);
    insert(200, "GetObjectByTag", R_OBJECT, {R_STRING, R_INT}, &GetObjectByTag);
    insert(201, "AdjustAlignment", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT}, &AdjustAlignment);
    insert(203, "SetAreaTransitionBMP", R_VOID, {R_INT, R_STRING}, &SetAreaTransitionBMP);
    insert(208, "GetReputation", R_INT, {R_OBJECT, R_OBJECT}, &GetReputation);
    insert(209, "AdjustReputation", R_VOID, {R_OBJECT, R_OBJECT, R_INT}, &AdjustReputation);
    insert(210, "GetModuleFileName", R_STRING, {}, &GetModuleFileName);
    insert(211, "GetGoingToBeAttackedBy", R_OBJECT, {R_OBJECT}, &GetGoingToBeAttackedBy);
    insert(213, "GetLocation", R_LOCATION, {R_OBJECT}, &GetLocation);
    insert(215, "Location", R_LOCATION, {R_VECTOR, R_FLOAT}, &CreateLocation);
    insert(216, "ApplyEffectAtLocation", R_VOID, {R_INT, R_EFFECT, R_LOCATION, R_FLOAT}, &ApplyEffectAtLocation);
    insert(217, "GetIsPC", R_INT, {R_OBJECT}, &GetIsPC);
    insert(218, "FeetToMeters", R_FLOAT, {R_FLOAT}, &FeetToMeters);
    insert(219, "YardsToMeters", R_FLOAT, {R_FLOAT}, &YardsToMeters);
    insert(220, "ApplyEffectToObject", R_VOID, {R_INT, R_EFFECT, R_OBJECT, R_FLOAT}, &ApplyEffectToObject);
    insert(221, "SpeakString", R_VOID, {R_STRING, R_INT}, &SpeakString);
    insert(222, "GetSpellTargetLocation", R_LOCATION, {}, &GetSpellTargetLocation);
    insert(223, "GetPositionFromLocation", R_VECTOR, {R_LOCATION}, &GetPositionFromLocation);
    insert(225, "GetFacingFromLocation", R_FLOAT, {R_LOCATION}, &GetFacingFromLocation);
    insert(226, "GetNearestCreatureToLocation", R_OBJECT, {R_INT, R_INT, R_LOCATION, R_INT, R_INT, R_INT, R_INT, R_INT}, &GetNearestCreatureToLocation);
    insert(227, "GetNearestObject", R_OBJECT, {R_INT, R_OBJECT, R_INT}, &GetNearestObject);
    insert(228, "GetNearestObjectToLocation", R_OBJECT, {R_INT, R_LOCATION, R_INT}, &GetNearestObjectToLocation);
    insert(229, "GetNearestObjectByTag", R_OBJECT, {R_STRING, R_OBJECT, R_INT}, &GetNearestObjectByTag);
    insert(230, "IntToFloat", R_FLOAT, {R_INT}, &IntToFloat);
    insert(231, "FloatToInt", R_INT, {R_FLOAT}, &FloatToInt);
    insert(232, "StringToInt", R_INT, {R_STRING}, &StringToInt);
    insert(233, "StringToFloat", R_FLOAT, {R_STRING}, &StringToFloat);
    insert(235, "GetIsEnemy", R_INT, {R_OBJECT, R_OBJECT}, &GetIsEnemy);
    insert(236, "GetIsFriend", R_INT, {R_OBJECT, R_OBJECT}, &GetIsFriend);
    insert(237, "GetIsNeutral", R_INT, {R_OBJECT, R_OBJECT}, &GetIsNeutral);
    insert(238, "GetPCSpeaker", R_OBJECT, {}, &GetPCSpeaker);
    insert(239, "GetStringByStrRef", R_STRING, {R_INT}, &GetStringByStrRef);
    insert(241, "DestroyObject", R_VOID, {R_OBJECT, R_FLOAT, R_INT, R_FLOAT, R_INT}, &DestroyObject);
    insert(242, "GetModule", R_OBJECT, {}, &GetModule);
    insert(243, "CreateObject", R_OBJECT, {R_INT, R_STRING, R_LOCATION, R_INT}, &CreateObject);
    insert(244, "EventSpellCastAt", R_EVENT, {R_OBJECT, R_INT, R_INT}, &EventSpellCastAt);
    insert(245, "GetLastSpellCaster", R_OBJECT, {}, &GetLastSpellCaster);
    insert(246, "GetLastSpell", R_INT, {}, &GetLastSpell);
    insert(247, "GetUserDefinedEventNumber", R_INT, {}, &GetUserDefinedEventNumber);
    insert(248, "GetSpellId", R_INT, {}, &GetSpellId);
    insert(249, "RandomName", R_STRING, {}, &RandomName);
    insert(251, "GetLoadFromSaveGame", R_INT, {}, &GetLoadFromSaveGame);
    insert(253, "GetName", R_STRING, {R_OBJECT}, &GetName);
    insert(254, "GetLastSpeaker", R_OBJECT, {}, &GetLastSpeaker);
    insert(255, "BeginConversation", R_INT, {R_STRING, R_OBJECT}, &BeginConversation);
    insert(256, "GetLastPerceived", R_OBJECT, {}, &GetLastPerceived);
    insert(257, "GetLastPerceptionHeard", R_INT, {}, &GetLastPerceptionHeard);
    insert(258, "GetLastPerceptionInaudible", R_INT, {}, &GetLastPerceptionInaudible);
    insert(259, "GetLastPerceptionSeen", R_INT, {}, &GetLastPerceptionSeen);
    insert(260, "GetLastClosedBy", R_OBJECT, {}, &GetLastClosedBy);
    insert(261, "GetLastPerceptionVanished", R_INT, {}, &GetLastPerceptionVanished);
    insert(262, "GetFirstInPersistentObject", R_OBJECT, {R_OBJECT, R_INT, R_INT}, &GetFirstInPersistentObject);
    insert(263, "GetNextInPersistentObject", R_OBJECT, {R_OBJECT, R_INT, R_INT}, &GetNextInPersistentObject);
    insert(264, "GetAreaOfEffectCreator", R_OBJECT, {R_OBJECT}, &GetAreaOfEffectCreator);
    insert(265, "ShowLevelUpGUI", R_INT, {}, &ShowLevelUpGUI);
    insert(266, "SetItemNonEquippable", R_VOID, {R_OBJECT, R_INT}, &SetItemNonEquippable);
    insert(267, "GetButtonMashCheck", R_INT, {}, &GetButtonMashCheck);
    insert(268, "SetButtonMashCheck", R_VOID, {R_INT}, &SetButtonMashCheck);
    insert(271, "GiveItem", R_VOID, {R_OBJECT, R_OBJECT}, &GiveItem);
    insert(272, "ObjectToString", R_STRING, {R_OBJECT}, &ObjectToString);
    insert(274, "GetIsImmune", R_INT, {R_OBJECT, R_INT, R_OBJECT}, &GetIsImmune);
    insert(276, "GetEncounterActive", R_INT, {R_OBJECT}, &GetEncounterActive);
    insert(277, "SetEncounterActive", R_VOID, {R_INT, R_OBJECT}, &SetEncounterActive);
    insert(278, "GetEncounterSpawnsMax", R_INT, {R_OBJECT}, &GetEncounterSpawnsMax);
    insert(279, "SetEncounterSpawnsMax", R_VOID, {R_INT, R_OBJECT}, &SetEncounterSpawnsMax);
    insert(280, "GetEncounterSpawnsCurrent", R_INT, {R_OBJECT}, &GetEncounterSpawnsCurrent);
    insert(281, "SetEncounterSpawnsCurrent", R_VOID, {R_INT, R_OBJECT}, &SetEncounterSpawnsCurrent);
    insert(282, "GetModuleItemAcquired", R_OBJECT, {}, &GetModuleItemAcquired);
    insert(283, "GetModuleItemAcquiredFrom", R_OBJECT, {}, &GetModuleItemAcquiredFrom);
    insert(284, "SetCustomToken", R_VOID, {R_INT, R_STRING}, &SetCustomToken);
    insert(285, "GetHasFeat", R_INT, {R_INT, R_OBJECT}, &GetHasFeat);
    insert(286, "GetHasSkill", R_INT, {R_INT, R_OBJECT}, &GetHasSkill);
    insert(289, "GetObjectSeen", R_INT, {R_OBJECT, R_OBJECT}, &GetObjectSeen);
    insert(290, "GetObjectHeard", R_INT, {R_OBJECT, R_OBJECT}, &GetObjectHeard);
    insert(291, "GetLastPlayerDied", R_OBJECT, {}, &GetLastPlayerDied);
    insert(292, "GetModuleItemLost", R_OBJECT, {}, &GetModuleItemLost);
    insert(293, "GetModuleItemLostBy", R_OBJECT, {}, &GetModuleItemLostBy);
    insert(295, "EventConversation", R_EVENT, {}, &EventConversation);
    insert(296, "SetEncounterDifficulty", R_VOID, {R_INT, R_OBJECT}, &SetEncounterDifficulty);
    insert(297, "GetEncounterDifficulty", R_INT, {R_OBJECT}, &GetEncounterDifficulty);
    insert(298, "GetDistanceBetweenLocations", R_FLOAT, {R_LOCATION, R_LOCATION}, &GetDistanceBetweenLocations);
    insert(299, "GetReflexAdjustedDamage", R_INT, {R_INT, R_OBJECT, R_INT, R_INT, R_OBJECT}, &GetReflexAdjustedDamage);
    insert(300, "PlayAnimation", R_VOID, {R_INT, R_FLOAT, R_FLOAT}, &PlayAnimation);
    insert(301, "TalentSpell", R_TALENT, {R_INT}, &TalentSpell);
    insert(302, "TalentFeat", R_TALENT, {R_INT}, &TalentFeat);
    insert(303, "TalentSkill", R_TALENT, {R_INT}, &TalentSkill);
    insert(304, "GetHasSpellEffect", R_INT, {R_INT, R_OBJECT}, &GetHasSpellEffect);
    insert(305, "GetEffectSpellId", R_INT, {R_EFFECT}, &GetEffectSpellId);
    insert(306, "GetCreatureHasTalent", R_INT, {R_TALENT, R_OBJECT}, &GetCreatureHasTalent);
    insert(307, "GetCreatureTalentRandom", R_TALENT, {R_INT, R_OBJECT, R_INT}, &GetCreatureTalentRandom);
    insert(308, "GetCreatureTalentBest", R_TALENT, {R_INT, R_INT, R_OBJECT, R_INT, R_INT, R_INT}, &GetCreatureTalentBest);
    insert(311, "GetGoldPieceValue", R_INT, {R_OBJECT}, &GetGoldPieceValue);
    insert(312, "GetIsPlayableRacialType", R_INT, {R_OBJECT}, &GetIsPlayableRacialType);
    insert(313, "JumpToLocation", R_VOID, {R_LOCATION}, &JumpToLocation);
    insert(315, "GetSkillRank", R_INT, {R_INT, R_OBJECT}, &GetSkillRank);
    insert(316, "GetAttackTarget", R_OBJECT, {R_OBJECT}, &GetAttackTarget);
    insert(317, "GetLastAttackType", R_INT, {R_OBJECT}, &GetLastAttackType);
    insert(318, "GetLastAttackMode", R_INT, {R_OBJECT}, &GetLastAttackMode);
    insert(319, "GetDistanceBetween2D", R_FLOAT, {R_OBJECT, R_OBJECT}, &GetDistanceBetween2D);
    insert(320, "GetIsInCombat", R_INT, {R_OBJECT, R_INT}, &GetIsInCombat);
    insert(321, "GetLastAssociateCommand", R_INT, {R_OBJECT}, &GetLastAssociateCommand);
    insert(322, "GiveGoldToCreature", R_VOID, {R_OBJECT, R_INT}, &GiveGoldToCreature);
    insert(323, "SetIsDestroyable", R_VOID, {R_INT, R_INT, R_INT}, &SetIsDestroyable);
    insert(324, "SetLocked", R_VOID, {R_OBJECT, R_INT}, &SetLocked);
    insert(325, "GetLocked", R_INT, {R_OBJECT}, &GetLocked);
    insert(326, "GetClickingObject", R_OBJECT, {}, &GetClickingObject);
    insert(327, "SetAssociateListenPatterns", R_VOID, {R_OBJECT}, &SetAssociateListenPatterns);
    insert(328, "GetLastWeaponUsed", R_OBJECT, {R_OBJECT}, &GetLastWeaponUsed);
    insert(330, "GetLastUsedBy", R_OBJECT, {}, &GetLastUsedBy);
    insert(331, "GetAbilityModifier", R_INT, {R_INT, R_OBJECT}, &GetAbilityModifier);
    insert(332, "GetIdentified", R_INT, {R_OBJECT}, &GetIdentified);
    insert(333, "SetIdentified", R_VOID, {R_OBJECT, R_INT}, &SetIdentified);
    insert(334, "GetDistanceBetweenLocations2D", R_FLOAT, {R_LOCATION, R_LOCATION}, &GetDistanceBetweenLocations2D);
    insert(335, "GetDistanceToObject2D", R_FLOAT, {R_OBJECT}, &GetDistanceToObject2D);
    insert(336, "GetBlockingDoor", R_OBJECT, {}, &GetBlockingDoor);
    insert(337, "GetIsDoorActionPossible", R_INT, {R_OBJECT, R_INT}, &GetIsDoorActionPossible);
    insert(338, "DoDoorAction", R_VOID, {R_OBJECT, R_INT}, &DoDoorAction);
    insert(339, "GetFirstItemInInventory", R_OBJECT, {R_OBJECT}, &GetFirstItemInInventory);
    insert(340, "GetNextItemInInventory", R_OBJECT, {R_OBJECT}, &GetNextItemInInventory);
    insert(341, "GetClassByPosition", R_INT, {R_INT, R_OBJECT}, &GetClassByPosition);
    insert(342, "GetLevelByPosition", R_INT, {R_INT, R_OBJECT}, &GetLevelByPosition);
    insert(343, "GetLevelByClass", R_INT, {R_INT, R_OBJECT}, &GetLevelByClass);
    insert(344, "GetDamageDealtByType", R_INT, {R_INT}, &GetDamageDealtByType);
    insert(345, "GetTotalDamageDealt", R_INT, {}, &GetTotalDamageDealt);
    insert(346, "GetLastDamager", R_OBJECT, {}, &GetLastDamager);
    insert(347, "GetLastDisarmed", R_OBJECT, {}, &GetLastDisarmed);
    insert(348, "GetLastDisturbed", R_OBJECT, {}, &GetLastDisturbed);
    insert(349, "GetLastLocked", R_OBJECT, {}, &GetLastLocked);
    insert(350, "GetLastUnlocked", R_OBJECT, {}, &GetLastUnlocked);
    insert(352, "GetInventoryDisturbType", R_INT, {}, &GetInventoryDisturbType);
    insert(353, "GetInventoryDisturbItem", R_OBJECT, {}, &GetInventoryDisturbItem);
    insert(354, "ShowUpgradeScreen", R_VOID, {R_OBJECT, R_OBJECT, R_INT, R_INT, R_STRING}, &ShowUpgradeScreen);
    insert(355, "VersusAlignmentEffect", R_EFFECT, {R_EFFECT, R_INT, R_INT}, &VersusAlignmentEffect);
    insert(356, "VersusRacialTypeEffect", R_EFFECT, {R_EFFECT, R_INT}, &VersusRacialTypeEffect);
    insert(357, "VersusTrapEffect", R_EFFECT, {R_EFFECT}, &VersusTrapEffect);
    insert(358, "GetGender", R_INT, {R_OBJECT}, &GetGender);
    insert(359, "GetIsTalentValid", R_INT, {R_TALENT}, &GetIsTalentValid);
    insert(361, "GetAttemptedAttackTarget", R_OBJECT, {}, &GetAttemptedAttackTarget);
    insert(362, "GetTypeFromTalent", R_INT, {R_TALENT}, &GetTypeFromTalent);
    insert(363, "GetIdFromTalent", R_INT, {R_TALENT}, &GetIdFromTalent);
    insert(364, "PlayPazaak", R_VOID, {R_INT, R_STRING, R_INT, R_INT, R_OBJECT}, &PlayPazaak);
    insert(365, "GetLastPazaakResult", R_INT, {}, &GetLastPazaakResult);
    insert(366, "DisplayFeedBackText", R_VOID, {R_OBJECT, R_INT}, &DisplayFeedBackText);
    insert(367, "AddJournalQuestEntry", R_VOID, {R_STRING, R_INT, R_INT}, &AddJournalQuestEntry);
    insert(368, "RemoveJournalQuestEntry", R_VOID, {R_STRING}, &RemoveJournalQuestEntry);
    insert(369, "GetJournalEntry", R_INT, {R_STRING}, &GetJournalEntry);
    insert(370, "PlayRumblePattern", R_INT, {R_INT}, &PlayRumblePattern);
    insert(371, "StopRumblePattern", R_INT, {R_INT}, &StopRumblePattern);
    insert(374, "SendMessageToPC", R_VOID, {R_OBJECT, R_STRING}, &SendMessageToPC);
    insert(375, "GetAttemptedSpellTarget", R_OBJECT, {}, &GetAttemptedSpellTarget);
    insert(376, "GetLastOpenedBy", R_OBJECT, {}, &GetLastOpenedBy);
    insert(377, "GetHasSpell", R_INT, {R_INT, R_OBJECT}, &GetHasSpell);
    insert(378, "OpenStore", R_VOID, {R_OBJECT, R_OBJECT, R_INT, R_INT}, &OpenStore);
    insert(380, "GetFirstFactionMember", R_OBJECT, {R_OBJECT, R_INT}, &GetFirstFactionMember);
    insert(381, "GetNextFactionMember", R_OBJECT, {R_OBJECT, R_INT}, &GetNextFactionMember);
    insert(384, "GetJournalQuestExperience", R_INT, {R_STRING}, &GetJournalQuestExperience);
    insert(385, "JumpToObject", R_VOID, {R_OBJECT, R_INT}, &JumpToObject);
    insert(386, "SetMapPinEnabled", R_VOID, {R_OBJECT, R_INT}, &SetMapPinEnabled);
    insert(388, "PopUpGUIPanel", R_VOID, {R_OBJECT, R_INT}, &PopUpGUIPanel);
    insert(389, "AddMultiClass", R_VOID, {R_INT, R_OBJECT}, &AddMultiClass);
    insert(390, "GetIsLinkImmune", R_INT, {R_OBJECT, R_EFFECT}, &GetIsLinkImmune);
    insert(393, "GiveXPToCreature", R_VOID, {R_OBJECT, R_INT}, &GiveXPToCreature);
    insert(394, "SetXP", R_VOID, {R_OBJECT, R_INT}, &SetXP);
    insert(395, "GetXP", R_INT, {R_OBJECT}, &GetXP);
    insert(396, "IntToHexString", R_STRING, {R_INT}, &IntToHexString);
    insert(397, "GetBaseItemType", R_INT, {R_OBJECT}, &GetBaseItemType);
    insert(398, "GetItemHasItemProperty", R_INT, {R_OBJECT, R_INT}, &GetItemHasItemProperty);
    insert(401, "GetItemACValue", R_INT, {R_OBJECT}, &GetItemACValue);
    insert(403, "ExploreAreaForPlayer", R_VOID, {R_OBJECT, R_OBJECT}, &ExploreAreaForPlayer);
    insert(405, "GetIsDay", R_INT, {}, &GetIsDay);
    insert(406, "GetIsNight", R_INT, {}, &GetIsNight);
    insert(407, "GetIsDawn", R_INT, {}, &GetIsDawn);
    insert(408, "GetIsDusk", R_INT, {}, &GetIsDusk);
    insert(409, "GetIsEncounterCreature", R_INT, {R_OBJECT}, &GetIsEncounterCreature);
    insert(410, "GetLastPlayerDying", R_OBJECT, {}, &GetLastPlayerDying);
    insert(411, "GetStartingLocation", R_LOCATION, {}, &GetStartingLocation);
    insert(412, "ChangeToStandardFaction", R_VOID, {R_OBJECT, R_INT}, &ChangeToStandardFaction);
    insert(413, "SoundObjectPlay", R_VOID, {R_OBJECT}, &SoundObjectPlay);
    insert(414, "SoundObjectStop", R_VOID, {R_OBJECT}, &SoundObjectStop);
    insert(415, "SoundObjectSetVolume", R_VOID, {R_OBJECT, R_INT}, &SoundObjectSetVolume);
    insert(416, "SoundObjectSetPosition", R_VOID, {R_OBJECT, R_VECTOR}, &SoundObjectSetPosition);
    insert(417, "SpeakOneLinerConversation", R_VOID, {R_STRING, R_OBJECT}, &SpeakOneLinerConversation);
    insert(418, "GetGold", R_INT, {R_OBJECT}, &GetGold);
    insert(419, "GetLastRespawnButtonPresser", R_OBJECT, {}, &GetLastRespawnButtonPresser);
    insert(421, "SetLightsaberPowered", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT}, &SetLightsaberPowered);
    insert(422, "GetIsWeaponEffective", R_INT, {R_OBJECT, R_INT}, &GetIsWeaponEffective);
    insert(423, "GetLastSpellHarmful", R_INT, {}, &GetLastSpellHarmful);
    insert(424, "EventActivateItem", R_EVENT, {R_OBJECT, R_LOCATION, R_OBJECT}, &EventActivateItem);
    insert(425, "MusicBackgroundPlay", R_VOID, {R_OBJECT}, &MusicBackgroundPlay);
    insert(426, "MusicBackgroundStop", R_VOID, {R_OBJECT}, &MusicBackgroundStop);
    insert(427, "MusicBackgroundSetDelay", R_VOID, {R_OBJECT, R_INT}, &MusicBackgroundSetDelay);
    insert(428, "MusicBackgroundChangeDay", R_VOID, {R_OBJECT, R_INT, R_INT}, &MusicBackgroundChangeDay);
    insert(429, "MusicBackgroundChangeNight", R_VOID, {R_OBJECT, R_INT, R_INT}, &MusicBackgroundChangeNight);
    insert(430, "MusicBattlePlay", R_VOID, {R_OBJECT}, &MusicBattlePlay);
    insert(431, "MusicBattleStop", R_VOID, {R_OBJECT}, &MusicBattleStop);
    insert(432, "MusicBattleChange", R_VOID, {R_OBJECT, R_INT}, &MusicBattleChange);
    insert(433, "AmbientSoundPlay", R_VOID, {R_OBJECT}, &AmbientSoundPlay);
    insert(434, "AmbientSoundStop", R_VOID, {R_OBJECT}, &AmbientSoundStop);
    insert(435, "AmbientSoundChangeDay", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundChangeDay);
    insert(436, "AmbientSoundChangeNight", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundChangeNight);
    insert(437, "GetLastKiller", R_OBJECT, {}, &GetLastKiller);
    insert(438, "GetSpellCastItem", R_OBJECT, {}, &GetSpellCastItem);
    insert(439, "GetItemActivated", R_OBJECT, {}, &GetItemActivated);
    insert(440, "GetItemActivator", R_OBJECT, {}, &GetItemActivator);
    insert(441, "GetItemActivatedTargetLocation", R_LOCATION, {}, &GetItemActivatedTargetLocation);
    insert(442, "GetItemActivatedTarget", R_OBJECT, {}, &GetItemActivatedTarget);
    insert(443, "GetIsOpen", R_INT, {R_OBJECT}, &GetIsOpen);
    insert(444, "TakeGoldFromCreature", R_VOID, {R_INT, R_OBJECT, R_INT}, &TakeGoldFromCreature);
    insert(445, "GetIsInConversation", R_INT, {R_OBJECT}, &GetIsInConversation);
    insert(455, "GetPlotFlag", R_INT, {R_OBJECT}, &GetPlotFlag);
    insert(456, "SetPlotFlag", R_VOID, {R_OBJECT, R_INT}, &SetPlotFlag);
    insert(461, "SetDialogPlaceableCamera", R_VOID, {R_INT}, &SetDialogPlaceableCamera);
    insert(462, "GetSoloMode", R_INT, {}, &GetSoloMode);
    insert(464, "GetMaxStealthXP", R_INT, {}, &GetMaxStealthXP);
    insert(468, "SetMaxStealthXP", R_VOID, {R_INT}, &SetMaxStealthXP);
    insert(474, "GetCurrentStealthXP", R_INT, {}, &GetCurrentStealthXP);
    insert(475, "GetNumStackedItems", R_INT, {R_OBJECT}, &GetNumStackedItems);
    insert(476, "SurrenderToEnemies", R_VOID, {}, &SurrenderToEnemies);
    insert(478, "SetCurrentStealthXP", R_VOID, {R_INT}, &SetCurrentStealthXP);
    insert(479, "GetCreatureSize", R_INT, {R_OBJECT}, &GetCreatureSize);
    insert(480, "AwardStealthXP", R_VOID, {R_OBJECT}, &AwardStealthXP);
    insert(481, "GetStealthXPEnabled", R_INT, {}, &GetStealthXPEnabled);
    insert(482, "SetStealthXPEnabled", R_VOID, {R_INT}, &SetStealthXPEnabled);
    insert(486, "GetLastTrapDetected", R_OBJECT, {R_OBJECT}, &GetLastTrapDetected);
    insert(488, "GetNearestTrapToObject", R_OBJECT, {R_OBJECT, R_INT}, &GetNearestTrapToObject);
    insert(489, "GetAttemptedMovementTarget", R_OBJECT, {}, &GetAttemptedMovementTarget);
    insert(490, "GetBlockingCreature", R_OBJECT, {R_OBJECT}, &GetBlockingCreature);
    insert(491, "GetFortitudeSavingThrow", R_INT, {R_OBJECT}, &GetFortitudeSavingThrow);
    insert(492, "GetWillSavingThrow", R_INT, {R_OBJECT}, &GetWillSavingThrow);
    insert(493, "GetReflexSavingThrow", R_INT, {R_OBJECT}, &GetReflexSavingThrow);
    insert(494, "GetChallengeRating", R_FLOAT, {R_OBJECT}, &GetChallengeRating);
    insert(495, "GetFoundEnemyCreature", R_OBJECT, {R_OBJECT}, &GetFoundEnemyCreature);
    insert(496, "GetMovementRate", R_INT, {R_OBJECT}, &GetMovementRate);
    insert(497, "GetSubRace", R_INT, {R_OBJECT}, &GetSubRace);
    insert(498, "GetStealthXPDecrement", R_INT, {}, &GetStealthXPDecrement);
    insert(499, "SetStealthXPDecrement", R_VOID, {R_INT}, &SetStealthXPDecrement);
    insert(500, "DuplicateHeadAppearance", R_VOID, {R_OBJECT, R_OBJECT}, &DuplicateHeadAppearance);
    insert(503, "CutsceneAttack", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT}, &CutsceneAttack);
    insert(504, "SetCameraMode", R_VOID, {R_OBJECT, R_INT}, &SetCameraMode);
    insert(505, "SetLockOrientationInDialog", R_VOID, {R_OBJECT, R_INT}, &SetLockOrientationInDialog);
    insert(506, "SetLockHeadFollowInDialog", R_VOID, {R_OBJECT, R_INT}, &SetLockHeadFollowInDialog);
    insert(507, "CutsceneMove", R_VOID, {R_OBJECT, R_VECTOR, R_INT}, &CutsceneMove);
    insert(508, "EnableVideoEffect", R_VOID, {R_INT}, &EnableVideoEffect);
    insert(509, "StartNewModule", R_VOID, {R_STRING, R_STRING, R_STRING, R_STRING, R_STRING, R_STRING, R_STRING, R_STRING}, &StartNewModule);
    insert(510, "DisableVideoEffect", R_VOID, {}, &DisableVideoEffect);
    insert(511, "GetWeaponRanged", R_INT, {R_OBJECT}, &GetWeaponRanged);
    insert(512, "DoSinglePlayerAutoSave", R_VOID, {}, &DoSinglePlayerAutoSave);
    insert(513, "GetGameDifficulty", R_INT, {}, &GetGameDifficulty);
    insert(514, "GetUserActionsPending", R_INT, {}, &GetUserActionsPending);
    insert(515, "RevealMap", R_VOID, {R_VECTOR, R_INT}, &RevealMap);
    insert(516, "SetTutorialWindowsEnabled", R_VOID, {R_INT}, &SetTutorialWindowsEnabled);
    insert(517, "ShowTutorialWindow", R_VOID, {R_INT}, &ShowTutorialWindow);
    insert(518, "StartCreditSequence", R_VOID, {R_INT, R_STRING}, &StartCreditSequence);
    insert(519, "IsCreditSequenceInProgress", R_INT, {}, &IsCreditSequenceInProgress);
    insert(522, "GetCurrentAction", R_INT, {R_OBJECT}, &GetCurrentAction);
    insert(523, "GetDifficultyModifier", R_FLOAT, {}, &GetDifficultyModifier);
    insert(524, "GetAppearanceType", R_INT, {R_OBJECT}, &GetAppearanceType);
    insert(525, "FloatingTextStrRefOnCreature", R_VOID, {R_INT, R_OBJECT, R_INT}, &FloatingTextStrRefOnCreature);
    insert(526, "FloatingTextStringOnCreature", R_VOID, {R_STRING, R_OBJECT, R_INT}, &FloatingTextStringOnCreature);
    insert(527, "GetTrapDisarmable", R_INT, {R_OBJECT}, &GetTrapDisarmable);
    insert(528, "GetTrapDetectable", R_INT, {R_OBJECT}, &GetTrapDetectable);
    insert(529, "GetTrapDetectedBy", R_INT, {R_OBJECT, R_OBJECT}, &GetTrapDetectedBy);
    insert(530, "GetTrapFlagged", R_INT, {R_OBJECT}, &GetTrapFlagged);
    insert(531, "GetTrapBaseType", R_INT, {R_OBJECT}, &GetTrapBaseType);
    insert(532, "GetTrapOneShot", R_INT, {R_OBJECT}, &GetTrapOneShot);
    insert(533, "GetTrapCreator", R_OBJECT, {R_OBJECT}, &GetTrapCreator);
    insert(534, "GetTrapKeyTag", R_STRING, {R_OBJECT}, &GetTrapKeyTag);
    insert(535, "GetTrapDisarmDC", R_INT, {R_OBJECT}, &GetTrapDisarmDC);
    insert(536, "GetTrapDetectDC", R_INT, {R_OBJECT}, &GetTrapDetectDC);
    insert(537, "GetLockKeyRequired", R_INT, {R_OBJECT}, &GetLockKeyRequired);
    insert(538, "GetLockKeyTag", R_STRING, {R_OBJECT}, &GetLockKeyTag);
    insert(539, "GetLockLockable", R_INT, {R_OBJECT}, &GetLockLockable);
    insert(540, "GetLockUnlockDC", R_INT, {R_OBJECT}, &GetLockUnlockDC);
    insert(541, "GetLockLockDC", R_INT, {R_OBJECT}, &GetLockLockDC);
    insert(542, "GetPCLevellingUp", R_OBJECT, {}, &GetPCLevellingUp);
    insert(543, "GetHasFeatEffect", R_INT, {R_INT, R_OBJECT}, &GetHasFeatEffect);
    insert(544, "SetPlaceableIllumination", R_VOID, {R_OBJECT, R_INT}, &SetPlaceableIllumination);
    insert(545, "GetPlaceableIllumination", R_INT, {R_OBJECT}, &GetPlaceableIllumination);
    insert(546, "GetIsPlaceableObjectActionPossible", R_INT, {R_OBJECT, R_INT}, &GetIsPlaceableObjectActionPossible);
    insert(547, "DoPlaceableObjectAction", R_VOID, {R_OBJECT, R_INT}, &DoPlaceableObjectAction);
    insert(548, "GetFirstPC", R_OBJECT, {}, &GetFirstPC);
    insert(549, "GetNextPC", R_OBJECT, {}, &GetNextPC);
    insert(550, "SetTrapDetectedBy", R_INT, {R_OBJECT, R_OBJECT}, &SetTrapDetectedBy);
    insert(551, "GetIsTrapped", R_INT, {R_OBJECT}, &GetIsTrapped);
    insert(552, "SetEffectIcon", R_EFFECT, {R_EFFECT, R_INT}, &SetEffectIcon);
    insert(553, "FaceObjectAwayFromObject", R_VOID, {R_OBJECT, R_OBJECT}, &FaceObjectAwayFromObject);
    insert(554, "PopUpDeathGUIPanel", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT, R_STRING}, &PopUpDeathGUIPanel);
    insert(555, "SetTrapDisabled", R_VOID, {R_OBJECT}, &SetTrapDisabled);
    insert(556, "GetLastHostileActor", R_OBJECT, {R_OBJECT}, &GetLastHostileActor);
    insert(557, "ExportAllCharacters", R_VOID, {}, &ExportAllCharacters);
    insert(558, "MusicBackgroundGetDayTrack", R_INT, {R_OBJECT}, &MusicBackgroundGetDayTrack);
    insert(559, "MusicBackgroundGetNightTrack", R_INT, {R_OBJECT}, &MusicBackgroundGetNightTrack);
    insert(560, "WriteTimestampedLogEntry", R_VOID, {R_STRING}, &WriteTimestampedLogEntry);
    insert(561, "GetModuleName", R_STRING, {}, &GetModuleName);
    insert(562, "GetFactionLeader", R_OBJECT, {R_OBJECT}, &GetFactionLeader);
    insert(564, "EndGame", R_VOID, {R_INT}, &EndGame);
    insert(565, "GetRunScriptVar", R_INT, {}, &GetRunScriptVar);
    insert(566, "GetCreatureMovmentType", R_INT, {R_OBJECT}, &GetCreatureMovmentType);
    insert(567, "AmbientSoundSetDayVolume", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundSetDayVolume);
    insert(568, "AmbientSoundSetNightVolume", R_VOID, {R_OBJECT, R_INT}, &AmbientSoundSetNightVolume);
    insert(569, "MusicBackgroundGetBattleTrack", R_INT, {R_OBJECT}, &MusicBackgroundGetBattleTrack);
    insert(570, "GetHasInventory", R_INT, {R_OBJECT}, &GetHasInventory);
    insert(571, "GetStrRefSoundDuration", R_FLOAT, {R_INT}, &GetStrRefSoundDuration);
    insert(572, "AddToParty", R_VOID, {R_OBJECT, R_OBJECT}, &AddToParty);
    insert(573, "RemoveFromParty", R_VOID, {R_OBJECT}, &RemoveFromParty);
    insert(574, "AddPartyMember", R_INT, {R_INT, R_OBJECT}, &AddPartyMember);
    insert(575, "RemovePartyMember", R_INT, {R_INT}, &RemovePartyMember);
    insert(576, "IsObjectPartyMember", R_INT, {R_OBJECT}, &IsObjectPartyMember);
    insert(577, "GetPartyMemberByIndex", R_OBJECT, {R_INT}, &GetPartyMemberByIndex);
    insert(578, "GetGlobalBoolean", R_INT, {R_STRING}, &GetGlobalBoolean);
    insert(579, "SetGlobalBoolean", R_VOID, {R_STRING, R_INT}, &SetGlobalBoolean);
    insert(580, "GetGlobalNumber", R_INT, {R_STRING}, &GetGlobalNumber);
    insert(581, "SetGlobalNumber", R_VOID, {R_STRING, R_INT}, &SetGlobalNumber);
    insert(582, "AurPostString", R_VOID, {R_STRING, R_INT, R_INT, R_FLOAT}, &AurPostString);
    insert(669, "AddJournalWorldEntry", R_VOID, {R_INT, R_STRING, R_STRING}, &AddJournalWorldEntry);
    insert(670, "AddJournalWorldEntryStrref", R_VOID, {R_INT, R_INT}, &AddJournalWorldEntryStrref);
    insert(671, "BarkString", R_VOID, {R_OBJECT, R_INT, R_INT, R_INT}, &BarkString);
    insert(672, "DeleteJournalWorldAllEntries", R_VOID, {}, &DeleteJournalWorldAllEntries);
    insert(673, "DeleteJournalWorldEntry", R_VOID, {R_INT}, &DeleteJournalWorldEntry);
    insert(674, "DeleteJournalWorldEntryStrref", R_VOID, {R_INT}, &DeleteJournalWorldEntryStrref);
    insert(677, "PlayVisualAreaEffect", R_VOID, {R_INT, R_LOCATION}, &PlayVisualAreaEffect);
    insert(678, "SetJournalQuestEntryPicture", R_VOID, {R_STRING, R_OBJECT, R_INT, R_INT, R_INT}, &SetJournalQuestEntryPicture);
    insert(679, "GetLocalBoolean", R_INT, {R_OBJECT, R_INT}, &GetLocalBoolean);
    insert(680, "SetLocalBoolean", R_VOID, {R_OBJECT, R_INT, R_INT}, &SetLocalBoolean);
    insert(681, "GetLocalNumber", R_INT, {R_OBJECT, R_INT}, &GetLocalNumber);
    insert(682, "SetLocalNumber", R_VOID, {R_OBJECT, R_INT, R_INT}, &SetLocalNumber);
    insert(689, "SoundObjectGetPitchVariance", R_FLOAT, {R_OBJECT}, &SoundObjectGetPitchVariance);
    insert(690, "SoundObjectSetPitchVariance", R_VOID, {R_OBJECT, R_FLOAT}, &SoundObjectSetPitchVariance);
    insert(691, "SoundObjectGetVolume", R_INT, {R_OBJECT}, &SoundObjectGetVolume);
    insert(692, "GetGlobalLocation", R_LOCATION, {R_STRING}, &GetGlobalLocation);
    insert(693, "SetGlobalLocation", R_VOID, {R_STRING, R_LOCATION}, &SetGlobalLocation);
    insert(694, "AddAvailableNPCByObject", R_INT, {R_INT, R_OBJECT}, &AddAvailableNPCByObject);
    insert(695, "RemoveAvailableNPC", R_INT, {R_INT}, &RemoveAvailableNPC);
    insert(696, "IsAvailableCreature", R_INT, {R_INT}, &IsAvailableCreature);
    insert(697, "AddAvailableNPCByTemplate", R_INT, {R_INT, R_STRING}, &AddAvailableNPCByTemplate);
    insert(698, "SpawnAvailableNPC", R_OBJECT, {R_INT, R_LOCATION}, &SpawnAvailableNPC);
    insert(699, "IsNPCPartyMember", R_INT, {R_INT}, &IsNPCPartyMember);
    insert(701, "GetIsConversationActive", R_INT, {}, &GetIsConversationActive);
    insert(704, "GetPartyAIStyle", R_INT, {}, &GetPartyAIStyle);
    insert(705, "GetNPCAIStyle", R_INT, {R_OBJECT}, &GetNPCAIStyle);
    insert(706, "SetPartyAIStyle", R_VOID, {R_INT}, &SetPartyAIStyle);
    insert(707, "SetNPCAIStyle", R_VOID, {R_OBJECT, R_INT}, &SetNPCAIStyle);
    insert(708, "SetNPCSelectability", R_VOID, {R_INT, R_INT}, &SetNPCSelectability);
    insert(709, "GetNPCSelectability", R_INT, {R_INT}, &GetNPCSelectability);
    insert(710, "ClearAllEffects", R_VOID, {}, &ClearAllEffects);
    insert(711, "GetLastConversation", R_STRING, {}, &GetLastConversation);
    insert(712, "ShowPartySelectionGUI", R_VOID, {R_STRING, R_INT, R_INT, R_INT}, &ShowPartySelectionGUI);
    insert(713, "GetStandardFaction", R_INT, {R_OBJECT}, &GetStandardFaction);
    insert(714, "GivePlotXP", R_VOID, {R_STRING, R_INT}, &GivePlotXP);
    insert(715, "GetMinOneHP", R_INT, {R_OBJECT}, &GetMinOneHP);
    insert(716, "SetMinOneHP", R_VOID, {R_OBJECT, R_INT}, &SetMinOneHP);
    insert(719, "SetGlobalFadeIn", R_VOID, {R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT}, &SetGlobalFadeIn);
    insert(720, "SetGlobalFadeOut", R_VOID, {R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT, R_FLOAT}, &SetGlobalFadeOut);
    insert(721, "GetLastHostileTarget", R_OBJECT, {R_OBJECT}, &GetLastHostileTarget);
    insert(722, "GetLastAttackAction", R_INT, {R_OBJECT}, &GetLastAttackAction);
    insert(723, "GetLastForcePowerUsed", R_INT, {R_OBJECT}, &GetLastForcePowerUsed);
    insert(724, "GetLastCombatFeatUsed", R_INT, {R_OBJECT}, &GetLastCombatFeatUsed);
    insert(725, "GetLastAttackResult", R_INT, {R_OBJECT}, &GetLastAttackResult);
    insert(726, "GetWasForcePowerSuccessful", R_INT, {R_OBJECT}, &GetWasForcePowerSuccessful);
    insert(727, "GetFirstAttacker", R_OBJECT, {R_OBJECT}, &GetFirstAttacker);
    insert(728, "GetNextAttacker", R_OBJECT, {R_OBJECT}, &GetNextAttacker);
    insert(729, "SetFormation", R_VOID, {R_OBJECT, R_OBJECT, R_INT, R_INT}, &SetFormation);
    insert(731, "SetForcePowerUnsuccessful", R_VOID, {R_INT, R_OBJECT}, &SetForcePowerUnsuccessful);
    insert(732, "GetIsDebilitated", R_INT, {R_OBJECT}, &GetIsDebilitated);
    insert(733, "PlayMovie", R_VOID, {R_STRING, R_INT}, &PlayMovie);
    insert(734, "SaveNPCState", R_VOID, {R_INT}, &SaveNPCState);
    insert(735, "GetCategoryFromTalent", R_INT, {R_TALENT}, &GetCategoryFromTalent);
    insert(736, "SurrenderByFaction", R_VOID, {R_INT, R_INT}, &SurrenderByFaction);
    insert(737, "ChangeFactionByFaction", R_VOID, {R_INT, R_INT}, &ChangeFactionByFaction);
    insert(738, "PlayRoomAnimation", R_VOID, {R_STRING, R_INT}, &PlayRoomAnimation);
    insert(739, "ShowGalaxyMap", R_VOID, {R_INT}, &ShowGalaxyMap);
    insert(740, "SetPlanetSelectable", R_VOID, {R_INT, R_INT}, &SetPlanetSelectable);
    insert(741, "GetPlanetSelectable", R_INT, {R_INT}, &GetPlanetSelectable);
    insert(742, "SetPlanetAvailable", R_VOID, {R_INT, R_INT}, &SetPlanetAvailable);
    insert(743, "GetPlanetAvailable", R_INT, {R_INT}, &GetPlanetAvailable);
    insert(744, "GetSelectedPlanet", R_INT, {}, &GetSelectedPlanet);
    insert(745, "SoundObjectFadeAndStop", R_VOID, {R_OBJECT, R_FLOAT}, &SoundObjectFadeAndStop);
    insert(746, "SetAreaFogColor", R_VOID, {R_OBJECT, R_FLOAT, R_FLOAT, R_FLOAT}, &SetAreaFogColor);
    insert(747, "ChangeItemCost", R_VOID, {R_STRING, R_FLOAT}, &ChangeItemCost);
    insert(748, "GetIsLiveContentAvailable", R_INT, {R_INT}, &GetIsLiveContentAvailable);
    insert(749, "ResetDialogState", R_VOID, {}, &ResetDialogState);
    insert(750, "SetGoodEvilValue", R_VOID, {R_OBJECT, R_INT}, &SetGoodEvilValue);
    insert(751, "GetIsPoisoned", R_INT, {R_OBJECT}, &GetIsPoisoned);
    insert(752, "GetSpellTarget", R_OBJECT, {R_OBJECT}, &GetSpellTarget);
    insert(753, "SetSoloMode", R_VOID, {R_INT}, &SetSoloMode);
    insert(757, "CancelPostDialogCharacterSwitch", R_VOID, {}, &CancelPostDialogCharacterSwitch);
    insert(758, "SetMaxHitPoints", R_VOID, {R_OBJECT, R_INT}, &SetMaxHitPoints);
    insert(759, "NoClicksFor", R_VOID, {R_FLOAT}, &NoClicksFor);
    insert(760, "HoldWorldFadeInForDialog", R_VOID, {}, &HoldWorldFadeInForDialog);
    insert(761, "ShipBuild", R_INT, {}, &ShipBuild);
    insert(762, "SurrenderRetainBuffs", R_VOID, {}, &SurrenderRetainBuffs);
    insert(763, "SuppressStatusSummaryEntry", R_VOID, {R_INT}, &SuppressStatusSummaryEntry);
    insert(764, "GetCheatCode", R_INT, {R_INT}, &GetCheatCode);
    insert(765, "SetMusicVolume", R_VOID, {R_FLOAT}, &SetMusicVolume);
    insert(766, "CreateItemOnFloor", R_OBJECT, {R_STRING, R_LOCATION, R_INT}, &CreateItemOnFloor);
    insert(767, "SetAvailableNPCId", R_VOID, {R_INT, R_OBJECT}, &SetAvailableNPCId);
    insert(768, "GetScriptParameter", R_INT, {R_INT}, &GetScriptParameter);
    insert(769, "SetFadeUntilScript", R_VOID, {}, &SetFadeUntilScript);
    insert(771, "GetItemComponent", R_INT, {}, &GetItemComponent);
    insert(772, "GetItemComponentPieceValue", R_INT, {}, &GetItemComponentPieceValue);
    insert(773, "ShowChemicalUpgradeScreen", R_VOID, {R_OBJECT}, &ShowChemicalUpgradeScreen);
    insert(774, "GetChemicals", R_INT, {}, &GetChemicals);
    insert(775, "GetChemicalPieceValue", R_INT, {}, &GetChemicalPieceValue);
    insert(776, "GetSpellForcePointCost", R_INT, {}, &GetSpellForcePointCost);
    insert(783, "GetFeatAcquired", R_INT, {R_INT, R_OBJECT}, &GetFeatAcquired);
    insert(784, "GetSpellAcquired", R_INT, {R_INT, R_OBJECT}, &GetSpellAcquired);
    insert(785, "ShowSwoopUpgradeScreen", R_VOID, {}, &ShowSwoopUpgradeScreen);
    insert(786, "GrantFeat", R_VOID, {R_INT, R_OBJECT}, &GrantFeat);
    insert(787, "GrantSpell", R_VOID, {R_INT, R_OBJECT}, &GrantSpell);
    insert(788, "SpawnMine", R_VOID, {R_INT, R_LOCATION, R_INT, R_INT, R_OBJECT}, &SpawnMine);
    insert(791, "SetFakeCombatState", R_VOID, {R_OBJECT, R_INT}, &SetFakeCombatState);
    insert(793, "GetOwnerDemolitionsSkill", R_INT, {R_OBJECT}, &GetOwnerDemolitionsSkill);
    insert(794, "SetOrientOnClick", R_VOID, {R_OBJECT, R_INT}, &SetOrientOnClick);
    insert(795, "GetInfluence", R_INT, {R_INT}, &GetInfluence);
    insert(796, "SetInfluence", R_VOID, {R_INT, R_INT}, &SetInfluence);
    insert(797, "ModifyInfluence", R_VOID, {R_INT, R_INT}, &ModifyInfluence);
    insert(798, "GetRacialSubType", R_INT, {R_OBJECT}, &GetRacialSubType);
    insert(799, "IncrementGlobalNumber", R_VOID, {R_STRING, R_INT}, &IncrementGlobalNumber);
    insert(800, "DecrementGlobalNumber", R_VOID, {R_STRING, R_INT}, &DecrementGlobalNumber);
    insert(801, "SetBonusForcePoints", R_VOID, {R_OBJECT, R_INT}, &SetBonusForcePoints);
    insert(802, "AddBonusForcePoints", R_VOID, {R_OBJECT, R_INT}, &AddBonusForcePoints);
    insert(803, "GetBonusForcePoints", R_INT, {R_OBJECT}, &GetBonusForcePoints);
    insert(805, "IsMoviePlaying", R_INT, {}, &IsMoviePlaying);
    insert(806, "QueueMovie", R_VOID, {R_STRING, R_INT}, &QueueMovie);
    insert(807, "PlayMovieQueue", R_VOID, {R_INT}, &PlayMovieQueue);
    insert(808, "YavinHackDoorClose", R_VOID, {R_OBJECT}, &YavinHackDoorClose);
    insert(810, "IsStealthed", R_INT, {R_OBJECT}, &IsStealthed);
    insert(811, "IsMeditating", R_INT, {R_OBJECT}, &IsMeditating);
    insert(812, "IsInTotalDefense", R_INT, {R_OBJECT}, &IsInTotalDefense);
    insert(813, "SetHealTarget", R_VOID, {R_OBJECT, R_OBJECT}, &SetHealTarget);
    insert(814, "GetHealTarget", R_OBJECT, {R_OBJECT}, &GetHealTarget);
    insert(815, "GetRandomDestination", R_VECTOR, {R_OBJECT, R_INT}, &GetRandomDestination);
    insert(816, "IsFormActive", R_INT, {R_OBJECT, R_INT}, &IsFormActive);
    insert(817, "GetSpellFormMask", R_INT, {R_INT}, &GetSpellFormMask);
    insert(818, "GetSpellBaseForcePointCost", R_INT, {R_INT}, &GetSpellBaseForcePointCost);
    insert(819, "SetKeepStealthInDialog", R_VOID, {R_INT}, &SetKeepStealthInDialog);
    insert(820, "HasLineOfSight", R_INT, {R_VECTOR, R_VECTOR, R_OBJECT, R_OBJECT}, &HasLineOfSight);
    insert(821, "ShowDemoScreen", R_INT, {R_STRING, R_INT, R_INT, R_INT, R_INT}, &ShowDemoScreen);
    insert(822, "ForceHeartbeat", R_VOID, {R_OBJECT}, &ForceHeartbeat);
    insert(824, "IsRunning", R_INT, {R_OBJECT}, &IsRunning);
    insert(826, "SetForfeitConditions", R_VOID, {R_INT}, &SetForfeitConditions);
    insert(827, "GetLastForfeitViolation", R_INT, {}, &GetLastForfeitViolation);
    insert(828, "ModifyReflexSavingThrowBase", R_VOID, {R_OBJECT, R_INT}, &ModifyReflexSavingThrowBase);
    insert(829, "ModifyFortitudeSavingThrowBase", R_VOID, {R_OBJECT, R_INT}, &ModifyFortitudeSavingThrowBase);
    insert(830, "ModifyWillSavingThrowBase", R_VOID, {R_OBJECT, R_INT}, &ModifyWillSavingThrowBase);
    insert(831, "GetScriptStringParameter", R_STRING, {}, &GetScriptStringParameter);
    insert(832, "GetObjectPersonalSpace", R_FLOAT, {R_OBJECT}, &GetObjectPersonalSpace);
    insert(833, "AdjustCreatureAttributes", R_VOID, {R_OBJECT, R_INT, R_INT}, &AdjustCreatureAttributes);
    insert(834, "SetCreatureAILevel", R_VOID, {R_OBJECT, R_INT}, &SetCreatureAILevel);
    insert(835, "ResetCreatureAILevel", R_VOID, {R_OBJECT}, &ResetCreatureAILevel);
    insert(836, "AddAvailablePUPByTemplate", R_INT, {R_INT, R_STRING}, &AddAvailablePUPByTemplate);
    insert(837, "AddAvailablePUPByObject", R_INT, {R_INT, R_OBJECT}, &AddAvailablePUPByObject);
    insert(838, "AssignPUP", R_INT, {R_INT, R_INT}, &AssignPUP);
    insert(839, "SpawnAvailablePUP", R_OBJECT, {R_INT, R_LOCATION}, &SpawnAvailablePUP);
    insert(840, "AddPartyPuppet", R_INT, {R_INT, R_OBJECT}, &AddPartyPuppet);
    insert(841, "GetPUPOwner", R_OBJECT, {R_OBJECT}, &GetPUPOwner);
    insert(842, "GetIsPuppet", R_INT, {R_OBJECT}, &GetIsPuppet);
    insert(844, "GetIsPartyLeader", R_INT, {R_OBJECT}, &GetIsPartyLeader);
    insert(845, "GetPartyLeader", R_OBJECT, {}, &GetPartyLeader);
    insert(846, "RemoveNPCFromPartyToBase", R_INT, {R_INT}, &RemoveNPCFromPartyToBase);
    insert(847, "CreatureFlourishWeapon", R_VOID, {R_OBJECT}, &CreatureFlourishWeapon);
    insert(850, "ChangeObjectAppearance", R_VOID, {R_OBJECT, R_INT}, &ChangeObjectAppearance);
    insert(851, "GetIsXBox", R_INT, {}, &GetIsXBox);
    insert(854, "PlayOverlayAnimation", R_VOID, {R_OBJECT, R_INT}, &PlayOverlayAnimation);
    insert(855, "UnlockAllSongs", R_VOID, {}, &UnlockAllSongs);
    insert(856, "DisableMap", R_VOID, {R_INT}, &DisableMap);
    insert(857, "DetonateMine", R_VOID, {R_OBJECT}, &DetonateMine);
    insert(858, "DisableHealthRegen", R_VOID, {R_INT}, &DisableHealthRegen);
    insert(859, "SetCurrentForm", R_VOID, {R_OBJECT, R_INT}, &SetCurrentForm);
    insert(860, "SetDisableTransit", R_VOID, {R_INT}, &SetDisableTransit);
    insert(861, "SetInputClass", R_VOID, {R_INT}, &SetInputClass);
    insert(862, "SetForceAlwaysUpdate", R_VOID, {R_OBJECT, R_INT}, &SetForceAlwaysUpdate);
    insert(863, "EnableRain", R_VOID, {R_INT}, &EnableRain);
    insert(864, "DisplayMessageBox", R_VOID, {R_INT, R_STRING}, &DisplayMessageBox);
    insert(865, "DisplayDatapad", R_VOID, {R_OBJECT}, &DisplayDatapad);
    insert(866, "RemoveHeartbeat", R_VOID, {R_OBJECT}, &RemoveHeartbeat);
    insert(867, "RemoveEffectByID", R_VOID, {R_OBJECT, R_INT}, &RemoveEffectByID);
    insert(868, "RemoveEffectByExactMatch", R_VOID, {R_OBJECT, R_EFFECT}, &RemoveEffectByExactMatch);
    insert(869, "AdjustCreatureSkills", R_VOID, {R_OBJECT, R_INT, R_INT}, &AdjustCreatureSkills);
    insert(870, "GetSkillRankBase", R_INT, {R_INT, R_OBJECT}, &GetSkillRankBase);
    insert(871, "EnableRendering", R_VOID, {R_OBJECT, R_INT}, &EnableRendering);
    insert(872, "GetCombatActionsPending", R_INT, {R_OBJECT}, &GetCombatActionsPending);
    insert(873, "SaveNPCByObject", R_VOID, {R_INT, R_OBJECT}, &SaveNPCByObject);
    insert(874, "SavePUPByObject", R_VOID, {R_INT, R_OBJECT}, &SavePUPByObject);
    insert(875, "GetIsPlayerMadeCharacter", R_INT, {R_OBJECT}, &GetIsPlayerMadeCharacter);
    insert(876, "RebuildPartyTable", R_VOID, {}, &RebuildPartyTable);
}

} // namespace game

} // namespace reone
