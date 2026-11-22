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

#include "reone/gui/control/slider.h"

#include <algorithm>
#include <cmath>

#include "reone/graphics/texture.h"
#include "reone/graphics/textureutil.h"
#include "reone/resource/di/services.h"
#include "reone/resource/parser/gff/gui.h"
#include "reone/resource/provider/textures.h"
#include "reone/resource/resources.h"
#include "reone/scene/render/pass.h"

using namespace reone::graphics;
using namespace reone::resource;

namespace reone {

namespace gui {

void Slider::load(const resource::generated::GUI_BASECONTROL &gui, bool protoItem) {
    Control::load(gui, protoItem);

    auto &controlStruct = *static_cast<const resource::generated::GUI_CONTROLS *>(&gui);
    _maxValue = std::max(0, controlStruct.MAXVALUE);
    _value = std::clamp(controlStruct.CURVALUE, 0, _maxValue);
    // Ours: a slider without a thumb image is still drawn and used.
    if (controlStruct.THUMB && !controlStruct.THUMB->IMAGE.empty()) {
        _thumb = _resourceSvc.textures.get(controlStruct.THUMB->IMAGE, TextureUsage::GUI);
    }
}

// Without a thumb image, the thumb is a narrow bar as tall as the track.
int Slider::thumbWidth() const {
    if (_thumb && _thumb->height() > 0) {
        return std::max(2, _extent.height * _thumb->width() / _thumb->height());
    }
    return std::max(2, _extent.height / 2);
}

// On a vertical track without a thumb image, a marker as wide as the track.
int Slider::thumbHeight() const {
    if (_thumb && _thumb->width() > 0) {
        return std::max(2, _extent.width * _thumb->height() / _thumb->width());
    }
    return std::max(2, _extent.width / 2);
}

// The thumb keeps its image's width, grown with the layout, and the track's
// height. It travels the track's width less its own. On a track taller than
// it is wide, the alignment meter's, it keeps its image's height and the
// track's width instead, and travels upwards as the value grows.
Control::Extent Slider::thumbExtent() const {
    if (isVertical()) {
        int height = _thumb ? static_cast<int>(getImageSize(*_thumb).y * _frameLayoutScale) : thumbHeight();
        int top = _extent.top;
        if (_maxValue > 0) {
            top += (_extent.height - height) * (_maxValue - _value) / _maxValue;
        }
        return Extent(_extent.left, top, _extent.width, height);
    }
    int width = _thumb ? static_cast<int>(getImageSize(*_thumb).x * _frameLayoutScale) : thumbWidth();
    int left = _extent.left;
    if (_maxValue > 0) {
        left += (_extent.width - width) * _value / _maxValue;
    }
    return Extent(left, _extent.top, width, _extent.height);
}

void Slider::render(const glm::ivec2 &screenSize,
                    const glm::ivec2 &offset,
                    scene::IRenderPass &pass) {
    if (!_visible) {
        return;
    }
    Control::render(screenSize, offset, pass);
    if (!_thumb) {
        return;
    }
    Extent thumb = thumbExtent();
    pass.drawImage(
        *_thumb,
        {thumb.left + offset.x, thumb.top + offset.y},
        {thumb.width, thumb.height});
}

bool Slider::handleKeyDown(input::KeyCode key) {
    if (!_selected) {
        return false;
    }
    switch (key) {
    case input::KeyCode::Left:
        changeValue(_value - 1);
        return true;
    case input::KeyCode::Right:
        changeValue(_value + 1);
        return true;
    default:
        return false;
    }
}

// A click on the track steps the value one towards the click.
bool Slider::handleClick(int x, int y, int clicks) {
    Extent thumb = thumbExtent();
    if (x < thumb.left) {
        changeValue(_value - 1);
    } else if (x >= thumb.left + thumb.width) {
        changeValue(_value + 1);
    }
    return true;
}

// Only a press on the thumb holds it; a press on the track is a click.
bool Slider::handleMouseDown(int x, int y) {
    _holdsThumb = thumbExtent().contains(x, y);
    return _holdsThumb;
}

// The thumb follows the pointer while it is held.
bool Slider::handleMouseDrag(int x, int y) {
    if (!_holdsThumb || _extent.width <= 0) {
        return false;
    }
    changeValue((x - _extent.left) * _maxValue / _extent.width);
    return true;
}

bool Slider::handleMouseUp(int x, int y, bool over, int clicks) {
    const bool heldThumb = _holdsThumb;
    _holdsThumb = false;
    return over && !heldThumb;
}

// Ours (gamepad support): Left and Right step a tenth of the range.
bool Slider::handlePadDirection(input::NavigateAction direction) {
    int step = std::max(1, _maxValue / 10);
    if (direction == input::NavigateAction::Left) {
        changeValue(_value - step);
    } else if (direction == input::NavigateAction::Right) {
        changeValue(_value + step);
    } else {
        return false;
    }
    return true;
}

void Slider::setValue(int value) {
    _value = std::clamp(value, 0, _maxValue);
}

void Slider::setFraction(float fraction) {
    setValue(static_cast<int>(std::lround(std::clamp(fraction, 0.0f, 1.0f) * _maxValue)));
}

float Slider::valueAt(int x) const {
    int travel = _extent.width - thumbWidth();
    if (travel <= 0) {
        return fraction();
    }
    float local = static_cast<float>(x - _extent.left - thumbWidth() / 2);
    return std::clamp(local / travel, 0.0f, 1.0f);
}

float Slider::valueAt(int x, int y) const {
    if (!isVertical()) {
        return valueAt(x);
    }
    int travel = _extent.height - thumbHeight();
    if (travel <= 0) {
        return fraction();
    }
    float local = static_cast<float>(y - _extent.top - thumbHeight() / 2);
    return 1.0f - std::clamp(local / travel, 0.0f, 1.0f);
}

void Slider::changeValue(int value) {
    int changed = std::clamp(value, 0, _maxValue);
    if (changed == _value) {
        return;
    }
    _value = changed;
    if (_onValueChanged) {
        _onValueChanged(_value);
    }
}

} // namespace gui

} // namespace reone
