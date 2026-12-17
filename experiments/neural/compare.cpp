// SPDX-License-Identifier: Apache-2.0
#include "predictor.h"
#include "rerank.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <set>
#include <utility>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void parity() {
    using neural::Predictor;
    for (std::size_t i=1; i<std::size(neural::data::inputs); ++i) {
        const auto* offsets = neural::data::offsets;
        const auto p = offsets[i];
        require(neural::lookup(std::string_view(neural::data::words+p, offsets[i+1]-p))==i,
                "word pool lookup");
    }
    std::ifstream file("build/neural/parity.tsv");
    std::string prefix, target, value;
    int n=0;
    float maxError=0;
    while (std::getline(file,prefix,'\t') && std::getline(file,target,'\t') && std::getline(file,value)) {
        const Predictor p(prefix);
        const auto err=std::abs(std::stof(value)-p.logit(target));
        require(err<.0001f,"Python vs C++ quantized logit mismatch");
        maxError=std::max(maxError,err);
        require(p.boost(target)>=0 && p.boost(target)<=.42f, "outside boost range");
        require(p.boost("123456")==0 && Predictor("").boost(target)==0, "unknown evidence");
        require(Predictor(prefix+".").boost(target)==0, "sentence reset");
        require(Predictor("other. "+prefix).logit(target)==p.logit(target),"context leak");
        ++n;
    }
    require(n==256,"parity probes incomplete");
    std::cout<<"Parity "<<n<<" probes, max absolute error "<<maxError<<"\n";
}

struct Counts {
    int correct=0, fixes=0, losses=0;
    void add(bool right, bool baseline) {
        correct+=right;
        fixes+=right && !baseline;
        losses+=!right && baseline;
    }
    void show(const char* name) const {
        std::cout<<name<<" correct "<<correct<<", fixes "<<fixes<<", losses "<<losses<<"\n";
    }
};
}

// Apply to both models so the expanded training comparison uses the same
// paired prompts. Always retain the unfiltered totals as diagnostics.
void evaluate(const std::string& extra) {
    std::ifstream file("tests/lm_blind.tsv");
    std::string prefix, target, foil;
    std::set<std::pair<std::string,std::string>> exclude;
    if (!extra.empty()) {
        while (std::getline(file,prefix,'\t') && std::getline(file,target,'\t') && std::getline(file,foil)) {
            if (!foil.empty() && foil.back()=='\r') foil.pop_back();
            std::string phrase=" ";
            for (char c:prefix+" "+target) {
                if (c>='A' && c<='Z') c=char(c+32);
                if (c>='a' && c<='z') phrase+=c;
                else if (phrase.back()!=' ') phrase+=' ';
            }
            if (extra.find(phrase+" ")!=std::string::npos) {
                exclude.emplace(target,foil);
                exclude.emplace(foil,target);
            }
        }
        file.clear();
        file.seekg(0);
    }
    int trials=0, baseline=0, covered=0, prompts=0;
    Counts neuralOnly, combined;
    while (std::getline(file,prefix,'\t') && std::getline(file,target,'\t') && std::getline(file,foil)) {
        if (!foil.empty() && foil.back()=='\r') foil.pop_back();
        require(!target.empty() && !foil.empty() && target!=foil && foil.find('\t')==std::string::npos,
                "invalid contrast");
        ++prompts;
        if (exclude.count({target,foil})) continue;
        neural::Predictor net(prefix);
        covered += neural::lookup(foil) && neural::lookup(target);
        for (int behind:{0,1}) {
            kb_candidate list[]={{target.c_str(),0.f},{foil.c_str(),0.f}};
            if (behind) std::swap(list[0],list[1]);
            list[1].cost=.12f;
            kb_result result[2]{};
            require(kb_rerank(list,2,prefix.c_str(),result,2)==2, "baseline ranker failed");
            float base[2]={};
            for (auto r:result) base[r.source_index]=r.context_boost;
            const bool right=result[0].source_index==behind;
            baseline+=right;
            const auto a=net.boost(list[0].word), b=net.boost(list[1].word);
            auto wins=[&](float first,float second) {
                return int(list[1].cost-second < list[0].cost-first)==behind;
            };
            neuralOnly.add(wins(a,b),right);
            combined.add(wins(std::max(base[0],a),std::max(base[1],b)),right);
            ++trials;
        }
    }
    require(prompts==80,"expected 80 paired prompts");
    std::cout<<trials<<" decisions, both candidates known to neural in "<<covered<<" of "<<trials/2<<" prompts\n";
    std::cout<<"kb_rerank correct "<<baseline<<"\n";
    neuralOnly.show("Neural only");
    combined.show("Higher of neural and kb_rerank bonus per word");
}

int main(int argc, char** argv) {
    require(argc<=2,"optional argument is the extra corpus for overlap filtering");
    parity();
    evaluate("");
    if (argc==2) {
        std::ifstream file(argv[1]);
        std::string text;
        for (std::string line;std::getline(file,line);) {
            if (!line.empty() && line.back()=='\r') line.pop_back();
            text+=" "+line+" \n";
        }
        require(!text.empty(),"missing extra corpus");
        std::cout<<"Excluding extra corpus overlaps and reverse prompts\n";
        evaluate(text);
    }
}
