// SPDX-License-Identifier: Apache-2.0
#include "personal_words.h"
#include "swipe.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace {
using Words = swipelab::PersonalWords;
using Field = Words::Field;
static_assert(!std::is_copy_constructible_v<Words> && !std::is_move_constructible_v<Words>);
void require(bool ok, const char* label) {
    if (!ok) {
        std::cerr << "FAIL: " << label << '\n';
        std::exit(1);
    }
}

std::vector<std::string> spellings(const Words& words) {
    std::vector<std::string> result;
    words.each([&](std::string_view word) { result.emplace_back(word); });
    return result;
}

void membership() {
    Words words;
    require(!words.add("Qivora"), "default off");
    for (auto field : {Field::Ordinary, Field::Sensitive, Field::Unknown}) {
        words.beginField(true, Field::Ordinary);
        require(words.add("Qivora"), "explicit user entry");
        words.beginField(field != Field::Ordinary, field);
        require(spellings(words).empty() && !words.add("Qivora"), "opt-out or private field");
        words.beginField(true, Field::Ordinary);
        require(spellings(words).empty(), "entries cannot reappear");
    }
    for (auto bad : {"", "a", "bBB", "ab0", "two words", "re-entry", "it's",
                     "new\nline", "new\tline", "new\rline", u8"café", "\xFFz",
                     "abcdefghijklmnopqrstuvwxy"})
        require(!words.add(bad), "invalid spelling");
    require(!words.add(std::string_view("hi\0there",8)), "embedded NUL");
    std::string source = "Qu";
    require(words.add(source), "two letter minimum");
    source.assign("Xi");
    require(!words.add("qU") && spellings(words).front()=="Qu", "owned, case folded identity");
    require(!words.remove("q") && !words.remove("") && words.remove("QU") &&
            !words.remove("qu"), "remove only an exact spelling");
    require(words.add("abcdefghijklmnopqrstuvwx"), "maximum length");
    require(words.remove("abcdefghijklmnopqrstuvwx"), "remove maximum length");
    for (std::size_t i=0; i<Words::capacity; ++i) {
        std::string token = "Zb";
        token += char('a'+i/26);
        token += char('a'+i%26);
        require(words.add(token), "fill slots");
    }
    const auto full = spellings(words);
    require(full.size()==Words::capacity && !words.add("Qivora") && full==spellings(words),
            "overflow cannot evict");
    require(words.remove(full.front()) && !words.add(full.back()) && words.add("Qivora"),
            "check duplicates after holes and allow reuse");
    words.reset();
    require(spellings(words).empty() && !words.add("Qivora"), "reset clears consent");
}

void gesture() {
    // Q-I-V-O-R-A, using the recognizer's normalized key centers.
    const float path[]={.5f,.5f, 7.5f,.5f, 5.f,2.5f, 8.5f,.5f, 3.5f,.5f, 1.f,1.5f};
    char original[256]{};
    kb_rank_filtered(path,6,"",nullptr,original,256);
    Words words, second;
    words.beginField(true, Field::Ordinary);
    second.beginField(true, Field::Ordinary);
    auto rank = [&](const Words& session,const char* blocked=nullptr) {
        std::array<char,257> out;
        out.fill('X');
        int n=kb_rank_personal(path,6,"",blocked,out.data(),256,session);
        require(out.back()=='X' && std::find(out.begin(),out.end(),0)!=out.end(),"bounds");
        const std::string result(out.data());
        require(n<=3 && n==(result.empty()?0:1+std::count(result.begin(),result.end(),'\n')),
                "count and buffer agreement");
        return result;
    };
    require(rank(words)==original && words.add("Qivora"), "empty session matches public API");
    const std::string choice=rank(words);
    require(choice.substr(0,choice.find('\n'))=="Qivora", "custom gesture and original case");
    require(rank(second)==original && rank(words,"qIvOrA\r\n")==original,
            "isolated session and veto");
    require(rank(words,"Qivoran")==choice, "whole word veto");
    char small[6]={'X','X','X','X','X','X'};
    require(!kb_rank_personal(path,6,"",nullptr,small,5,words) &&
            small[0]==0 && small[5]=='X', "never truncate");
    require(!kb_rank_personal(nullptr,6,"",nullptr,small,5,words) &&
            !kb_rank_personal(path,6,"",nullptr,nullptr,0,words), "invalid requests");
    require(words.remove("qivora") && rank(words)==original, "withdrawal");
    require(words.add("Qivora"), "re-add");
    words.beginField(true, Field::Sensitive);
    require(rank(words)==original, "clear before sensitive field");
    words.beginField(true, Field::Ordinary);
    const float test[]={4.5f,.5f, 2.5f,.5f, 2.f,1.5f, 4.5f,.5f};
    require(words.add("Test"), "explicit duplicate of a public word");
    char out[256]{};
    kb_rank_personal(test,4,"",nullptr,out,256,words);
    std::string results="\n"+std::string(out)+"\n";
    for (auto& c:results) if (c>='A' && c<='Z') c=char(c+32);
    const auto first=results.find("\ntest\n");
    require(first!=std::string::npos && results.find("\ntest\n",first+1)==std::string::npos,
            "an existing word occupies just one slot");
}
}

int main() {
    membership();
    gesture();
    std::cout << "Personal words, field isolation, swipe and veto checks passed.\n";
}
