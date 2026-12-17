// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "context.h"
#include <initializer_list>

namespace swipelab {
namespace grammar {
inline bool among(Text word, std::initializer_list<Text> choices) {
    return std::find(choices.begin(), choices.end(), word) != choices.end();
}

// History stores successively longer suffixes, most recent first.
inline Text oldest(Text suffix) {
    return suffix.substr(0, suffix.find(' '));
}

inline bool modal(Text word) {
    return among(word, {"can", "could", "may", "might", "must", "shall", "should",
                        "will", "would"});
}

inline bool subject(Text word) {
    return among(word, {"i", "you", "we", "they", "he", "she", "it"});
}

// Only the common auxiliaries. Inferring verb forms from an arbitrary final
// 's' would also match nouns, possessives and many uninflected verbs.
inline float agreement(Text pronoun, Text word) {
    if (pronoun == "i")
        return among(word, {"am", "have", "do"}) ? 0.24f : 0.f;
    if (among(pronoun, {"he", "she", "it"}))
        return among(word, {"is", "has", "does"}) ? 0.24f : 0.f;
    return among(word, {"are", "have", "do"}) ? 0.24f : 0.f;
}
} // namespace grammar

// Hand-authored English hints for close calls. No phrase counts, learned
// state or caller text retained. Return one positive hint at most, never a
// penalty. The caller supplies a normalized lowercase candidate.
inline float grammarBoost(const History& history, Text word) {
    using namespace grammar;
    const Text last = history.suffix[0];
    if (last.empty() || word.empty()) return 0.f;
    const Text previous = oldest(history.suffix[1]);
    const Text earlier = oldest(history.suffix[2]);

    // Object pronouns after prepositions. Exclude ambiguous "to" (infinitive)
    // and "for" (can introduce a clause).
    if (among(last, {"with", "from", "between", "without", "beside", "against"}))
        return among(word, {"me", "us", "him", "her", "them"}) ? 0.14f : 0.f;

    // Look past one intervening adverb, e.g. "they usually" or "might not".
    const bool adverb = among(last, {"always", "usually", "often", "never",
                                    "still", "really", "already", "sometimes", "not"});
    const Text head = adverb ? previous : last;
    const Text before = adverb ? earlier : previous;
    // Inverted questions need a different form ("could she be", "does he
    // have"). Abstain on other inversions, coordinated subjects and likely
    // objects. Avoid was/were altogether because of the subjunctive.
    if (modal(head) || (subject(head) && modal(before)))
        return among(word, {"be", "have", "do"}) ? 0.16f : 0.f;
    if (!subject(head) || last == "not") return 0.f;
    if (among(before, {"do", "does", "did"}))
        return among(word, {"have", "do"}) ? 0.16f : 0.f;
    if (among(before, {"am", "is", "are", "was", "were", "has", "have", "had",
                       "and", "or", "nor", "to", "for", "with", "from", "of", "at"}))
        return 0.f;
    return agreement(head, word);
}
} // namespace swipelab
