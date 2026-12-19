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

#include "reone/game/gui/ingame/messages.h"

#include "reone/game/combattables.h"
#include "reone/game/game.h"
#include "reone/game/creaturestates.h"
#include "reone/game/messagelog.h"
#include "reone/game/object/creature.h"
#include "reone/game/party.h"
#include "reone/resource/di/services.h"
#include "reone/resource/provider/textures.h"
#include "reone/resource/2da.h"
#include "reone/resource/provider/2das.h"
#include "reone/gui/control/button.h"
#include "reone/resource/strings.h"

using namespace reone::audio;

using namespace reone::graphics;
using namespace reone::gui;
using namespace reone::resource;

namespace reone {

namespace game {

static constexpr int kStrRefMessages = 1563;
static constexpr int kStrRefDialog = 371;
static constexpr int kStrRefFeedback = 42167;
static constexpr int kStrRefShowFeedback = 42142;
static constexpr int kStrRefShowDialog = 42143;

// In TSL a feedback or combat line, or a conversation line's speaker name,
// holding a token or a note is parsed again when the list shows it, and loses
// its trailing spaces. K1 lists every line as it was logged.
static std::string getTslMessageLine(const Game &game, std::string text) {
    if (text.find_first_of("<{") == std::string::npos) {
        return text;
    }
    text = game.substituteLogTokens(std::move(text));
    text.erase(text.find_last_not_of(' ') + 1);
    return text;
}

// The newest line is selected, which scrolls it into view.
static void selectNewest(ListBox &list) {
    list.setSelectedItemIndex(list.getItemCount() - 1);
}

bool MessagesMenu::handle(const input::Event &event) {
    if (isTSL() && event.type == input::EventType::KeyDown && event.key.code == input::KeyCode::Escape &&
        !event.key.repeat) {
        leave();
        return true;
    }
    return GameGUI::handle(event);
}

// TSL's messages go back to the journal they opened within; KotOR's close
// the menu.
void MessagesMenu::leave() {
    // Ours: by the presented layout (K2's in a K1 session goes back to the
    // journal too).
    if (isTSL()) {
        _game.openInGameMenu(InGameMenuTab::Journal);
    } else {
        _game.openInGame();
    }
}

void MessagesMenu::onGUILoaded() {
    loadBackground(BackgroundType::Menu);
    bindControls();

    _controls.BTN_EXIT->setOnClick([this]() {
        leave();
    });
    // The presented layout decides the page's shape (ours: a K1 session can
    // present K2's, with its filter buttons, combat and effect lists); every
    // list the layout lacks is skipped.
    // The log shown holds the keyboard; the buttons never take it.
    if (isTSL()) {
        followKeyboard(*_gui, {"BTN_EXIT", "BTN_DIALOG", "BTN_FEEDBACK", "BTN_COMBAT", "BTN_EFFECTS"});
    } else {
        followKeyboard(*_gui, {"BTN_SHOW", "BTN_EXIT"});
    }
    if (!isTSL()) {
        _controls.BTN_SHOW->setOnClick([this]() {
            toggleMessages();
        });
        for (const auto &list : {_controls.LB_MESSAGES, _controls.LB_DIALOG}) {
            if (list) {
                setUpList(*list, true);
            }
        }
        // The dialog log draws the rows its edges cut; the feedback log only
        // whole rows.
        if (_controls.LB_DIALOG) {
            _controls.LB_DIALOG->setPartRowsDrawn(true);
        }
        return;
    }

    _controls.BTN_DIALOG->setOnClick([this]() {
        setFilter(MessageLog::ShownList::Dialog);
    });
    _controls.BTN_FEEDBACK->setOnClick([this]() {
        setFilter(MessageLog::ShownList::Feedback);
    });
    _controls.BTN_COMBAT->setOnClick([this]() {
        setFilter(MessageLog::ShownList::Combat);
    });
    _controls.BTN_EFFECTS->setOnClick([this]() {
        setFilter(MessageLog::ShownList::Effects);
    });

    for (const auto &list : {_controls.LB_MESSAGES, _controls.LB_COMBAT, _controls.LB_DIALOG}) {
        if (list) {
            setUpList(*list, true);
            list->setPartRowsDrawn(true);
        }
    }
    for (const auto &list : {_controls.LB_EFFECTS_GOOD, _controls.LB_EFFECTS_BAD}) {
        if (list) {
            setUpList(*list, false);
            list->setPartRowsDrawn(true);
        }
    }
}

// A log's selection moves on a click or an arrow key, an effects list's under
// the pointer. KotOR hilights the selected row with a pulsing yellow frame,
// its text keeping its colour; TSL's frame has no art, and the row's text
// takes the hilight colour.
void MessagesMenu::setUpList(ListBox &list, bool log) {
    list.setProtoMatchContent(true);
    list.setProtoMatchContentFramed(true);
    list.setIconSquares(false);
    if (log) {
        list.setSelectionMode(ListBox::SelectionMode::OnClick);
    }
    list.setBottomAnchoring(true);
    list.protoItem().setHilightColor(isTSL() ? kTSLColorNewHighlight : kK1ColorYellow);
    if (log) {
        list.protoItem().setHilightPulsing(true, false);
    }
    list.setSelectedTextKept(!isTSL());
}

// A double click or Return on a list does nothing, and sounds nothing.
void MessagesMenu::onClick(const std::string &control) {
    for (const auto &list : {_controls.LB_MESSAGES, _controls.LB_DIALOG, _controls.LB_COMBAT,
                             _controls.LB_EFFECTS_GOOD, _controls.LB_EFFECTS_BAD}) {
        if (list && control == list->tag()) {
            return;
        }
    }
    GameGUI::onClick(control);
}

MessagesMenu::Split MessagesMenu::split(const std::deque<MessageLog::Entry> &entries) {
    Split result;
    for (const MessageLog::Entry &entry : entries) {
        if (entry.type & MessageLog::kFeedbackMessageType) {
            result.feedback.push_back(&entry);
            (entry.style == MessageLog::Style::Combat ? result.combat : result.general).push_back(&entry);
        } else if (entry.type & MessageLog::kDialogMessageType) {
            result.dialog.push_back(&entry);
        }
    }
    return result;
}

static std::string effectName(resource::IStrings &strings, resource::ITwoDAs &twoDas, const EffectIconEntry &icon) {
    if (icon.descriptionStrRef >= 0) {
        if (auto text = strings.getText(icon.descriptionStrRef); !text.empty()) {
            return text;
        }
    }
    // effecticon.2da ships no descriptions: its label, made readable
    // (FORCE_POWER_SPEED_BURST -> Speed Burst).
    auto table = twoDas.get("effecticon");
    std::string label = table ? table->getString(icon.row, "label") : std::string();
    for (auto prefix : {"FORCE_POWER_", "ITEM_ABILITY_", "DROID_ITEM_"}) {
        if (label.rfind(prefix, 0) == 0) {
            label = label.substr(std::string(prefix).size());
        }
    }
    std::string result;
    bool start = true;
    for (char c : label) {
        if (c == '_') {
            result += ' ';
            start = true;
            continue;
        }
        result += start ? static_cast<char>(std::toupper(static_cast<unsigned char>(c)))
                        : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        start = false;
    }
    return result;
}

void MessagesMenu::refresh() {
    // The lists the presented layout has: K2's (a K1 session can present it)
    // adds the combat and effect lists.
    const bool k2Layout = isTSL();
    for (auto list : {_controls.LB_DIALOG, _controls.LB_MESSAGES, _controls.LB_COMBAT}) {
        if (list) {
            list->clearItems();
        }
    }

    // A conversation line shows as "speaker: text", or the text alone. The
    // text is shown as it was logged; in TSL the speaker's name is the part
    // parsed as a message line.
    if (_controls.LB_DIALOG) {
        for (const MessageLog::DialogEntry &entry : _game.messageLog().dialogEntries()) {
            gui::ListBox::Item item;
            const std::string speaker = _game.isTSL() ? getTslMessageLine(_game, entry.speaker) : entry.speaker;
            item.text = speaker.empty() ? entry.text : speaker + ": " + entry.text;
            _controls.LB_DIALOG->addItem(std::move(item));
        }
        selectNewest(*_controls.LB_DIALOG);
    }

    // Every line is listed, whatever its type.
    for (const MessageLog::Entry &entry : _game.messageLog().entries()) {
        gui::ListBox::Item item;
        // Lines are resolved when they are written; K1 lists them as written.
        item.text = _game.isTSL() ? getTslMessageLine(_game, entry.text) : entry.text;
        item.textColor = entry.style == MessageLog::Style::Combat
                             ? kTSLColorRed
                             : (k2Layout ? kTSLColorNewText : kK1ColorBlue);
        // The list follows the line's buffer; the colour follows its highlight flag.
        auto &list = k2Layout && entry.buffer == MessageLog::Buffer::Combat && _controls.LB_COMBAT
                         ? _controls.LB_COMBAT
                         : _controls.LB_MESSAGES;
        if (list) {
            list->addItem(std::move(item));
        }
    }
    if (_controls.LB_MESSAGES) {
        selectNewest(*_controls.LB_MESSAGES);
    }
    if (k2Layout) {
        if (_controls.LB_COMBAT) {
            selectNewest(*_controls.LB_COMBAT);
        }
        setFilter(_game.messageLog().shownList());
        return;
    }

    if (_game.messageLog().shownList() == MessageLog::ShownList::Feedback) {
        showFeedbackMessages();
    } else {
        showDialogMessages();
    }
}

void MessagesMenu::showDialogMessages() {
    _controls.LB_MESSAGES->setVisible(false);
    _controls.LB_DIALOG->setVisible(true);
    _gui->setActiveControl(*_controls.LB_DIALOG);
    _controls.LBL_MESSAGES->setTextMessage(
        _services.resource.strings.getText(kStrRefMessages) + " - " +
        _services.resource.strings.getText(kStrRefDialog));
    _controls.BTN_SHOW->setTextMessage(
        _services.resource.strings.getText(kStrRefShowFeedback));
    _game.messageLog().setShownList(MessageLog::ShownList::Dialog);
}

void MessagesMenu::showFeedbackMessages() {
    _controls.LB_DIALOG->setVisible(false);
    _controls.LB_MESSAGES->setVisible(true);
    _gui->setActiveControl(*_controls.LB_MESSAGES);
    _controls.LBL_MESSAGES->setTextMessage(
        _services.resource.strings.getText(kStrRefMessages) + " - " +
        _services.resource.strings.getText(kStrRefFeedback));
    _controls.BTN_SHOW->setTextMessage(
        _services.resource.strings.getText(kStrRefShowDialog));
    _game.messageLog().setShownList(MessageLog::ShownList::Feedback);
}

void MessagesMenu::toggleMessages() {
    if (_game.messageLog().shownList() == MessageLog::ShownList::Feedback) {
        showDialogMessages();
    } else {
        showFeedbackMessages();
    }
}

// The log a list shows takes the keyboard; the effects leave it where it was.
void MessagesMenu::setFilter(MessageLog::ShownList list) {
    _game.messageLog().setShownList(list);
    if (list == MessageLog::ShownList::Effects) {
        refreshEffects();
    }
    refreshFilterVisibility();
    std::shared_ptr<ListBox> log;
    switch (list) {
    case MessageLog::ShownList::Dialog:
        log = _controls.LB_DIALOG;
        break;
    case MessageLog::ShownList::Feedback:
        log = _controls.LB_MESSAGES;
        break;
    case MessageLog::ShownList::Combat:
        log = _controls.LB_COMBAT;
        break;
    default:
        break;
    }
    if (log) {
        _gui->setActiveControl(*log);
    }
}

// The effects page names the leader's effect icons that have a name, in the
// order of their priority, those that help it apart from those that hinder
// it, the first of each list selected. It is filled each time it is shown.
void MessagesMenu::refreshEffects() {
    if (!_controls.LB_EFFECTS_GOOD || !_controls.LB_EFFECTS_BAD) {
        return;
    }
    _controls.LB_EFFECTS_GOOD->clearItems();
    _controls.LB_EFFECTS_BAD->clearItems();
    auto leader = _game.party().getLeader();
    if (!leader) {
        return;
    }
    if (!_game.isTSL()) {
        // Ours: K2's layout in a K1 session. K1's effecticon.2da names no
        // effect, so each icon is named from its description or its label,
        // and shows its icon (creatureEffectIcons).
        for (const auto &icon : creatureEffectIcons(_services.resource.twoDas, *leader)) {
            gui::ListBox::Item item;
            item.text = effectName(_services.resource.strings, _services.resource.twoDas, icon);
            item.iconTexture = _services.resource.textures.get(icon.icon, graphics::TextureUsage::GUI);
            (icon.good ? _controls.LB_EFFECTS_GOOD : _controls.LB_EFFECTS_BAD)->addItem(std::move(item));
        }
    } else {
        for (const EffectIconRow &icon : leader->effectIcons()) {
            // A name below 1 is none.
            if (!icon.nameStrRef || *icon.nameStrRef <= 0) {
                continue;
            }
            gui::ListBox::Item item;
            item.text = _services.resource.strings.getText(*icon.nameStrRef);
            auto &list = icon.good.value_or(false) ? _controls.LB_EFFECTS_GOOD : _controls.LB_EFFECTS_BAD;
            list->addItem(std::move(item));
        }
    }
    _controls.LB_EFFECTS_GOOD->setSelectedItemIndex(0);
    _controls.LB_EFFECTS_BAD->setSelectedItemIndex(0);
}

void MessagesMenu::refreshFilterVisibility() {
    const MessageLog::ShownList shown = _game.messageLog().shownList();
    bool dialog = shown == MessageLog::ShownList::Dialog;
    bool feedback = shown == MessageLog::ShownList::Feedback;
    bool combat = shown == MessageLog::ShownList::Combat;
    bool effects = shown == MessageLog::ShownList::Effects;

    updateK2FilterButton(_controls.BTN_DIALOG, dialog);
    updateK2FilterButton(_controls.BTN_FEEDBACK, feedback);
    updateK2FilterButton(_controls.BTN_COMBAT, combat);
    updateK2FilterButton(_controls.BTN_EFFECTS, effects);

    auto show = [](const std::shared_ptr<Control> &control, bool visible) {
        if (control) {
            control->setVisible(visible);
        }
    };
    show(_controls.LB_DIALOG, dialog);
    show(_controls.LB_MESSAGES, feedback);
    show(_controls.LB_COMBAT, combat);
    show(_controls.LBL_EFFECTS_GOOD, effects);
    show(_controls.LBL_EFFECTS_BAD, effects);
    show(_controls.LB_EFFECTS_GOOD, effects);
    show(_controls.LB_EFFECTS_BAD, effects);
}

} // namespace game

} // namespace reone
