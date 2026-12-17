// SPDX-License-Identifier: Apache-2.0
#include "language_model.h"
#include <cassert>
#include <iostream>

int main() {
    using namespace swipelab::lm;
    using namespace swipelab::lm::weights;
    static_assert(std::size(starts)==std::size(offsets));
    assert(offsets[0]==0 && starts[0]==0);
    assert(offsets[std::size(offsets)-1]+1u==sizeof(pool));
    assert(starts[std::size(starts)-1]==std::size(topics));
    for (std::size_t i=1;i<std::size(offsets);++i) {
        assert(offsets[i]>offsets[i-1] && offsets[i]<sizeof(pool));
        assert(id({pool+offsets[i-1],std::size_t(offsets[i]-offsets[i-1])})==i);
        assert(starts[i]>=starts[i-1] && starts[i]<=std::size(topics));
        for (int j=starts[i-1]+1;j<starts[i];++j) assert(topics[j-1]<topics[j]);
    }
    Key previous=0;
    for (const auto entry:entries) {
        assert((entry>>8)>previous && (entry&255));
        previous=entry>>8;
        const Id a=(entry>>32)&4095,b=(entry>>20)&4095,c=(entry>>8)&4095;
        const unsigned kind=unsigned(entry>>44);
        assert(kind<=2 && (a!=0)==(kind==1) && b && c);
        assert(std::max({a,b,c})<std::size(offsets));
        Row row;
        row.select(kind,a,b);
        assert(row.score(c)==float(entry&255)/255.f);
    }
    assert(!id("") && !id("1234") && !id("two words"));
    std::cout<<std::size(entries)<<" packed LM scores round-tripped\n";
}
