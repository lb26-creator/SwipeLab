// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "grammar.h"
#include "semantic.h"

#if !defined(SWIPELAB_SEED_ONLY) && !defined(SWIPELAB_V2)
#include "language_model.h"
#endif

namespace swipelab {
// Construct once per request. The history must outlive the scorer.
class Scoring {
    const History& history;
#ifndef SWIPELAB_SEED_ONLY
    SemanticFrame frame;
#ifndef SWIPELAB_V2
    lm::Predictor predictor;
#endif
#endif
public:
    Scoring(const History& h, [[maybe_unused]] Text prefix) : history(h)
#ifndef SWIPELAB_SEED_ONLY
        , frame(semanticFrame(h))
#ifndef SWIPELAB_V2
        , predictor(prefix)
#endif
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
        const float prior=std::max({phrase, meaning, grammarBoost(history,word)});
#ifdef SWIPELAB_V2
        return prior;
#else
        // Prefer established strong phrase evidence over a learned hint.
        return prior >= .68f ? prior : std::max(prior,predictor.boost(word));
#endif
#endif
    }
};
} // namespace swipelab
