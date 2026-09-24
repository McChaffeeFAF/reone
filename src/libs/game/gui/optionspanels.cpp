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

#include "reone/game/gui/optionspanels.h"

#include "reone/gui/control/button.h"
#include "reone/gui/control/listbox.h"
#include "reone/gui/control/togglebutton.h"
#include "reone/system/logutil.h"

#include "reone/game/game.h"

using namespace reone::gui;

namespace reone {

namespace game {

namespace {

// Buttons that leave a panel, as its Close / OK / Cancel do.
const char *const kBackTags[] {"BTN_BACK", "BTN_Accept", "BTN_OK", "BTN_Cancel", "BTN_CANCEL", "BTN_EXIT"};
const char *const kDefaultTags[] {"BTN_DEFAULT", "BTN_Default"};

bool isPopup(const std::string &base) {
    return base.rfind("optresolution", 0) == 0 || base.rfind("optkeyentry", 0) == 0;
}

} // namespace

OptionsPanel::OptionsPanel(OptionsPanels &stack, Game &game, ServicesView &services, std::string base) :
    GameGUI(game, services),
    _stack(stack),
    _base(std::move(base)) {
    _resRef = _base;
}

std::string OptionsPanel::settingKey(const Control &control) const {
    return _base + "." + control.tag();
}

void OptionsPanel::onGUILoaded() {
    if (!isPopup(_base)) {
        loadBackground(BackgroundType::Menu);
    }
    if (!isPopup(_base)) {
        centerRootInCanvas(isTSL() ? 800 : 640, isTSL() ? 600 : 480);
    }

    // The sub-panels each panel's buttons open.
    struct Link {
        const char *panel;
        const char *tag;
        std::string target;
    };
    const std::vector<Link> links {
        {"optionsmain", "BTN_GAMEPLAY", guiResRef("optgameplay")},
        {"optionsmain", "BTN_FEEDBACK", guiResRef("optfeedback")},
        {"optionsmain", "BTN_AUTOPAUSE", guiResRef("optautopause")},
        {"optionsmain", "BTN_GRAPHICS", guiResRef("optgraphics")},
        {"optionsmain", "BTN_SOUND", guiResRef("optsound")},
        {"optgameplay", "BTN_KEYMAP", guiResRef("optkeymapping")},
        {"optgameplay", "BTN_MOUSE", guiResRef("optmouse")},
        {"optgraphics", "BTN_RESOLUTION", guiResRef("optresolution")},
        {"optgraphics", "BTN_ADVANCED", guiResRef("optgraphicsadv")},
        {"optsound", "BTN_ADVANCED", guiResRef("optsoundadv")},
    };
    for (const auto &link : links) {
        if (_base.rfind(link.panel, 0) != 0) {
            continue;
        }
        if (auto button = findControl<Button>(link.tag)) {
            std::string target = link.target;
            button->setOnClick([this, target]() {
                _stack.open(target);
            });
        }
    }
    // A key binding is changed in the key-entry popup.
    if (auto events = findControl<ListBox>("LST_EventList")) {
        std::string keyEntry = guiResRef("optkeyentry");
        events->setOnItemDoubleClick([this, keyEntry](const std::string &) {
            _stack.open(keyEntry);
        });
    }

    for (const char *tag : kBackTags) {
        if (auto button = findControl<Button>(tag)) {
            button->setOnClick([this]() {
                _stack.back();
            });
        }
    }

    // Check boxes are toggle buttons; each remembers its setting.
    for (const char *tag : {"CB_INVERTCAM", "CB_LEVELUP", "CB_AUTOSAVE", "CB_REVERSE", "CB_DISABLEMOVE",
                            "CB_ENEMYSIGHTED", "CB_PARTYKILLED", "CB_ACTIONMENU", "CB_ENDROUND", "CB_TRIGGERS",
                            "CB_MINESIGHTED", "CB_SHADOWS", "CB_GRASS", "CB_FRAMEBUFF", "CB_VSYNC",
                            "CB_SOFTSHADOWS", "CB_FORCESOFTWARE", "CB_REVBUTTONS"}) {
        auto toggle = std::dynamic_pointer_cast<ToggleButton>(_gui->findControl(tag));
        if (!toggle) {
            continue;
        }
        _toggles.push_back(toggle);
        ToggleButton *raw = toggle.get();
        toggle->setOnClick([this, raw]() {
            raw->toggle();
            _game.userSettings()[settingKey(*raw)] = raw->isOn();
        });
    }
    for (const char *tag : kDefaultTags) {
        if (auto button = findControl<Button>(tag)) {
            button->setOnClick([this]() {
                for (auto &toggle : _toggles) {
                    _game.userSettings().erase(settingKey(*toggle));
                }
                refresh();
            });
        }
    }
    refresh();
}

void OptionsPanel::refresh() {
    auto &settings = _game.userSettings();
    for (auto &toggle : _toggles) {
        auto it = settings.find(settingKey(*toggle));
        bool on = it != settings.end() && it->second;
        if (toggle->isOn() != on) {
            toggle->toggle();
        }
    }
}

bool OptionsPanel::handle(const input::Event &event) {
    if (event.type == input::EventType::KeyDown && !event.key.repeat &&
        event.key.code == input::KeyCode::Escape) {
        _stack.back();
        return true;
    }
    return GameGUI::handle(event);
}

bool OptionsPanels::open(const std::string &base) {
    auto it = _panels.find(base);
    if (it == _panels.end()) {
        auto panel = std::make_unique<OptionsPanel>(*this, _game, _services, base);
        try {
            panel->init();
        } catch (const std::exception &e) {
            warn("Options: panel " + base + " did not load: " + e.what());
            return false;
        }
        it = _panels.emplace(base, std::move(panel)).first;
    }
    it->second->refresh();
    _stack.push_back(base);
    return true;
}

void OptionsPanels::back() {
    if (_stack.empty()) {
        return;
    }
    _stack.pop_back();
    if (_stack.empty() && _onClosed) {
        _onClosed();
    }
}

void OptionsPanels::closeAll() {
    bool wasOpen = !_stack.empty();
    _stack.clear();
    if (wasOpen && _onClosed) {
        _onClosed();
    }
}

OptionsPanel *OptionsPanels::active() const {
    if (_stack.empty()) {
        return nullptr;
    }
    auto it = _panels.find(_stack.back());
    return it != _panels.end() ? it->second.get() : nullptr;
}

bool OptionsPanels::handle(const input::Event &event) {
    auto panel = active();
    return panel && panel->handle(event);
}

void OptionsPanels::update(float dt) {
    if (auto panel = active()) {
        panel->update(dt);
    }
}

void OptionsPanels::render() {
    if (_stack.empty()) {
        return;
    }
    // A popup panel draws over the panel that opened it.
    size_t first = _stack.size() - 1;
    while (first > 0 && isPopup(_stack[first])) {
        --first;
    }
    for (size_t i = first; i < _stack.size(); ++i) {
        auto it = _panels.find(_stack[i]);
        if (it != _panels.end()) {
            it->second->render();
        }
    }
}

} // namespace game

} // namespace reone
