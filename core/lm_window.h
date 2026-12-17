// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace swipelab::lm {

// Only a contiguous suffix of complete ASCII words contributes evidence.
// Punctuation, newlines and unsupported spellings break the chain. In
// particular, don't turn the ends of contractions or hostnames into words.
class Window {
public:
    explicit Window(std::string_view prefix) noexcept {
        const bool clipped = prefix.size() > text_.size();
        if (clipped) prefix.remove_prefix(prefix.size() - text_.size());
        std::size_t end = prefix.size();
        while (count_ < spans_.size()) {
            while (end && gap(prefix[end - 1])) --end;
            if (!end) break;
            std::size_t begin = end;
            while (begin && letter(prefix[begin - 1])) --begin;
            // Don't infer a left boundary beyond the permitted byte window.
            if (begin == end || (begin ? !gap(prefix[begin - 1]) : clipped)) break;
            for (auto i = begin; i < end; ++i) {
                const auto c = prefix[i];
                text_[i] = c <= 'Z' ? char(c - 'A' + 'a') : c;
            }
            spans_[count_++] = {static_cast<std::uint16_t>(begin),
                                static_cast<std::uint16_t>(end - begin)};
            end = begin;
        }
    }

    std::size_t size() const noexcept { return count_; }

    // Views borrow this instance. Copies own their own characters and offsets.
    std::string_view recent(std::size_t offset) const noexcept {
        if (offset >= count_) return {};
        const auto span = spans_[offset];
        return {text_.data() + span.begin, span.length};
    }

private:
    static bool gap(char c) noexcept { return c == ' ' || c == '\t'; }
    static bool letter(char c) noexcept {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    struct Span { std::uint16_t begin, length; };
    std::array<char, 256> text_{};
    std::array<Span, 8> spans_{};
    std::size_t count_ = 0;
};
} // namespace swipelab::lm
