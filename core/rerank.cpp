// SPDX-License-Identifier: Apache-2.0
#include "rerank.h"
#include "scoring.h"

#include <array>
#include <cmath>
#include <string_view>

namespace {
// Reject incomplete sequences, overlong forms, surrogates and scalars above
// U+10FFFF. Validate before taking the scorer's 256-byte suffix, which may
// start in the middle of a valid character.
bool validUtf8(std::string_view text) {
    for (size_t i = 0; i < text.size();) {
        const auto lead = static_cast<unsigned char>(text[i++]);
        if (lead < 0x80) continue;
        if (lead < 0xc2 || lead > 0xf4) return false;
        const size_t extra = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        if (text.size() - i < extra) return false;
        const auto second = static_cast<unsigned char>(text[i]);
        if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second >= 0xa0) ||
            (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second >= 0x90))
            return false;
        for (size_t k = 0; k < extra; ++k)
            if ((text[i++] & 0xc0) != 0x80) return false;
    }
    return true;
}
}

extern "C" int kb_rerank(const kb_candidate* candidates, int count, const char* prefix,
                         kb_result* results, int capacity) {
    constexpr int limit = 64;
    if (!candidates || !results || count < 1 || count > limit || capacity < 1) return 0;
    try {
        const std::string_view context(prefix ? prefix : "");
        if (!validUtf8(context)) return 0;
        const auto history = prefix ? swipelab::preceding(context) : swipelab::History{};
        const swipelab::Scoring scoring(history,context);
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
            if (!validUtf8(key)) return 0;
            const auto* evidence = prefix ? swipelab::lookup(key) : nullptr;
            const float boost = prefix ? scoring.boost(key,evidence) : 0.f;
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
