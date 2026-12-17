// SPDX-License-Identifier: Apache-2.0
#ifndef SWIPELAB_RERANK_H
#define SWIPELAB_RERANK_H

#ifdef __cplusplus
extern "C" {
#endif

// Host owns and filters its shortlist. A lower cost is better. Costs are
// finite, nonnegative and on the host's chosen scale. Default cost: zero
// for a tie. Context can lower a cost by up to 1.61 in the prototype.
typedef struct {
    const char* word;     // nonempty NUL-terminated token, up to 128 UTF-8 bytes
    float cost;
} kb_candidate;

typedef struct {
    int source_index;     // refers to the original spelling in the host's list
    float adjusted_cost;  // not a probability or permission to edit text
    float context_boost;
} kb_result;

// No touch points, dictionary membership, host editor or UI are required.
// NULL prefix skips context. "" denotes a known sentence start. Otherwise pass
// NUL-terminated UTF-8 text (up to eight words in the last 256 bytes inform the ranking).
// Malformed UTF-8 anywhere in a candidate or prefix rejects the request.
// Equal adjusted costs preserve source order. No deduplication or new words.
// count 1..64. Writes min(count, capacity) results. Returns that number or
// zero for an invalid request. On failure results are unchanged. All buffers
// are caller-owned and non-overlapping. No input text is retained.
int kb_rerank(const kb_candidate* candidates, int count, const char* prefix,
              kb_result* results, int capacity);

#ifdef __cplusplus
}
#endif
#endif
