// SPDX-License-Identifier: Apache-2.0
#include "semantic.h"
#include <iostream>

int main() {
    using namespace swipelab;
    struct Case { Text prefix, preferred, unrelated; };
    constexpr Case cases[] = {
        {"Could you deposit our ", "cash", "client"},
        {"She borrowed her remaining ", "money", "mother"},
        {"You wasted some ", "time", "friend"},
        {"They visited their younger ", "sister", "savings"},
        {"WE PRINTED THE FINAL ", "proposal", "flowers"},
        {"He's eating ", "breakfast", "report"},
        {"Sing your favorite ", "song", "movie"},
        {"We streamed a ", "film", "garden"},
        {"We streamed a ", "podcast", "truck"},
        {"She watered those ", "plants", "letters"},
        {"Flex your ", "arms", "armchair"},
        {"He parked his new ", "car", "care"},
        {"Their sales ", "doubled", "garden"},
        {"The temperature ", "fell", "film"}
    };
    for (auto sample : cases) {
        const auto h = preceding(sample.prefix);
        const auto frame = semanticFrame(h);
        const auto score = semanticBoost(h,sample.preferred);
        if (!frame.active() || !(score > 0.f && score <= 0.55f) ||
            semanticBoost(frame,sample.preferred) != score ||
            semanticBoost(h,sample.unrelated) != 0.f) {
            std::cerr << "Unexpected selectional preference after " << sample.prefix << '\n';
            return 1;
        }
    }
    for (Text prefix : {"", "unspecified ", "recall our ", "I called. Their ",
                        "borrow! Our ", "he drove\nhis ", "we visited with their ",
                        "she printed the very last ", "please read and then ",
                        "he sang my my ", "our revenue the ", "they cooked? "}) {
        if (semanticFrame(preceding(prefix)).active()) {
            std::cerr << "Unexpected semantic cue after " << prefix << '\n';
            return 1;
        }
    }
    const auto frame = semanticFrame(preceding("visit your "));
    for (Text word : {"", "other", "moth", "mothers", "mother father", "Mother", u8"mère"})
        if (semanticBoost(frame,word) != 0.f) return 1;
    std::cout << "Semantic class, boundary and exact-token tests passed.\n";
}
