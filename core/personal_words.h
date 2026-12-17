// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace swipelab {

// One editor thread, one field. Only add words from a deliberate Add action.
// The host must reset on blur, consent withdrawal or a change of field and
// discard any old suggestions. No file I/O, automatic learning or persistence.
class PersonalWords {
public:
    enum class Field { Unknown, Sensitive, Ordinary };
    static constexpr std::size_t capacity = 32;
    static constexpr std::size_t maxLength = 24;

    PersonalWords() = default;
    PersonalWords(const PersonalWords&) = delete;
    PersonalWords& operator=(const PersonalWords&) = delete;
    ~PersonalWords() { reset(); }

    void beginField(bool optedIn, Field field) noexcept {
        reset();
        enabled_ = optedIn && field == Field::Ordinary;
    }

    void reset() noexcept {
        enabled_ = false;
        for (auto& entry : entries_) entry.clear();
    }

    // Never silently evict a deliberate addition. Reject single-key paths,
    // including repeated copies of one letter, because they cannot be swiped.
    bool add(std::string_view spelling) noexcept {
        if (!enabled_ || spelling.size() < 2 || spelling.size() > maxLength) return false;
        bool moves = false;
        for (char c : spelling) {
            if (lower(c) < 'a' || lower(c) > 'z') return false;
            if (lower(c) != lower(spelling.front())) moves = true;
        }
        if (!moves) return false;
        Entry* available = nullptr;
        for (auto& entry : entries_) {
            if (entry.matches(spelling)) return false;
            if (!entry.size && !available) available = &entry;
        }
        if (!available) return false;
        spelling.copy(available->letters.data(), spelling.size());
        available->size = spelling.size();
        return true;
    }

    bool remove(std::string_view spelling) noexcept {
        if (!enabled_ || spelling.empty() || spelling.size() > maxLength) return false;
        for (auto& entry : entries_) {
            if (entry.matches(spelling)) {
                entry.clear();
                return true;
            }
        }
        return false;
    }

    // The view borrows the original spelling, including case. The visitor
    // must not modify the collection or retain the view after ranking.
    template<class Visitor>
    void each(Visitor&& visit) const {
        if (!enabled_) return;
        for (const auto& entry : entries_)
            if (entry.size) visit(std::string_view(entry.letters.data(),entry.size));
    }

private:
    static char lower(char c) noexcept {
        return c >= 'A' && c <= 'Z' ? char(c + ('a'-'A')) : c;
    }

    struct Entry {
        std::array<char,maxLength> letters{};
        std::size_t size = 0;

        bool matches(std::string_view word) const noexcept {
            if (size != word.size()) return false;
            for (std::size_t i = 0; i < size; ++i)
                if (lower(letters[i]) != lower(word[i])) return false;
            return true;
        }

        void clear() noexcept {
            // Overwrite our storage. The caller manages its own buffers.
            volatile char* dst = letters.data();
            for (std::size_t i = 0; i < size; ++i) dst[i] = 0;
            size = 0;
        }
    };

    std::array<Entry,capacity> entries_{};
    bool enabled_ = false;
};

} // namespace swipelab

// Optional C++ entry point with the buffer and veto contract of kb_rank_filtered.
// The host keeps the field and the vocabulary alive for the duration of this call.
int kb_rank_personal(const float* xy, int count, const char* context, const char* blocked,
                     char* out, int capacity, const swipelab::PersonalWords& words);
