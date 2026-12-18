// SPDX-License-Identifier: Apache-2.0
#include "mobile_personal.h"
#include "swipe.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

int main() {
    const float path[] = {.5f,.5f, 7.5f,.5f, 5.f,2.5f, 8.5f,.5f, 3.5f,.5f, 1.f,1.5f};
    char baseline[256]{};
    const int original = kb_rank_filtered(path,6,"",nullptr,baseline,256);
    auto rank = [&](const std::string& entries, const char* veto = nullptr) {
        char out[257];
        std::memset(out,'X',sizeof(out));
        int n = kb_rank_mobile_personal(path,6,"",veto,out,256,entries.data(),int(entries.size()));
        assert(n >= 0 && n <= 3 && out[256] == 'X' && std::memchr(out,0,256));
        return std::make_pair(n,std::string(out));
    };
    assert(rank("") == std::make_pair(original,std::string(baseline)));
    assert(rank("Qivora").second.find("Qivora") == 0);
    assert(rank("Qivora","qivora") == rank(""));
    assert(rank("") == std::make_pair(original,std::string(baseline))); // no retained state
    for (auto bad : {"Qivora\n", "\nQivora", "Qivora\n\nTest", "Qivora\nqIVORA", "Qivora\nfoo!", "a", "aaaa", "éa",
                     "abcdefghijklmnopqrstuvwxyz"}) {
        assert(rank(bad) == std::make_pair(0,std::string{}));
    }
    assert(rank(std::string("Qivora\0Test",11)).first == 0);
    std::string full = "Qivora";
    for (int i=0; i<31; ++i) {
        full += '\n';
        full += std::string(22,'x') + char('a'+i/26) + char('a'+i%26);
    }
    assert(rank(full).second.find("Qivora") == 0);
    assert(rank(full+"\nThird").first == 0);
    std::string max = "";
    for (int i=0; i<32; ++i) {
        if (i) max += '\n';
        max += std::string(22,'x') + char('a'+i/26) + char('a'+i%26);
    }
    assert(max.size() == 799);
    assert(rank(max).first > 0);
    assert(rank(max+"x").first == 0);
    char small[5] = {'X','X','X','X','X'};
    assert(kb_rank_mobile_personal(path,6,"",nullptr,small,4,"Qivora",6)==0 && small[0]==0 && small[4]=='X');
    assert(kb_rank_mobile_personal(path,6,"",nullptr,small,4,nullptr,6)==0);
    assert(kb_rank_mobile_personal(path,6,"",nullptr,small,4,"Qivora",-1)==0);
    std::cout << "Mobile personal adapter: parity, isolation, veto, malformed list, bounds and capacity PASS\n";
}
