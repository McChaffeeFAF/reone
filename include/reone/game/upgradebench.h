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

#pragma once

#include "runtimeref.h"

namespace reone {

namespace resource {
class TwoDA;
}

namespace game {

class Creature;
class Game;
struct ServicesView;
class Item;
class Object;

/** The four upgrade bench categories (upgradesel.gui). */
enum class UpgradeCategory {
    None,
    Lightsaber,
    Ranged,
    Melee,
    Armor
};

/** One row of upgrade.2da: an upgrade kind. */
struct UpgradeKind {
    int row {-1};
    std::string templateResRef; // lower case
    int type {-1};              // upgradetypes.2da row
};

/** upgrade.2da as the bench reads it. */
class UpgradeTable {
public:
    UpgradeTable() = default;
    explicit UpgradeTable(const resource::TwoDA &upgrades);

    const std::vector<UpgradeKind> &kinds() const { return _kinds; }
    const UpgradeKind *kind(int row) const;
    const UpgradeKind *kindForTemplate(const std::string &resRef) const;

private:
    std::vector<UpgradeKind> _kinds;
};

/** A slot on an upgradeable item. */
struct UpgradeSlot {
    int type {-1};         // upgradetypes.2da row the slot takes
    bool color {false};    // the lightsaber colour crystal slot
    int installedRow {-1}; // upgrade.2da row in it, or -1 (a power/part slot)
};

UpgradeCategory upgradeCategoryOf(const Item &item);

/** Lightsaber model variation a colour crystal gives, or -1 if it is none. */
int colorCrystalModelVariation(const std::string &templateResRef);
/** The colour crystal template for a lightsaber model variation, or "". */
std::string colorCrystalForModelVariation(int modelVariation);

/** The slots of an item holding the given installed rows (gui_screens.md). */
std::vector<UpgradeSlot> upgradeSlotsFor(const Item &item, uint32_t installed, const UpgradeTable &table);

/**
 * The upgrade bench's working copy of one item: slot edits are staged here
 * and applied together on Assemble. The screen and the harness `upgrade`
 * command both drive it.
 */
class UpgradeBench {
public:
    UpgradeBench(Game &game, ServicesView &services) :
        _game(game),
        _services(services) {
    }

    /** Start editing an item (loads upgrade.2da). */
    bool begin(const std::shared_ptr<Item> &item);
    void cancel();
    bool isEditing() const;
    std::shared_ptr<Item> item() const;

    const UpgradeTable &table() const { return _table; }
    std::vector<UpgradeSlot> slots() const;
    uint32_t stagedUpgrades() const { return _staged; }
    int stagedModelVariation() const { return _stagedModelVariation; }

    /** Party inventory items that could go into a slot now. */
    std::vector<std::shared_ptr<Item>> candidates(int slot) const;
    /** Stage an upgrade item into a slot. False when it does not fit. */
    bool install(int slot, const std::shared_ptr<Item> &upgrade);
    /** Stage emptying a slot. False when there is nothing to take out. */
    bool remove(int slot);
    bool isDirty() const;

    /**
     * Apply the staged slots to the item (the Assemble button): installed
     * upgrade items leave the party inventory, removed ones come back, and an
     * equipped item's effects are rebuilt. Ends the edit.
     */
    bool assemble();

    /** Every upgradeable item the party holds in a category (or all). */
    std::vector<std::shared_ptr<Item>> partyItems(UpgradeCategory category) const;

private:
    Game &_game;
    ServicesView &_services;
    UpgradeTable _table;
    RuntimeObjectRef<Item> _item;
    uint32_t _staged {0};
    int _stagedModelVariation {-1};
    // Upgrade items staged for consumption, keyed by upgrade row (or -2 for
    // the colour crystal).
    std::vector<std::pair<int, RuntimeObjectRef<Item>>> _consumed;

    std::shared_ptr<Object> partyInventory() const;
    int stagedCount(const std::shared_ptr<Item> &upgrade) const;
};

} // namespace game

} // namespace reone
