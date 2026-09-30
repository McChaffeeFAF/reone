/* Copyright (c) 2026 The reone project contributors */

#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <glm/vec3.hpp>

namespace reone {

namespace game {

/**
 * Free Mode per-guest loot, kept for the session (host only).
 *
 * Each guest loots its own copy of a container or body. The copy and what
 * each guest took are recorded per module, container and guest, so leaving
 * a module and coming back restores them. Object ids change between visits,
 * so a container is keyed by its tag and position. Session-only: the host's
 * save does not carry co-op state (guest characters are not saved either).
 */
class CoopLootLedger {
public:
    struct Entry {
        std::string resref;
        std::string tag;
        uint16_t stack {1};
        bool plot {false};
        bool credits {false};
    };

    struct Record {
        std::vector<Entry> baseline;
        std::map<std::string, std::set<size_t>> taken; // guest name -> baseline indices
    };

    /** Stable key of a container within its module. */
    static std::string key(const std::string &tag, const glm::vec3 &position);

    const Record *find(const std::string &module, const std::string &container) const;
    /** Record the copy taken when a container was first opened (kept if already there). */
    Record &capture(const std::string &module, const std::string &container, const std::vector<Entry> &baseline);
    void markTaken(const std::string &module, const std::string &container, const std::string &guest, size_t index);
    bool isTaken(const std::string &module, const std::string &container, const std::string &guest, size_t index) const;
    void clear() { _records.clear(); }
    size_t size() const { return _records.size(); }

private:
    std::map<std::pair<std::string, std::string>, Record> _records;
};

} // namespace game

} // namespace reone
