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

#include "reone/game/effect/linkeffects.h"

namespace reone {

namespace game {

// A link applies, lasts and is removed as one: both effects go on with it
// and come off with it. Instant children (e.g. damage) take effect at apply.
void LinkEffectsEffect::applyTo(Object &object) {
    for (const auto &effect : {_childEffect, _parentEffect}) {
        if (effect) {
            effect->applyTo(object);
        }
    }
}

bool LinkEffectsEffect::onApply(Object &object, const EffectInstance &instance) {
    for (const auto &effect : {_childEffect, _parentEffect}) {
        if (effect) {
            effect->onApply(object, instance);
        }
    }
    return true;
}

void LinkEffectsEffect::onRemove(Object &object, const EffectInstance &instance) {
    for (const auto &effect : {_parentEffect, _childEffect}) {
        if (effect) {
            effect->onRemove(object, instance);
        }
    }
}

bool LinkEffectsEffect::onUpdate(Object &object, const EffectInstance &instance, float dt) {
    bool keep = true;
    for (const auto &effect : {_childEffect, _parentEffect}) {
        if (effect && !effect->onUpdate(object, instance, dt)) {
            keep = false;
        }
    }
    return keep;
}

bool LinkEffectsEffect::containsType(EffectType type) const {
    for (const auto &effect : {_childEffect, _parentEffect}) {
        if (!effect) {
            continue;
        }
        if (effect->type() == type) {
            return true;
        }
        if (auto link = std::dynamic_pointer_cast<LinkEffectsEffect>(effect); link && link->containsType(type)) {
            return true;
        }
    }
    return false;
}

void LinkEffectsEffect::retireAreaRuntime(
    const std::set<const Object *> &retainedObjects) {
    if (_childEffect) _childEffect->retireAreaRuntime(retainedObjects);
    if (_parentEffect) _parentEffect->retireAreaRuntime(retainedObjects);
}

} // namespace game

} // namespace reone
