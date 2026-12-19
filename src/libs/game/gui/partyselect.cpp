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

#include "reone/game/gui/partyselect.h"

#include <array>
#include <utility>

#include "reone/game/d20/class.h"
#include "reone/game/di/services.h"
#include "reone/game/game.h"
#include "reone/game/gui/sounds.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/module.h"
#include "reone/game/party.h"
#include "reone/game/portrait.h"
#include "reone/game/portraits.h"
#include "reone/game/script/runner.h"
#include "reone/game/d20/classes.h"
#include "reone/game/types.h"
#include "reone/gui/sceneinitializer.h"
#include "reone/resource/provider/models.h"
#include "reone/scene/di/services.h"
#include "reone/scene/graphs.h"
#include "reone/resource/di/services.h"
#include "reone/resource/provider/gffs.h"
#include "reone/resource/provider/textures.h"
#include "reone/resource/resources.h"
#include "reone/resource/strings.h"
#include "reone/script/types.h"
#include "reone/system/logutil.h"

using namespace reone::audio;

using namespace reone::graphics;
using namespace reone::gui;
using namespace reone::resource;
using namespace reone::scene;
using namespace reone::script;

namespace reone {

namespace game {

static constexpr int kPartySelectionTutorial = 41;

static constexpr int kMaxFollowerCount = 2;

static int g_strRefAdd = 38455;
static int g_strRefRemove = 38456;
static constexpr int kStrRefCannotChangeHere = 108426;
static constexpr int kStrRefCannotChangeInCombat = 126692;
static constexpr int kStrRefCannotChangeWhileUnconscious = 126693;
static constexpr int kStrRefMustStayInParty = 42406;
static constexpr int kStrRefUnableToJoinParty = 42376;
static constexpr int kTSLStrRefUnableToLeaveParty = 108425;

// The portrait of a companion that cannot be selected is drawn faint.
static constexpr float kUnselectablePortraitAlpha = 0.25f;

static constexpr int kStrRefAvailableSlots = 1564;
/** The caption before a companion's level. */
static constexpr int kStrRefLevel = 32154;
/** At or below this good/evil, KotOR shows a companion's dark picture where there is one. */
static constexpr int kDarkPictureGoodEvil = 49;

static glm::vec3 g_kotorColorOn = {0.984314f, 1.0f, 0};
// KotOR's layout specifies no in-party colour. It uses green for an active
// companion.
static glm::vec3 g_kotorColorAdded = {0, 0.831373f, 0.090196f};
// TSL tells a slot's states apart by its frame alone: the interface colour,
// or the layout's border colour for a companion in the party, dimmed by this
// much unless the slot is the chosen one.
static constexpr float kTSLUnchosenFrameBrightness = 0.67f;

// K1 companions on K2's ring (p3_menus.md): each takes the seat K2 gives its
// nearest counterpart. G0-T0's seat and the two seats K2 shares
// (Hanharr, the Disciple) stay empty.
static constexpr int kK1NpcSeatInK2Ring[kKotorNpcCount] {
    4, // Bastila: the Handmaiden's seat
    2, // Canderous: Mandalore's (the same man)
    0, // Carth: Atton's
    5, // HK-47: HK-47's
    6, // Jolee: Kreia's
    9, // Juhani: Visas's
    7, // Mission: Mira's
    8, // T3-M4: T3-M4's
    1, // Zaalbar: Bao-Dur's
};

PartySelection::PartySelection(Game &game, ServicesView &services, bool hosted) :
    GameGUI(game, services),
    _hosted(hosted) {

    if (isTSL()) {
        _resRef = "partyselect_p";
    } else {
        _resRef = "partyselection";
    }
}

void PartySelection::onGUILoaded() {
    loadBackground(BackgroundType::Menu);

    bindControls();

    _acceptTextColor = _controls.BTN_ACCEPT->text().color;

    for (int i = 0; i < npcCount(); ++i) {
        ToggleButton &button = getNpcButton(i);
        if (!_game.isTSL()) {
            button.setOnColor(g_kotorColorOn);
            button.setBorderColorOverride(g_kotorColorAdded);
        }
    }

    bindEventHandlers();
}

void PartySelection::bindEventHandlers() {
    _controls.BTN_ACCEPT->setOnClick([this]() {
        onAcceptButtonClick();
    });
    _controls.BTN_DONE->setOnClick([this]() {
        onDoneButtonClick();
    });
    _controls.BTN_BACK->setOnClick([this]() {
        // A script that forbids cancelling leaves Done as the only way out.
        if (!_context.allowCancel) {
            return;
        }
        releaseMaterialized();
        _game.openInGame();
        runExitScript(false);
        endScriptOpened();
    });
    for (int slot = 0; slot < slotCount(); ++slot) {
        if (auto button = slotButton(slot)) {
            button->setOnClick([this, slot]() {
                int npc = npcOfSlot(slot);
                if (npc >= 0) {
                    onNpcButtonClick(npc);
                }
            });
        }
    }

    // Pointing at a portrait or a button gives it no keyboard: the keyboard
    // stays on the portrait last chosen, which pressing the button on a
    // portrait, or the keyboard coming onto one, chooses (see handle).
    // Fork: a seat our K1-on-K2 ring or a layout lacks has no button.
    for (int npc = 0; npc < npcCount(); ++npc) {
        if (auto button = slotButton(slotOf(npc))) {
            button->setTakesKeyboardOnHover(false);
        }
    }
    for (const auto &button : {_controls.BTN_ACCEPT, _controls.BTN_BACK, _controls.BTN_DONE}) {
        if (button) {
            button->setTakesKeyboardOnHover(false);
        }
    }
}

void PartySelection::prepare(const PartySelectionContext &ctx) {
    // In KotOR the screen opens with the player character leading.
    if (!_game.isTSL()) {
        _game.party().leadWithPlayerCharacter();
    }
    _gui->setEventListener(*this);
    bindEventHandlers();
    _game.requestTutorialWindow(kPartySelectionTutorial);
    if (isTSL() && _controls.LBL_TITLE) {
        // Ours: the hosted and stand-alone screens share one GUI instance:
        // each sets the title its own way when it opens.
        _controls.LBL_TITLE->setVisible(!_hosted);
    }

    _context = ctx;
    // Disabled, Back is also passed over by Escape (activateCancel).
    _controls.BTN_BACK->setDisabled(!ctx.allowCancel);
    _availableCount = kMaxFollowerCount;
    _selectedNpc = -1;

    for (int i = 0; i < kMaxNpcCount; ++i) {
        _added[i] = false;
    }
    refreshNpcButtons();

    if (ctx.forceNpc1 >= 0) {
        addNpc(ctx.forceNpc1);
    }
    if (ctx.forceNpc2 >= 0) {
        addNpc(ctx.forceNpc2);
    }

    // Once all forced NPC are selected, add current party members until the
    // limit.
    Party &party = _game.party();
    for (auto &member : party.members()) {
        if (_availableCount <= 0) {
            break;
        }

        int npc = member.npc;
        if (npc != kNpcPlayer && member.creature && !isNpcAdded(npc)) {
            addNpc(npc);
        }
    }

    if (isK2LayoutInK1()) {
        // K1's roster is nine NPCs: the seats no K1 companion takes stay empty.
        for (int slot = 0; slot < slotCount(); ++slot) {
            if (npcOfSlot(slot) >= 0) {
                continue;
            }
            for (Control *control : std::initializer_list<Control *> {slotButton(slot), slotPortrait(slot), slotUnavailable(slot)}) {
                if (control) {
                    control->setVisible(false);
                }
            }
        }
    }

    for (int i = 0; i < npcCount(); ++i) {
        ToggleButton &BTN_NPC = getNpcButton(i);
        Label &LBL_CHAR = *slotPortrait(slotOf(i));
        Label &LBL_NA = *slotUnavailable(slotOf(i));

        // A companion with no creature yet is brought into being for its
        // portrait, outside the area.
        const bool existed = static_cast<bool>(party.getAvailableMember(i));
        auto member = party.getAvailableMember(i, true);
        _materialized[i] = !existed && member;
        // An empty slot can be pressed too: it chooses no one, and a double
        // click says no companion can join from it.
        BTN_NPC.setDisabled(false);
        if (member) {
            BTN_NPC.setVisible(true);
            // TSL shows the portrait for the companion's good/evil.
            LBL_CHAR.setBorderFill(_game.isTSL() ? member->portraitResRefForGoodEvil() : member->basePortraitResRef());
            LBL_CHAR.setBorderAlpha(party.isRosterSelectable({RosterKind::Npc, i}) ? 1.0f : kUnselectablePortraitAlpha);
            LBL_NA.setVisible(false);
        } else {
            BTN_NPC.setVisible(true);
            LBL_CHAR.setBorderFill(std::shared_ptr<Texture>(nullptr));
            LBL_CHAR.setBorderAlpha(1.0f);
            // TSL shows an empty slot as its button's frame alone.
            LBL_NA.setVisible(!_game.isTSL());
        }
    }
    if (_game.isTSL()) {
        // Handmaiden/Disciple and Mira/Hanharr are authored on one shared
        // slot each. With one of the pair available, the other's disabled
        // button frame would draw over the occupant's portrait, and with both
        // away a single frame is enough.
        static constexpr std::pair<int, int> kSharedSlots[] {
            {4, 11}, // Handmaiden, Disciple
            {7, 10}, // Mira, Hanharr
        };
        for (const auto &slot : kSharedSlots) {
            bool firstAvailable = party.isMemberAvailable(slot.first);
            bool secondAvailable = party.isMemberAvailable(slot.second);
            const auto [firstVisible, secondVisible] = sharedSlotVisibility(firstAvailable, secondAvailable);
            getNpcButton(slot.first).setVisible(firstVisible);
            getNpcButton(slot.second).setVisible(secondVisible);
        }
    }
    refreshAvailableCount();
    // Ours: a K2 layout opens on the first available member, in ring order,
    // with its model and name shown (chooseNpc, as a click on it would).
    if (isTSL()) {
        for (int slot = 0; slot < slotCount(); ++slot) {
            int npc = npcOfSlot(slot);
            if (npc >= 0 && party.isMemberAvailable(npc)) {
                chooseNpc(npc);
                break;

            }
        }
    }
    // Otherwise the screen opens with no companion chosen: no details
    // (upstream), and in a K2 layout an empty panel.
    if (_selectedNpc == -1) {
        showMemberDetails(std::nullopt);
        refreshAcceptButton();
        refreshPreview();
    }
}

int PartySelection::slotCount() const {
    return isTSL() ? kTSLNpcCount : kKotorNpcCount;
}

int PartySelection::slotOf(int npc) const {
    if (isK2LayoutInK1() && npc >= 0 && npc < kKotorNpcCount) {
        return kK1NpcSeatInK2Ring[npc];
    }
    return npc;
}

int PartySelection::npcOfSlot(int slot) const {
    for (int npc = 0; npc < npcCount(); ++npc) {
        if (slotOf(npc) == slot) {
            return npc;
        }
    }
    return -1;
}

ToggleButton *PartySelection::slotButton(int slot) const {
    const std::shared_ptr<ToggleButton> *buttons[] {
        &_controls.BTN_NPC0, &_controls.BTN_NPC1, &_controls.BTN_NPC2, &_controls.BTN_NPC3,
        &_controls.BTN_NPC4, &_controls.BTN_NPC5, &_controls.BTN_NPC6, &_controls.BTN_NPC7,
        &_controls.BTN_NPC8, &_controls.BTN_NPC9, &_controls.BTN_NPC10, &_controls.BTN_NPC11};
    return slot >= 0 && slot < kMaxNpcCount ? buttons[slot]->get() : nullptr;
}

Label *PartySelection::slotPortrait(int slot) const {
    const std::shared_ptr<Label> *labels[] {
        &_controls.LBL_CHAR0, &_controls.LBL_CHAR1, &_controls.LBL_CHAR2, &_controls.LBL_CHAR3,
        &_controls.LBL_CHAR4, &_controls.LBL_CHAR5, &_controls.LBL_CHAR6, &_controls.LBL_CHAR7,
        &_controls.LBL_CHAR8, &_controls.LBL_CHAR9, &_controls.LBL_CHAR10, &_controls.LBL_CHAR11};
    return slot >= 0 && slot < kMaxNpcCount ? labels[slot]->get() : nullptr;
}

Label *PartySelection::slotUnavailable(int slot) const {
    const std::shared_ptr<Label> *labels[] {
        &_controls.LBL_NA0, &_controls.LBL_NA1, &_controls.LBL_NA2, &_controls.LBL_NA3,
        &_controls.LBL_NA4, &_controls.LBL_NA5, &_controls.LBL_NA6, &_controls.LBL_NA7,
        &_controls.LBL_NA8, &_controls.LBL_NA9, &_controls.LBL_NA10, &_controls.LBL_NA11};
    return slot >= 0 && slot < kMaxNpcCount ? labels[slot]->get() : nullptr;
}

void PartySelection::refreshPreview() {
    if (!isTSL()) {
        return;
    }
    std::shared_ptr<Creature> member;
    if (_selectedNpc >= 0 && _game.party().isMemberAvailable(_selectedNpc)) {
        member = _game.party().getAvailableMember(_selectedNpc, true);
    }
    for (auto &control : std::initializer_list<std::shared_ptr<Label>> {_controls.LBL_NPC_NAME, _controls.LBL_NPC_LEVEL, _controls.LBL_NAMEBACK}) {
        if (control) {
            control->setVisible(member != nullptr);
        }
    }
    if (!member) {
        if (_controls.LBL_3D) {
            _controls.LBL_3D->setSceneName("");
        }
        return;
    }
    if (_controls.LBL_NPC_NAME) {
        _controls.LBL_NPC_NAME->setTextMessage(member->name());
    }
    if (_controls.LBL_NPC_LEVEL) {
        // "Level <n> <class>": K1 content, so K1's TLK and classes.
        auto &attributes = member->attributes();
        std::string className;
        for (int position = 2; position >= 1 && className.empty(); --position) {
            auto clazz = attributes.getClassByPosition(position);
            if (clazz != ClassType::Invalid) {
                className = _services.game.classes.get(clazz)->name();
            }
        }
        std::string text = _services.resource.strings.getText(kStrRefLevel) + " " +
                           std::to_string(attributes.getAggregateLevel());
        if (!className.empty()) {
            text += " " + className;
        }
        _controls.LBL_NPC_LEVEL->setTextMessage(text);
    }
    if (_controls.LBL_3D) {
        auto &sceneGraph = _services.scene.graphs.get(kScenePartySelect);
        const auto &extent = _controls.LBL_3D->extent();
        float aspect = extent.height > 0 ? extent.width / static_cast<float>(extent.height) : 1.0f;
        SceneInitializer(sceneGraph)
            .aspect(aspect)
            .depth(kDefaultClipPlaneNear, 10.0f)
            .modelSupplier(std::bind(&PartySelection::getPreviewModel, this, std::placeholders::_1))
            .modelOffset(glm::vec2(0.0f, 1.7f))
            .cameraFromModelNode("camerahook")
            .invoke();
        _controls.LBL_3D->setSceneName(kScenePartySelect);
    }
}

std::shared_ptr<ModelSceneNode> PartySelection::getPreviewModel(ISceneGraph &sceneGraph) const {
    auto member = _game.party().getAvailableMember(_selectedNpc, true);
    auto light = _services.resource.models.get("charrec_light");
    if (!member || !light) {
        return nullptr;
    }
    auto character = _game.newPresentationCreature(sceneGraph.name());
    character->setFacing(-glm::half_pi<float>());
    character->setAppearance(member->appearance());
    for (auto &item : member->equipment()) {
        if (item.first == InventorySlots::body) {
            auto previewItem = _game.newPresentationItem();
            previewItem->clone(*item.second);
            character->equip(item.first, previewItem);
        }
    }
    character->loadAppearance();
    character->updateModelAnimation();

    auto sceneModel = sceneGraph.newModel(light, ModelUsage::GUI);
    sceneModel->attach("charrec_light", *character->sceneNode());
    return sceneModel;
}

void PartySelection::addNpc(int npc) {
    if (!isSupportedNpc(npc) || _added[npc]) {
        return;
    }

    --_availableCount;
    _added[npc] = true;
    refreshNpcButtons();
    refreshAvailableCount();
}

ToggleButton &PartySelection::getNpcButton(int npc) {
    return *slotButton(slotOf(npc));
}

bool PartySelection::isSupportedNpc(int npc) const {
    return npc >= 0 && npc < npcCount();
}

int PartySelection::npcCount() const {
    return _game.isTSL() ? kTSLNpcCount : kKotorNpcCount;
}

void PartySelection::onDoneButtonClick() {
    std::vector<int> selectedNpcs;
    for (int npc = 0; npc < npcCount(); ++npc) {
        if (_added[npc]) {
            selectedNpcs.push_back(npc);
        }
    }
    std::array<bool, kMaxNpcCount> wasMember {};
    for (int npc = 0; npc < npcCount(); ++npc) {
        wasMember[npc] = _game.party().isMember(npc);
    }
    _game.reconcilePartySelection(selectedNpcs);
    // A companion that left the party goes with the screen.
    for (int npc = 0; npc < npcCount(); ++npc) {
        if (wasMember[npc] && !_game.party().isMember(npc)) {
            _materialized[npc] = true;
        }
    }
    releaseMaterialized();
    _game.openInGame();
    runExitScript(true);
    endScriptOpened();
}

std::optional<int> PartySelection::partyLockStrRef() const {
    if (!_game.isTSL() || _context.openedByScript) {
        return std::nullopt;
    }
    const Party &party = _game.party();
    auto player = party.player();
    // Ours: a screen with no module (the hosted menu's tests, a guest
    // between modules) has no area to lock it.
    const auto module = _game.module();
    const bool unescapable = module && module->area() && module->area()->isUnescapable();
    if (unescapable || (player && !player->isPlayerCreated())) {
        return kStrRefCannotChangeHere;
    }
    if (!party.isReadyToTravel()) {
        return kStrRefCannotChangeWhileUnconscious;
    }
    if (party.isInCombat()) {
        return kStrRefCannotChangeInCombat;
    }
    return std::nullopt;
}

std::optional<int> PartySelection::companionLockStrRef(int npc) const {
    if (npc == _context.forceNpc1 || npc == _context.forceNpc2) {
        return kStrRefMustStayInParty;
    }
    if (_game.party().isRosterSelectable({RosterKind::Npc, npc})) {
        return std::nullopt;
    }
    return _game.isTSL() && _added[npc] ? kTSLStrRefUnableToLeaveParty : kStrRefUnableToJoinParty;
}

void PartySelection::onAcceptButtonClick() {
    if (auto lockStrRef = partyLockStrRef()) {
        _game.showMessagePopup(_services.resource.strings.getText(*lockStrRef));
        return;
    }
    if (_selectedNpc == -1)
        return;
    if (auto lockStrRef = companionLockStrRef(_selectedNpc)) {
        _game.showMessagePopup(_services.resource.strings.getText(*lockStrRef));
        return;
    }

    bool added = _added[_selectedNpc];
    if (added) {
        removeNpc(_selectedNpc);
        refreshAcceptButton();

    } else if (_availableCount > 0) {
        addNpc(_selectedNpc);
        refreshAcceptButton();
    }
}

void PartySelection::clearSelection() {
    releaseMaterialized();
    GameGUI::clearSelection();
}

// Leaving the screen destroys each companion it brought into being that did
// not join the party, and each that left the party.
void PartySelection::releaseMaterialized() {
    for (int npc = 0; npc < npcCount(); ++npc) {
        if (_materialized[npc] && !_game.party().isMember(npc)) {
            _game.killRosterCreature({RosterKind::Npc, npc});
        }
        _materialized[npc] = false;
    }
}

// KotOR names the count in a label beside it; TSL's one label holds both.
void PartySelection::refreshAvailableCount() {
    // Ours: a K2 layout with an Available Slots label of its own (the K2 GUI
    // profile) keeps the bare number.
    const bool tsl = _game.isTSL() && !_controls.LBL_AVAILABLE;
    const std::string label = tsl ? _services.resource.strings.getText(kStrRefAvailableSlots) : "";
    _controls.LBL_COUNT->setTextMessage(availableCountText(_availableCount, tsl && !label.empty(), label));
}

void PartySelection::refreshAcceptButton() {
    const bool chosen = _selectedNpc != -1;
    const bool remove = chosen && _added[_selectedNpc];
    std::string text(_services.resource.strings.getText(remove ? g_strRefRemove : g_strRefAdd));
    _controls.BTN_ACCEPT->setTextMessage(text);
    // The caption is greyed when it would add with no place left, and in TSL
    // while the party cannot change; a companion that has to stay or cannot
    // join is refused by a click instead. Its text and frame grey together.
    const bool disabled = (!remove && _availableCount <= 0) || partyLockStrRef().has_value();
    if (_game.isTSL()) {
        _controls.BTN_ACCEPT->setTextColor(disabled ? kTSLColorNewGreen : _acceptTextColor);
        _controls.BTN_ACCEPT->setBorderColor(disabled ? kTSLColorDisabledText : kTSLColorNewGreen);
    } else {
        _controls.BTN_ACCEPT->setTextColor(disabled ? kK1ColorDisabledText : _acceptTextColor);
        _controls.BTN_ACCEPT->setBorderColor(disabled ? kK1ColorDisabledIcon : kK1ColorEnabledIcon);
    }
}

void PartySelection::removeNpc(int npc) {
    ++_availableCount;
    _added[npc] = false;
    refreshNpcButtons();
    refreshAvailableCount();
}

// TSL's selection sets the script variable as it runs its exit script: 1
// when it was accepted and 0 when it was left. KotOR's leaves it.
void PartySelection::runExitScript(bool accepted) {
    if (_context.exitScript.empty()) {
        return;
    }
    if (_game.isTSL()) {
        _game.scriptRunner().setRunScriptVar(accepted ? 1 : 0);
    }
    _game.scriptRunner().run(_context.exitScript);
}

// A selection a script opened lifts the player's pause as it closes, and
// closes with the sound of the party accepted.
void PartySelection::endScriptOpened() {
    if (!_context.openedByScript) {
        return;
    }
    if (_game.isPausedAtFrameEnd()) {
        _game.setPaused(false, PauseReason::Player);
    }
    _services.game.guiSounds.play(_services.game.guiSounds.getPanelRemoved());
}

// A portrait adds or takes out its companion on a double click, or on Return;
// a single click only chooses it.
void PartySelection::onNpcButtonClick(int npc) {
    if (!isSupportedNpc(npc)) {
        return;
    }
    chooseNpc(npc);
    if (isSingleClick()) {
        return;
    }
    // An empty slot's click is refused as the party's is, or as one that
    // cannot join.
    if (_selectedNpc == -1) {
        const int strRef = partyLockStrRef().value_or(kStrRefUnableToJoinParty);
        _game.showMessagePopup(_services.resource.strings.getText(strRef));
        return;
    }
    onAcceptButtonClick();
}

// A single click on a portrait makes no sound.
void PartySelection::onClick(const std::string &control) {
    if (isSingleClick()) {
        for (int npc = 0; npc < npcCount(); ++npc) {
            if (getNpcButton(npc).tag() == control) {
                return;
            }
        }
    }
    GameGUI::onClick(control);
}

// A release keeps its count of clicks while it is handled, for the click it
// gives. As in the games, the primary button pressed on a portrait chooses
// it and gives it the keyboard, and the keyboard coming onto one chooses it;
// the pointer passing over portraits on its way to Add or Remove chooses
// none of them, and Return then still acts on the one chosen.
bool PartySelection::handle(const input::Event &event) {
    switch (event.type) {
    case input::EventType::MouseButtonUp: {
        _releaseClicks = event.button.clicks;
        const bool handled = GameGUI::handle(event);
        _releaseClicks = 0;
        return handled;
    }
    case input::EventType::MouseButtonDown: {
        const auto pointed = event.button.button == input::MouseButton::Left ? pointedNpc() : std::nullopt;
        const bool handled = GameGUI::handle(event);
        if (pointed) {
            _gui->selectActiveControl(getNpcButton(*pointed));
            chooseNpc(*pointed);
        }
        return handled;
    }
    case input::EventType::Navigate: {
        // Ours: the gamepad's focus coming onto a portrait chooses it, as the
        // keyboard's does (pad focus is the GUI's hovered selection, which
        // need not take the keyboard). Pad Accept is then Return: it adds or
        // takes out the chosen companion through onNpcButtonClick.
        auto focusedNpc = [this]() -> std::optional<int> {
            const auto hovered = _gui->hoveredControl();
            if (!hovered) {
                return std::nullopt;
            }
            for (int npc = 0; npc < npcCount(); ++npc) {
                if (&hovered->get() == &getNpcButton(npc)) {
                    return npc;
                }
            }
            return std::nullopt;
        };
        const auto before = focusedNpc();
        const bool handled = GameGUI::handle(event);
        if (event.navigate.action != input::NavigateAction::Accept) {
            if (const auto after = focusedNpc(); after && after != before) {
                chooseNpc(*after);
            }
        }
        return handled;
    }
    case input::EventType::KeyDown: {
        const auto before = keyboardNpc();
        const bool handled = GameGUI::handle(event);
        if (const auto after = keyboardNpc(); after && after != before) {
            chooseNpc(*after);
        }
        return handled;
    }
    default:
        return GameGUI::handle(event);
    }
}

void PartySelection::chooseNpc(int npc) {
    if (!isSupportedNpc(npc)) {
        return;
    }
    auto member = availableMember(npc);
    _selectedNpc = member ? npc : -1;
    showMemberDetails(member ? std::make_optional(std::cref(*member)) : std::nullopt);
    refreshNpcButtons();
    refreshAcceptButton();
    refreshPreview();
}

std::optional<int> PartySelection::pointedNpc() {
    for (int npc = npcCount() - 1; npc >= 0; --npc) {
        if (_gui->isPointerOver(getNpcButton(npc))) {
            return npc;
        }
    }
    return std::nullopt;
}

std::optional<int> PartySelection::keyboardNpc() {
    const auto active = _gui->activeControl();
    if (!active) {
        return std::nullopt;
    }
    for (int npc = 0; npc < npcCount(); ++npc) {
        if (&active->get() == &getNpcButton(npc)) {
            return npc;
        }
    }
    return std::nullopt;
}

std::shared_ptr<Creature> PartySelection::availableMember(int npc) const {
    if (!isSupportedNpc(npc)) {
        return nullptr;
    }
    Party &party = _game.party();
    return party.isMemberAvailable(npc) ? party.getAvailableMember(npc) : nullptr;
}

// Ours: the layout decides (a K2 layout in a K1 session has the 3D view
// refreshPreview fills, not KotOR's picture), and a control the presented
// layout lacks is skipped.
void PartySelection::showMemberDetails(std::optional<std::reference_wrapper<const Creature>> member) {
    const bool tsl = isTSL();
    const bool shown = member.has_value();
    for (const auto &label : {_controls.LBL_NPC_NAME, _controls.LBL_NPC_LEVEL}) {
        if (label) {
            label->setVisible(shown);
        }
    }
    if (!tsl && _controls.LBL_3D) {
        _controls.LBL_3D->setVisible(shown);
    }
    if (!member) {
        return;
    }
    const Creature &creature = *member;
    if (_controls.LBL_NPC_NAME) {
        _controls.LBL_NPC_NAME->setTextMessage(creature.name());
    }
    if (_controls.LBL_NPC_LEVEL) {
        const auto &classLevels = creature.attributes().classLevels();
        const std::string className = classLevels.empty() ? std::string() : classLevels.back().first->name();
        _controls.LBL_NPC_LEVEL->setTextMessage(_services.resource.strings.getText(kStrRefLevel) + " " +
                                                std::to_string(creature.attributes().getAggregateLevel()) + " " +
                                                className);
    }
    if (!tsl && _controls.LBL_3D) {
        _controls.LBL_3D->setBorderFill(memberPicture(creature));
    }
}

std::string PartySelection::memberPicture(const Creature &member) const {
    const std::string picture = member.basePortraitResRef() + "3";
    const std::string dark = picture + "e";
    auto &resources = _services.resource.resources;
    if (member.goodEvil() <= kDarkPictureGoodEvil &&
        (resources.locate(ResourceId(dark, ResType::Tga)) || resources.locate(ResourceId(dark, ResType::Tpc)))) {
        return dark;
    }
    return picture;
}

void PartySelection::refreshNpcButtons() {
    const bool tsl = _game.isTSL();
    for (int i = 0; i < npcCount(); ++i) {
        ToggleButton &button = getNpcButton(i);
        const bool chosen = i == _selectedNpc;
        if (tsl) {
            button.setBorderColorOverride(tslFrameColor(_baseColor, button.border().color, _added[i], chosen));
            button.setUseBorderColorOverride(true);
            continue;
        }
        button.setOn(chosen);
        button.setUseBorderColorOverride(_added[i]);
    }
}

glm::vec3 PartySelection::tslFrameColor(
    const glm::vec3 &baseColor,
    const glm::vec3 &inPartyColor,
    bool inParty,
    bool chosen) {

    const glm::vec3 color = inParty ? inPartyColor : baseColor;
    return chosen ? color : color * kTSLUnchosenFrameBrightness;
}

std::pair<bool, bool> PartySelection::sharedSlotVisibility(bool firstAvailable, bool secondAvailable) {
    return {firstAvailable || !secondAvailable, secondAvailable};
}

std::string PartySelection::availableCountText(int count, bool tsl, const std::string &label) {
    std::string result(std::to_string(count));
    if (tsl) {
        result += " " + label;
    }
    return result;
}

} // namespace game

} // namespace reone
