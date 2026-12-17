// SPDX-License-Identifier: Apache-2.0
#include "lm_window.h"

#include <cassert>
#include <initializer_list>
#include <limits>
#include <string>
#include <type_traits>

using swipelab::lm::Window;
static_assert(std::is_trivially_copyable_v<Window>);

static void check(std::string_view text, std::initializer_list<std::string_view> expected) {
    const Window window(text);
    assert(window.size() == expected.size());
    std::size_t i = 0;
    for (const auto word : expected) assert(window.recent(i++) == word);
    assert(window.recent(i).empty());
    assert(window.recent(std::numeric_limits<std::size_t>::max()).empty());
}

int main() {
    check({}, {});
    check("   \t ", {});
    check("Go", {"go"});
    check("  One  TWO\tThree   ", {"three", "two", "one"});
    check("a b c d e f g h i j", {"j", "i", "h", "g", "f", "e", "d", "c"});
    for (const char* end : {".", "!", "?", "\r", "\n", "\r\n"}) {
        check(std::string("past") + end + "  ", {});
        check(std::string("past") + end + " New idea", {"idea", "new"});
    }
    for (const char* token : {"isn't", "e-mail", "a.b", "name@domain", "3pm",
                              "a1", "up,", "#why", "na\xC3\xAFve", "\xFF" "abc"}) {
        check(std::string("past ") + token, {});
        check(std::string("past ") + token + " last", {"last"});
    }
    check(std::string_view("a\0cd ok", 7), {"ok"});
    check(std::string(256, 'B'), {std::string(256, 'b')});
    check(std::string(257, 'B'), {});
    check(std::string(260, 'X') + " ok", {"ok"});
    check(std::string(300, 'X') + " " + std::string(255, 'Y'), {std::string(255, 'y')});

    std::string source = "Original Text";
    Window a(source);
    source.assign(source.size(), 'x');
    const auto b = a;
    assert(a.recent(0).data() != b.recent(0).data());
    a = Window("replacement");
    assert(b.recent(0) == "text" && b.recent(1) == "original");
}
