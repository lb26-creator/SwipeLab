// SPDX-License-Identifier: Apache-2.0
#include "rerank.h"
#include "context.h"

#include <array>
#include <cmath>

extern "C" int kb_rerank(const kb_candidate* candidates, int count, const char* prefix,
                         kb_result* results, int capacity) {
    constexpr int limit = 64;
    if (!candidates || !results || count < 1 || count > limit || capacity < 1) return 0;
    try {
        const auto history = prefix ? swipelab::preceding(prefix) : swipelab::History{};
        std::array<kb_result, limit> ranked{};
        for (int i = 0; i < count; ++i) {
            const auto& item = candidates[i];
            if (!item.word || !item.word[0] || !std::isfinite(item.cost) || item.cost < 0)
                return 0;
            std::string key;
            for (const char* p = item.word; *p; ++p) {
                const auto c = static_cast<unsigned char>(*p);
                if (key.size() == 128 || c <= 32 || c == 127) return 0;
                key.push_back(swipelab::lower(*p));
            }
            const auto* evidence = prefix ? swipelab::lookup(key) : nullptr;
            const float boost = evidence ? evidence->boost(history) : 0.f;
            ranked[i] = {i, item.cost - boost, boost};
        }
        std::sort(ranked.begin(), ranked.begin() + count, [](kb_result a, kb_result b) {
            if (a.adjusted_cost == b.adjusted_cost) return a.source_index < b.source_index;
            return a.adjusted_cost < b.adjusted_cost;
        });
        const int written = std::min(count, capacity);
        std::copy_n(ranked.begin(), written, results);
        return written;
    } catch (...) {
        return 0;
    }
}
