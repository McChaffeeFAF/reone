<<<<<<< HEAD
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

#include "u_screeneffect.glsl"

<<<<<<<< HEAD:glsl/f_pp_speedblur.glsl
uniform sampler2D sMainTex;
uniform sampler2D sLightmap;
========
#include "reone/game/game.h"
#include "reone/resource/di/services.h"
#include "reone/resource/strings.h"

namespace reone {
>>>>>>>> coop/harness:src/libs/game/action/barkstring.cpp

noperspective in vec2 fragUV1;

<<<<<<<< HEAD:glsl/f_pp_speedblur.glsl
out vec4 fragColor;

// The current frame (sMainTex) blended with the up-sampled history of the
// earlier output (sLightmap): history weighted by the ratio, the frame by the
// rest.
void main() {
    vec4 current = texture(sMainTex, fragUV1);
    vec3 history = texture(sLightmap, fragUV1).rgb;
    fragColor = vec4(mix(current.rgb, history, uSpeedBlurRatio), current.a);
========
void BarkStringAction::execute(std::shared_ptr<Action> self, Object &actor, float dt) {
    // The bark bubble, timed as BarkString times it.
    std::string text = _services.resource.strings.getText(_strRef);
    if (!text.empty()) {
        float duration = barkDuration(text);
        _game.setBarkBubbleText(text, duration);
    }
    complete();
>>>>>>>> coop/harness:src/libs/game/action/barkstring.cpp
=======
#include "u_screeneffect.glsl"

// The speed blur (upstream #356): the current frame (sMainTex) blended with
// the up-sampled 128x128 history of the earlier output (sLightmap), history
// weighted by the ratio (uFrameEffectParams.x), the frame by the rest.

uniform sampler2D sMainTex;
uniform sampler2D sLightmap;

noperspective in vec2 fragUV1;

out vec4 fragColor;

void main() {
    vec4 current = texture(sMainTex, fragUV1);
    vec3 history = texture(sLightmap, fragUV1).rgb;
    fragColor = vec4(mix(current.rgb, history, uFrameEffectParams.x), current.a);
>>>>>>> coop/harness
}
