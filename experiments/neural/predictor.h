// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "lm_window.h"
#include "neural_data.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <string_view>

namespace neural {

// Inputs are lowercase ASCII. ID zero and unseen words contribute no hint.
inline std::size_t lookup(std::string_view token) noexcept {
    if (token.empty()) return 0;
    std::size_t lo = 1, hi = std::size(data::offsets) - 1;
    while (lo < hi) {
        const auto mid = lo + (hi-lo)/2;
        const std::size_t p = data::offsets[mid];
        const std::string_view word(data::words+p, data::offsets[mid+1]-p);
        if (word == token) return mid;
        if (word < token) lo = mid+1;
        else hi = mid;
    }
    return 0;
}

// Int8 storage, float accumulation, no per-call heap allocation.
// The host supplies a filtered shortlist. This component has no editor access.
class Predictor {
    std::array<float,data::dim> hidden_{};
public:
    explicit Predictor(std::string_view prefix) noexcept {
        const swipelab::lm::Window window(prefix);
        for (std::size_t t=0; t<std::min(window.size(),std::size(data::decay)); ++t) {
            const auto index = lookup(window.recent(t));
            if (!index) continue;
            for (int k=0; k<data::dim; ++k)
                hidden_[k] += data::decay[t] * data::inputs[index][k];
        }
        for (auto& h:hidden_) h = std::tanh(h * data::inputScale);
    }

    float logit(std::string_view word) const noexcept {
        const auto index = lookup(word);
        if (!index) return 0.f;
        float z=0.f;
        for (int k=0; k<data::dim; ++k) z += hidden_[k] * data::outputs[index][k];
        return z * data::outputScale;
    }

    float boost(std::string_view word) const noexcept {
        return .42f * std::tanh(.5f * std::max(0.f, logit(word)));
    }
};
} // namespace neural
