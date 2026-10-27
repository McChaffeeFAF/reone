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
#include <optional>

#include "../combattables.h"
=======
#include <map>
#include <utility>
#include <vector>

>>>>>>> coop/harness
#include "../effect.h"

namespace reone {

namespace game {

<<<<<<< HEAD
/** What a Force shield gives a creature: its visual and its damage resistance. */
struct ForceShieldDefinition {
    int visual;
    int damageFlags;
    int vulnerabilities;
    int resistance;
    int amount;
};

/**
 * The Force shield \p row on a creature of \p appearance. The shield's own
 * visual gives way to that of the first of its appearances the creature has.
 */
inline ForceShieldDefinition forceShieldDefinition(const ForceShieldRow &row, int appearance) {
    int visual = row.visual;
    for (size_t index = 0; index < row.appearances.size(); ++index) {
        if (row.appearances[index] && *row.appearances[index] == appearance) {
            visual = row.appearanceVisuals[index];
            break;
        }
    }
    return {visual, row.damageFlags, row.vulnerabilities, row.resistance, row.amount};
}

/**
 * The Force shield a new one replaces: the first in \p records, unless its
 * shield row is 0, which none replaces.
 */
template <class Records>
inline std::optional<EffectId> replacedForceShield(const Records &records) {
    for (const auto &record : records) {
        if (record.serializedType > SavedEffectTypes::forceShield) {
            break;
        }
        if (record.serializedType != SavedEffectTypes::forceShield) {
            continue;
        }
        return record.integerParameter(0) != 0 ? std::optional<EffectId>(record.id) : std::nullopt;
    }
    return std::nullopt;
}

/**
 * Shields a creature with a forceshields.2da row: a visual and a damage
 * resistance, which leave with the shield. A new shield replaces the last.
 */
class ForceShieldEffect : public CopyableEffect<ForceShieldEffect> {
public:
    ForceShieldEffect(int shield) :
        CopyableEffect(EffectType::ForceShield) {
        setSaveFacingInteger(0, shield);
    }

    EffectApplicationResult onApply(Object &object, EffectInstance &) override;
=======
class ServicesView;
class VisualEffect;

/**
 * An energy shield from forceshields.2da: absorbs a total amount of damage
 * of its listed types, then collapses (eval/spec/c08_effects.md).
 */
class ForceShieldEffect : public Effect {
public:
    ForceShieldEffect(int shield, ServicesView &services);

    bool onApply(Object &object, const EffectInstance &instance) override;
    void onRemove(Object &object, const EffectInstance &instance) override;
    void retireAreaRuntime(
        const std::set<const Object *> &retainedObjects) override;

    struct Absorption {
        int prevented {0};
        bool exhausted {false};
    };

    /** Take a hit of damageFlags on the shield on this object. */
    Absorption absorb(const Object &object, int damageFlags, int damage);

    /** Damage the shield on this object can still absorb (0 when not up). */
    int remaining(const Object &object) const;

    int damageFlags() const { return _damageFlags; }
    int amount() const { return _amount; }

private:
    int _shield;
    ServicesView &_services;
    int _damageFlags {0};
    int _vulnerFlags {0};
    int _amount {0};
    int _hitCap {300}; // most the shield stops from one hit (forceshields.2da `resistance`)
    int _visualEffect {-1};
    std::vector<std::pair<int, int>> _appearanceVisuals; /**< appearance row, visual */

    std::map<uint32_t, int> _remaining;
    std::map<uint32_t, std::shared_ptr<VisualEffect>> _visuals;
>>>>>>> coop/harness
};

} // namespace game

} // namespace reone
