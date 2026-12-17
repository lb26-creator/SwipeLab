// SPDX-License-Identifier: Apache-2.0
// Black-box safety checks. Build with -pthread core/rerank.cpp core/swipe.cpp.
// These synthetic requests test contracts, not prediction accuracy.
#include "rerank.h"
#include "swipe.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <limits>
#include <random>
#include <string>
#include <thread>

namespace {
using Results = std::array<kb_result, 64>;
constexpr kb_result sentinel{-77, -42.f, -13.f};

void require(bool ok, const char* message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        std::abort();
    }
}

bool equal(kb_result a, kb_result b) {
    return a.source_index == b.source_index && a.adjusted_cost == b.adjusted_cost &&
           a.context_boost == b.context_boost;
}

Results rank(const kb_candidate* words, int n, const char* prefix) {
    Results out;
    out.fill(sentinel);
    require(kb_rerank(words, n, prefix, out.data(), n) == n, "full shortlist");
    std::array<bool, 64> seen{};
    for (int i = 0; i < n; ++i) {
        const auto item = out[i];
        const int s = item.source_index;
        require(s >= 0 && s < n && !seen[s], "only supplied indices, each exactly once");
        seen[s] = true;
        require(item.context_boost >= 0.f && item.context_boost <= 1.61f,
                "bounded context influence");
        require(prefix || item.context_boost == 0.f, "NULL must disable context");
        require(std::isfinite(item.adjusted_cost) &&
                    item.adjusted_cost == words[s].cost - item.context_boost,
                "no hidden score changes");
        if (i) {
            const auto prev = out[i - 1];
            require(prev.adjusted_cost < item.adjusted_cost ||
                        (prev.adjusted_cost == item.adjusted_cost && prev.source_index < s),
                    "ascending scores and stable ties");
        }
    }
    for (int i = n; i < 64; ++i) require(equal(out[i], sentinel), "output boundary");
    return out;
}

void rejection() {
    const std::string badPrefix = std::string("\xed\xa0\x80") + std::string(512, 'x');
    auto reject = [](kb_candidate last, const char* prefix) {
        const kb_candidate words[] = {{"first", 0.f}, last};
        Results out;
        out.fill(sentinel);
        require(kb_rerank(words, 2, prefix, out.data(), 1) == 0, "invalid input accepted");
        for (auto item : out) require(equal(item, sentinel), "partial write on failure");
    };
    reject({"tail", 1.f}, badPrefix.c_str());
    for (auto malformed : {"\xff", "\xe0\x80\x80", "\xc2", "\xf4\x90\x80\x80"}) {
        reject({"tail", 1.f}, malformed);
        reject({malformed, 1.f}, "a valid prefix ");
    }
    reject({"tail", std::numeric_limits<float>::quiet_NaN()}, nullptr);
    reject({"tail", -1.f}, "go ");
    reject({nullptr, 1.f}, "");
}

void veto() {
    // T-E-S-T in the public QWERTY coordinate system. Veto every returned
    // candidate, including the leader, then remove the veto on the next call.
    const float xy[] = {4.5f, .5f, 2.5f, .5f, 2.f, 1.5f, 4.5f, .5f};
    const char* prefix = "run a ";
    char before[256]{}, after[256]{}, replay[256]{};
    int n = kb_rank(xy, 4, prefix, before, 256);
    require(n >= 1 && n <= 3, "veto needs a real gesture candidate");
    auto upper = [](std::string s) {
        for (char& c : s) if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
        return s;
    };
    const auto blocked = upper(before);
    int m = kb_rank_filtered(xy, 4, prefix, blocked.c_str(), after, 256);
    require(m >= 0 && m <= 3 && (m != 0 || !after[0]), "invalid filtered output");
    const auto lines = "\n" + blocked + "\n";
    const auto remaining = upper(after);
    std::size_t start = 0;
    for (int i = 0; i < m; ++i) {
        const auto end = remaining.find('\n', start);
        const auto word = remaining.substr(start, end - start);
        require(!word.empty() && (end == std::string::npos) == (i + 1 == m),
                "filtered output format");
        require(lines.find("\n" + word + "\n") == std::string::npos, "veto bypass");
        if (end != std::string::npos) start = end + 1;
    }
    require(kb_rank(xy, 4, prefix, replay, 256) == n && std::string(before) == replay,
            "veto or history leaked across gestures");
}

constexpr const char* contexts[] = {nullptr, "", "please call my ", "we need to ",
                                   "before. After ", "take the ", u8"東京 🙂 ", "I am "};
constexpr const char* pool[] = {"a", "an", "the", "go", "go", "to", "home", "today", "office",
                                "park", "mother", "test", "run", "that", "send", "is", "very",
                                "happy", "with", "are", "for", "there", "you", u8"été", "X7"};

void stress(unsigned seed) {
    std::mt19937 random(seed);
    std::array<kb_candidate, 64> words{};
    for (int trial = 0; trial < 512; ++trial) {
        const int n = 1 + int(random() % 64);
        const auto prefix = contexts[random() % std::size(contexts)];
        for (auto& w : words) w = {pool[random() % std::size(pool)], float(random() % 50) / 32.f};
        if (trial % 4 == 0) {
            for (auto& w : words) w.cost += 1.62f;
            words[n - 1].cost = 0.f;
        }
        auto full = rank(words.data(), n, prefix);
        if (trial % 4 == 0) require(full[0].source_index == n - 1, "strong host lead flipped");
        // Interleave a different request and vary capacity on replay.
        rank(words.data(), n, prefix ? nullptr : "another sentence ");
        Results display;
        display.fill(sentinel);
        const int cap = 1 + int(random() % 64);
        const int shown = kb_rerank(words.data(), n, prefix, display.data(), cap);
        require(shown == std::min(n, cap), "display size");
        for (int i = 0; i < 64; ++i)
            require(equal(display[i], i < shown ? full[i] : sentinel), "nondeterministic replay");
    }
}
} // namespace

int main() {
    rejection();
    const kb_candidate sample[] = {{"the", 0.f}, {"to", 0.f}, {"mother", .1f}, {"is", .05f}};
    std::array<Results, std::size(contexts)> reference{};
    bool active = false;
    for (std::size_t i = 0; i < reference.size(); ++i) {
        reference[i] = rank(sample, 4, contexts[i]);
        for (int j = 0; j < 4; ++j) active |= reference[i][j].context_boost > 0;
    }
    require(active, "context controls never activated");
    std::array<std::thread, 4> workers;
    std::atomic<bool> start{false};
    for (unsigned id = 0; id < workers.size(); ++id) {
        workers[id] = std::thread([&, id] {
            while (!start.load()) std::this_thread::yield();
            veto();
            stress(0xc0ffeeu + id);
            for (unsigned j = 0; j < 128; ++j) {
                const auto i = (j + id) % reference.size();
                auto now = rank(sample, 4, contexts[i]);
                require(std::equal(now.begin(), now.end(), reference[i].begin(), equal),
                        "cross-caller contamination");
            }
        });
    }
    start.store(true);
    for (auto& worker : workers) worker.join();
    std::cout << "Public API safety passed (2048 randomized shortlists, 4 threads).\n";
}
