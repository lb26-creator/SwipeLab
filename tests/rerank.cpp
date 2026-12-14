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
    kb_candidate many[64];
    for (auto& item : many) item = {"hostWord", 1.f};
    check(kb_rerank(many, 64, "", out, 64) == 64 && out[63].source_index == 63, "full list");
    check(kb_rerank(nullptr, 1, "", out, 1) == 0 && kb_rerank(many, 65, "", out, 1) == 0 &&
          kb_rerank(pair, 0, "", out, 1) == 0 && kb_rerank(pair, 2, "", nullptr, 1) == 0 &&
          kb_rerank(pair, 2, "", out, 0) == 0, "invalid buffers or lengths");
    const std::string longKey(129, 'a');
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
    std::cout << checks << " standalone reranking checks passed (seed examples only).\n";
}
