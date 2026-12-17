// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace swipelab {

// Non-owning prototype. The immutable backing bytes must outlive every view.
class Lexicon {
public:
    struct Entry {
        std::string_view word;
        std::uint8_t prior;
    };
    struct Range {
        std::size_t begin, end;
    };

    // Fail closed even if an earlier pack was valid.
    bool open(std::string_view bytes) {
        *this = {};
        Lexicon next;
        next.bytes_ = bytes;
        if (!next.validate()) return false;
        *this = next;
        return true;
    }

    std::size_t size() const { return count_; }

    Range endpoints(char first, char last) const {
        if (!count_ || !letter(first) || !letter(last)) return {};
        const auto bucket = (first - 'a') * 26 + (last - 'a');
        return {start(bucket), start(bucket + 1)};
    }

    Entry at(std::size_t i) const {
        if (i >= count_) return {};
        const auto begin = offset(i);
        return {bytes_.substr(data_ + begin + 1, offset(i + 1) - begin - 1),
                static_cast<std::uint8_t>(bytes_[data_ + begin])};
    }

    Entry find(std::string_view word) const {
        if (word.size() < 2 || word.size() > 48) return {};
        auto range = endpoints(word.front(), word.back());
        while (range.begin < range.end) {
            const auto mid = (range.begin + range.end) / 2;
            const auto item = at(mid);
            if (item.word == word) return item;
            if (item.word < word) range.begin = mid + 1;
            else range.end = mid;
        }
        return {};
    }

private:
    static constexpr std::size_t buckets = 26 * 26;
    static constexpr std::size_t header = 8 + 4 * (buckets + 1);
    std::string_view bytes_;
    std::size_t count_ = 0, data_ = 0;

    static bool letter(char c) { return c >= 'a' && c <= 'z'; }

    std::uint32_t read(std::size_t pos) const {
        std::uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i)
            value |= std::uint32_t(static_cast<unsigned char>(bytes_[pos + i])) << (8 * i);
        return value;
    }
    std::size_t start(std::size_t b) const { return read(8 + 4 * b); }
    std::size_t offset(std::size_t i) const { return read(header + 4 * i); }

    bool validate() {
        if (bytes_.size() < header || bytes_.substr(0, 4) != "SLX1") return false;
        count_ = read(4);
        if (!count_ || count_ > 1000000 || start(0) || start(buckets) != count_)
            return false;
        data_ = header + 4 * (count_ + 1);
        if (bytes_.size() < data_ || offset(0) || offset(count_) != bytes_.size() - data_)
            return false;
        for (std::size_t b = 0; b < buckets; ++b) {
            const auto end = start(b + 1);
            if (end < start(b) || end > count_) return false;
            std::string_view prev;
            for (auto i = start(b); i < end; ++i) {
                const auto a = offset(i), z = offset(i + 1);
                if (z <= a || z > bytes_.size() - data_ || z - a < 3 || z - a > 49)
                    return false;
                const auto word = at(i).word;
                if (word.front() != char('a' + b / 26) || word.back() != char('a' + b % 26)
                    || prev >= word) return false;
                for (char c : word) if (!letter(c)) return false;
                prev = word;
            }
        }
        return true;
    }
};
} // namespace swipelab
