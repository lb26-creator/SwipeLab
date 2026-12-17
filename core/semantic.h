// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "context.h"

namespace swipelab {

// Hand-authored English selectional preferences for the prototype. These are
// deliberately small, overlapping classes, not probabilities or exclusions.
// A frame is safe to reuse across a shortlist and retains no input strings.
struct SemanticFrame {
    unsigned classes = 0;
    float weight = 0.f;
    bool active() const { return classes != 0; }
};

namespace semantic_detail {
enum Class : unsigned {
    funds = 1, duration = 2, person = 4, writing = 8, meal = 16,
    audio = 32, plant = 64, muscle = 128, vehicle = 256, video = 512, change = 1024
};

struct Group { unsigned classes; Text words; };

// Each list is a set of individual tokens. No training examples or prompts.
inline constexpr Group governors[] = {
    {funds | duration, "spend spent spending save saved saving waste wasted invest invested"},
    {funds, "deposit deposited withdraw withdrew borrow borrowed lend lent earn earned refund"},
    {person, "call called calling phone phoned visit visited visiting invite invited meet met "
             "thank thanked hug hugged contact contacted ask asked tell told"},
    {person | writing, "text texted email emailed"},
    {writing, "read reading write wrote writing print printed edit edited forward forwarded "
              "type typed proofread revise revised"},
    {meal, "cook cooked eat ate eating bake baked taste tasted order ordered"},
    {audio | video, "play played playing stream streamed record recorded"},
    {audio, "sing sang hum hummed"},
    {video, "watch watched watching"},
    {plant, "grow grew plant planted prune pruned water watered"},
    {muscle, "stretch stretched strengthen strengthened flex flexed"},
    {vehicle, "park parked drive drove driving refuel refueled"}
};

inline constexpr Group objects[] = {
    {funds, "money cash dollars savings paycheck income earnings salary funds profits bonus"},
    {duration, "time hours minutes days weeks weekend"},
    {person, "mother father sister brother child parents family friend friends client clients "
             "wife husband daughter son partner mom dad cousin doctor manager teacher neighbor"},
    {writing, "letter message draft note email reply revision report book text code sentence "
              "document proposal article words review"},
    {meal, "dinner lunch breakfast food bread soup chicken rice pasta meat cake pizza"},
    {audio, "song music songs album podcast track"},
    {video, "movie video film show game"},
    {plant, "rose roses flower flowers garden tree trees plants grass"},
    {muscle, "abs arm arms legs core back muscles"},
    {vehicle, "car truck van bus taxi vehicle"},
    {change, "rose fell dropped increased decreased climbed doubled declined jumped"}
};

inline bool contains(Text words, Text word) {
    if (word.empty() || word.find(' ') != Text::npos) return false;
    for (auto p = words.find(word); p != Text::npos; p = words.find(word, p+1)) {
        if ((p == 0 || words[p-1] == ' ') &&
            (p+word.size() == words.size() || words[p+word.size()] == ' ')) return true;
    }
    return false;
}
} // namespace semantic_detail

// Walk backwards over at most one adjective and one determiner. Never skip
// arbitrary tokens to find a distant match. The existing scanner handles
// sentence boundaries and lowercasing, but discards commas and other symbols.
inline SemanticFrame semanticFrame(const History& history) {
    using namespace semantic_detail;
    constexpr Text adjectives = "new old first last next favorite best extra spare remaining "
                                "entire whole final fresh young older younger upper lower";
    constexpr Text determiners = "a an the that this these those my your his her its our their "
                                 "some more less another any";
    auto token = [&](size_t n) {
        const Text suffix = history.suffix[n];
        return suffix.substr(0, suffix.find(' '));
    };
    // Quantitative subjects also prefer predicates expressing a change.
    // Require adjacency. A determiner after a quantity starts a new phrase.
    if (contains("price prices cost costs rent rates revenue profit profits temperature "
                 "level levels sales demand supply inflation wages",token(0)))
        return {change, 0.35f};
    size_t n = 0;
    if (contains(adjectives,token(n))) ++n;
    if (contains(determiners,token(n))) ++n;
    const Text cue = token(n);
    if (cue.empty()) return {};
    for (const auto& group : governors) {
        if (contains(group.words,cue)) {
            // A bare verb can be a noun. Two intervening words also weaken
            // the evidence. Overlapping classes never stack their weights.
            return {group.classes, n == 1 ? 0.50f : 0.35f};
        }
    }
    return {};
}

inline float semanticBoost(SemanticFrame frame, Text word) {
    if (!frame.active()) return 0.f;
    for (const auto& group : semantic_detail::objects)
        if ((group.classes & frame.classes) && semantic_detail::contains(group.words,word))
            return frame.weight;
    return 0.f;
}

inline float semanticBoost(const History& history, Text word) {
    return semanticBoost(semanticFrame(history),word);
}
} // namespace swipelab
