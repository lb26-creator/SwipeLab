// SPDX-License-Identifier: Apache-2.0
// A native C host supplies its own guesses. No gesture code or editor.
#include "rerank.h"
#include <stdio.h>

int main(void) {
    const kb_candidate words[] = {{"money", 0.0f}, {"mother", 0.12f}};
    const char *contexts[] = {NULL, "the opportunity cost of the ", "I want to call my "};
    const int expected[] = {0, 0, 1};
    for (int i = 0; i < 3; ++i) {
        kb_result ranked[2];
        if (kb_rerank(words, 2, contexts[i], ranked, 2) != 2) return 1;
        if (ranked[0].source_index != expected[i]) return 1;
        printf("%s -> %s (context adjustment %.2f)\n",
               contexts[i] ? contexts[i] : "(host only)",
               words[ranked[0].source_index].word, ranked[0].context_boost);
    }
    return 0;
}
