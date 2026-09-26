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

#include "../gui.h"

#include "reone/gui/control/button.h"
#include "reone/gui/control/label.h"
#include "reone/gui/control/listbox.h"

#include "../upgradebench.h"

namespace reone {

namespace game {

class Item;
class UpgradeGUI;

/** upgradeitems.gui: the upgradeable items of one category. */
class UpgradeItemsPanel : public GameGUI {
public:
    UpgradeItemsPanel(UpgradeGUI &host, Game &game, ServicesView &services) :
        GameGUI(game, services),
        _host(host) {
        _resRef = guiResRef("upgradeitems");
    }

    void show(UpgradeCategory category);
    void refresh();
    const std::vector<std::shared_ptr<Item>> &items() const { return _items; }
    std::shared_ptr<Item> selectedItem() const;

private:
    UpgradeGUI &_host;
    UpgradeCategory _category {UpgradeCategory::None};
    std::vector<std::shared_ptr<Item>> _items;
    std::shared_ptr<gui::ListBox> _list;
    std::shared_ptr<gui::ListBox> _description;
    std::shared_ptr<gui::Button> _upgradeButton;
    std::shared_ptr<gui::Button> _backButton;

    void onGUILoaded() override;
    void describeSelection();
};

/** upgrade.gui: one item's slots and the upgrades that fit them. */
class UpgradeSlotsPanel : public GameGUI {
public:
    UpgradeSlotsPanel(UpgradeGUI &host, Game &game, ServicesView &services) :
        GameGUI(game, services),
        _host(host) {
        _resRef = guiResRef("upgrade");
    }

    /** Lay out the bench's item. */
    void show();
    void selectSlot(int slot);
    int selectedSlot() const { return _selectedSlot; }
    void refresh();

private:
    struct SlotControls {
        std::shared_ptr<gui::Button> button;
        std::shared_ptr<gui::Label> label;
    };

    UpgradeGUI &_host;
    std::vector<SlotControls> _slots3;
    std::vector<SlotControls> _slots4;
    std::vector<SlotControls> *_active {nullptr};
    int _selectedSlot {0};
    // LB_ITEMS rows: the installed upgrade (to take out) or a candidate.
    struct Row {
        bool installed {false};
        std::shared_ptr<Item> candidate;
    };
    std::vector<Row> _rows;

    std::shared_ptr<gui::ListBox> _list;
    std::shared_ptr<gui::ListBox> _description;
    std::shared_ptr<gui::ListBox> _descriptionSaber;
    std::shared_ptr<gui::Label> _descBackground;
    std::shared_ptr<gui::Label> _descBackgroundSaber;
    std::shared_ptr<gui::Label> _slotName;
    std::shared_ptr<gui::Label> _saberSlotName;
    std::shared_ptr<gui::Label> _property;
    std::shared_ptr<gui::Label> _count;
    std::shared_ptr<gui::Label> _title;
    std::shared_ptr<gui::Button> _assemble;
    std::shared_ptr<gui::Button> _back;

    void onGUILoaded() override;
    void activateRow(int row);
    std::string slotName(const UpgradeSlot &slot) const;
};

/**
 * The upgrade bench (ShowUpgradeScreen): upgradesel.gui to pick a category,
 * then upgradeitems.gui, then upgrade.gui for one item. Assemble applies the
 * staged slots through UpgradeBench, which the harness `upgrade` command uses
 * too.
 */
class UpgradeGUI : public GameGUI {
public:
    enum class Page {
        Select,
        Items,
        Slots
    };

    UpgradeGUI(Game &game, ServicesView &services);

    void init() override;
    bool handle(const input::Event &event) override;
    void update(float dt) override;
    void render() override;
    PresentationGUI *inputPage() override {
        auto page = pageGUI();
        return page ? static_cast<PresentationGUI *>(page) : this;
    }

    /** Open on the category page, or straight on an item. */
    void open(const std::shared_ptr<Item> &item);
    void openCategory(UpgradeCategory category);
    void openItem(const std::shared_ptr<Item> &item);
    /** Back: from the slots page discards staged changes. */
    void back();
    /** Assemble: apply the staged slots and return. */
    bool assemble();
    void close();

    Page page() const { return _page; }
    UpgradeBench &bench() { return _bench; }
    UpgradeSlotsPanel &slotsPanel() { return *_slotsPanel; }
    /** The icon and name of an upgrade.2da row's template item. */
    std::pair<std::shared_ptr<graphics::Texture>, std::string> templateLook(const std::string &resRef) const;

private:
    UpgradeBench _bench;
    Page _page {Page::Select};
    UpgradeCategory _category {UpgradeCategory::None};
    // Opened on an item by a script: Back and Assemble leave the bench.
    bool _directItem {false};
    std::unique_ptr<UpgradeItemsPanel> _itemsPanel;
    std::unique_ptr<UpgradeSlotsPanel> _slotsPanel;
    // K2's workbench page lists the items itself, filtered by the category
    // buttons (and All); K1's picks a category for the items page.
    std::shared_ptr<gui::ListBox> _selectList;
    std::shared_ptr<gui::ListBox> _selectDescription;
    std::vector<std::shared_ptr<Item>> _selectItems;

    void onGUILoaded() override;
    GameGUI *pageGUI();
    /** Mark the chosen category's button; the others plain. */
    void showCategoryChoice();
    void refreshSelectList();
    void describeSelectItem();
    std::shared_ptr<Item> selectedSelectItem() const;
    /** Back to the page that lists items: K2's workbench page, K1's items page. */
    void returnToItemList();
};

} // namespace game

} // namespace reone
