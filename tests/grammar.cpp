// SPDX-License-Identifier: Apache-2.0
#include "grammar.h"
#include <cstdlib>
#include <iostream>

namespace {
using swipelab::Text;
int checks = 0;
void check(Text prefix, Text word, bool expected) {
    const float value = swipelab::grammarBoost(swipelab::preceding(prefix), word);
    if (!(value >= 0.f && value <= 0.28f) || (value > 0.f) != expected) {
        std::cerr << "Unexpected grammar score " << value << " for [" << prefix
                  << "] + [" << word << "]\n";
        std::exit(1);
    }
    ++checks;
}
}

int main() {
    for (Text prefix : {"She ", "HE NEVER ", "It usually ", "Although she "}) {
        for (Text word : {"is", "has", "does"}) check(prefix, word, true);
        for (Text word : {"are", "have", "do", "am"}) check(prefix, word, false);
    }
    for (Text prefix : {"We ", "you ", "they still ", "Because they often "}) {
        for (Text word : {"are", "have", "do"}) check(prefix, word, true);
        for (Text word : {"is", "has", "does", "am"}) check(prefix, word, false);
    }
    check("I already ", "am", true);
    check("I ", "are", false);
    for (Text prefix : {"It could ", "They might not ", "Should she ", "Can we really "}) {
        check(prefix, "be", true);
        check(prefix, "is", false);
        check(prefix, "are", false);
    }
    check("Does she ", "have", true);
    check("Does she ", "has", false);
    check("Did he ", "be", false);
    check("Without ", "him", true);
    check("Without ", "he", false);
    check("I heard from ", "them", true);
    check("I heard from ", "they", false);
    for (Text prefix : {"", "it. ", "she? ", "he! ", "it\n", "With it ", "Is he ",
                        "she not ", "He and she ", "He and she often ", "Arbitrary name "})
        check(prefix, "is", false);
    check("If she ", "was", false);
    check("If she ", "were", false);
    check("She ", "business", false);
    check("She ", "", false);
    check("She ", u8"東京", false);
    std::cout << checks << " grammar checks passed.\n";
}
