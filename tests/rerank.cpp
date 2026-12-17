// SPDX-License-Identifier: Apache-2.0
#include "rerank.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

namespace {
int checks = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
    ++checks;
}
}

int main() {
    kb_result out[64]{};
    const kb_candidate pair[] = {{"money", 0.f}, {"Mother", 0.12f}};
    auto first = [&](const char* text, int expected) {
        check(kb_rerank(pair, 2, text, out, 2) == 2, "pair result count");
        check(out[0].source_index == expected && out[1].source_index == 1 - expected,
              "ranked source indices");
        check(out[0].adjusted_cost <= out[1].adjusted_cost, "ascending costs");
        check(out[0].adjusted_cost == pair[expected].cost - out[0].context_boost,
              "cost explanation");
    };
    first(nullptr, 0);
    check(out[0].context_boost == 0 && out[1].context_boost == 0, "no context");
    first("I want to call my ", 1);
    first("the opportunity cost of the ", 0);
    first("I WANT TO CALL MY ", 1);
    first("I want to call my. unrelated ", 0);
    first((std::string(300, 'x') + " call my ").c_str(), 1);
    first(nullptr, 0); // No carryover from the previous caller.
    const kb_candidate names[] = {{"Terri", 0.f}, {"yep", 0.f}};
    check(kb_rerank(names, 2, nullptr, out, 1) == 1 && out[0].source_index == 0,
          "unavailable prefix preserves input tie");
    check(kb_rerank(names, 2, "", out, 1) == 1 && out[0].source_index == 1,
          "explicit start");
    check(kb_rerank(names, 2, "Dear ", out, 1) == 1 && out[0].source_index == 0,
          "salutation");
    const kb_candidate mixed[] = {{u8"Renée", 0.f}, {"Acme", 0.f}, {"mother", 3.f}};
    out[2].source_index = 99;
    check(kb_rerank(mixed, 3, "call my ", out, 2) == 2 &&
          out[0].source_index == 0 && out[1].source_index == 1 &&
          out[2].source_index == 99, "unknown spelling, host evidence, stable ties and capacity");
    // Same synthetic costs, different context. Record both a rescue from
    // below the display cutoff and a known error without tuning the model.
    const kb_candidate four[] = {
        {"lift", 0.f}, {"more", 0.1f}, {"mother", 0.2f}, {"money", 0.3f}
    };
    check(kb_rerank(four, 4, nullptr, out, 4) == 4 && out[3].source_index == 3,
          "money starts fourth");
    check(kb_rerank(four, 4, "save the ", out, 1) == 1 && out[0].source_index == 3,
          "rank all candidates before limiting displayed results");
    check(kb_rerank(four, 4, "I want to call my ", out, 1) == 1 && out[0].source_index == 2,
          "known phrase favors mother");
#ifdef SWIPELAB_SEED_ONLY
    check(kb_rerank(four, 4, "I want to spend my ", out, 1) == 1 && out[0].source_index == 2,
          "seed limitation: spend my also picks mother");
#else
    check(kb_rerank(four, 4, "I want to spend my ", out, 1) == 1 && out[0].source_index == 3,
          "verb and determiner backoff favors money");
    check(kb_rerank(four, 4, "I want to spend. My ", out, 1) == 1 && out[0].source_index == 2,
          "do not borrow a verb across a full stop");
#endif
    // Rounded costs from a constructed D-O-E-S path. No device data.
    const kb_candidate edge[] = {{"does", 0.911635f}, {"roses", 0.9209f}, {"this", 1.02002f}};
    check(kb_rerank(edge, 3, nullptr, out, 3) == 3 && out[0].source_index == 0,
          "without context the synthetic edge favors does");
#ifdef SWIPELAB_SEED_ONLY
    check(kb_rerank(edge, 3, "", out, 3) == 3 && out[0].source_index == 2 &&
          out[1].source_index == 0, "seed limitation: sentence start flips does to this");
#else
    check(kb_rerank(edge, 3, "", out, 3) == 3 && out[0].source_index == 0,
          "start count cannot overturn a clear lead");
#endif
    check(kb_rerank(edge, 3, "What ", out, 3) == 3 && out[0].source_index == 0,
          "same costs inside a sentence");
    kb_candidate many[64];
    for (auto& item : many) item = {"hostWord", 1.f};
    check(kb_rerank(many, 64, "", out, 64) == 64 && out[63].source_index == 63, "full list");
    check(kb_rerank(nullptr, 1, "", out, 1) == 0 && kb_rerank(many, 65, "", out, 1) == 0 &&
          kb_rerank(pair, 0, "", out, 1) == 0 && kb_rerank(pair, 2, "", nullptr, 1) == 0 &&
          kb_rerank(pair, 2, "", out, 0) == 0, "invalid buffers or lengths");
    const std::string longKey(129, 'a');
    const std::string atLimit = std::string(124, 'a') + u8"🙂";
    const kb_candidate valid[] = {{atLimit.c_str(), 0}, {u8"東京", 0}, {u8"can't", 0}};
    const std::string splitWindow = std::string(u8"🙂") + std::string(254, ' ');
    check(kb_rerank(valid, 3, splitWindow.c_str(), out, 3) == 3 && out[0].source_index == 0,
          "128-byte token and valid prefix split by the context window");
    const kb_candidate invalid[] = {
        {nullptr, 0}, {"", 0}, {"two words", 0}, {"x\ny", 0}, {longKey.c_str(), 0},
        {"a", -1}, {"b", std::numeric_limits<float>::infinity()},
        {"c", std::numeric_limits<float>::quiet_NaN()}
    };
    for (auto bad : invalid) {
        kb_candidate list[] = {pair[0], bad};
        out[0] = {73, 1.f, 2.f};
        check(kb_rerank(list, 2, "test ", out, 1) == 0 &&
              out[0].source_index == 73 && out[0].adjusted_cost == 1.f &&
              out[0].context_boost == 2.f, "atomic rejection");
    }
    for (const char* malformed : {"\x80", "\xc0\x80", "\xc2", "\xe0\x80\x80", "\xe2\x82",
                                   "\xed\xa0\x80", "\xf0\x80\x80\x80", "\xf0\x9f\x99",
                                   "\xf4\x90\x80\x80", "\xf5\x80\x80\x80", "x\xe2!y"}) {
        const kb_candidate list[] = {pair[0], {malformed, 1.f}};
        out[0] = {73, 1.f, 2.f};
        check(kb_rerank(list, 2, "test ", out, 1) == 0 && out[0].source_index == 73,
              "malformed UTF-8 after the display cutoff");
        check(kb_rerank(pair, 2, malformed, out, 1) == 0 && out[0].source_index == 73,
              "malformed UTF-8 in prefix");
    }
    std::cout << checks << " standalone reranking checks passed.\n";
}
