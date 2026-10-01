/* Copyright (c) 2026 The reone project contributors */

#include "reone/game/cooploot.h"

#include <cmath>

namespace reone {

namespace game {

std::string CoopLootLedger::key(const std::string &tag, const glm::vec3 &position) {
    // Half-metre cells: stable across a reload, distinct for same-tag bodies.
    auto cell = [](float v) { return std::to_string(static_cast<int>(std::floor(v * 2.0f))); };
    return tag + "@" + cell(position.x) + "," + cell(position.y) + "," + cell(position.z);
}

const CoopLootLedger::Record *CoopLootLedger::find(const std::string &module, const std::string &container) const {
    auto it = _records.find({module, container});
    return it != _records.end() ? &it->second : nullptr;
}

CoopLootLedger::Record &CoopLootLedger::capture(const std::string &module, const std::string &container, const std::vector<Entry> &baseline) {
    auto [it, added] = _records.try_emplace({module, container});
    if (added) {
        it->second.baseline = baseline;
    }
    return it->second;
}

void CoopLootLedger::markTaken(const std::string &module, const std::string &container, const std::string &guest, size_t index) {
    auto it = _records.find({module, container});
    if (it != _records.end()) {
        it->second.taken[guest].insert(index);
    }
}

bool CoopLootLedger::isTaken(const std::string &module, const std::string &container, const std::string &guest, size_t index) const {
    auto record = find(module, container);
    if (!record) {
        return false;
    }
    auto it = record->taken.find(guest);
    return it != record->taken.end() && it->second.count(index) > 0;
}

} // namespace game

} // namespace reone
