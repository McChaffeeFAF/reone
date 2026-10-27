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

=======
>>>>>>> coop/harness
#include "u_globals.glsl"
#include "u_locals.glsl"

#include "i_oit.glsl"

<<<<<<< HEAD
=======
// A projected beam (upstream #356): the silhouette shadow volume of a mesh,
// in a flat translucent colour.

>>>>>>> coop/harness
layout(location = 0) out vec4 fragColor1;
layout(location = 1) out vec4 fragColor2;

void main() {
    float alpha = uColor.a;
    if (alpha == 0.0) {
        discard;
    }
<<<<<<< HEAD

<<<<<<<< HEAD:glsl/f_oit_projbeam.glsl
    float w = OIT_weight(gl_FragCoord.z, alpha);
    fragColor1 = vec4(uColor.rgb * w, alpha);
    fragColor2 = vec4(w);
}
========
    void applyTo(Object &object) override;
    void onRemove(Object &object, const EffectInstance &instance) override;
};

} // namespace game

} // namespace reone
>>>>>>>> coop/harness:include/reone/game/effect/choke.h
=======
    float w = OIT_weight(gl_FragCoord.z, alpha);
    fragColor1 = vec4(uColor.rgb * w, alpha);
    fragColor2 = vec4(w, 0.0, 0.0, 0.0);
}
>>>>>>> coop/harness
