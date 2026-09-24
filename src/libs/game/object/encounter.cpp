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

#include "reone/game/object/encounter.h"

#include "reone/game/di/services.h"
#include "reone/game/game.h"
#include "reone/game/object/area.h"
#include "reone/game/object/module.h"
#include "reone/game/party.h"
#include "reone/game/script/runner.h"
#include "reone/resource/di/services.h"
#include "reone/resource/provider/gffs.h"
#include "reone/resource/strings.h"

using namespace reone::resource;
using namespace reone::scene;

namespace reone {

namespace game {

void Encounter::deserialize(
    const resource::Gff &gff,
    const SerializedIdentityContext &identityContext) {
    std::string templateRes;
    if (!identityContext.isSerializedState() &&
        gff.readResRef(templateRes, "TemplateResRef")) {
        if (auto ute = _services.resource.gffs.get(templateRes, ResType::Ute)) {
            deserializeAll(*ute, SerializedIdentityContext::templateResource(templateRes));
        }
    }
    deserializeAll(gff, identityContext);
}

void Encounter::deserializeAll(
    const resource::Gff &gff,
    const SerializedIdentityContext &identityContext) {
    deserializeRuntimeState(gff, identityContext);
    deserializeSavedRuntimeState(gff);
    if (gff.readString(_tag, "Tag")) {
        boost::to_lower(_tag);
    }

    if (gff.readLocString(_locName, "LocalizedName", _services.resource.strings)) {
        _name = _locName.str();
    }

    gff.readBool(_active, "Active");
    gff.readBool(_reset, "Reset");
    gff.readInt(_resetTime, "ResetTime");
    gff.readInt(_respawns, "Respawns");
    gff.readInt(_spawnOption, "SpawnOption");
    gff.readInt(_maxCreatures, "MaxCreatures");
    gff.readInt(_recCreatures, "RecCreatures");
    gff.readBool(_playerOnly, "PlayerOnly");
    gff.readEnum(_faction, "Faction");

    // index into encdifficulty.2da
    gff.readInt(_difficultyIndex, "DifficultyIndex");
    gff.readInt(_difficulty, "Difficulty");

    gff.readFloat(_position[0], "XPosition");
    gff.readFloat(_position[1], "YPosition");
    gff.readFloat(_position[2], "ZPosition");

    gff.readResRef(_onEntered, "OnEntered");
    gff.readResRef(_onExit, "OnExit");
    gff.readResRef(_onExhausted, "OnExhausted");
    gff.readResRef(_onHeartbeat, "OnHeartbeat");
    gff.readResRef(_onUserDefined, "OnUserDefined");

    deserializeCreatures(gff);
    deserializeGeometry(gff);
    deserializeSpawnPoints(gff);

    updateTransform();
}

void Encounter::deserializeSavedRuntimeState(const resource::Gff &gff) {
    _savedRuntimeState = SavedRuntimeState {};
    gff.readInt(_savedRuntimeState.areaListMaxSize, "AreaListMaxSize");
    gff.readInt(_savedRuntimeState.areaListSize, "AreaListSize");
    gff.readFloat(_savedRuntimeState.areaPoints, "AreaPoints");
    gff.readInt(_savedRuntimeState.currentSpawns, "CurrentSpawns");
    gff.readInt(_savedRuntimeState.customScriptId, "CustomScriptId");
    gff.readBool(_savedRuntimeState.exhausted, "Exhausted");
    gff.readDword(_savedRuntimeState.heartbeatDay, "HeartbeatDay");
    gff.readDword(_savedRuntimeState.heartbeatTime, "HeartbeatTime");
    gff.readDword(_savedRuntimeState.lastEntered, "LastEntered");
    gff.readDword(_savedRuntimeState.lastLeft, "LastLeft");
    gff.readDword(_savedRuntimeState.lastSpawnDay, "LastSpawnDay");
    gff.readDword(_savedRuntimeState.lastSpawnTime, "LastSpawnTime");
    gff.readInt(_savedRuntimeState.numberSpawned, "NumberSpawned");
    gff.readFloat(_savedRuntimeState.spawnPoolActive, "SpawnPoolActive");
    gff.readBool(_savedRuntimeState.started, "Started");

    size_t index = 0;
    for (const auto &entry : gff.getList("AreaList")) {
        uint32_t id = 0;
        if (entry->readDword(id, "AreaObject")) {
            _savedRuntimeState.areaObjectIds.push_back(id);
            _savedReferenceIds.insert_or_assign(
                "EncounterArea/" + std::to_string(index), id);
        }
        ++index;
    }
}

std::shared_ptr<Object> Encounter::savedAreaObject(size_t index) const {
    return savedReference("EncounterArea/" + std::to_string(index));
}

bool Encounter::contains(const glm::vec2 &point) const {
    // Even-odd rule over the polygon; the points are relative to the
    // encounter's position.
    bool inside = false;
    size_t count = _geometry.size();
    if (count < 3) {
        return false;
    }
    glm::vec2 origin(_position);
    for (size_t i = 0, j = count - 1; i < count; j = i++) {
        glm::vec2 a(origin + glm::vec2(_geometry[i]));
        glm::vec2 b(origin + glm::vec2(_geometry[j]));
        if ((a.y > point.y) != (b.y > point.y) &&
            point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x) {
            inside = !inside;
        }
    }
    return inside;
}

bool Encounter::isOccupant(uint32_t objectId) const {
    return _occupants.count(objectId) > 0;
}

void Encounter::update(float dt) {
    Object::update(dt);

    auto module = _game.module();
    auto area = module ? module->area() : nullptr;
    if (!area || _geometry.size() < 3) {
        return;
    }
    const Party &party = _game.party();
    std::set<uint32_t> inside;
    for (const auto &object : area->getObjectsByType(ObjectType::Creature)) {
        if (object->isDead()) {
            continue;
        }
        if (_playerOnly && !party.isMember(*object)) {
            continue;
        }
        if (contains(glm::vec2(object->position()))) {
            inside.insert(object->id());
        }
    }
    std::vector<uint32_t> left;
    for (uint32_t id : _occupants) {
        if (inside.count(id) == 0) {
            left.push_back(id);
        }
    }
    std::vector<uint32_t> entered;
    for (uint32_t id : inside) {
        if (_occupants.count(id) == 0) {
            entered.push_back(id);
        }
    }
    _occupants = std::move(inside);
    for (uint32_t id : left) {
        runExitScript(id);
    }
    for (uint32_t id : entered) {
        runEnteredScript(id);
    }
}

void Encounter::runEnteredScript(uint32_t entering) {
    if (_onEntered.empty()) {
        return;
    }
    _game.scriptRunner().run(
        _onEntered,
        {{script::ArgKind::Caller, script::Variable::ofObject(_id)},
         {script::ArgKind::EnteringObject, script::Variable::ofObject(entering)}});
}

void Encounter::runExitScript(uint32_t exiting) {
    if (_onExit.empty()) {
        return;
    }
    _game.scriptRunner().run(
        _onExit,
        {{script::ArgKind::Caller, script::Variable::ofObject(_id)},
         {script::ArgKind::ExitingObject, script::Variable::ofObject(exiting)}});
}

void Encounter::deserializeCreatures(const resource::Gff &gff) {
    for (const auto &creatureGff : gff.getList("CreatureList")) {
        EncounterCreature creature;
        creatureGff->readDword(creature._appearance, "Appearance");
        creatureGff->readFloat(creature._cr, "CR");
        creatureGff->readResRef(creature._resRef, "ResRef");
        creatureGff->readBool(creature._singleSpawn, "SingleSpawn");
        _creatures.push_back(std::move(creature));
    }
}

void Encounter::deserializeGeometry(const resource::Gff &gff) {
    for (const auto &pointGff : gff.getList("Geometry")) {
        glm::vec3 point;
        pointGff->readFloat(point[0], "X");
        pointGff->readFloat(point[1], "Y");
        pointGff->readFloat(point[2], "Z");
        _geometry.push_back(point);
    }
}

void Encounter::deserializeSpawnPoints(const resource::Gff &gff) {
    for (const auto &pointGff : gff.getList("SpawnPointList")) {
        SpawnPoint point;
        pointGff->readFloat(point.position[0], "X");
        pointGff->readFloat(point.position[1], "Y");
        pointGff->readFloat(point.position[2], "Z");
        pointGff->readFloat(point.orientation, "Orientation");
        _spawnPoints.push_back(point);
    }
}

} // namespace game

} // namespace reone
