// SPDX-License-Identifier: Apache-2.0
// Standalone translation unit. Compare the public gesture API against a
// full scan of independently unpacked words, with no coarse or top-k pruning.
#include "../core/swipe.cpp"
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}

std::vector<Point> pointsFor(Text word) {
    std::vector<Point> path;
    for (char c:word) path.push_back(center(lower(c)));
    return path;
}

struct RawWord {
    Text word;
    float prior;
    Curve shape;
};

std::vector<RawWord> unpack(const Vocabulary& seed) {
    const EnglishIndex index;
    using swipelab::english::chunks;
    require(index.paths.size()==swipelab::english::count,"indexed count");
    std::vector<RawWord> all;
    all.reserve(index.paths.size());
    std::array<size_t,676> sizes{};
    std::array<size_t,3> levels{};
    std::unordered_map<Text,bool> seeds;
    for (const auto& e:seed.entries) seeds.emplace(e.normalized,true);
    int previous=-1;
    for (const auto& chunk:chunks) {
        for (size_t i=0;i<sizeof(chunk) && chunk[i];) {
            const char level=chunk[i++];
            require(level>='0' && level<='2',"weight level");
            ++levels[level-'0'];
            size_t start=i;
            while (i<sizeof(chunk) && swipelab::isLetter(chunk[i])) ++i;
            require(i<sizeof(chunk)-1 && chunk[i]==' ',"word separator");
            Text word(chunk+start,i-start);
            ++i;
            require(word.size()>=2 && word.size()<=24,"word length");
            require(!seeds.count(word),"seed duplicate");
            const int bucket=(word.front()-'a')*26+word.back()-'a';
            require(bucket>previous || (bucket==previous && word>all.back().word),
                    "bucket or word order, including duplicates");
            previous=bucket;
            ++sizes[bucket];
            const auto& bounds=index.buckets[bucket];
            require(bounds.start<=all.size() && all.size()<bounds.end,"bucket range");
            const auto& entry=index.paths.at(all.size());
            require(entry.offset==(&chunk-chunks)*sizeof(chunk)+start &&
                    entry.length==word.size() && entry.level==level-'0',"packed metadata");
            Curve shape{};
            require(resample(pointsFor(word),shape),"zero length word");
            Curve fast{};
            require(spell(word,fast),"unspellable word");
            for (size_t k=0;k<shape.size();++k)
                require(squared(shape[k],fast[k])<1e-9f,"spell and resample disagree");
            for (size_t k=0;k<8;++k) {
                const auto p=mean4(shape,k);
                const int cell=entry.cells[k];
                require(cell<220 && std::abs(p.x-.5f*(cell%20))<=.251f &&
                        std::abs(p.y-.25f*(cell/20))<=.126f,"invalid centroid bound");
            }
            all.push_back({word,level=='2'?0.f:level=='1'?-.35f:-.65f,shape});
        }
    }
    require(all.size()==index.paths.size(),"unpacked count");
    for (size_t i=0;i<sizes.size();++i) {
        const auto range=index.buckets[i];
        require(range.start<=range.end && range.end<=all.size() &&
                range.end-range.start==sizes[i],"bucket size");
    }
    std::cout<<"Checked "<<all.size()<<" packed words, levels "
             <<levels[0]<<"/"<<levels[1]<<"/"<<levels[2]<<"\n";
    return all;
}

void checkCompetition() {
    using swipelab::competitionPenalty;
    require(competitionPenalty("test",-.35f,0.f)==0.f,"strong match stays unaffected");
    const float backed=competitionPenalty("the",0.f,1.f);
    const float unseen=competitionPenalty("qivora",0.f,1.f);
    const float listOnly=competitionPenalty("qivora",-.35f,1.f);
    require(0<=backed && backed<unseen && unseen<listOnly,"model support order");
    for(float prior:{0.f,-.35f,-.65f}) {
        float previous=0.f;
        for(int i=0;i<=100;++i) {
            const float penalty=competitionPenalty("table",prior,i*.02f);
            require(penalty>=previous && penalty<=.35f,"bounded monotone prior penalty");
            previous=penalty;
        }
    }
    Curve shape,gesture;
    require(spell("telephone",shape),"curve setup");
    gesture=shape;
    for(size_t i=0;i<gesture.size();++i) gesture[i]=shape[std::min(i+2,shape.size()-1)];
    const float err=swipelab::alignedError(gesture,shape);
    const float adjustment=swipelab::localResidual(gesture,shape,err,.3f,.3f,9);
    require(adjustment<0.f && adjustment>=-.50f*err,"local shift and score bound");
    float raw=0;
    for (size_t i=0;i<gesture.size();++i) raw+=squared(gesture[i],shape[i]);
    require(1.85f*err+adjustment+1e-5f>=1.85f*.35f*raw/gesture.size(),"index bound");
    require(swipelab::localResidual(gesture,shape,err,.3f,.3f,3)==0 &&
            swipelab::localResidual(gesture,shape,err,1.f,.3f,9)==0 &&
            swipelab::localResidual(gesture,shape,err,0.f,0.f,9)==0,"anchor guards");
}

void compare(const Vocabulary& seed,const std::vector<RawWord>& all,
             const std::vector<Point>& path,const char* prefix,const char* veto) {
    Curve trace;
    require(resample(path,trace),"invalid probe");
    const auto history=swipelab::preceding(prefix);
    const swipelab::Scoring scoring(history,prefix);
    struct Match { float cost=1e9f; Text word{}; };
    std::array<Match,3> best{};
    auto score=[&](Text word,Text key,float prior,const Curve& curve,bool supplemental) {
        const float a=squared(trace.front(),curve.front()), b=squared(trace.back(),curve.back());
        if (a>4.f || b>4.f) return;
#ifdef SWIPELAB_ALIGNMENT
        const float mse=swipelab::alignedError(trace,curve,key.size()<=3);
#else
        float mse=0;
        for (size_t i=0;i<trace.size();++i) mse+=squared(trace[i],curve[i]);
        mse/=float(trace.size());
#endif
        if (mse>1.65f || blockedBy(veto,word)) return;
        float boost=scoring.boost(key,swipelab::lookup(std::string(key)));
#ifdef SWIPELAB_CONFIDENCE
        if (history.suffix[1].empty()) boost=std::min(boost,.45f);
        boost=swipelab::guardedBoost(mse,a+b,boost);
#endif
        const float geometry=1.85f*mse+.34f*(a+b);
        const float extra=supplemental ? swipelab::competitionPenalty(key,prior,geometry) : 0.f;
        const float residual=swipelab::localResidual(trace,curve,mse,a,b,key.size());
        Match candidate{geometry-prior+extra+residual-boost,word};
        for (auto& slot:best) if (candidate.cost<slot.cost) std::swap(slot,candidate);
    };
    for (const auto& e:seed.entries) score(e.display,e.normalized,.9f*e.prior,e.shape,false);
    for (const auto& e:all) score(e.word,e.word,e.prior,e.shape,true);
    std::string expected;
    int count=0;
    for (auto slot:best) if (!slot.word.empty()) {
        if (count++) expected+='\n';
        expected+=slot.word;
    }
    std::vector<float> xy;
    for (auto p:path) { xy.push_back(p.x); xy.push_back(p.y); }
    char out[256]{};
    const int n=kb_rank_filtered(xy.data(),int(path.size()),prefix,veto,out,sizeof out);
    if (n!=count || expected!=out)
        throw std::runtime_error("full scan ["+expected+"] versus index ["+out+"]");
}
}

int main() {
    checkCompetition();
    const auto seed=vocabulary();
    const auto all=unpack(seed);
    size_t checked=0;
    for (Text word:{"qwerty","quiz","zoo","buzz","bookkeeper","committee","umbrella",
                    "letter","xylophone","call","mother","money","typing"}) {
        auto path=pointsFor(word);
        compare(seed,all,path,"call my ","");
        path.front().x+=.37f;
        path.back().y-=.28f;
        const auto veto=std::string(word)+"\r\nMoThEr\nAND\n";
        compare(seed,all,path,"I should spend my ",veto.c_str());
        checked+=2;
    }
    compare(seed,all,{{-1,0},{11,3}},"","");
    compare(seed,all,{{2.5f,.5f},{9.5f,.5f}},"the price ","");
    std::cout<<checked+2<<" ordered full-scan comparisons passed\n";
}
