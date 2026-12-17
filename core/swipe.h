// SPDX-License-Identifier: Apache-2.0
#ifndef SWIPELAB_SWIPE_H
#define SWIPELAB_SWIPE_H

#ifdef __cplusplus
extern "C" {
#endif

// Optional background warmup of the immutable bundled dictionary. Uses no
// editor data. Safe to race with ranking. Returns one on success, zero on error.
int kb_prepare(void);

// xy is an array of 2 * count floats. Pass 2..1024 (x,y) pairs, in key
// widths and row heights. Q=(0.5,0.5), A=(1,1.5), Z=(2,2.5).
// context: zero-terminated UTF-8 preceding the cursor, or NULL.
// Returns 0..3. Output: zero-terminated, newline-separated ASCII candidates,
// no partial words or trailing newline. A 256-byte buffer is sufficient.
// All buffers are caller-owned and non-overlapping. No state is retained.
int kb_rank(const float *xy, int count, const char *context,
            char *out, int capacity);

// Optional per-request veto list. One ASCII word per line, case-insensitive.
// The caller decides how long these preferences last. NULL means none.
int kb_rank_filtered(const float *xy, int count, const char *context,
                     const char *blocked, char *out, int capacity);

#ifdef __cplusplus
}
#endif
#endif
