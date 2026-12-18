// SPDX-License-Identifier: Apache-2.0
#include "mobile_personal.h"
#include "personal_words.h"
#include "swipe.h"

extern "C" int kb_rank_mobile_personal(const float* xy, int count, const char* context,
                                       const char* blocked, char* out, int capacity,
                                       const char* entries, int length) {
    if (!out || capacity <= 0) return 0;
    out[0] = 0;
    if (length == 0) return kb_rank_filtered(xy,count,context,blocked,out,capacity);
    using Words = swipelab::PersonalWords;
    if (!entries || length < 0 || length > int(Words::capacity*(Words::maxLength+1)-1)) return 0;
    Words words;
    words.beginField(true, Words::Field::Ordinary);
    std::string_view remaining(entries,static_cast<std::size_t>(length));
    while (true) {
        auto end = remaining.find('\n');
        if (!words.add(remaining.substr(0,end))) return 0;
        if (end == std::string_view::npos) break;
        remaining.remove_prefix(end+1);
    }
    return kb_rank_personal(xy,count,context,blocked,out,capacity,words);
}
