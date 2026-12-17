// SPDX-License-Identifier: Apache-2.0
// Standalone geometry experiment. Build as a single translation unit to use
// the engine's exact layout and resampler without exposing them in the ABI.
#include "../core/swipe.cpp"
#include "geometry.h"
#include <iostream>
#include <random>
#include <sstream>
#include <cstdlib>

namespace {
struct Target {
    std::vector<Point> keys;
    Curve ideal;
    float prior;
};
std::vector<Target> targets() {
    std::vector<Target> words;
    auto append=[&](const char* group,float prior) {
        std::istringstream input(group);
        for (std::string word; input>>word;) {
            Target target{{},{},prior};
            for (char c:word) target.keys.push_back(center(lower(c)));
            if (resample(target.keys,target.ideal)) words.push_back(target);
        }
    };
    append(seeds::frequent,.38f);
    append(seeds::common,.18f);
    append(seeds::occasional,0.f);
    return words;
}

struct Scores {
    int total=0, original=0, aligned=0, fixes=0, losses=0;
    void compare(const std::vector<Target>& words, int expected, const std::vector<Point>& path) {
        ++total;
        Curve input{};
        if (!resample(path,input)) return;
        float best[2]={1e9f,1e9f};
        int winner[2]={-1,-1};
        for (int i=0; i<int(words.size()); ++i) {
            const auto& t=words[i];
            const float start=squared(input.front(),t.ideal.front());
            const float finish=squared(input.back(),t.ideal.back());
            if (start>4.f || finish>4.f) continue;
            float raw=0.f;
            for (size_t j=0;j<input.size();++j) raw+=squared(input[j],t.ideal[j]);
            raw/=float(input.size());
            const float adjusted=swipelab::alignedError(input,t.ideal);
            if (!(adjusted>=0 && adjusted<=raw && (raw>.04f || adjusted==raw) && (raw>1.65f)==(adjusted>1.65f)))
                std::abort();
            if (raw>1.65f) continue;
            // No text evidence. Isolate geometry with identical priors.
            for (int mode=0; mode<2; ++mode) {
                const float cost=1.85f*(mode?adjusted:raw)+.34f*(start+finish)-t.prior;
                if (cost<best[mode]) { best[mode]=cost; winner[mode]=i; }
            }
        }
        original+=winner[0]==expected;
        aligned+=winner[1]==expected;
        fixes+=winner[0]!=expected && winner[1]==expected;
        losses+=winner[0]==expected && winner[1]!=expected;
    }
    void show(const char* label) const {
        std::cout<<label<<" baseline "<<original<<"/"<<total<<", aligned "<<aligned
                 <<"/"<<total<<", fixes "<<fixes<<", regressions "<<losses<<"\n";
    }
};
}

int main() {
    const auto words=targets();
    Scores clean,jitter,rounded;
    std::mt19937 rng(8375);
    auto noise=[&]() { return (float(rng()%10001)/5000.f-1.f)*.45f; };
    for (int i=0; i<int(words.size()); ++i) {
        clean.compare(words,i,words[i].keys);
        for (int trial=0;trial<20;++trial) {
            auto p=words[i].keys;
            for (auto& point:p) { point.x+=noise(); point.y+=noise(); }
            jitter.compare(words,i,p);
            std::vector<Point> cut{p.front()};
            for (size_t j=1;j+1<p.size();++j) {
                for (auto side:{p[j-1],p[j+1]}) {
                    const float w=std::min(.3f,.5f/std::max(.01f,std::sqrt(squared(side,p[j]))));
                    cut.push_back({p[j].x+w*(side.x-p[j].x),p[j].y+w*(side.y-p[j].y)});
                }
            }
            cut.push_back(p.back());
            rounded.compare(words,i,cut);
        }
    }
    clean.show("Ideal");
    jitter.show("Jitter");
    rounded.show("Jitter plus corner cuts");
    std::cout<<"Synthetic geometry only. No human swipes or context.\n";
    return (clean.total!=443 || clean.losses || jitter.aligned<jitter.original ||
            rounded.aligned<rounded.original) ? 1 : 0;
}
