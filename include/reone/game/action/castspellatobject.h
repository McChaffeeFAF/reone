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

<<<<<<< HEAD
#include "castspell.h"
=======
#include "../action.h"
#include "../castspell.h"
#include "../object.h"
#include "../types.h"
#include "../visualeffectpresenter.h"
>>>>>>> coop/harness

namespace reone {

namespace game {

/** A spell cast or an item use aimed at an object. */
class CastSpellAtObjectAction : public CastSpellAction {
public:
    CastSpellAtObjectAction(
        Game &game,
        ServicesView &services,
        std::shared_ptr<Spell> spell,
        std::shared_ptr<Object> target,
        std::optional<std::shared_ptr<Item>> item,
<<<<<<< HEAD
        bool cheat = false,
        ProjectilePathType projectilePathType = ProjectilePathType::Default,
        bool instantSpell = false,
        std::optional<size_t> itemProperty = std::nullopt,
        std::optional<int> itemCasterLevel = std::nullopt,
        std::optional<SpellSelection> selection = std::nullopt,
        std::optional<FeatType> associatedFeat = std::nullopt,
        bool fake = false);
=======
        bool cheat = false);
    ~CastSpellAtObjectAction() override;
>>>>>>> coop/harness

    static bool classof(Action *from) {
        return from->type() == ActionType::CastSpellAtObject;
    }

<<<<<<< HEAD
    /** The same item use, made at the command's location with no target. */
    std::shared_ptr<Action> toLocationUse() const;

    /**
     * The location the command carries, which the spell's target location
     * reports until the impact: none (the origin) for a script or menu cast,
     * the target's position when the command was given for a talent or an
     * item used at another creature.
     */
    void setCommandLocation(const glm::vec3 &location) { _location = location; }
=======
    void execute(std::shared_ptr<Action> self, Object &actor, float dt) override;
    void cancel(std::shared_ptr<Action> self, Object &actor) override;
    void finish(Creature &caster);

    const std::shared_ptr<Spell> &spell() const { return _spell; }
    const std::optional<std::shared_ptr<Item>> &item() const { return _item; }
    const std::shared_ptr<Object> &target() const { return _target; }

    /**
     * C13 smarter companions only: the impact script runs as this object, not
     * the caster. The retail item scripts (k_sup_healing) heal and cure
     * OBJECT_SELF, so a medpac, repair kit or anti-toxin a companion gives to
     * an ally runs as the ally (eval/spec/c13_companions.md, "Ally items").
     */
    void setImpactCaller(std::shared_ptr<Object> caller) { _impactCaller = std::move(caller); }
    /** ActionCastSpellAtObject's bInstantSpell: the cast has no range, so no walk to the target. */
    void setInstant(bool instant) { _instant = instant; }

private:
    std::shared_ptr<Spell> _spell;
    std::shared_ptr<Object> _target;
    std::shared_ptr<Object> _impactCaller;
    std::optional<std::shared_ptr<Item>> _item;
    SpellSchedule _schedule;
    std::optional<Grenade> _grenade;
    std::shared_ptr<VisualEffectPresenter::Request> _castHand; /**< the cast-hand visual while casting */
    std::string _castLoop; /**< a Force power's held cast pose, played at Cast; empty for items */

    void releaseCastPose(Creature &caster);
    bool _cheat;
    // A single-use item whose last charge this cast spent. It has left the
    // inventory, but stays alive until the module's OnActivateItem script
    // has seen it (or the cast ends without taking effect).
    std::shared_ptr<Item> _consumedItem;

    void releaseConsumedItem();
    bool _targetRecorded {false};
    bool _inRange {false};
    bool _instant {false};
    // Force points (eval/spec/c03_stats.md, "Power cost"): a power the caster
    // cannot afford when the cast is taken up is dropped; the cost is paid
    // once, as the cast begins.
    bool _affordabilityChecked {false};
    bool _forcePaid {false};

    bool paysForcePoints() const { return !_cheat && !_item; }
>>>>>>> coop/harness
};

} // namespace game

} // namespace reone
