// SPDX-License-Identifier: Apache-2.0
#ifndef SWIPELAB_DIAGNOSTIC_H
#define SWIPELAB_DIAGNOSTIC_H

#ifdef __cplusplus
extern "C" {
#endif

// Practice host only. Compile swipe.cpp with SWIPELAB_DIAGNOSTICS and link
// rerank.cpp. Neither the editor nor the normal keyboard needs this interface.
typedef struct {
    int count;         // 0..32 candidates, before any context
    int control_rank;  // 1-based position without context, 0 if absent
    int context_rank;  // 1-based position with context, 0 if absent
} kb_diagnostic;

// Pass the scripted prefix, never editor text. Prefix is NUL-terminated
// printable ASCII, at most 256 bytes. "" means sentence start. Target is a
// NUL-terminated word of 2..24 ASCII letters, compared case-insensitively.
// xy uses the same layout and bounds as kb_rank. Buffers must not overlap.
// Returns 1 on a valid trial, including no match or absent target. Returns 0
// on failure, clearing a non-null out. No words or touch points are retained.
int kb_diagnose(const float* xy, int count, const char* prefix,
                const char* target, kb_diagnostic* out);

#ifdef __cplusplus
}
#endif
#endif
