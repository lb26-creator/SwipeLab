// SPDX-License-Identifier: Apache-2.0
// Diagnostic pairs authored before running the combined model. Each target
// is presented once ahead and once behind. No phrases are learned here.
#include "rerank.h"
#include <iostream>
#include <cstdlib>

struct Case { const char *prefix, *target, *foil; };
int main() {
    const Case cases[] = {
        {"Can we borrow some ", "money", "mother"},
        {"I finally phoned my ", "mother", "money"},
        {"She invested her ", "money", "mother"},
        {"I really miss my ", "mother", "money"},
        {"They paid the ", "rent", "rest"},
        {"You deserve a ", "rest", "rent"},
        {"Please reply to his ", "email", "meal"},
        {"We cooked a ", "meal", "email"},
        {"Could you refill my ", "water", "watch"},
        {"I just checked my ", "watch", "water"},
        {"They parked the ", "car", "cat"},
        {"He fed the ", "cat", "car"},
        {"My parents ", "are", "is"},
        {"The proposal ", "is", "are"},
        {"He rarely ", "does", "do"},
        {"We probably ", "do", "does"},
        {"Those clients ", "have", "has"},
        {"She still ", "has", "have"},
        {"They should ", "call", "called"},
        {"They already ", "called", "call"},
        {"We saw an ", "owl", "wolf"},
        {"We saw a ", "wolf", "owl"},
        {"Yesterday we ", "went", "go"},
        {"Tomorrow we will ", "go", "went"}
    };
    int correct=0, fixes=0, losses=0;
    for (auto row : cases) for (int behind : {0,1}) {
        kb_candidate list[]={{row.target,behind?.12f:0.f},{row.foil,behind?0.f:.12f}};
        kb_result result[2]{};
        if (kb_rerank(list,2,row.prefix,result,2)!=2) return EXIT_FAILURE;
        const bool ok=result[0].source_index==0;
        correct+=ok;
        fixes+=behind && ok;
        losses+=!behind && !ok;
        std::cout<<row.prefix<<row.target<<" "<<behind<<" "<<ok<<"\n";
    }
    std::cout<<"Correct "<<correct<<"/"<<2*std::size(cases)
             <<", fixes vs host "<<fixes<<", losses "<<losses<<"\n";
}
