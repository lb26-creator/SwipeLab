// SPDX-License-Identifier: Apache-2.0
#include "swipe.h"
#include "seeds.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using Path = std::vector<float>;
using namespace std;

static int checks=0;
void require(bool ok, const string& message) {
    if (!ok) { cerr << "FAIL: " << message << '\n'; exit(1); }
    ++checks;
}

Path trace(string word) {
    const string rows[]={"qwertyuiop","asdfghjkl","zxcvbnm"};
    Path result;
    for(char c:word){
        for(int i=0;i<3;++i){
            size_t x=rows[i].find(char(tolower((unsigned char)c)));
            if(x==string::npos) continue;
            result.push_back((11.f-float(rows[i].size()))/2.f+float(x));
            result.push_back(i+.5f);
        }
    }
    return result;
}

// Interpolate pairs by physical distance. Both contexts receive the same
// midpoint trace, so only the preceding text can explain a changed ranking.
Path uniform(const Path& p) {
    vector<float> steps{0};
    for(size_t i=2;i<p.size();i+=2)
        steps.push_back(steps.back()+hypot(p[i]-p[i-2],p[i+1]-p[i-1]));
    Path r;
    size_t j=1;
    for(int i=0;i<=32;++i) {
        float d = steps.back() * float(i)/32;
        while(j+1<steps.size() && steps[j]<d) ++j;
        float w=(d-steps[j-1])/(steps[j]-steps[j-1]);
        for(size_t k=2*j;k<2*j+2;k++) r.push_back((1-w)*p[k-2]+w*p[k]);
    }
    return r;
}

Path between(string word,string other) {
    Path a=uniform(trace(word)),b=uniform(trace(other));
    for(size_t i=0;i<a.size();i++) a[i]=(a[i]+b[i])/2.f;
    return a;
}

string rankWords(const Path& path, const string& before="", const string& veto="") {
    char out[256]={};
    int n=kb_rank_filtered(path.data(),int(path.size()/2),before.c_str(),veto.c_str(),out,256);
    string s(out);
    require(n<=3 && n==(s.empty()?0:1+count(s.begin(),s.end(),'\n')), "candidate count");
    return s;
}

void expect(const Path& path, const string& before, string expected) {
    string list=rankWords(path,before);
    require(list.substr(0,list.find('\n'))==expected,before+" ___ expected "+expected+" got "+list);
}

// Reproduce first-choice sensitivity using only constructed paths. These
// probes document the seed scorer separately from the frozen 460-row fixture.
static void checkFirstChoices() {
    const Path edge={3.4f,1.1f,8.1f,.9f,2.1f,.5f,1.8f,1.9f};
    expect(edge,"What ","does");
#ifdef SWIPELAB_SEED_ONLY
    expect(edge,"","this");
    expect(edge,"What? ","this");
#else
    expect(edge,"","does");
    expect(edge,"What? ","does");
    const auto ambiguous=between("money","mother");
    expect(ambiguous,"We can spend my ","money");
    expect(ambiguous,"We can call my ","mother");
    expect(trace("mother"),"spend my ","mother");
    expect(between("else","rose"),"the cost ","rose");
    expect(between("else","rose"),"the price ","rose");
    require(rankWords(ambiguous,"spend my ","money").find("money")==string::npos,
            "semantic hint must respect blocks");
#endif

    // Keep O-T-H-E-R fixed. With a centered M the first word wins even
    // without a trailing space, as in successive Instant insertions.
    auto path=trace("mother");
    expect(path,"call my","mother");
    expect(trace("other"),"call my","other"); // e.g. "call my other number"

    // Move only the first point 60%, then 70%, of the way from M to O.
    // A contextual rescue and a miss with the target still selectable.
    path[0]=8.30f; path[1]=1.30f;
    expect(path,"my ","other");
    expect(path,"call my","mother");
    expect(path,"call my ","mother");
    path[0]=8.35f; path[1]=1.10f;
#ifdef SWIPELAB_EXPANDED_PROBES
    require(rankWords(path,"call my").find("other\nmother\n")==0,
            "expanded edge should keep mother second while allowing a new third choice");
#else
    require(rankWords(path,"call my")=="other\nmother\noffer",
            "seed edge should retain mother as the second choice");
#endif
}

// Each case has a stable name and the complete ordered result from the public
// API. Reject missing, extra and reordered rows as well as altered candidates.
class SeedReference {
    vector<string> rows{"case\tordered_candidates"};
public:
    void add(const string& name, string result) {
        replace(result.begin(),result.end(),'\n',',');
        rows.push_back(name+'\t'+(result.empty()?"-":result));
    }

    void check(const string& path) const {
        ifstream input(path);
        require(input.is_open(),"cannot open reference "+path);
        string line;
        size_t i=0;
        for(const auto& actual:rows) {
            ++i;
            require(bool(getline(input,line)),"missing reference row "+to_string(i));
            if(!line.empty() && line.back()=='\r') line.pop_back(); // CRLF checkout
            require(line==actual,"reference mismatch at row "+to_string(i)+
                    "\nexpected: "+line+"\nobserved: "+actual);
        }
        require(!getline(input,line) && input.eof() && !input.bad(),
                "extra rows or read error in "+path);
        cout<<"Verified "<<rows.size()-1<<" ordered seed cases.\n";
    }

    void write(const string& path) const {
        ofstream output(path,ios::binary);
        for(const auto& row:rows) output<<row<<'\n';
        output.close();
        require(bool(output),"cannot write reference "+path);
    }
};

int main(int argc,char** argv) {
    const bool write=argc==3 && string(argv[1])=="--write-reference";
    if(argc!=1 && !write && !(argc==3 && string(argv[1])=="--reference")) {
        cerr<<"Usage: engine_tests [--reference FILE | --write-reference FILE]\n";
        return 2;
    }
    SeedReference reference;
    checkFirstChoices();
    const auto financial=between("money","mother");
    const auto reply=between("yep","terri");
    const auto conjunction=between("and","abs");
    const auto other=between("else","rose");
    expect(financial,"What about the opportunity cost of the ","money");
    expect(financial,"I want to call my ","mother");
    expect(reply,"","yep");
    expect(reply,"Dear ","Terri");
    expect(conjunction,"bread ","and");
    expect(conjunction,"I trained my ","abs");
    expect(other,"Does anyone ","else");
    expect(other,"A red ","rose");
    expect(other,"a RED rose. How ","else");
    expect(reply,"Dear. ","yep");
#ifdef SWIPELAB_EXPANDED_PROBES
    cout<<checks<<" expanded dictionary first-choice checks passed.\n";
    return 0;
#endif
    auto record=[&](const string& id,const Path& path,const string& context="",
                    const string& blocked="") {
        const string matches=rankWords(path,context,blocked);
        reference.add(id,matches);
        return matches;
    };
    record("money-mother/cost",financial,"What about the opportunity cost of the ");
    record("money-mother/call",financial,"I want to call my ");
    record("yep-Terri/start",reply);
    record("yep-Terri/dear",reply,"Dear ");
    record("and-abs/bread",conjunction,"bread ");
    record("and-abs/trained",conjunction,"I trained my ");
    record("else-rose/anyone",other,"Does anyone ");
    record("else-rose/red",other,"A red ");
    record("boundary/reset",reply,"Dear. ");
    record("block/mixed-case",reply,"Dear ","ABS\r\ntErRi");
    record("block/whole-word",reply,"Dear ","Terrier");
    // Parallel one-key strokes 'as' and 'we' have equal seed priors. The
    // midpoint and an unseen context make vocabulary order the tie-breaker.
    const Path tied={1.25f,1.f,2.25f,1.f};
    const auto ordered=record("tie/as-we",tied,"sentinel ");
    require(ordered=="as\nwe" || ordered.find("as\nwe\n")==0,"seed tie order");
    record("block/tie-winner",tied,"sentinel ","as");
    record("reject/geometry",{-1.f,-1.f,11.f,4.f});
    record("reject/zero-motion",{1,1,1,1});
    record("reject/nonfinite",{1,1,1,numeric_limits<float>::quiet_NaN()});
    record("reject/out-of-bounds",{-100,1,5,1});
    expect(trace("abs"),"","abs");
    expect(trace("terri"),"","Terri");
    expect(trace("mother"),"","mother");
    expect(trace("rose"),"","rose");
    expect(trace("one"),"","one");
    expect(trace("two"),"one ","two");
    expect(trace("three"),"one two ","three");
    require(rankWords(reply,"Dear ","ABS\r\ntErRi").find("Terri")==string::npos,"per-call veto");
    expect(reply,"Dear ","Terri");
    require(rankWords(reply,"Dear ","Terrier").find("Terri")==0,"whole word filter");

    const string example = "yep we talked about the opportunity cost of the money and everything else";
    istringstream phrase(example);
    string prefix,word;
    while(phrase>>word) {
        expect(trace(word),prefix,word);
        prefix += word+" ";
    }
    // Geometry smoke test across the entire handwritten dictionary.
    set<string> lexicon;
    int top=0, included=0, total=0;
    for(auto group:{seeds::frequent,seeds::common,seeds::occasional}) {
        istringstream input(group);
        while(input>>word) {
            string folded=word;
            transform(folded.begin(),folded.end(),folded.begin(),[](unsigned char c){return char(tolower(c));});
            require(lexicon.insert(folded).second,"duplicate "+word);
            if(word.size()<2) continue;
            ++total;
            const string matches=rankWords(trace(word));
            reference.add("ideal/"+word,matches);
            top+=int(matches.substr(0,matches.find('\n'))==word);
            included+=int(("\n"+matches+"\n").find("\n"+word+"\n")!=string::npos);
        }
    }
    cout << lexicon.size()<<" seed entries. Perfect key-center paths, no prefix: "
         <<top<<"/"<<total<<" first, "<<included<<"/"<<total<<" top three.\n";
    require(lexicon.size()==444 && total==443 && top==438 && included==443,
            "seed-v1 ideal-path totals changed");
    const float qwerty[]={.5f,.5f,1.5f,.5f};
    char buf[32]="x";
    require(kb_rank(nullptr,2,"",buf,32)==0 && buf[0]==0,"null path");
    require(kb_rank(qwerty,1025,nullptr,buf,32)==0,"excess count");
    require(kb_rank(qwerty,2,"",nullptr,0)==0,"null output");
    auto p=trace("money");
    require(kb_rank(p.data(),5,nullptr,buf,1)==0 && buf[0]==0,"short buffer");
    require(kb_rank(p.data(),5,nullptr,buf,6)==1 && string(buf)=="money","exact fit");
    require(rankWords({1,1,1,1}).empty(),"zero length");
    require(rankWords({1,1,1,numeric_limits<float>::quiet_NaN()}).empty(),"NaN");
    require(rankWords({1,1,1,numeric_limits<float>::infinity()}).empty(),"infinity");
    require(rankWords({-100,1,5,1}).empty(),"out of bounds");
    mt19937 rng(413);
    for(int trial=0; trial<500; ++trial){
        Path randomPath;
        int count=2+int(rng()%100);
        for(int i=0; i<count; ++i) {
            randomPath.push_back(float(rng()%1001)/100);
            randomPath.push_back(float(rng()%301)/100);
        }
        int room=1+int(rng()%30);
        array<char,33> out{};out.fill('X');
        int n=kb_rank(randomPath.data(),count,"Hello",out.data(),room);
        require(n>=0 && n<=3 && out[room]=='X' &&
                find(out.begin(),out.begin()+room,0)!=out.begin()+room, "randomized bounds");
    }
    if(write) reference.write(argv[2]);
#ifdef SWIPELAB_SEED_ONLY
    else reference.check(argc==3?argv[2]:"tests/fixtures/seed-v1.tsv");
#else
    else reference.check(argc==3?argv[2]:"tests/fixtures/context-v2.tsv");
#endif
    cout << "All "<<checks<<" checks passed. These are synthetic fixtures, not accuracy on human swipes.\n";
}
