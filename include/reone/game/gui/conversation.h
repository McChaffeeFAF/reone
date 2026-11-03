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

#pragma once

#include <map>

#include "reone/audio/source.h"
#include "reone/graphics/lipanimation.h"
#include "reone/graphics/model.h"
#include "reone/resource/dialog.h"
#include "reone/system/timer.h"

#include "../gui.h"
#include "../globalfade.h"
#include "../object.h"
#include "../runtimeref.h"
#include "../types.h"

namespace reone {

namespace gui {

class ListBox;

}

namespace game {

class Conversation : public GameGUI {
    friend class TestConversation;

public:
    Conversation(Game &game, ServicesView &services) :
        GameGUI(game, services, PresentationFamily::Game) {
    }

    bool handle(const input::Event &event) override;
    /** Per-frame presentation only: GUI animation. */
    void update(float dt) override;

    /**
     * Fixed-step half: entry timing and the owner check. Runs once per
     * simulation tick while the conversation is the active screen, so when an
     * entry ends (and its scripts run) does not depend on the frame rate.
     */
    void updateSimulation(float dt);

    /**
     * Start \p dialog owned by \p owner. \p listener is the object that
     * started the conversation with the owner, when there is one.
     */
    void start(const std::shared_ptr<resource::Dialog> &dialog, const std::shared_ptr<Object> &owner,
               GlobalFade::DialogTicket admission = {},
               const std::shared_ptr<Object> &listener = nullptr);
    void cleanupForModuleTransition();

    CameraType getCamera(int &cameraId) const;

    /**
     * The node whose camera fields frame the screen: the current entry, or
     * the first reply while the reply list is shown (eval/spec/p2_cine.md).
     */
    const resource::Dialog::EntryReply *cameraNode() const;
    bool isReplyListShown() const;
    /** Whether `node` is shown by the conversation's camera animation. */
    bool usesCameraAnimation(const resource::Dialog::EntryReply *node) const;

    /** Who speaks to whom and how the dialog camera frames it, for dumpstate. */
    struct PresentationReport {
        std::shared_ptr<Object> speaker;
        std::shared_ptr<Object> listener;
        bool dialogShot {false};
        int angle {0};
        int side {0};
        bool closeUpFallback {false};
        glm::vec3 eye {0.0f};
        glm::vec3 target {0.0f};
    };
    virtual PresentationReport presentationReport() const { return {}; }

    /**
     * SetDialogPlaceableCamera: show static camera `cameraId` until the next
     * entry loads, whatever the current entry asks for.
     */
    void setPlaceableCamera(int cameraId) { _placeableCamera = cameraId; }
    std::optional<int> placeableCamera() const { return _placeableCamera; }

    void pause();

    // Picks the reply shown at list row `row`, exactly as clicking it does.
    // Returns false when no such row is shown.
    bool pickReplyAtRow(int row);

    void resume();

    /** The owner breaking off ends the conversation; any other participant leaves it. */
    void stopParticipant(const Object &object);
    /**
     * Cut the conversation off before it reaches an end node: the dialog's
     * EndConverAbort script runs instead of EndConversation, and no creature
     * receives the end-of-dialogue event. No-op without a running dialog.
     */
    void abort();

    /** True from start() until the conversation has ended either way. */
    bool isRunning() const { return _dialog && !_ended; }

    // Co-op client: a replica of the host's conversation (eval/spec/coop_net.md).
    // It shows the host's entries, speaker camera, animations and replies, but
    // runs no condition, action, journal or XP: the host leads, so replies are
    // shown and never picked here.

    void startReplica(const std::shared_ptr<resource::Dialog> &dialog, const std::shared_ptr<Object> &owner);
    /** Show entry `entry` with the host's reply list; entryEnded shows the replies. */
    /**
     * Co-op client: show the host's entry. The host's placeable camera cut
     * (SetDialogPlaceableCamera) is mirrored too, so a cut that hides a
     * scripted move hides it on every screen.
     */
    void showReplicaEntry(int entry, const std::vector<int> &replies, bool entryEnded,
                          std::optional<int> placeableCamera = std::nullopt);
    void endReplica();
    bool isReplica() const { return _replica; }
    /** The dialog entry shown, -1 for none. */
    int currentEntryIndex() const;

    /** How one conversation ended, for diagnostics (dumpstate). */
    struct EndRecord {
        std::string dialog;
        int entry {-1}; // the last entry shown, -1 when none was
        bool normal {false};
        uint64_t tick {0};
    };

    // The most recent ends, oldest first; bounded.
    const std::vector<EndRecord> &endHistory() const { return _endHistory; }

    struct AutoSkip {
        std::queue<std::optional<int>> replies;
        std::queue<bool> entries;
        bool enabled {false};

        std::optional<int> trySkipReply();
        std::optional<bool> trySkipEntry();
    };

    void setAutoSkip(AutoSkip *skip) { _autoSkip = skip; }

    /**
     * Read-only snapshot of the running conversation for diagnostics. Reply
     * positions match the rows of the reply list, and therefore the indices
     * that the selectdialogoption console command accepts.
     */
    struct InspectionState {
        std::shared_ptr<Object> owner;
        std::shared_ptr<resource::Dialog> dialog;
        const resource::Dialog::EntryReply *entry {nullptr};
        std::vector<const resource::Dialog::EntryReply *> replies;
        bool autoPickFirstReply {false};
        bool entryEnded {false};
        bool paused {false};
    };

    InspectionState inspectionState() const {
        return {_owner.resolve(), _dialog, _currentEntry, _replies, _autoPickFirstReply, _entryEnded, _paused};
    }

    /** The conversation's dialog is an animated cutscene. */
    bool isAnimatedCutscene() const { return _dialog && _dialog->isAnimatedCutscene(); }

protected:
    /**
     * The conversation's own input (skip, reply keys), for a presentation
     * that handles other input first.
     */
    bool handleConversationInput(const input::Event &event);
    /** The list the replies are listed in; none in a presentation without one. */
    virtual std::shared_ptr<gui::ListBox> replyList() const { return nullptr; }
    /** A reply was taken without a choice, as the entry ended. */
    virtual void onReplyTaken(const resource::Dialog::EntryReply &reply) {}
    /** Whether a participant of the list waited for still shows a dialog animation. */
    virtual bool isDialogAnimationPlaying() const { return false; }

    /**
     * The dialogue letterbox's fade: a colour over the whole screen. MERGE-NOTE:
     * this fork's entry timing does not set it yet (upstream's does), so the
     * fade stays clear; the presentation reads it all the same.
     */
    struct EntryFade {
        glm::vec3 color {0.0f};
        float alpha {0.0f};
        float delay {0.0f};
        float length {0.0f};
        float clock {0.0f};
        bool fromColor {false};
    };
    const EntryFade &entryFade() const { return _entryFade; }
    void advanceEntryFade(float dt) {}
    void resetEntryFade() { _entryFade = EntryFade(); }
    std::shared_ptr<Object> owner() const { return _owner.resolve(); }
    std::shared_ptr<resource::Dialog> _dialog;
    RuntimeObjectRef<Object> _owner;
    /** The object that started the conversation with the owner. */
    RuntimeObjectRef<Object> _partner;
    std::shared_ptr<graphics::Model> _cameraModel;
    std::shared_ptr<graphics::LipAnimation> _lipAnimation;
    const resource::Dialog::EntryReply *_currentEntry {nullptr};
    std::optional<int> _placeableCamera;
    bool _entryEnded {false};
    bool _paused {false};
    bool _replica {false};

    virtual void loadEntry(int index, bool start = false);

    /** The current entry's shot is an animation of the conversation's camera model. */
    bool isAnimatedCameraShot() const;
    /** The camera angle of the current entry's shot: its own, or the one the conversation gave it. */
    int entryCameraAngle() const { return _entryCameraAngle; }
    /** The camera angle of the first listed reply's shot: its own, or the one the conversation gave it. */
    int firstReplyCameraAngle() const { return _firstReplyCameraAngle; }
    /**
     * The view takes the camera of \p shot at \p angle: a placed camera
     * (angle 6) shows the shot's camera, angle 5 keeps the view of a cinematic
     * conversation as it is, and any other angle is a dialog camera shot.
     * After an animated shot the dialog camera takes the view first.
     */
    void takeCameraShot(const resource::Dialog::EntryReply &shot, int angle);
    /** The dialog camera shows the shot, as for a placed camera the area lacks. */
    void showShotOnDialogCamera() { _shotCamera = CameraType::Dialog; }
    /** The camera shot of \p shot, an entry or a reply, keeps the previous speaker pair. */
    static bool keepsPreviousSpeakerPair(const resource::Dialog::EntryReply &shot);

    /** The current entry's sole reply is taken when the entry ends, rather than its replies listed. */
    bool autoPicksFirstReply() const { return _autoPickFirstReply; }
    /** The first of the current entry's replies, if it has any. */
    std::optional<std::reference_wrapper<const resource::Dialog::EntryReply>> firstReply() const;

    void pickReply(int index);

    // Complete the active entry's presentation using the same path as expiry.
    void endCurrentEntry();

    /** One line per reply, in reply order; an empty line stands for a reply that is not listed. */
    virtual void setReplyLines(std::vector<std::string> lines) = 0;

    // How a one-liner presents its entry, alongside setMessage/setReplyLines.
    virtual void setBarkText(std::string text, float duration);

    virtual void onStart();
    virtual void onFinish();
    virtual void onLoadEntry();
    virtual void onEntryEnded();
    /** The player chose \p reply from the listed replies; called before the reply's scripts run. */
    virtual void onReplyPicked(const resource::Dialog::EntryReply &reply);

private:
    std::shared_ptr<audio::AudioSource> _currentVoice;
    std::shared_ptr<audio::AudioSource> _ambientTrack;
    Timer _endEntryTimer;
    // Simulation time the current voice-over has been playing. Compared with
    // the clip length instead of asking the mixer, which runs on wall time.
    float _voiceElapsed {0.0f};
    float _entryDuration {0.0f};
    // The entry started inside a tick before that tick's conversation step:
    // its first timer update and end check wait for the next tick, after its
    // script's queued actions (ActionPauseConversation) have run once.
    bool _entryEndDeferred {false};
    // The entry's end follows its camera animation, not its voice.
    bool _entryTimedByAnimation {false};
    // An empty node held by a pause its script queued: no time of its own.
    bool _heldEmptyEntry {false};
    // A click asked to skip this entry (it ends whatever its voice).
    bool _skipRequested {false};
    uint64_t _entryLoadTick {0};
    EntryFade _entryFade;
    std::vector<const resource::Dialog::EntryReply *> _replies;
    bool _autoPickFirstReply {false};
    /** Whether the conversation has shown the entry it ends on. */
    bool _endReached {false};
    AutoSkip *_autoSkip {nullptr};
    GlobalFade::DialogTicket _fadeDialog;
    uint64_t _generation {0};
    /** The objects this conversation has made its participants. */
    std::vector<RuntimeObjectRef<Object>> _dialogParticipants;

    // Camera shots

    /** The place in the cycle of camera angles, and the step and direction it moves by. */
    int _angleCyclePlace {0};
    int _angleCycleStep {1};
    bool _angleCycleForward {false};
    /** No entry, or no list of replies, has been given a camera angle yet. */
    bool _firstEntryShot {true};
    bool _firstReplyShot {true};
    /** The camera angles of the entries and replies by index, once shown, as given. */
    std::map<int, int> _entryCameraAngles;
    std::map<int, int> _replyCameraAngles;
    /** The resolved camera angle of the current entry. */
    int _entryCameraAngle {0};
    /** The resolved camera angle of the first listed reply. */
    int _firstReplyCameraAngle {0};
    /** The camera the last shot took, and the placed camera's id. */
    CameraType _shotCamera {CameraType::Dialog};
    int _shotCameraId {0};
    /** The view is an animated shot, until another shot is taken. */
    bool _animatedView {false};

    /** Starts the cycle of camera angles where the dialog's name puts it. */
    void seedCameraAngles();
    /** The next angle of the cycle, for an entry or reply without one. */
    int drawCameraAngle();

    // END Camera shots

    /** Make \p object a participant of this conversation, unless another conversation still holds it. */
    void attachDialogParticipant(const std::shared_ptr<Object> &object);
    /** Release the participants that \p owner's conversation still holds. */
    void releaseDialogParticipants(const std::shared_ptr<Object> &owner);
    /** Run the end-dialogue scripts of the creatures and placeables in \p owner's area. */
    void runAreaEndDialogScripts(const Object &owner);
    bool _ended {true};
    std::vector<EndRecord> _endHistory;
    /** Give the current entry, \p index, its camera angle: as authored, or drawn from the cycle. */
    void resolveEntryCameraAngle(int index);

    bool isCurrent(uint64_t generation) const;

    void loadCameraModel();
    void loadStartEntry();
    void loadVoiceOver();
    void scheduleEndOfEntry();
    void loadReplies();

    bool isSkippableEntry() const;
    bool isNonPresentationalEntry() const;
    /** Add the shown entry's \p text to the dialogue log under its speaker's name. */
    void logEntryLine(const std::string &text);

    void refreshReplies();

    /**
     * Ends the conversation.
     *
     * @param runsEndScript whether the conversation's end script runs now; a
     *        one-liner has already run it, or runs none
     * @param aborted whether the conversation was cut off before the entry it
     *        ends on: its abort script then runs in place of the end script
     *        and the end-dialogue scripts
     */
    void finish(bool runsEndScript = true, bool aborted = false);

    /**
     * Runs the conversation's end script, with the owner as the caller.
     */
    void runEndScript(const resource::Dialog &dialog, const Object &owner);

    int indexOfFirstActive(const std::vector<resource::Dialog::EntryReplyLink> &links);

    bool isLinkActive(const resource::Dialog::EntryReplyLink &link);
    bool evaluateCondition(const std::string &scriptResRef, const resource::Dialog::EntryReplyLink::ConditionParams &params);
    void runScript(const std::string &scriptResRef, const resource::Dialog::EntryReply::ActionParams &params);
    void runScripts(const resource::Dialog::EntryReply &node);
    void applyStatusSummaryEntries(const resource::Dialog::EntryReply &node);
    /** Set or clear the video effect for the current entry's camera shot. */
    void applyShotVideoEffect();
    void applyNodeFade(const resource::Dialog::EntryReply &node);

    virtual void setMessage(std::string message) = 0;

    // Event handlers

    bool handleMouseButtonDown(const input::MouseButtonEvent &event);
    bool handleKeyUp(const input::KeyEvent &event);

    // END Event handlers
};

} // namespace game

} // namespace reone
