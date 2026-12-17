// SPDX-License-Identifier: Apache-2.0
// Optional full sweep of ideal paths with an empty sentence prefix.
#include "english.inc"
#include "swipe.h"
#include "seeds.h"
#include <array>
#include <cctype>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

struct Counts { unsigned first=0,listed=0,total=0; };

int main() {
    using namespace std;
    const string rows[]{"qwertyuiop","asdfghjkl","zxcvbnm"};
    array<float,128> x{},y{};
    for (int i=0;i<3;++i) for (size_t j=0;j<rows[i].size();++j) {
        const auto c=rows[i][j];
        x[c]=float(j)+(11.f-float(rows[i].size()))/2;
        y[c]=float(i)+0.5f;
    }
    auto check=[&](const string& word, Counts& count) {
        if (word.size()<2) return;
        if (word.size()>24) throw runtime_error("unexpected spelling length");
        float path[48]{};
        int n=0;
        for (unsigned char ch:word) {
            const int letter=tolower(ch);
            if (letter<'a' || letter>'z') throw runtime_error("invalid letter");
            path[2*n]=x[letter];
            path[2*n+1]=y[letter];
            ++n;
        }
        char result[256]{};
        kb_rank(path,n,"",result,sizeof(result));
        const string ranked(result);
        ++count.total;
        count.first+=word==ranked.substr(0,ranked.find('\n'));
        count.listed+=("\n"+ranked+"\n").find("\n"+word+"\n")!=string::npos;
    };
    Counts levels[4]{},all{};
    for (auto group:{seeds::frequent,seeds::common,seeds::occasional}) {
        istringstream input(group);
        for (string word;input>>word;) check(word,levels[3]);
    }
    for (auto group:swipelab::english::chunks) {
        istringstream input(group);
        for (string s;input>>s;) {
            if (s[0]<'0' || s[0]>'2') throw runtime_error("invalid tier");
            check(s.substr(1),levels[s[0]-'0']);
        }
    }
    for (auto t:levels) {
        all.total+=t.total; all.first+=t.first; all.listed+=t.listed;
        cout<<t.total<<" words, top 1 "<<t.first<<", top 3 "<<t.listed<<'\n';
    }
    cout<<"Total "<<all.total<<", top 1 "<<all.first<<", top 3 "<<all.listed<<'\n';
    return all.total==swipelab::english::count+443 ? 0 : 1;
}
