// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "rerank.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace swipelab {

// Optional hint for a Pick UI. Own one instance on the editor thread. Reset
// on blur, field change, lexicon change or withdrawal of consent. Never pass
// secret or unclassified field data. IDs can reveal vocabulary choices, so
// treat this object as private even though it never holds strings or paths.
class SessionPreferences {
public:
    enum class Field { Unknown, Sensitive, Ordinary };
    // Stable dictionary IDs, never source positions or hashes of user text.
    // Use zero for a word that must not participate in personalization.
    using Id = std::uint32_t;
    struct List {
        const Id* ids;            // In original host order
        const kb_result* ranked;  // Complete, unmodified kb_rerank output
        int count;                // Length of both arrays
    };

    SessionPreferences() = default;
    SessionPreferences(const SessionPreferences&) = delete;
    SessionPreferences& operator=(const SessionPreferences&) = delete;

    void reset() noexcept {
        entries_ = {};
        next_ = 0;
        enabled_ = false;
    }

    void beginField(bool optedIn, Field field) noexcept {
        reset();
        enabled_ = optedIn && field == Field::Ordinary;
    }

    // Invoke once per current, explicitly tapped suggestion accepted by the
    // host. Never invoke for a prediction, Instant insertion or stale event.
    // Each leader gets one alternative. Contradictory picks break a streak.
    void recordPick(List list, int selectedSource) noexcept {
        if (!enabled_ || selectedSource < 0 || selectedSource >= list.count ||
            !valid(list)) return;
        const Id leader = list.ids[list.ranked[0].source_index];
        const Id selected = list.ids[selectedSource];
        if (!leader || !selected) return;
        for (auto& e : entries_) {
            if (e.leader != leader) continue;
            if (selected == leader) e = {};
            else if (selected == e.choice) e.confirmed = true;
            else e = {leader, selected, false};
            return;
        }
        if (selected == leader) return;
        entries_[next_] = {leader, selected, false};
        next_ = (next_ + 1) % entries_.size();
    }

    // Return a source index to highlight, or -1 to leave the list alone.
    // Only recommend a previously selected alternative after two explicit
    // picks against the same leader and a close current score. The 0.10
    // margin assumes seed-scale costs. Do not use with unscaled scores.
    int alternative(List list) const noexcept {
        if (!enabled_ || !valid(list)) return -1;
        const auto first = list.ranked[0];
        for (const auto& e : entries_) {
            if (!e.confirmed || e.leader != list.ids[first.source_index]) continue;
            for (int i = 1; i < list.count; ++i) {
                const auto item = list.ranked[i];
                if (item.adjusted_cost - first.adjusted_cost > 0.10f) break;
                if (list.ids[item.source_index] == e.choice) return item.source_index;
            }
            break;
        }
        return -1;
    }

private:
    static bool valid(List list) noexcept {
        if (!list.ids || !list.ranked || list.count < 2 || list.count > 64) return false;
        std::array<bool,64> seen{};
        for (int i = 0; i < list.count; ++i) {
            const auto item = list.ranked[i];
            const int s = item.source_index;
            if (s < 0 || s >= list.count || seen[s] || !std::isfinite(item.adjusted_cost) ||
                (i && item.adjusted_cost < list.ranked[i-1].adjusted_cost)) return false;
            seen[s] = true;
            if (list.ids[i])
                for (int j = 0; j < i; ++j)
                    if (list.ids[i] == list.ids[j]) return false;
        }
        return true;
    }

    struct Entry { Id leader, choice; bool confirmed; };
    std::array<Entry,32> entries_{};
    std::size_t next_ = 0;
    bool enabled_ = false;
};

} // namespace swipelab
