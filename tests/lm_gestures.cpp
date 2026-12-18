// SPDX-License-Identifier: Apache-2.0
// Paired synthetic benchmark. Link a separately namespaced small-dictionary swipe.cpp
// (public C symbols renamed) and the candidate engine. Keep these prompts
// out of modeling inputs. Repeated paths are not independent human trials.
#include "swipe.h"
#ifdef SWIPELAB_DIAGNOSTICS
#include "diagnostic.h"
#endif
#include "lm_overlap.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" int baseline_filtered(const float*,int,const char*,const char*,char*,int);

namespace {
// Choose geometrically close seed pairs. Both targets see the same ambiguous
// path, including exact collisions (to/too). Do not choose by model score.
struct Pair { const char *a,*b,*beforeA,*beforeB; };
constexpr Pair pairs[] = {
    {"for","four","This envelope is ","We need a table for "},
    {"to","too","Is the printer connected ","That suitcase is way "},
    {"the","three","Could you open ","They have exactly "},
    {"live","love","Where do they ","Sending you lots of "},
    {"back","bank","Let me call you ","Deposit the check at the "},
    {"well","will","Hope you're feeling ","Tomorrow my sister "},
    {"hard","heard","I know this is ","Nobody else has "},
    {"hello","help","Just popping in to say ","Could you please "},
    {"left","let","Take the second ","Don't forget to "},
    {"choice","code","It was an easy ","What's the door "},
    {"long","looking","How much longer? How ","That's what I was "},
    {"tested","texted","Has anyone actually ","I got your number and "},
    {"fine","five","No worries, that's ","Set an alarm for "},
    {"sent","went","The receipt was ","Do you know where he "},
    {"decision","revision","It's finally time to make a ","Please attach the latest "},
    {"choose","close","Which color would you ","Remember to "},
    {"say","way","What did the doctor ","I'm already on my "},
    {"more","note","I could use a little ","Thanks for leaving a "},
    {"offer","over","What a generous ","Are you coming "},
    {"like","line","What would you ","I got stuck in "},
    {"buy","by","What else should we ","I'll swing "},
    {"her","here","I haven't seen ","Can you get "},
    {"test","text","Good luck on your math ","Sorry I missed your "},
    {"she","sure","Do you know if ","Are you absolutely "},
    {"after","agreed","Could we talk ","That's exactly what we "},
    {"still","will","Is the cafe ","I promise I "},
    {"bad","had","That doesn't sound so ","Have you ever "},
    {"late","later","I'm running a little ","Catch you "},
    {"day","say","Have a wonderful ","What were you going to "},
    {"word","words","Just one more ","I'm at a loss for "},
    {"them","then","I'll ask both of ","Let's eat first and "},
    {"fun","run","Hope you're having ","I went for a "},
    {"car","cat","I parked the ","Did you feed the "},
    {"rain","train","Looks like it's going to ","Can I catch the last "},
    {"start","stay","What time does it ","Are you planning to "},
    {"food","good","Don't forget the dog ","That sounds really "},
    {"house","how","Meet outside my ","I can't remember "},
    {"song","wrong","What's your favorite ","I think something went "},
    {"meet","must","Where should we ","There's no other option, we "},
    {"email","small","Forward the original ","The shirt is a little too "}
};

struct Key { float x,y; };
using Stroke=std::vector<Key>;
using Path=std::vector<float>;
Stroke trace(const std::string& word) {
    Stroke stroke;
    const std::string rows[]={"qwertyuiop","asdfghjkl","zxcvbnm"};
    for (char c:word) {
        for (int i=0;i<3;++i) {
            auto col=rows[i].find(c);
            if (col!=std::string::npos)
                stroke.push_back({float(col)+(11.f-float(rows[i].size()))*.5f,i+.5f});
        }
    }
    if (stroke.size()!=word.size()) throw std::runtime_error("unmapped key");
    return stroke;
}
float distance(Key a,Key b) { return std::hypot(b.x-a.x,b.y-a.y); }
Key mix(Key a,Key b,float t) { return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t}; }
Path flatten(const Stroke& s) {
    Path path;
    for (Key k:s) { path.push_back(k.x); path.push_back(k.y); }
    return path;
}
Key sample(const Stroke& s,float t) {
    float length=0;
    for (size_t i=1;i<s.size();++i) length+=distance(s[i-1],s[i]);
    float left=t*length;
    for (size_t i=1;i<s.size();++i) {
        const auto d=distance(s[i-1],s[i]);
        if (d>0 && left<=d) return mix(s[i-1],s[i],left/d);
        left-=d;
    }
    return s.back();
}
Path ambiguous(const Stroke& a,const Stroke& b,float weight) {
    Stroke path;
    for (int i=0;i<=32;++i) path.push_back(mix(sample(a,i/32.f),sample(b,i/32.f),weight));
    return flatten(path);
}
// Correlated landing offset, independent key errors, rounded turns and a
// late touchdown / early lift. Parameters in keyboard units, not fitted data.
Path noisy(Stroke s,std::mt19937& rng) {
    auto unit=[&](){return float(rng()%10001)/10000.f;};
    const float dx=.5f*(unit()-.5f),dy=.5f*(unit()-.5f);
    for (Key& k:s) {
        k.x+=dx+.9f*(unit()-.5f);
        k.y+=dy+.9f*(unit()-.5f);
    }
    auto trim=[&](Key p,Key q) {
        return mix(p,q,std::min(.3f,.7f*unit()/std::max(.01f,distance(p,q))));
    };
    Stroke path{trim(s[0],s[1])};
    for (size_t j=1;j+1<s.size();++j) {
        path.push_back(trim(s[j],s[j-1]));
        path.push_back(trim(s[j],s[j+1]));
    }
    path.push_back(trim(s.back(),s[s.size()-2]));
    return flatten(path);
}

struct Result { std::string first; bool missing; };
struct Stats {
    std::vector<long long> ns;
    int correct=0,missing=0;
    Result run(decltype(&kb_rank_filtered) fn,const Path& p,const char* before,const std::string& target) {
        char out[256]={};
        using Clock=std::chrono::steady_clock;
        const auto start=Clock::now();
        int n=fn(p.data(),int(p.size()/2),before,nullptr,out,sizeof(out));
        const auto stop=Clock::now();
        ns.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(stop-start).count());
        const std::string text(out);
        if (n<0 || n>3 || n!=(text.empty()?0:1+std::count(text.begin(),text.end(),'\n')))
            throw std::runtime_error("invalid candidate count");
        Result result{text.substr(0,text.find('\n')),("\n"+text+"\n").find("\n"+target+"\n")==std::string::npos};
        correct+=result.first==target;
        missing+=result.missing;
        return result;
    }
    void print() {
        std::sort(ns.begin(),ns.end());
        std::cout<<" first "<<correct<<", absent from returned list "<<missing
                 <<", p50/p95 ns "<<ns[(ns.size()-1)/2]<<"/"<<ns[(95*ns.size()+99)/100-1];
    }
};
struct Comparison {
    Stats base,next;
#ifdef SWIPELAB_DIAGNOSTICS
    int plain=0,withContext=0,rescues=0,harms=0,absent=0,deep=0;
    int baseThree=0,contextThree=0;
#endif
    int fixes=0,losses=0;
    std::set<std::string> regressions,misses;
    void compare(const Path& p,const char* context,const std::string& target) {
        Result old,current;
        const bool reverse=base.ns.size()%2;
        if (reverse) current=next.run(kb_rank_filtered,p,context,target);
        old=base.run(baseline_filtered,p,context,target);
        if (!reverse) current=next.run(kb_rank_filtered,p,context,target);
        const bool was=old.first==target,now=current.first==target;
        fixes+=!was && now;
        losses+=was && !now;
#ifdef SWIPELAB_DIAGNOSTICS
        kb_diagnostic ranks{};
        if (!kb_diagnose(p.data(),int(p.size()/2),context,target.c_str(),&ranks) ||
            (ranks.control_rank==0)!=(ranks.context_rank==0))
            throw std::runtime_error("invalid paired diagnostic");
        const bool hit=ranks.control_rank==1,adjusted=ranks.context_rank==1;
        plain+=hit;
        withContext+=adjusted;
        rescues+=!hit && adjusted;
        harms+=hit && !adjusted;
        absent+=ranks.control_rank==0;
        deep+=ranks.control_rank>3 && adjusted;
        baseThree+=ranks.control_rank>0 && ranks.control_rank<=3;
        contextThree+=ranks.context_rank>0 && ranks.context_rank<=3;
#endif
        if (!now) {
            std::string example=std::string(context)+"["+target+"] got "+
                (current.first.empty()?"<none>":current.first);
            (was?regressions:misses).insert(example);
        }
    }
    void print(const char* label) {
#ifdef SWIPELAB_DIAGNOSTICS
        std::cout<<label<<" fixed-list n="<<base.ns.size()<<" host first "<<plain
                 <<" context first "<<withContext<<" fixes "<<rescues<<" harms "<<harms
                 <<" missing "<<absent<<" rescued from below third "<<deep
                 <<" top three "<<baseThree<<" -> "<<contextThree<<"\n";
        std::cout<<label<<" n="<<base.ns.size()<<" expanded baseline";
#else
        std::cout<<label<<" n="<<base.ns.size()<<" small";
#endif
        base.print();
        std::cout<<" | candidate";
        next.print();
        std::cout<<" | fixes "<<fixes<<", losses "<<losses<<"\n";
        for (auto rows:{&regressions,&misses}) {
            int shown=0;
            for (const auto& row:*rows) {
                std::cout<<(rows==&regressions?"  loss ":"  shared miss ")<<row<<"\n";
                if (++shown==3) break;
            }
        }
    }
};
}

int main() {
    std::set<std::string> seed,covered;
    for (auto group:{seeds::frequent,seeds::common,seeds::occasional}) {
        std::istringstream words(group);
        for (std::string word;words>>word;) if (word.size()>1) seed.insert(word);
    }
    TrainingText training;
    Comparison clean,noise,blend,warmup;
    int overlaps=0;
    std::mt19937 rng(946731);
    for (const auto& pair:pairs) {
        const auto a=trace(pair.a),b=trace(pair.b);
        if (training.contains(pair.beforeA,pair.a) || training.contains(pair.beforeB,pair.b)) {
            ++overlaps;
            // Keep identical perturbations for all remaining trials.
            for (int i=0;i<32;++i) { noisy(a,rng); noisy(b,rng); }
            continue;
        }
        for (auto word:{pair.a,pair.b}) {
            if (!seed.count(word)) throw std::runtime_error("unsupported target");
            covered.insert(word);
        }
        warmup.compare(flatten(a),pair.beforeA,pair.a);
        warmup.compare(flatten(b),pair.beforeB,pair.b);
        clean.compare(flatten(a),pair.beforeA,pair.a);
        clean.compare(flatten(b),pair.beforeB,pair.b);
        for (int i=0;i<32;++i) {
            noise.compare(noisy(a,rng),pair.beforeA,pair.a);
            noise.compare(noisy(b,rng),pair.beforeB,pair.b);
        }
        for (float w:{.4f,.45f,.5f,.55f,.6f}) {
            const auto path=ambiguous(a,b,w);
            blend.compare(path,pair.beforeA,pair.a);
            blend.compare(path,pair.beforeB,pair.b);
        }
    }
    std::cout<<"Synthetic paired swipes, "<<covered.size()<<"/"<<seed.size()
             <<" swipeable seed words. Warm process timings only.\n";
    std::cout<<overlaps<<" overlapping gesture pairs excluded\n";
    clean.print("Clean");
    noise.print("Noisy");
    blend.print("Ambiguous");
}
