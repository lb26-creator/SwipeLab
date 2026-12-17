// SPDX-License-Identifier: Apache-2.0
#include "language_model.h"
#include "rerank.h"
#include "lm_overlap.h"
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" int baseline_rerank(const kb_candidate*, int, const char*, kb_result*, int);
namespace {
struct Trial { std::string prefix, target, foil; };
struct Totals {
    int count=0, first=0, second=0, fixes=0, losses=0, changed=0;
    void add(bool a, bool b, bool diff) {
        ++count;
        first+=a; second+=b; fixes+=!a && b; losses+=a && !b; changed+=diff;
    }
    void print(const char* name) const {
        std::cout<<name<<" n="<<count<<" control="<<first<<" LM="<<second
                 <<" fixes="<<fixes<<" losses="<<losses<<" score changes="<<changed<<"\n";
    }
};
}
void compare(const char* path,std::size_t expected) {
    std::ifstream file(path);
    std::vector<Trial> trials;
    for (std::string line;std::getline(file,line);) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        std::istringstream fields(line);
        Trial t;
        if (!std::getline(fields,t.prefix,'\t') || !std::getline(fields,t.target,'\t') ||
            !std::getline(fields,t.foil) || t.foil.find('\t')!=std::string::npos ||
            t.target.empty() || t.foil.empty() || t.target==t.foil)
            throw std::runtime_error("invalid holdout");
        trials.push_back(t);
    }
    if (trials.size()!=expected) throw std::runtime_error("incomplete holdout");
    std::set<std::string> seed;
    for (auto words:{seeds::frequent,seeds::common,seeds::occasional}) {
        std::istringstream in(words);
        for (std::string w;in>>w;) if (w.size()>1) seed.insert(w);
    }
    TrainingText training;
    std::set<std::pair<std::string,std::string>> overlaps;
    for (const auto& t:trials) if (training.contains(t.prefix,t.target)) {
        overlaps.emplace(t.target,t.foil);
        overlaps.emplace(t.foil,t.target);
    }
    int known=0, supported=0;
    for (const auto& t:trials) {
        known+=swipelab::lm::id(t.target)!=0;
        supported+=seed.count(t.target);
    }
    std::cout<<path<<" "<<expected<<" targets: "<<known<<" in LM, "<<supported<<" in original gesture dictionary\n";
    for (float gap:{.12f,.04f,.25f}) {
        Totals all, distant, supportedBoth, filtered, filteredDistant;
        for (const auto& t:trials) {
            const swipelab::lm::Window window(t.prefix);
            bool shared=false;
            for (const auto& other:trials) {
                if (t.target!=other.foil || t.foil!=other.target) continue;
                const swipelab::lm::Window o(other.prefix);
                if (window.size()>=3 && window.recent(0)==o.recent(0) &&
                    window.recent(1)==o.recent(1) && window.recent(2)==o.recent(2))
                    shared=true;
            }
            for (int behind:{0,1}) {
                kb_candidate list[]={{t.target.c_str(),0.f},{t.foil.c_str(),0.f}};
                if (behind) std::swap(list[0],list[1]);
                list[1].cost=gap;
                kb_result a[2]{}, b[2]{};
                if (baseline_rerank(list,2,t.prefix.c_str(),a,2)!=2 ||
                    kb_rerank(list,2,t.prefix.c_str(),b,2)!=2)
                    throw std::runtime_error("invalid result");
                const bool x=a[0].source_index==behind,y=b[0].source_index==behind;
                const bool diff=x!=y || a[0].context_boost!=b[0].context_boost ||
                                      a[1].context_boost!=b[1].context_boost;
                all.add(x,y,diff);
                if (!overlaps.count({t.target,t.foil})) {
                    filtered.add(x,y,diff);
                    if (shared) filteredDistant.add(x,y,diff);
                }
                if (shared) distant.add(x,y,diff);
                if (seed.count(t.target) && seed.count(t.foil)) supportedBoth.add(x,y,diff);
            }
        }
        std::cout<<"Cost gap "<<gap<<"\n";
        all.print("All");
        distant.print("Shared last three");
        filtered.print("Excluding overlap pairs");
        filteredDistant.print("Shared last three excluding overlap pairs");
        supportedBoth.print("Both in original swipe vocabulary");
    }
}

int main() {
    compare("tests/lm_holdout.tsv",138);
    compare("tests/lm_blind.tsv",80);
}
