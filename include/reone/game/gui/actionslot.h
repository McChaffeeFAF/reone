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

#include <optional>
#include <string>

#include "reone/game/contextaction.h"

namespace reone {
<<<<<<< HEAD

namespace audio {

class AudioSource;

}

=======
namespace resource {
class ITextures;
}
>>>>>>> coop/harness
namespace game {

class Game;
struct ContextAction;
struct ServicesView;

/**
 * The action menus' answer to a selection: a refused power shows why on the
 * menu for five seconds, fading over the second half, with the rejection
 * sound; a form, implant mode or behaviour announces itself for four seconds.
 */
class ActionMenuFeedback {
public:
    /** Sound the rejection and show the message of \p reason; a reason without one keeps the last. */
    void reject(PowerUnavailableReason reason, ServicesView &services);
    /** Sound the acceptance of a selection. */
    void accept(ServicesView &services);
    /** Sound a menu scrolling to another entry. */
    void scroll(ServicesView &services);
    /** Show \p message, the outcome of a selection, for a while; none shows an empty line. */
    void announce(std::optional<uint32_t> message);
    /** Take the rejection message away. */
    void clearRejection() { _remaining = 0.0f; }
    /** Take the announcement away. */
    void clearAnnouncement() { _announcementRemaining = 0.0f; }
    void update(float dt);

    /** The rejection message is shown. */
    bool active() const { return _remaining > 0.0f; }
    bool announcing() const { return _announcementRemaining > 0.0f; }
    std::string text(const Game &game) const;
    std::string announcementText(const Game &game) const;
    /** The opacity of the menu's description line, which a rejection fades out. */
    float descriptionOpacity() const;

private:
    /** The seconds the rejection message has left. */
    float _remaining {0.0f};
    std::optional<uint32_t> _message;
    std::shared_ptr<audio::AudioSource> _sound;
    float _announcementRemaining {0.0f};
    std::optional<uint32_t> _announcement;
};

struct ActionSlot {
    std::vector<ContextAction> actions;
    size_t indexSelected {0};
};

<<<<<<< HEAD
/** Draw the icon of \p action, dimmed unless \p enabled. */
void renderContextActionIcon(const ContextAction &action, glm::mat4 transform, bool enabled, ServicesView &services);
=======
/**
 * Draws the icon of a context action. GUI art (the attack icon) comes from
 * guiTextures, the HUD profile's; content icons (feats, skills, powers, items)
 * are the running game's.
 */
void renderContextActionIcon(const ContextAction &action, glm::mat4 transform, ServicesView &services,
                             resource::ITextures &guiTextures);
>>>>>>> coop/harness

} // namespace game
} // namespace reone
