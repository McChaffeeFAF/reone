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

#include "reone/resource/types.h"

namespace reone {

namespace gui {

class IGUIs;

}

namespace resource {

struct ResourceServices;

}

namespace game {

/**
 * What the HUD family presents through.
 *
 * The presentation ID picks layouts, colours and styling; it is the running
 * game's ID unless the HUD profile says otherwise. The GUI loader and resource
 * view are the K2 GUI set for a K2 HUD in a K1 session, and the main ones in
 * every other case. Game rules never key off the presentation ID.
 *
 * Content art stays on the main services whatever the profile: portraits,
 * item, feat and power icons, and area maps are K1 data in a K1 session.
 */
struct HudPresentationServices {
    resource::GameID presentationId;
    gui::IGUIs &guis;
    resource::ResourceServices &resource;

    bool isTSL() const { return presentationId == resource::GameID::TSL; }
};

/** Which family a game GUI belongs to, for choosing its presentation. */
enum class PresentationFamily {
    /// Full-screen menus and everything else: presented as the running game.
    Menu,
    /// The HUD and the screens it opens directly: presented per the HUD profile.
    Hud
};

} // namespace game

} // namespace reone
