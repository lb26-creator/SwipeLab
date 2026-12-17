// SPDX-License-Identifier: Apache-2.0
// Compare the same swipe scorer with and without SWIPELAB_CONFIDENCE.
// Link the unguarded build with kb_rank_filtered renamed original_filtered
// and a distinct internal namespace. Keep the vocabulary identical.
#include "confidence.h"
#include "context.h"
#include "swipe.h"

#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" int original_filtered(const float*,int,const char*,const char*,char*,int);

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("context gate contract");
}
using Path = std::vector<float>;
Path trace(const std::string& word) {
    Path path;
    for (auto c:word) {
        int row=0;
        for (std::string_view keys:{"qwertyuiop","asdfghjkl","zxcvbnm"}) {
            const auto column=keys.find(c);
            if (column!=std::string_view::npos) {
                path.push_back(float(column)+.5f*(11.f-float(keys.size())));
                path.push_back(float(row)+.5f);
                break;
            }
            ++row;
        }
    }
    return path;
}
struct Comparison {
    int trials=0, fixes=0, losses=0, before=0, after=0;
    void compare(const Path& path, const std::string& prefix, const std::string& target) {
        auto first=[&](decltype(&kb_rank_filtered) fn) {
            char out[256]={};
            const int n=fn(path.data(),int(path.size()/2),prefix.c_str(),nullptr,out,256);
            check(n>=0 && n<=3);
            std::string result(out);
            result=result.substr(0,result.find('\n'));
            for (auto& c:result) c=swipelab::lower(c);
            return result==target;
        };
        bool a=first(original_filtered), b=first(kb_rank_filtered);
        ++trials;
        before+=a;
        after+=b;
        fixes+=!a && b;
        losses+=a && !b;
    }
    void show(const char* name) const {
        std::cout<<name<<" n="<<trials<<" first "<<before<<" -> "<<after
                 <<" fixes="<<fixes<<" losses="<<losses<<"\n";
    }
};
}

int main() {
    using swipelab::guardedBoost;
    for (float x:{-1.f,std::numeric_limits<float>::infinity(),
                  std::numeric_limits<float>::quiet_NaN()}) {
        check(guardedBoost(x,0,.4f)==0.f);
        check(guardedBoost(0,x,.4f)==0.f);
        check(guardedBoost(0,0,x)==0.f);
    }
    check(guardedBoost(0,0,1.61f)<1.61f);
    check(guardedBoost(.1f,.4f,.08f)==.08f);
    for (int m=0;m<=33;++m) for (int e=0;e<=16;++e) {
        float previous=0;
        for (int hint=0;hint<=161;++hint) {
            const float value=float(hint)*.01f;
            const float gated=guardedBoost(.05f*m,.5f*e,value);
            check(gated>=previous && gated<=value);
            previous=gated;
        }
    }

    // Stress adverse context by pairing every seed target with every
    // two- or three-word seed prefix, including unlikely combinations.
    // Matched checks use in-sample phrases to flag damage to known behavior.
    std::set<std::string> words, prefixes;
    for (auto group:{seeds::frequent,seeds::common,seeds::occasional}) {
        std::istringstream stream(group);
        for (std::string word;stream>>word;) if (word.size()>1) {
            for (auto& c:word) c=swipelab::lower(c);
            words.insert(word);
        }
    }
    std::set<std::pair<std::string,std::string>> matched;
    swipelab::scan(seeds::examples,[&](const swipelab::History& h,const std::string& word){
        if (h.suffix[1].empty() || !words.count(word)) return;
        const auto& prefix=h.suffix[2].empty()?h.suffix[1]:h.suffix[2];
        prefixes.insert(prefix);
        matched.emplace(prefix,word);
    });
    Comparison conflict, jitter, useful, usefulNoise;
    std::mt19937 rng(3819307);
    auto perturb=[&](Path path) {
        for (auto& v:path) v+=.001f*float(int(rng()%901)-450);
        return path;
    };
    for (const auto& word:words) {
        const auto path=trace(word);
        for (const auto& prefix:prefixes) {
            if (matched.count({prefix,word})) continue;
            conflict.compare(path,prefix,word);
            jitter.compare(perturb(path),prefix,word);
        }
    }
    for (const auto& sample:matched) {
        const auto path=trace(sample.second);
        useful.compare(path,sample.first,sample.second);
        for (int i=0;i<128;++i)
            usefulNoise.compare(perturb(path),sample.first,sample.second);
    }
    conflict.show("Mismatched prefixes, ideal");
    jitter.show("Mismatched prefixes, jitter");
    useful.show("Matched phrases, ideal");
    usefulNoise.show("Matched phrases, jitter");
    // This development control deliberately uses the small dictionary.
    // A silently disabled gate would produce zero changed decisions.
    check(conflict.fixes>0 && conflict.losses==0);
    check(useful.before==useful.trials && useful.after==useful.trials);
}
