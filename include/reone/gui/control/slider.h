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

#include "../control.h"

#include <functional>

namespace reone {

namespace graphics {
class Texture;
}

namespace gui {

/**
 * A horizontal track with a thumb that sits at the value's share of the
 * track. The player drags the thumb, clicks the track either side of it to
 * step the value by one, or steps it with Left and Right while the slider has
 * the focus.
 *
 * A track taller than it is wide stands upright, its thumb higher as the
 * value grows. The games' one such track, the alignment meter, only shows
 * its value.
 *
 * On a gamepad, Left and Right step the value by a tenth of its range.
 */
class Slider : public Control {
public:
    Slider(
        IGUI &gui,
        scene::ISceneGraphs &sceneGraphs,
        graphics::GraphicsServices &graphicsSvc,
        resource::ResourceServices &resourceSvc) :
        Control(
            gui,
            ControlType::Slider,
            sceneGraphs,
            graphicsSvc,
            resourceSvc) {
        _selectable = true;

        _takesKeyboardOnHover = true;
        _selectable = true;
    }

    void load(const resource::generated::GUI_BASECONTROL &gui, bool protoItem) override;
    void render(const glm::ivec2 &screenSize, const glm::ivec2 &offset, scene::IRenderPass &pass) override;

    bool handleKeyDown(input::KeyCode key) override;
    bool handleClick(int x, int y, int clicks = 1) override;
    bool handleMouseDown(int x, int y) override;
    bool handleMouseDrag(int x, int y) override;
    /** Letting the thumb go is no click; a release on the track over the slider is. */
    bool handleMouseUp(int x, int y, bool over, int clicks) override;
    /** Left and right step the value a tenth of its range. */
    bool handlePadDirection(input::NavigateAction direction) override;
    bool handlePadAccept() override { return false; }

    int value() const { return _value; }
    int maxValue() const { return _maxValue; }

    /** Show a value, held within the slider's range, without reporting it as a change. */
    void setValue(int value);

    /** Called with the new value each time the player moves the slider. */
    void setOnValueChanged(std::function<void(int)> fn) { _onValueChanged = std::move(fn); }

    /** The value as a share of the range, 0..1 (0 when the range is empty). */
    float fraction() const { return _maxValue > 0 ? static_cast<float>(_value) / _maxValue : 0.0f; }
    /** Show a share of the range, 0..1, without reporting it as a change. */
    void setFraction(float fraction);

    /** The share of the range a control-local x position selects, 0..1. */
    float valueAt(int x) const;
    /** The share a point selects: x on a horizontal track, y on a vertical one (top is 1). */
    float valueAt(int x, int y) const;
    bool isVertical() const { return _extent.height > _extent.width; }

private:
    std::shared_ptr<graphics::Texture> _thumb;
    int _value {0};
    int _maxValue {0};
    /** The left button was pressed on the thumb, and is not yet released. */
    bool _holdsThumb {false};
    std::function<void(int)> _onValueChanged;

    Extent thumbExtent() const;
    /** The thumb's size along a horizontal track, or across a vertical one, without its image. */
    int thumbWidth() const;
    int thumbHeight() const;
    void changeValue(int value);
};

} // namespace gui

} // namespace reone
