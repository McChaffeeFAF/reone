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
#include "reone/gui/control/listbox.h"

namespace reone {

namespace graphics {

class Texture;

}

namespace game {

/**
 * Centered in-game message popup based on the game's confirmation dialog,
 * dismissed with the OK button. An optional icon is shown above the message
 * text.
 */
/**
 * Height of a popup panel (authored units) that holds a stack of buttons whose
 * last one starts at lastButtonTop: the button's bottom plus the same inset the
 * panel keeps above its first element, plus any growth for a long message.
 */
inline int confirmPanelHeight(int lastButtonTop, int lastButtonHeight, int inset, int growth = 0) {
    return lastButtonTop + lastButtonHeight + inset + growth;
}

class ConfirmPopup : public GameGUI {
public:
    ConfirmPopup(Game &game, ServicesView &services) :
        GameGUI(game, services) {
        _resRef = guiResRef("confirm");
    }

    void show(const std::string &message, std::shared_ptr<graphics::Texture> icon = nullptr,
              std::function<void()> onConfirm = {});
    void showConfirm(
        const std::string &message,
        std::function<void()> onConfirm,
        std::function<void()> onCancel = {});
    void hide();
    /** Close as its key would: cancelled when it offers Cancel, otherwise confirmed. */
    void close();
    /** Relabel OK until the next show; the box is laid out again for the new label. */
    void setConfirmText(const std::string &text);

    /**
     * Up to four stacked buttons, top to bottom, each running its action
     * after the popup closes. The death screen uses it. No choices: the
     * message alone, until hide().
     */
    struct Choice {
        std::string label;
        std::function<void()> action;
    };
    void showChoices(const std::string &message, std::vector<Choice> choices);

    bool isVisible() const { return _visible; }
    /** Changes with every show and hide: tells a caller whether what it put up is still what shows. */
    uint64_t serial() const { return _serial; }

private:
    uint64_t _serial {0};
    struct Controls {
        std::shared_ptr<gui::Button> BTN_CANCEL;
        std::shared_ptr<gui::Button> BTN_OK;
        std::shared_ptr<gui::ListBox> LB_MESSAGE;
    };

    Controls _controls;
    bool _visible {false};
    std::function<void()> _onConfirm;
    std::function<void()> _onCancel;
<<<<<<< HEAD
    std::string _defaultConfirmText;
=======
    std::function<void()> _onThird;
    std::function<void()> _onFourth;
    std::shared_ptr<gui::Button> _thirdButton;
    std::shared_ptr<gui::Button> _fourthButton;
    gui::Control::Extent _fourChoicesRootExtent;
    std::string _okLabel;
    std::string _cancelLabel;
    gui::Control::Extent _trimmedRootExtent;
    gui::Control::Extent _choicesRootExtent;
    gui::Control::Extent _twoChoicesRootExtent;
>>>>>>> coop/harness

    std::shared_ptr<gui::Control> _icon;
    /** The message shown, its tokens resolved. */
    std::string _message;
    /** Whether an icon is shown above the message. */
    bool _hasIcon {false};

    // The box as loaded; every message is laid out again from it.
    gui::Control::Extent _rootExtent;
    gui::Control::Extent _listExtent;
    gui::Control::Extent _messageExtent;
    gui::Control::Extent _okExtent;
    gui::Control::Extent _cancelExtent;
    gui::Control::Extent _scrollBarExtent;

    // Authored extents of what moves when a long message needs more room
    // (the panel is sized for about two lines), and the growth applied now.
    gui::Control::Extent _baseOk;
    gui::Control::Extent _baseCancel;
    gui::Control::Extent _baseThird;
    gui::Control::Extent _baseFourth;
    gui::Control::Extent _baseMessageList;
    int _growth {0};

    void applyGrowth(int growth);
    void fitPanelForTwoButtons();
    int growthForMessageLines(size_t lines) const;

    void preload(gui::IGUI &gui) override;
    void onGUILoaded() override;
    void createThirdButton(int bottomInset);

    /**
     * Shows a message, with OK and, when asked for, Cancel.
     *
     * @param message the message; its tokens are resolved
     * @param icon the icon shown above the message, if any
     * @param allowCancel whether Cancel is offered
     */
    void open(const std::string &message, std::shared_ptr<graphics::Texture> icon, bool allowCancel);

    /**
     * Lays the message out from the box as loaded. An icon makes the box
     * taller and the box loses the Cancel row when Cancel is not offered. The
     * buttons are sized to their labels and the box widened to hold them. A
     * message that does not fit grows the box, wider and taller, up to a
     * limit; only a message that still does not fit then shows the scroll
     * bar, its text wrapped clear of it. The icon, OK and Cancel are then
     * stacked, centred, from the top and below the message.
     */
    void layoutMessage();

    /**
     * The width a message box button takes for its label: a minimum width
     * grown in steps until the label fits on one line inside the border, plus
     * the border on both sides.
     */
    int buttonWidth(const gui::Button &button) const;

    void bindControls() {
        _controls.BTN_CANCEL = findControl<gui::Button>("BTN_CANCEL");
        _controls.BTN_OK = findControl<gui::Button>("BTN_OK");
        _controls.LB_MESSAGE = findControl<gui::ListBox>("LB_MESSAGE");
    }
};

} // namespace game

} // namespace reone
