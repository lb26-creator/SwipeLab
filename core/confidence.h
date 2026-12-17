// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <algorithm>
#include <cmath>

namespace swipelab {
// Experimental. Limit the fraction of a candidate's shape cost that the
// language model can cancel. Leave a small allowance for close paths.
// Use the same squared key units and cost weights as the gesture scorer.
inline float guardedBoost(float mse, float endpointSquaredSum, float boost) noexcept {
    if (!std::isfinite(mse) || !std::isfinite(endpointSquaredSum) ||
        !std::isfinite(boost) || mse < 0.f || endpointSquaredSum < 0.f || boost <= 0.f)
        return 0.f;
    const float geometry = 1.85f*mse + .34f*endpointSquaredSum;
    return std::min(boost, .45f + .45f*geometry);
}
} // namespace swipelab
