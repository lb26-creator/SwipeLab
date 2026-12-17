// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "grammar.h"
#include "semantic.h"

namespace swipelab {
// Construct once per request. The history must outlive the scorer.
class Scoring {
    const History& history;
#ifndef SWIPELAB_SEED_ONLY
    SemanticFrame frame;
#endif
public:
    explicit Scoring(const History& h) : history(h)
#ifndef SWIPELAB_SEED_ONLY
        , frame(semanticFrame(h))
#endif
    {}
    float boost(Text word, const Evidence* evidence) const {
        float phrase = evidence ? evidence->boost(history) : 0.f;
#ifdef SWIPELAB_SEED_ONLY
        (void)word;
        return phrase;
#else
        // A start count from a few examples is only a tie breaker.
        if (history.suffix[0].empty()) return std::min(phrase, .08f);
        // A single-word association can be incidental, especially after a
        // determiner. Preserve longer phrase evidence and avoid double counting.
        if (frame.active() && phrase < .95f) phrase *= .25f;
        float meaning = semanticBoost(frame,word);
        // Back off across determiners only when both an object class and a
        // seed verb-object pair agree. Keep below an exact two-word match.
        if (meaning > 0 && evidence && !history.suffix[1].empty()) {
            const Text verb = grammar::oldest(history.suffix[1]);
            constexpr Text articles = "a an the my your our his her their its";
            if (semantic_detail::contains(articles,history.suffix[0])) {
                for (const auto& pair : evidence->evidence[1]) {
                    Text key = pair.first;
                    if (grammar::oldest(key) == verb &&
                        semantic_detail::contains(articles,key.substr(verb.size()+1))) {
                        meaning = .75f;
                        break;
                    }
                }
            }
        }
        return std::max({phrase, meaning, grammarBoost(history,word)});
#endif
    }
};
} // namespace swipelab
