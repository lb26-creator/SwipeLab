// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

namespace swipelab {

// For finite key-unit coordinates already resampled at equal
// arc lengths. Rounding a corner shortens the path and shifts subsequent
// samples. Permit small local shifts along the template tangent,
// but keep the endpoints and part of the original timing penalty.
template<class Point, std::size_t N>
float alignedError(const std::array<Point,N>& gesture, const std::array<Point,N>& shape,
                   bool shortWord=false) {
    static_assert(N >= 2, "a gesture needs two endpoints");
    float total = 0.f;
    for (std::size_t i=0; i<N; ++i) {
        const float x=gesture[i].x-shape[i].x, y=gesture[i].y-shape[i].y;
        total+=x*x+y*y;
    }
    const float raw=total/float(N);
    // Do not open the seed engine's rejection gate or discount close matches.
    if (raw<=0.04f || raw>1.65f) return raw;
    float gain=0.f;
    for (std::size_t i=1; i+1<N; ++i) {
        const float dx=(shape[i+1].x-shape[i-1].x)*.5f;
        const float dy=(shape[i+1].y-shape[i-1].y)*.5f;
        const float residual=(gesture[i].x-shape[i].x)*dx+(gesture[i].y-shape[i].y)*dy;
        const float length2=dx*dx+dy*dy;
        // Least-squares shift regularized by a fifth of a key per sample,
        // capped at 1.5 samples to avoid skipping unrelated turns.
        const float shift=std::clamp(residual/(length2+.04f),-1.5f,1.5f);
        gain+=shift*(2.f*residual-shift*length2);
    }
    // Fade in the discount above 0.2 keys RMS. At least
    // 35% of the raw error remains even under perfect local alignment.
    // Two or three letters give few interior anchors. Keep alignment
    // from rewarding a different turn merely because its endpoints fit.
    const float discount=.65f*(1.f-.04f/raw)*gain/float(N);
    return raw-(shortWord ? std::min(.09f,discount) : discount);
}
} // namespace swipelab
