// SPDX-License-Identifier: Apache-2.0
#include "lexicon.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char** argv) {
    assert(argc == 2);
    std::ifstream input(argv[1], std::ios::binary);
    assert(input);
    std::string bytes((std::istreambuf_iterator<char>(input)), {});
    swipelab::Lexicon lex;
    assert(lex.open(bytes) && lex.size() == 100000);
    assert(lex.at(lex.size()).word.empty() && lex.find("").word.empty());
    assert(lex.find("zzzzzzzz").word.empty() && lex.endpoints('A', 'b').end == 0);
    std::size_t maxBucket = 0, total = 0;
    for (char a = 'a'; a <= 'z'; ++a) {
        for (char b = 'a'; b <= 'z'; ++b) {
            auto range = lex.endpoints(a, b);
            assert(range.begin == total);
            if (range.end - range.begin > maxBucket) maxBucket = range.end - range.begin;
            for (auto i = range.begin; i < range.end; ++i) {
                auto item = lex.at(i);
                assert(item.word.front() == a && item.word.back() == b);
                assert(item.word.size() == 8);
                unsigned n = 0;
                for (char c : item.word) n = n * 26 + (c - 'a');
                assert(lex.find(item.word).word == item.word);
                assert(lex.find(item.word).prior == n % 256);
                ++total;
            }
        }
    }
    assert(total == lex.size());
    std::cout << total << " synthetic entries, " << bytes.size()
              << " bytes, largest endpoint bucket " << maxBucket << "\n";

    auto reject = [&](std::string_view bad) {
        assert(!lex.open(bad));
        assert(!lex.size() && lex.at(0).word.empty() && lex.find("aa").word.empty());
    };
    reject({});
    reject(std::string_view(bytes).substr(0, bytes.size() - 1));
    reject(bytes + "a");
    constexpr int offsets = 8 + 4 * 677;
    constexpr int firstWord = offsets + 4 * 100001 + 1;
    for (std::size_t pos : {0, 7, 8, 15, offsets, offsets + 7, firstWord, firstWord + 3}) {
        auto bad = bytes;
        bad[pos] = char(255);
        reject(bad);
    }
    // Duplicate sorted entries with the same endpoints.
    auto duplicate = bytes;
    duplicate.replace(firstWord + 9, 8, bytes, firstWord, 8);
    reject(duplicate);
}
