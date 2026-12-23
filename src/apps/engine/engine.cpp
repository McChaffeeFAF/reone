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

#include "engine.h"

#include "SDL3/SDL.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl3.h"
#include "imgui.h"

#include "reone/game/coopsession.h"
#include "reone/game/dedicated.h"
#include "reone/graphics/format/tgawriter.h"
#include "reone/graphics/gamepadevents.h"
#include "reone/graphics/gputimer.h"
#include "reone/graphics/preset.h"
#include "reone/graphics/window.h"
#include "reone/resource/exception/notfound.h"
#include "reone/resource/gameprobe.h"
#include "reone/resource/presentationresources.h"
#include "reone/system/frameperf.h"
#include "reone/system/renderdiag.h"
#include "reone/system/framerate.h"
#include "reone/system/profilezone.h"
#include "reone/system/stream/fileoutput.h"
#include "reone/system/stringutil.h"
#include "reone/system/unicodeutil.h"

#include <chrono>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <thread>

using namespace reone::audio;
using namespace reone::game;
using namespace reone::graphics;
using namespace reone::gui;
using namespace reone::movie;
using namespace reone::resource;
using namespace reone::scene;
using namespace reone::script;

namespace reone {

static const std::string kMainThreadName {"main"};

/**
 * How far, in the window's units, the pointer may move between the clicks
 * of a double click: a few pixels, as on the desktop. SDL's own reach is
 * meant for touch screens and spans neighbouring rows and icons.
 */
static constexpr char kDoubleClickRadius[] = "2";

static constexpr int kProfilerInputTimeIndex = 0;
static constexpr int kProfilerUpdateTimeIndex = 1;
static constexpr int kProfilerRenderGraphicsTimeIndex = 2;
static constexpr int kProfilerRenderAudioTimeIndex = 3;

static void imguiInit(bool systemCursor) {
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    // With the game's cursor shown as the system's, the engine alone shows,
    // hides and picks the system cursor.
    if (systemCursor) {
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    }
    ImGui::GetStyle().FontScaleMain = 1.5f;
}

static void imguiInitWindow(Window &w) {
    ImGui_ImplSDL3_InitForOpenGL(w.sdlWindow(), w.sdlContext());
    ImGui_ImplOpenGL3_Init();
}

static bool imguiHandle(SDL_Event &ev) {
    ImGuiIO &io = ImGui::GetIO();
    ImGui_ImplSDL3_ProcessEvent(&ev);
    return io.WantCaptureMouse || io.WantCaptureKeyboard;
}

static void imguiNewFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    if (!ImGui::GetIO().WantCaptureMouse) {
        // Switch to software cursor when it leaves ImGui windows.
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    }
}

static void imguiRender() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

static void imguiShutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void Engine::init() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error("SDL_Init failed: " + std::string(SDL_GetError()));
    }
    // Closing the window asks the game before anything quits.
    SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
    SDL_SetHint(SDL_HINT_MOUSE_DOUBLE_CLICK_RADIUS, kDoubleClickRadius);

    // Gamepads are optional: a machine without them (or without the means to look) plays on.
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        warn("Gamepad support is unavailable: " + std::string(SDL_GetError()));
    }

    if (_options.graphics.headless) {
        _options.graphics.winScale = 100;
        _options.audio.muted = true;
    }
    _window = std::make_unique<Window>(_options.graphics);
    _window->init();

    imguiInit(_options.graphics.systemCursor);
    imguiInitWindow(*_window);

    _optionsView = _options.toView();
    GameProbe probe {_options.game.path};
    auto gameId = probe.probe();

    _clock = std::make_unique<Clock>();
    _clock->init();

    _systemModule = std::make_unique<SystemModule>(*_clock, _options.workers);
    _graphicsModule = std::make_unique<GraphicsModule>(_options.graphics);
    _audioModule = std::make_unique<AudioModule>(_options.audio);
    _movieModule = std::make_unique<MovieModule>();
    _scriptModule = std::make_unique<ScriptModule>();
    OdysseyResourceRoots roots;
    roots.k2OverrideRoots = _options.game.contentRoots;
    _resourceModule = std::make_unique<ResourceModule>(
        gameId,
        _options.game.path,
        _options.graphics,
        _options.audio,
        *_graphicsModule,
        *_audioModule,
        std::move(roots),
        _systemModule.get());
    configureHudPresentation(gameId);
    configureK2Merge(gameId);
    // The co-op install fingerprint reads the whole install the first time
    // (later only what changed), so it starts now, on a worker, wherever
    // co-op may be used: in a window (the Co-op screen), or headless with
    // --host, --join or --dedicated. A headless run without those starts it
    // on its first host or join, if any.
    bool coopJoining = !_options.coop.joinAddress.empty() || !_options.coop.joinCode.empty();
    if (!_options.graphics.headless || _options.coop.hostPort > 0 || coopJoining || _options.dedicated.enabled) {
        _installFingerprinter = std::make_shared<net::InstallFingerprinter>(game::coopFingerprintRequest(gameId, _options.game));
    }
    _sceneModule = std::make_unique<SceneModule>(
        _options.graphics,
        *_resourceModule,
        *_graphicsModule,
        *_audioModule);
    _guiModule = std::make_unique<GUIModule>(
        _options.graphics,
        *_sceneModule,
        *_graphicsModule,
        *_resourceModule);
    _gameModule = std::make_unique<GameModule>(
        gameId,
        *_optionsView,
        *_resourceModule,
        *_graphicsModule,
        *_audioModule,
        *_sceneModule,
        *_scriptModule);
    _systemModule->init();
    debug(LogChannel::Global, "Background workers: %d", _systemModule->services().jobs.stats().workers);
    _graphicsModule->init();
    _audioModule->init();
    _movieModule->init();
    _scriptModule->init();
    _resourceModule->init();
    _sceneModule->init();
    _guiModule->init();
    _gameModule->init();
    // The screen covers the window's pixels, which a high-density display
    // has more of than the window has units.
    _graphicsModule->context().setScreenPixelSize(_window->pixelSize());

    _services = std::make_unique<ServicesView>(
        _gameModule->services(),
        _movieModule->services(),
        _audioModule->services(),
        _graphicsModule->services(),
        _sceneModule->services(),
        _guiModule->services(),
        _scriptModule->services(),
        _resourceModule->services(),
        _systemModule->services());

    _profiler = std::make_unique<Profiler>(
        _options.graphics,
        _services->graphics,
        _services->resource,
        _services->system);
    _profiler->init();
    _profiler->reserveThread(
        kMainThreadName,
        {glm::vec3 {0.0f, 1.0f, 1.0f},
         glm::vec3 {0.0f, 1.0f, 0.0f},
         glm::vec3 {1.0f, 0.0f, 0.0f},
         glm::vec3 {1.0f, 1.0f, 0.0f}});

    _console = std::make_unique<Console>(
        _options.graphics,
        _services->graphics,
        _services->resource);
    _console->init();
    initAutomationCommands();

    _pointer = std::make_shared<PresentationPointer>(_services->resource.cursors);
    _game = std::make_unique<Game>(
        gameId,
        _options.game.path,
        *_optionsView,
        *_services,
        *_console,
        _pointer);
    _game->setLoadFramePump([this]() { return showLoadFrame(); });
    _game->init();
    if (_installFingerprinter) {
        _game->setInstallFingerprinter(_installFingerprinter);
    }

    if (_options.controlPort > 0) {
        _channel = std::make_unique<ControlChannel>();
        _channel->start(_options.controlPort);
    }

    // Co-op networking stays off unless asked for: --host / --join here, or
    // Host / Join on the Co-op screen. What sessions share is set up now.
    CoopLaunch defaults;
    defaults.port = static_cast<uint16_t>(_options.coop.hostPort);
    defaults.mode = _options.coop.mode;
    defaults.playerName = _options.coop.name;
    defaults.preferredTag = _options.coop.slot;
    defaults.hostOnlyTransitions = _options.coop.hostOnlyTransitions;
    defaults.hostOnlyTrading = _options.coop.hostOnlyTrading;
    defaults.hostOnlyScenes = _options.coop.hostOnlyScenes;
    defaults.noPause = _options.coop.noPause;
    defaults.pauseCooldown = _options.coop.pauseCooldown;
    defaults.enemyScaling = _options.coop.enemyScaling;
    defaults.gamePath = _options.game.path;
    defaults.k2Path = _options.game.k2Path;
    defaults.executablePath = _options.executablePath;
    defaults.service = _options.coop.server;
    defaults.relayOnly = _options.coop.relayOnly;
    defaults.askToJoin = _options.coop.askJoin;
    defaults.password = _options.coop.password;
    defaults.allowMismatch = _options.coop.allowMismatch;
    _game->setCoopDefaults(defaults);
    if (!_options.coop.recordPath.empty()) {
        _game->setCoopRecordPath(_options.coop.recordPath);
    }
    if (_options.coop.simLagMs || _options.coop.simLossPercent > 0.0f || _options.coop.simJitterMs) {
        net::NetworkSimulation simulation;
        simulation.lagMs = _options.coop.simLagMs;
        simulation.lossPercent = _options.coop.simLossPercent;
        simulation.jitterMs = _options.coop.simJitterMs;
        net::setNetworkSimulation(simulation);
    }
    bool joining = !_options.coop.joinAddress.empty() || !_options.coop.joinCode.empty();
    if (_options.dedicated.enabled) {
        initDedicated(); // it starts hosting itself, in Free Mode, on its first frame
    } else if (_options.coop.hostPort > 0 || joining) {
        CoopLaunch launch = defaults;
        launch.role = _options.coop.hostPort > 0 ? CoopRole::Host : CoopRole::Client;
        launch.address = _options.coop.joinAddress;
        launch.code = _options.coop.joinCode;
        if (launch.role == CoopRole::Client) {
            launch.port = 0;
        }
        std::string error;
        // From the command line, in a window too: the game must not start
        // before the session does, so a cold file check (seconds) is waited
        // for here, with progress in the log, as headless engines do.
        if (!_game->requestCoopSession(launch, error, true)) {
            throw std::runtime_error("co-op: " + error);
        }
    }
}

/**
 * A K2 HUD in a K1 session reads K2's GUI resources from a second install.
 * Asking for it without a usable install is an error at startup, not a HUD
 * that half-loads with missing art.
 */
void Engine::configureHudPresentation(resource::GameID gameId) {
    auto hud = _options.game.hud;
    if (hud == game::HudProfile::K1 && gameId == resource::GameID::TSL) {
        throw std::runtime_error("--hud k1 is not supported in a K2 session");
    }
    if (hud != game::HudProfile::K2 || gameId != resource::GameID::KotOR) {
        return;
    }
    const auto &k2Path = _options.game.k2Path;
    if (k2Path.empty()) {
        throw std::runtime_error("--hud k2 in a K1 session needs --k2game <K2 install directory>");
    }
    if (!resource::isK2Install(k2Path)) {
        throw std::runtime_error("--k2game is not a K2 install (chitin.key and swkotor2.exe expected): " + k2Path.string());
    }
    _resourceModule->setK2PresentationPath(k2Path);
}

/**
 * The K2 systems merge (eval/spec/k2_merge.md) needs a K2 install; it is on
 * whenever a K1 session names one, unless --k2merge 0. A named install that
 * is not a K2 install is an error at startup, not a half-merged game.
 */
void Engine::configureK2Merge(resource::GameID gameId) {
    const auto &k2Path = _options.game.k2Path;
    if (gameId != resource::GameID::KotOR || k2Path.empty() || !_options.game.k2Merge) {
        return;
    }
    if (!resource::isK2Install(k2Path)) {
        throw std::runtime_error("--k2game is not a K2 install (chitin.key and swkotor2.exe expected): " + k2Path.string());
    }
    _resourceModule->setK2DataPath(k2Path);
}

// A frame while the game is in the middle of a load. The game's world is not
// updated and nothing typed or clicked reaches it: what arrives waits in the
// queue for the frame after the load, as it always has.
bool Engine::showLoadFrame() {
    bool quit = false;
    _inLoadFrame = true;
    processEvents(quit);
    _inLoadFrame = false;
    if (quit) {
        _quitDuringLoad = true;
        return false;
    }
    _services->graphics.context.clearColorDepth();
    _game->renderLoadFrame();
    // The loading screen shows no pointer, as the system's cursor either. The
    // frame after the load shows it again.
    if (_options.graphics.systemCursor) {
        showCursor(false);
    }
    _window->swapNow();
    R_PROFILE_FRAME_MARK();
    _services->audio.mixer.render();
    return true;
}

void Engine::deinit() {
    // Before anything a background job may be using goes.
    if (_systemModule) {
        _systemModule->stopJobs();
    }
    _channel.reset();
    _console.reset();
    _profiler.reset();
    _game.reset();
    _installFingerprinter.reset(); // stops a scan still running
    _pointer.reset();
    for (auto &cursor : _overlayCursors) {
        SDL_DestroyCursor(cursor.second);
    }
    _overlayCursors.clear();
    _services.reset();

    _gameModule.reset();
    _guiModule.reset();
    _sceneModule.reset();
    _resourceModule.reset();
    _scriptModule.reset();
    _movieModule.reset();
    _audioModule.reset();
    _graphicsModule.reset();
    _systemModule.reset();
    _clock.reset();

    _optionsView.reset();
    _window.reset();

    SDL_Quit();
}

int Engine::run() {
    auto &clock = _services->system.clock;
    // Sampled in microseconds every frame below, so the baseline has to be
    // microseconds too. Seeding it from millis() made the first frame time
    // come out as very nearly the whole clock epoch - the counter runs from
    // system boot, so it was routinely days.
    _ticks = clock.micros();

    // Wall pacing for free-running headless engines (see the end of the loop).
    using PaceClock = std::chrono::steady_clock;
    auto paceDeadline = PaceClock::now();

    // Startup is a frame of its own.
    R_PROFILE_FRAME_MARK();
    bool quit = false;
    while (!quit) {
        frameperf::beginFrame(_frame + 1);
        // Debug and trace lines wait in the log's buffer; flushing each frame
        // means a crash loses at most the ones from the frame it happens in.
        Logger::instance.flush();
        {
            frameperf::Scope inputScope(frameperf::Phase::Input);
            processEvents(quit);
        }
        if (quit || _quitDuringLoad) {
            break;
        }
        if (_exitQueryAfterLoad && !_game->isTransitionPending()) {
            _exitQueryAfterLoad = false;
            _game->queryExit();
        }
        bool focused = _window->isInFocus();
        bool serving = _options.dedicated.enabled || (_game->coop() && _game->coop()->runsUnfocused());
        const bool sleeps = input::FocusTracker::sleepsUnfocused(focused, _options.graphics.headless, _harnessFocusLost, _options.runUnfocused, serving);
        // Sounds wait while the world waits for focus (upstream: while the
        // window has lost focus; a co-op host keeps running, and sounding).
        if (!_options.graphics.headless) {
            _services->audio.mixer.setFocusLost(sleeps);
        }
        // A transition under way goes on to its end, as a load asked for at
        // once does, and holds the world meanwhile (upstream).
        if (sleeps && !_game->isTransitionPending()) {
            std::this_thread::sleep_for(std::chrono::milliseconds {100});
            if (_channel && !_pendingReply && !_captureRequest && _scriptPauseFrames <= 0 && !_game->hasCommandBlocker()) {
                // The harness can still ask and give focus back ("focus
                // gained"). A command that needs frames waits, as the world does.
                while (auto request = _channel->poll()) {
                    executeChannelCommand(*request);
                    if (_pendingReply || _captureRequest || _scriptPauseFrames > 0 || _game->hasCommandBlocker()) {
                        break;
                    }
                }
            }
            // Time spent without focus is not charged to the next frame.
            _ticks = clock.micros();
            continue;
        }
        if (input::FocusTracker::throttlesUnfocused(focused, serving) && !_options.graphics.headless) {
            // A co-op host in the background keeps the world going for its
            // guests; it only draws less (about 30 frames a second).
            std::this_thread::sleep_for(std::chrono::milliseconds {25});
        }
        // Ours measures the frame before the command file, the harness and the
        // dedicated host run (they take its time); a load one of them or this
        // frame's input starts is rebased on the next frame.
        uint64_t ticks = clock.micros();
        const bool discontinuity = _game->consumeTimingDiscontinuity();
        if (discontinuity) {
            // A synchronous load or save blocked somewhere in the last frame.
            // Rebase onto now so that interval is not charged to the world as
            // elapsed gameplay time: this frame opens a new epoch and starts
            // at zero.
            _ticks = ticks;
            frameperf::markLastFrameLoad();
        }
        auto frameTime = (ticks - _ticks) / 10e5f;
        _ticks = ticks;
        if (_options.dedicated.enabled) {
            // A server runs on the wall clock (paced below), not on fixed headless frames.
            // A stall is not charged to the world as more than a quarter second.
            frameTime = std::min(frameTime, 0.25f);
        } else if (_options.graphics.headless) {
            // A headless frame lasts a fixed tick, except the one that opens a
            // new epoch, which starts at zero there too (upstream).
            frameTime = discontinuity ? 0.0f : _options.headlessFrameTime;
        }
        ++_frame;
        _engineTime += frameTime;
        processScriptedCommands(quit);
        if (quit) {
            break;
        }
        if (_dedicated) {
            processDedicated(frameTime, quit);
            if (quit) {
                break;
            }
        }
        _profiler->measure(kMainThreadName, kProfilerInputTimeIndex, [this, &quit]() {
            frameperf::Scope inputScope(frameperf::Phase::Input);
            R_PROFILE_ZONE("input");
            // A handler can start a load. Once the application has quit
            // during one, what is left in the queue reaches nothing: the game
            // it was meant for has been given up.
            // What is typed or clicked while a transition waits for its
            // destination waits too, as it does through a load's frames.
            while (!_events.empty() && !_quitDuringLoad && !_game->isTransitionPending()) {
                auto event = _events.front();
                _events.pop();
                if (_profiler->handle(event)) {
                    continue;
                }
                if (_console->handle(event)) {
                    continue;
                }
                if (_game->handle(event)) {
                    if (_game->isQuitRequested()) {
                        quit = true;
                        break;
                    }
                    continue;
                }
            }
        });
        if (quit || _quitDuringLoad) {
            break;
        }
        _profiler->measure(kMainThreadName, kProfilerUpdateTimeIndex, [this, &frameTime]() {
            R_PROFILE_ZONE("update");
            if (!_options.dedicated.enabled) {
                imguiNewFrame();
            }
            _game->update(frameTime);
            // The system translates keys into text only while the console, a
            // text box or the developer overlay takes typing.
            _window->setTextInputActive(_console->isOpen() || _game->wantsTextInput() ||
                                        ImGui::GetIO().WantTextInput);
            if (auto capture = _game->takeAuditCapture()) {
                if (!_captureRequest) {
                    _captureRequest = CaptureRequest {std::filesystem::path(*capture), 1, 0};
                }
            }
            // The pointer shown as the system's cursor is made for the
            // window's units per screen unit and its pixel density, and
            // leaves the system cursor to the developer overlay while the
            // overlay holds the mouse. The system cursor is shown once the
            // frame has decided what it shows (upstream; updateSystemCursor).
            const glm::ivec2 windowSize = _window->size();
            const glm::ivec2 pixelSize = _window->pixelSize();
            _pointer->setWindowScale(
                windowUnitsPerScreenUnit(screenAreaInWindow()),
                windowSize.x > 0 && pixelSize.x > 0 ? pixelSize.x / static_cast<float>(windowSize.x) : 1.0f);
            _overlayHoldsMouse = _options.graphics.systemCursor && ImGui::GetIO().WantCaptureMouse;
            _pointer->setOverlayHoldsMouse(_overlayHoldsMouse);
            syncPointer(false);
            // The cursor is moved once the mouse is free to go there (upstream).
            // Only while the window has focus: a background engine never moves
            // the desktop's pointer, nor does a headless one (Window::warpMouse).
            if (auto warp = _game->consumePointerWarp()) {
                if (_focus.focused()) {
                    const glm::vec2 position = windowFromScreen(warp->x, warp->y);
                    _window->warpMouse(position.x, position.y);
                }
            }
            _profiler->update(frameTime);
        });
        if (_options.dedicated.enabled) {
            // No rendering and no audio: a dedicated host only simulates. Sleep off the rest of the frame.
            frameperf::endFrame();
            auto spent = std::chrono::microseconds(static_cast<int64_t>(clock.micros() - ticks));
            constexpr auto kFrame = std::chrono::microseconds(1000000 / 60);
            if (spent < kFrame) {
                std::this_thread::sleep_for(kFrame - spent);
            }
            continue;
        }
        _profiler->measure(kMainThreadName, kProfilerRenderGraphicsTimeIndex, [this, &quit]() {
            frameperf::Scope renderScope(frameperf::Phase::Render);
            R_PROFILE_ZONE("graphics");
            _services->graphics.statistic.reset();
            if (_options.graphics.pbr) {
                _services->graphics.pbrTextures.refresh();
            }
            _services->graphics.context.clearColorDepth();
            graphics::gputimer::begin("frame");
            // Asked before the frame is drawn: a picture that cannot be drawn
            // ends the transition.
            const bool transitionFrame = _game->isTransitionPending();
            _game->render();
            _profiler->render();
            _console->render();
            imguiRender();
            R_PROFILE_PLOT("draw calls", _services->graphics.statistic.numDrawCalls());
            R_PROFILE_PLOT("particles", _services->graphics.statistic.numParticles());
            if (_options.graphics.systemCursor && _focus.focused()) {
                // A frame that waits for a load shows no pointer, as the
                // load's own frames show none.
                if (_game->isTransitionPending()) {
                    showCursor(false);
                } else {
                    updateSystemCursor();
                }
            }
            // A capture waits for the first frame after the transition.
            if (!transitionFrame) {
                captureIfRequested(quit);
            }
            graphics::gputimer::end("frame");
            graphics::gputimer::endFrame();
            frameperf::Scope swapScope(frameperf::Phase::Swap);
            _window->swap();
            _game->framePresented();
        });
        R_PROFILE_FRAME_MARK();
        _profiler->measure(kMainThreadName, kProfilerRenderAudioTimeIndex, [this]() {
            frameperf::Scope audioScope(frameperf::Phase::Audio);
            R_PROFILE_ZONE("audio");
            _services->audio.mixer.render();
        });
        frameperf::endFrame();
        // Headless swaps never wait for the display (window.cpp). Pacing instead:
        // - a free-running engine (a co-op guest, an ungated host) has no gate to
        //   hold it, so it keeps the pace vsync gave it: one frame of
        //   headlessFrameTime per frame of wall time; its game time stays wall time.
        // - a tick-gated engine runs granted ticks (a step) and a reply it owes
        //   unpaced. Otherwise it is waiting for the harness (or in a `pause`): it
        //   also takes the vsync pace, so idle engines do not spin the GPU against
        //   the busy ones, but a newly queued command ends the wait at once.
        // --vsync 0 runs every headless engine unpaced.
        bool gated = _game->isTickGateClosed();
        bool busy = gated && (_game->hasCommandBlocker() || _pendingReply || _captureRequest ||
                              !_scriptedCommands.empty() || (_channel && _channel->hasPending()));
        if (_options.graphics.headless && _options.graphics.vsync && !busy) {
            auto frame = std::chrono::duration_cast<PaceClock::duration>(
                std::chrono::duration<double>(_options.headlessFrameTime));
            paceDeadline += frame;
            auto now = PaceClock::now();
            if (paceDeadline < now - frame) {
                paceDeadline = now; // a long frame (a load): do not race to catch up
            } else if (gated) {
                // Nothing advances while it waits: poll for the next command. SDL's
                // delays use a high-resolution timer; std::this_thread::sleep_for
                // rounds up to the 15.6 ms system tick on Windows.
                while (PaceClock::now() < paceDeadline && !(_channel && _channel->hasPending())) {
                    SDL_DelayNS(250000);
                }
                paceDeadline = std::min(paceDeadline, PaceClock::now());
            } else if (paceDeadline > now) {
                SDL_DelayPrecise(static_cast<Uint64>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(paceDeadline - now).count()));
            }
        } else {
            paceDeadline = PaceClock::now();
        }
    }

    imguiShutdown();
    return _exitCode;
}

void Engine::initDedicated() {
    auto &settings = _options.dedicated;
    // The backend runs console commands (newgame, warp) the way a command file does.
    _dedicatedBackend = std::make_unique<DedicatedGameBackend>(*_game, [this](const std::string &command) {
        return _console->execute(command);
    });
    _dedicated = std::make_unique<DedicatedHost>(settings, *_dedicatedBackend);
    // On the control port: `dedicated players`, `dedicated kick 3`, `dedicated save`, `dedicated shutdown`.
    _console->registerCommand("dedicated", "dedicated host admin: dedicated [help|status|players|kick <id|name>|save|shutdown]", [this](const auto &args) {
        std::string line;
        for (size_t i = 1; i < args.size(); ++i) {
            line += (i > 1 ? " " : "") + std::string(*args[i]);
        }
        auto reply = executeDedicatedAdmin(*_dedicated, line.empty() ? "help" : line);
        for (const auto &text : reply.lines) {
            _console->printLine(text);
        }
        if (!reply.ok) {
            throw std::runtime_error("dedicated: command failed");
        }
    });
    if (settings.adminStdin) {
        // std::getline blocks, so the reader is a thread that hands lines over. It
        // is detached: at exit it may still be waiting on a terminal nobody types in.
        _adminQueue = std::make_shared<ControlQueue>();
        std::thread([queue = _adminQueue]() {
            std::string line;
            while (std::getline(std::cin, line)) {
                if (!line.empty()) {
                    queue->push(line);
                }
            }
        }).detach();
    }
    installDedicatedSignalHandlers();
    info("Dedicated host: Free Mode on UDP port " + std::to_string(settings.port) + ", up to " + std::to_string(settings.maxPlayers) +
         " players, save slot " + std::to_string(settings.saveSlot) + ", autosave " +
         (settings.autosaveSeconds > 0.0 ? std::to_string(static_cast<int>(settings.autosaveSeconds)) + " s" : std::string("off")));
}

void Engine::runAdminLine(const std::string &line, bool toStdout) {
    auto reply = executeDedicatedAdmin(*_dedicated, line);
    if (toStdout) {
        for (const auto &text : reply.lines) {
            std::cout << text << std::endl;
        }
    }
}

void Engine::processDedicated(double dt, bool &quit) {
    if (_adminQueue) {
        while (auto request = _adminQueue->pop()) {
            runAdminLine(request->command, true);
        }
    }
    _dedicated->update(dt);
    if (_dedicated->finished()) {
        if (_dedicated->failed()) {
            _exitCode = 4;
        }
        quit = true;
    }
}

void Engine::initAutomationCommands() {
    auto pause = [this](const game::ConsoleArgs &args) {
        auto frames = args.get<int>(1);
        if (!frames || *frames < 1) {
            throw std::invalid_argument("usage: pause <frames>, where frames is positive");
        }
        _scriptPauseFrames = *frames;
    };
    _console->registerCommand("pause", "pause command-file execution for a number of rendered frames", pause);
    _console->registerCommand("frames", "alias of pause", pause);
    _console->registerCommand("focus", "window focus harness: focus lost|gained|hold|release|state, one line of JSON", [this](const auto &args) {
        auto mode = args[1];
        std::string m = mode ? std::string(*mode) : "state";
        if (m == "lost" || m == "gained") {
            _harnessFocusLost = m == "lost";
            SDL_Event e {};
            e.type = m == "lost" ? SDL_EVENT_WINDOW_FOCUS_LOST : SDL_EVENT_WINDOW_FOCUS_GAINED;
            e.window.windowID = SDL_GetWindowID(_window->sdlWindow());
            SDL_PushEvent(&e);
        } else if (m == "hold") {
            { auto injected = input::Event::newMouseButtonDown(input::MouseButtonEvent(input::MouseButton::Right, true, 1, 640, 360)); _focus.observe(injected); _events.push(injected); }
        } else if (m == "release") {
            { auto injected = input::Event::newMouseButtonUp(input::MouseButtonEvent(input::MouseButton::Right, false, 1, 640, 360)); _focus.observe(injected); _events.push(injected); }
        } else if (m != "state") {
            throw std::invalid_argument("usage: focus [lost|gained|hold|release|state]");
        }
        _console->printLine(focusReport());
    });
    _console->registerCommand("ping", "reply pong", [this](const auto &) {
        _console->printLine("pong");
    });
    _console->registerCommand("perf", "frame-time statistics and hitches as one line of JSON: perf [window|reset]", [this](const auto &args) {
        auto mode = args[1];
        if (mode && *mode == "reset") {
            frameperf::resetWindow();
            _console->printLine("{}");
            return;
        }
        // "perf window" reports and starts a new window, and hands over the
        // hitches since the last such call: the playtest recorder's poll.
        bool window = mode && *mode == "window";
        _console->printLine(frameperf::json(window));
        if (window) {
            frameperf::resetWindow();
        }
    });
    // Rendering only: none of this reaches the simulation.
    _console->registerCommand("gfx", "graphics options: gfx [preset retail|enhanced | <option> <value>], as one line of JSON", [this](const auto &args) {
        auto name = args[1];
        if (name) {
            auto value = args[2];
            if (!value) {
                throw std::invalid_argument("usage: gfx <option> <value>");
            }
            int anisotropy = _options.graphics.anisotropicFiltering;
            graphics::setGraphicsOption(_options.graphics, std::string(*name), std::string(*value));
            if (_options.graphics.anisotropicFiltering != anisotropy) {
                _services->resource.textures.applyAnisotropy();
            }
        }
        _console->printLine(graphics::graphicsOptionsJson(_options.graphics));
    });
    _console->registerCommand("surfacedetail", "surface detail (gfx normalmaps): folder, maps found and missed, tangent cost, as one line of JSON", [this](const auto &) {
        _console->printLine(_services->resource.textures.surfaceDetailJson());
    });
    _console->registerCommand("gfxperf", "GPU milliseconds per render pass as one line of JSON: gfxperf [on|off|reset]", [this](const auto &args) {
        auto mode = args[1];
        if (mode && *mode == "on") {
            graphics::gputimer::setEnabled(true);
            graphics::gputimer::reset();
        } else if (mode && *mode == "off") {
            graphics::gputimer::setEnabled(false);
        } else if (mode && *mode == "reset") {
            graphics::gputimer::setEnabled(true);
            graphics::gputimer::reset();
        }
        _console->printLine(graphics::gputimer::json());
    });
    _console->registerCommand("rdiag", "print the render diagnostics summary as one line of JSON", [this](const auto &) {
        _console->printLine(renderdiag::summaryJson());
    });
    _console->registerCommand("capture", "capture one or more rendered frames", [this](const auto &args) {
        auto path = args[1];
        auto count = args.template get<int>(2).value_or(1);
        if (!path || count < 1) {
            throw std::invalid_argument("usage: capture <path> [frames], where frames is positive");
        }
        _captureRequest = CaptureRequest {std::filesystem::path(std::string(*path)), count, 0};
    });
    _console->registerCommand("capturedepth", "capture the window's depth buffer as a grey image, with its range as JSON: capturedepth <path>", [this](const auto &args) {
        auto path = args[1];
        if (!path) {
            throw std::invalid_argument("usage: capturedepth <path>");
        }
        _captureRequest = CaptureRequest {std::filesystem::path(std::string(*path)), 1, 0, true};
    });
    _console->registerCommand("quit", "end the engine run", [this](const auto &) {
        _scriptQuitRequested = true;
    });

    if (_options.commandsFile.empty()) {
        return;
    }
    std::ifstream file(_options.commandsFile);
    if (!file.good()) {
        throw std::runtime_error("Failed to open commands file: " + _options.commandsFile);
    }
    for (std::string line; std::getline(file, line);) {
        std::string_view command = string_strip(line);
        if (!command.empty()) {
            _scriptedCommands.emplace_back(command);
        }
    }
}

void Engine::processScriptedCommands(bool &quit) {
    if (_scriptQuitRequested) {
        quit = true;
        return;
    }
    // A command file waits for a transition as what is typed does, and a
    // pause does not count the frames it holds: how many there are depends on
    // how long the destination takes.
    if (_game->isTransitionPending()) {
        return;
    }
    if (_captureRequest) {
        return;
    }
    if (_scriptPauseFrames > 0) {
        --_scriptPauseFrames;
        if (_scriptPauseFrames > 0) {
            return;
        }
    }
    // Multi-frame game commands (waitidle) hold the queue until satisfied.
    if (_game->pollCommandBlocker()) {
        return;
    }
    if (_pendingReply) {
        sendReply(*_pendingReply);
        _pendingReply.reset();
    }

    while (!_scriptedCommands.empty()) {
        std::string command(std::move(_scriptedCommands.front()));
        _scriptedCommands.pop_front();
        _console->execute(command);

        if (_scriptQuitRequested) {
            quit = true;
            return;
        }
        if (_captureRequest) {
            return;
        }
        if (_scriptPauseFrames > 0) {
            return;
        }
        if (_game->hasCommandBlocker()) {
            return;
        }
    }

    // Channel commands run only once the commands file is exhausted, and one
    // at a time behind any pause or capture that is still in progress.
    if (!_channel) {
        return;
    }
    while (auto request = _channel->poll()) {
        executeChannelCommand(*request);
        if (_scriptQuitRequested) {
            quit = true;
            return;
        }
        if (_captureRequest || _scriptPauseFrames > 0 || _game->hasCommandBlocker()) {
            return;
        }
    }
}

void Engine::executeChannelCommand(const ControlRequest &request) {
    _console->beginCapture();
    bool ok = _console->execute(request.command);
    ControlReply reply {request.id, request.command, ok, _console->endCapture()};
    if (_captureRequest || _scriptPauseFrames > 0 || _game->hasCommandBlocker()) {
        // Multi-frame command: reply when it has finished.
        _pendingReply = std::move(reply);
        return;
    }
    sendReply(reply);
    if (_scriptQuitRequested) {
        _channel->stop();
    }
}

void Engine::sendReply(const ControlReply &reply) {
    if (_channel) {
        _channel->send(formatControlReply(reply, _frame, _engineTime, _game->tickCount()));
    }
}

void Engine::captureIfRequested(bool &quit) {
    if (_captureRequest) {
        if (_captureRequest->depth) {
            captureDepth(_captureRequest->path);
        } else {
            captureFrame(numberedCapturePath(*_captureRequest));
        }
        ++_captureRequest->index;
        if (_captureRequest->index >= _captureRequest->count) {
            _captureRequest.reset();
        }
    }
}

void Engine::captureDepth(const std::filesystem::path &path) {
    int w = _options.graphics.width;
    int h = _options.graphics.height;
    auto depth = _services->graphics.context.captureScreenDepth(w, h);
    if (depth.empty()) {
        warn("capturedepth: the window's depth buffer cannot be read");
        if (_pendingReply) {
            _pendingReply->output.push_back("{\"error\":\"depth unreadable\"}");
        }
        return;
    }
    // Stretch the range below the clear value (1.0) to grey, near is white.
    float lo = 1.0f;
    float hi = 0.0f;
    size_t cleared = 0;
    std::set<int> levels;
    for (float d : depth) {
        if (d >= 1.0f) {
            ++cleared;
            continue;
        }
        lo = std::min(lo, d);
        hi = std::max(hi, d);
        levels.insert(static_cast<int>(d * 65536.0f));
    }
    auto pixels = std::make_shared<ByteBuffer>(static_cast<size_t>(3) * w * h);
    float range = std::max(hi - lo, 1e-6f);
    for (size_t i = 0; i < depth.size(); ++i) {
        float t = depth[i] >= 1.0f ? 0.0f : 1.0f - (depth[i] - lo) / range;
        auto v = static_cast<uint8_t>(std::clamp(t, 0.0f, 1.0f) * 235.0f + (depth[i] >= 1.0f ? 0.0f : 20.0f));
        (*pixels)[3 * i] = (*pixels)[3 * i + 1] = (*pixels)[3 * i + 2] = v;
    }
    auto texture = std::make_shared<graphics::Texture>("depthshot", graphics::TextureType::TwoDim, graphics::Texture::Properties {});
    texture->setPixels(w, h, graphics::PixelFormat::RGB8, graphics::Texture::Layer {pixels});
    auto stream = FileOutputStream(path);
    TgaWriter(texture).save(stream);
    std::ostringstream json;
    json << "{\"path\":\"" << path.generic_string() << "\",\"min\":" << (levels.empty() ? 1.0f : lo)
         << ",\"max\":" << (levels.empty() ? 1.0f : hi)
         << ",\"cleared\":" << static_cast<double>(cleared) / depth.size()
         << ",\"levels\":" << levels.size() << "}";
    info("Wrote depth: " + json.str());
    if (_pendingReply) {
        _pendingReply->output.push_back(json.str());
    }
}

void Engine::captureFrame(const std::filesystem::path &path) {
    // The window's pixels, more than its size on a high-density display.
    const glm::ivec4 &viewport = _services->graphics.context.viewport();
    auto screenshot = _services->graphics.context.captureScreen(viewport[2], viewport[3]);
    auto stream = FileOutputStream(path);
    TgaWriter(screenshot).save(stream);
    info("Wrote screenshot: " + path.string());
    if (_pendingReply) {
        _pendingReply->output.push_back("Wrote screenshot: " + path.string());
    }
}

std::filesystem::path Engine::numberedCapturePath(const CaptureRequest &request) const {
    if (request.count == 1) {
        return request.path;
    }
    std::ostringstream suffix;
    suffix << '-' << std::setfill('0') << std::setw(4) << (request.index + 1);
    return request.path.parent_path() /
           (request.path.stem().string() + suffix.str() + request.path.extension().string());
}

void Engine::processEvents(bool &quit) {
    std::queue<input::Event> unhandled;
    SDL_Event sdlEvent;
    while (SDL_PollEvent(&sdlEvent)) {
        // Quitting the application, as a signal or the system asks, quits at
        // once; closing the window asks the game first.
        if (sdlEvent.type == SDL_EVENT_QUIT) {
            quit = true;
            break;
        }
        if (auto pad = graphics::gamepadEventFromSDL(sdlEvent)) {
            // Hot-plug: open a pad that arrives, let go of one that leaves.
            if (sdlEvent.type == SDL_EVENT_GAMEPAD_ADDED) {
                SDL_OpenGamepad(sdlEvent.gdevice.which);
            } else if (sdlEvent.type == SDL_EVENT_GAMEPAD_REMOVED) {
                if (auto *gamepad = SDL_GetGamepadFromID(sdlEvent.gdevice.which)) {
                    SDL_CloseGamepad(gamepad);
                }
            }
            if (!_options.graphics.headless) {
                unhandled.push(*pad);
            }
            continue;
        }
        if ((sdlEvent.type == SDL_EVENT_WINDOW_FOCUS_LOST || sdlEvent.type == SDL_EVENT_WINDOW_FOCUS_GAINED) && _window->isAssociatedWith(sdlEvent)) {
            onFocusChanged(sdlEvent.type == SDL_EVENT_WINDOW_FOCUS_GAINED);
        }
        if (_options.graphics.headless) {
            if (_window->isAssociatedWith(sdlEvent) && _window->handle(sdlEvent) && _window->isCloseRequested()) {
                quit = true;
                break;
            }
            continue;
        }
        if (sdlEvent.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && _window->isAssociatedWith(sdlEvent)) {
            // Asked once the load is done: the question needs a game to pause.
            if (_inLoadFrame || _game->isTransitionPending()) {
                _exitQueryAfterLoad = true;
            } else {
                _game->queryExit();
            }
            continue;
        }
        // The window's own events reach it whatever the developer overlay
        // holds; any other event the overlay takes goes no further.
        const bool windowEvent = sdlEvent.type >= SDL_EVENT_WINDOW_FIRST && sdlEvent.type <= SDL_EVENT_WINDOW_LAST;
        if (imguiHandle(sdlEvent) && !windowEvent) {
            continue;
        }
        if (!_window->isAssociatedWith(sdlEvent)) {
            continue;
        }
        // While the window is out of focus the world waits, as it does while
        // the window is dragged or resized on a system that holds the event
        // loop until it is let go; such a drag leaves the window moved or
        // resized. None of that time is charged to the world: the frame clock
        // starts again from the moment the window is back.
        if (sdlEvent.type == SDL_EVENT_WINDOW_FOCUS_GAINED || sdlEvent.type == SDL_EVENT_WINDOW_MOVED ||
            sdlEvent.type == SDL_EVENT_WINDOW_RESIZED) {
            _ticks = _services->system.clock.micros();
        }
        // Moving to a display of another density, or in or out of
        // fullscreen, changes the window's pixels.
        if (sdlEvent.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
            _services->graphics.context.setScreenPixelSize({sdlEvent.window.data1, sdlEvent.window.data2});
        }
        if (_window->handle(sdlEvent)) {
            if (_window->isCloseRequested()) {
                quit = true;
                break;
            }
            continue;
        }
        // Text arrives one character at a time.
        if (sdlEvent.type == SDL_EVENT_TEXT_INPUT) {
            for (uint32_t codePoint : codePointsFromUTF8(sdlEvent.text.text)) {
                unhandled.push(input::Event::newTextInput(input::TextInputEvent {codePoint}));
            }
            continue;
        }
        // A press over a black bar presses nothing, and its release releases
        // nothing. A relative mouse's position is not the pointer shown, so
        // then every press counts.
        if (sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN || sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            const uint32_t bit = sdlEvent.button.button < 32 ? 1u << sdlEvent.button.button : 0u;
            if (sdlEvent.button.down && !_relativeMouseMode && !isOverScreen(sdlEvent.button.x, sdlEvent.button.y)) {
                _barPresses |= bit;
                continue;
            }
            if (!sdlEvent.button.down && (_barPresses & bit) != 0) {
                _barPresses &= ~bit;
                continue;
            }
        }
        auto event = eventFromSDLEvent(sdlEvent);
        if (!event) {
            continue;
        }
        if (_profiler->handle(*event)) {
            continue;
        }
        _focus.observe(*event);
        unhandled.push(*event);
        // While nothing takes typing the system translates no text, but a key
        // pressed still gives the character it types, so that the console
        // character opens the console.
        if (event->type == input::EventType::KeyDown && !event->key.repeat && event->key.character != 0 &&
            !_window->isTextInputActive()) {
            unhandled.push(input::Event::newTextInput(input::TextInputEvent {event->key.character}));
        }
    }
    while (!unhandled.empty()) {
        _events.push(std::move(unhandled.front()));
        unhandled.pop();
    }
}

/**
 * Focus left or came back (alt-tab, a minimise, a pop-up window over us).
 * Losing it lets go of everything held - the release happens in another
 * window and never arrives - and of the mouse capture; gaining it applies
 * the pointer state the current screen wants from scratch, because the OS
 * may have changed the real state behind our cached copy.
 */
void Engine::onFocusChanged(bool gained) {
    if (gained) {
        _focus.gainFocus();
        syncPointer(true);
        return;
    }
    // Off-screen position: a release must not click whatever lies under the last position.
    auto releases = _focus.loseFocus(-1, -1);
    _game->releaseHeldInput(releases);
    setRelativeMouseMode(false);
    showCursor(true);
}

void Engine::syncPointer(bool force) {
    if (force) {
        _showCursor = !_showCursor;
        _relativeMouseMode = !_relativeMouseMode;
    }
    bool allowed = input::FocusTracker::allowRelativeMouse(_game->relativeMouseMode(), _game->isPopupVisible(), _focus.focused());
    showCursor(_game->cursorType() == CursorType::None || !_focus.focused());
    setRelativeMouseMode(allowed);
}

std::string Engine::focusReport() const {
    std::ostringstream json;
    json << "{\"focused\":" << _focus.focused()
         << ",\"osCursorShown\":" << SDL_CursorVisible()
         << ",\"osRelative\":" << SDL_GetWindowRelativeMouseMode(_window->sdlWindow())
         << ",\"cachedCursor\":" << _showCursor
         << ",\"cachedRelative\":" << _relativeMouseMode
         << ",\"gameRelative\":" << _game->relativeMouseMode()
         << ",\"popup\":" << _game->isPopupVisible()
         << ",\"heldKeys\":" << _focus.heldKeys()
         << ",\"heldButtons\":" << _focus.heldButtons()
         << ",\"cursorType\":" << static_cast<int>(_game->cursorType())
         << ",\"pointer\":[" << _game->cursorPosition().x << "," << _game->cursorPosition().y << "]"
         << ",\"harnessLost\":" << _harnessFocusLost << "}";
    return json.str();
}

// The system cursor that stands for the developer overlay's cursor.
static SDL_SystemCursor overlaySystemCursor(ImGuiMouseCursor cursor) {
    switch (cursor) {
    case ImGuiMouseCursor_TextInput:
        return SDL_SYSTEM_CURSOR_TEXT;
    case ImGuiMouseCursor_ResizeAll:
        return SDL_SYSTEM_CURSOR_MOVE;
    case ImGuiMouseCursor_ResizeNS:
        return SDL_SYSTEM_CURSOR_NS_RESIZE;
    case ImGuiMouseCursor_ResizeEW:
        return SDL_SYSTEM_CURSOR_EW_RESIZE;
    case ImGuiMouseCursor_ResizeNESW:
        return SDL_SYSTEM_CURSOR_NESW_RESIZE;
    case ImGuiMouseCursor_ResizeNWSE:
        return SDL_SYSTEM_CURSOR_NWSE_RESIZE;
    case ImGuiMouseCursor_Hand:
        return SDL_SYSTEM_CURSOR_POINTER;
    case ImGuiMouseCursor_Wait:
        return SDL_SYSTEM_CURSOR_WAIT;
    case ImGuiMouseCursor_Progress:
        return SDL_SYSTEM_CURSOR_PROGRESS;
    case ImGuiMouseCursor_NotAllowed:
        return SDL_SYSTEM_CURSOR_NOT_ALLOWED;
    default:
        return SDL_SYSTEM_CURSOR_DEFAULT;
    }
}

// With the game's cursor shown as the system's, the system cursor shows the
// pointer, the system's default image for a pointer of no type, or, while
// the developer overlay holds the mouse, the overlay's cursor; else it is
// hidden.
void Engine::updateSystemCursor() {
    if (!_overlayHoldsMouse) {
        showCursor(_game->cursorType() == CursorType::None || _pointer->showsSystemCursor());
        return;
    }
    const ImGuiMouseCursor wanted = ImGui::GetMouseCursor();
    if (wanted == ImGuiMouseCursor_None) {
        showCursor(false);
        return;
    }
    auto &cursor = _overlayCursors[wanted];
    if (!cursor) {
        cursor = SDL_CreateSystemCursor(overlaySystemCursor(wanted));
    }
    if (cursor && SDL_GetCursor() != cursor) {
        SDL_SetCursor(cursor);
    }
    showCursor(true);
}

void Engine::showCursor(bool show) {
    if (_showCursor == show) {
        return;
    }
    if (show) {
        SDL_ShowCursor();
    } else {
        SDL_HideCursor();
    }
    _showCursor = show;
}

void Engine::setRelativeMouseMode(bool relative) {
    if (_relativeMouseMode == relative) {
        return;
    }
    _window->setRelativeMouseMode(relative);
    _relativeMouseMode = relative;
}

// The character a key types with the modifiers \p mod, or 0 for none.
// Command and Control make shortcuts, and so does Alt, unless it changes the
// key's character, as Option does. AltGr arrives as Mode, as Control and Alt
// together, or as right Alt alone where the system drops the Control it
// sends; the keymap holds its characters for Mode.
static uint32_t typedCharacter(SDL_Scancode scancode, SDL_Keymod mod) {
    if ((mod & SDL_KMOD_GUI) != 0) {
        return 0;
    }
    const bool control = (mod & SDL_KMOD_CTRL) != 0;
    const SDL_Keymod alt = mod & SDL_KMOD_ALT;
    SDL_Keycode typed = SDLK_UNKNOWN;
    if (alt == 0) {
        if (!control) {
            typed = SDL_GetKeyFromScancode(scancode, mod, false);
        }
    } else {
        const auto others = static_cast<SDL_Keymod>(mod & ~(SDL_KMOD_CTRL | SDL_KMOD_ALT));
        const SDL_Keycode plain = SDL_GetKeyFromScancode(scancode, others, false);
        if (control || alt == SDL_KMOD_RALT) {
            typed = SDL_GetKeyFromScancode(scancode, static_cast<SDL_Keymod>(others | SDL_KMOD_MODE), false);
        }
        if ((typed == SDLK_UNKNOWN || typed == plain) && !control) {
            typed = SDL_GetKeyFromScancode(scancode, static_cast<SDL_Keymod>(others | alt), false);
        }
        if (typed == plain) {
            typed = SDLK_UNKNOWN;
        }
    }
    const bool isCharacter = typed >= 0x20 && typed != 0x7f && (typed & SDLK_SCANCODE_MASK) == 0;
    return isCharacter ? static_cast<uint32_t>(typed) : 0;
}

// The mouse is reported in the window's coordinates. The screen lies in
// the window where its viewport lies in the window's pixels: the whole
// window when stretched, between black bars otherwise. A position over a
// bar is taken to the screen's nearest edge.
glm::ivec2 Engine::screenFromWindow(float x, float y) const {
    const glm::vec4 area = screenAreaInWindow();
    const auto &graphics = _options.graphics;
    const float screenX = area.z > 0.0f ? (x - area.x) * graphics.width / area.z : x;
    const float screenY = area.w > 0.0f ? (y - area.y) * graphics.height / area.w : y;
    return {
        std::clamp(static_cast<int>(std::floor(screenX)), 0, std::max(0, graphics.width - 1)),
        std::clamp(static_cast<int>(std::floor(screenY)), 0, std::max(0, graphics.height - 1))};
}

// The middle of the screen's unit at x, y, in the window's coordinates.
glm::vec2 Engine::windowFromScreen(int x, int y) const {
    const glm::vec4 area = screenAreaInWindow();
    const glm::vec2 scale = windowUnitsPerScreenUnit(area);
    const auto &graphics = _options.graphics;
    return {
        area.x + (graphics.width > 0 ? (x + 0.5f) * scale.x : static_cast<float>(x)),
        area.y + (graphics.height > 0 ? (y + 0.5f) * scale.y : static_cast<float>(y))};
}

// The window's units across one of the screen's, across and down, where the
// screen lies at \p area in the window; one where the screen has no size.
glm::vec2 Engine::windowUnitsPerScreenUnit(const glm::vec4 &area) const {
    const auto &graphics = _options.graphics;
    return {
        graphics.width > 0 ? area.z / graphics.width : 1.0f,
        graphics.height > 0 ? area.w / graphics.height : 1.0f};
}

// The screen's place in the window's coordinates, from the window's top
// left: left, top, width and height.
glm::vec4 Engine::screenAreaInWindow() const {
    const glm::ivec2 windowSize = _window->size();
    const glm::ivec2 pixelSize = _window->pixelSize();
    if (pixelSize.x <= 0 || pixelSize.y <= 0) {
        return {0.0f, 0.0f, static_cast<float>(windowSize.x), static_cast<float>(windowSize.y)};
    }
    const glm::ivec4 &viewport = _services->graphics.context.viewport();
    const glm::vec2 scale {
        windowSize.x / static_cast<float>(pixelSize.x),
        windowSize.y / static_cast<float>(pixelSize.y)};
    const int top = pixelSize.y - (viewport.y + viewport.w);
    return {viewport.x * scale.x, top * scale.y, viewport.z * scale.x, viewport.w * scale.y};
}

// Whether the window's point x, y lies on the screen rather than a black bar.
bool Engine::isOverScreen(float x, float y) const {
    const glm::vec4 area = screenAreaInWindow();
    return x >= area.x && x < area.x + area.z && y >= area.y && y < area.y + area.w;
}

// SDL counts every click of a quick run. Of those, every second click is a
// double click, and the one after it starts the next pair: 1, 2, 1, 2...
static uint8_t pairedClicks(uint8_t clicks) {
    return 2 - clicks % 2;
}

std::optional<input::Event> Engine::eventFromSDLEvent(const SDL_Event &sdlEvent) const {
    switch (sdlEvent.type) {
    case SDL_EVENT_KEY_DOWN:
        return input::Event::newKeyDown(input::KeyEvent {
            sdlEvent.key.down,
            static_cast<input::KeyCode>(sdlEvent.key.key),
            sdlEvent.key.mod,
            sdlEvent.key.repeat,
            typedCharacter(sdlEvent.key.scancode, sdlEvent.key.mod)});
    case SDL_EVENT_KEY_UP:
        return input::Event::newKeyUp(input::KeyEvent {
            sdlEvent.key.down,
            static_cast<input::KeyCode>(sdlEvent.key.key),
            sdlEvent.key.mod,
            sdlEvent.key.repeat});
    case SDL_EVENT_MOUSE_MOTION: {
        const glm::ivec2 position = screenFromWindow(sdlEvent.motion.x, sdlEvent.motion.y);
        return input::Event::newMouseMotion(input::MouseMotionEvent {
            position.x,
            position.y,
            sdlEvent.motion.xrel,
            sdlEvent.motion.yrel});
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        const glm::ivec2 position = screenFromWindow(sdlEvent.button.x, sdlEvent.button.y);
        return input::Event::newMouseButtonDown(input::MouseButtonEvent {
            static_cast<input::MouseButton>(sdlEvent.button.button),
            sdlEvent.button.down,
            pairedClicks(sdlEvent.button.clicks),
            position.x,
            position.y});
    }
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        const glm::ivec2 position = screenFromWindow(sdlEvent.button.x, sdlEvent.button.y);
        return input::Event::newMouseButtonUp(input::MouseButtonEvent {
            static_cast<input::MouseButton>(sdlEvent.button.button),
            sdlEvent.button.down,
            pairedClicks(sdlEvent.button.clicks),
            position.x,
            position.y});
    }
    case SDL_EVENT_MOUSE_WHEEL: {
        return input::Event::newMouseWheel(input::MouseWheelEvent {
            sdlEvent.wheel.x,
            sdlEvent.wheel.y,
            static_cast<input::MouseWheelDirection>(sdlEvent.wheel.direction)});
    default:
        return std::nullopt;
    }
    }
}

} // namespace reone
