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

#include <string>

namespace reone {

namespace game {

/**
 * An area's music controller: a background track and a battle track, each
 * switched on and off by script (MusicBackgroundPlay/Stop,
 * MusicBattlePlay/Stop). Battle music takes precedence while both are on.
 * The switches are simulation state; the game's music player follows
 * current() per frame.
 */
class AreaMusic {
public:
    void setTracks(std::string background, std::string battle) {
        _background = std::move(background);
        _battle = std::move(battle);
    }

    void setBackgroundPlaying(bool playing) { _backgroundPlaying = playing; }
    void setBattlePlaying(bool playing) { _battlePlaying = playing; }

    bool isBackgroundPlaying() const { return _backgroundPlaying; }
    bool isBattlePlaying() const { return _battlePlaying; }
    const std::string &background() const { return _background; }
    const std::string &battle() const { return _battle; }

    /** The track that should be heard now, or empty for silence. */
    std::string current() const {
        if (_battlePlaying && !_battle.empty()) {
            return _battle;
        }
        if (_backgroundPlaying) {
            return _background;
        }
        return std::string();
    }

private:
    std::string _background;
    std::string _battle;
    bool _backgroundPlaying {true};
    bool _battlePlaying {false};
};

} // namespace game

} // namespace reone
