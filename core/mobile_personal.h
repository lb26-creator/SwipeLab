// SPDX-License-Identifier: Apache-2.0
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
// One ephemeral request: newline-separated ASCII entries, with explicit byte
// length (0..799). Malformed lists return no candidates, never partial lists.
// The host must authorize the field and discard stale results before insertion.
int kb_rank_mobile_personal(const float* xy, int count, const char* context,
                            const char* blocked, char* out, int capacity,
                            const char* entries, int length);
#ifdef __cplusplus
}
#endif
