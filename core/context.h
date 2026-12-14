// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "seeds.h"
#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <unordered_map>

namespace swipelab {
using Text = std::string_view;

inline char lower(char v) { return v >= 'A' && v <= 'Z' ? char(v + 32) : v; }
inline bool isLetter(char v) { return v >= 'a' && v <= 'z'; }

struct History {
    // suffix[i] is the most recent i+1 words of this sentence.
    std::array<std::string,3> suffix{};
    void push(const std::string& word) {
        for(int i=2; i>0; --i)
            suffix[i] = suffix[i-1].empty() ? "" : suffix[i-1]+" "+word;
        suffix[0] = word;
    }
};

template<class Visit>
History scan(Text input, Visit visit) {
    History context;
    std::string w;
    for (size_t i=0; i<=input.size(); ++i) {
        const char c = i<input.size() ? lower(input[i]) : ' ';
        if (isLetter(c)) { w+=c; continue; }
        if (!w.empty()) {
            visit(context, w);
            context.push(w);
            w.clear();
        }
        if (c=='.' || c=='!' || c=='?' || c=='\n') context=History{};
    }
    return context;
}

struct Evidence {
    std::array<std::unordered_map<std::string,int>,3> evidence;
    int starts=0;
    float boost(const History& context) const {
        if(context.suffix[0].empty())
            return 0.13f * float(std::min(starts,3));
        // Use just the longest available suffix. A single phrase should
        // never count as three independent observations.
        constexpr float levels[] = {0.45f, 0.95f, 1.45f};
        for (int i=2; i>=0; --i) {
            auto found = evidence[i].find(context.suffix[i]);
            if (found!=evidence[i].end())
                return levels[i] + 0.08f * float(std::min(3,found->second-1));
        }
        return 0.f;
    }
};

// The model contains only seed examples. Caller text never enters this table.
// Read-only after initialization, so gesture entries can keep stable pointers.
inline const Evidence* lookup(const std::string& normalized) {
    static const auto model = [] {
        std::unordered_map<std::string, Evidence> result;
        scan(seeds::examples, [&](const History& h, const std::string& word) {
            auto& e = result[word];
            if (h.suffix[0].empty()) ++e.starts;
            for (size_t i = 0; i < h.suffix.size(); ++i)
                if (!h.suffix[i].empty()) ++e.evidence[i][h.suffix[i]];
        });
        return result;
    }();
    const auto found = model.find(normalized);
    return found == model.end() ? nullptr : &found->second;
}

inline History preceding(Text context) {
    if (context.size() > 256) context.remove_prefix(context.size() - 256);
    return scan(context, [](const History&, const std::string&) {});
}
} // namespace swipelab
