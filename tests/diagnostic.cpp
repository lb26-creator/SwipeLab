// SPDX-License-Identifier: Apache-2.0
// Link swipe.cpp (SWIPELAB_DIAGNOSTICS) and rerank.cpp. These constructed
// paths exercise the practice measurement, never the user's keyboard input.
#include "diagnostic.h"
#include "swipe.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {
int checks=0;
void check(bool ok,const char* why) {
    ++checks;
    if (!ok) { std::cerr<<"FAIL: "<<why<<"\n"; std::exit(1); }
}
using Path=std::vector<float>;
Path path(const std::string& word) {
    const std::string rows[]={"qwertyuiop","asdfghjkl","zxcvbnm"};
    Path p;
    for (char c:word) {
        for (int i=0;i<3;++i) {
            const auto at=rows[i].find(c);
            if (at==std::string::npos) continue;
            p.push_back((11.f-float(rows[i].size()))/2.f+float(at));
            p.push_back(.5f+i);
        }
    }
    return p;
}
kb_diagnostic trial(const Path& p,const char* prefix,const char* label) {
    kb_diagnostic out{-1,-1,-1};
    check(kb_diagnose(p.data(),int(p.size()/2),prefix,label,&out)==1,"valid input");
    check(out.count>=0 && out.count<=32 && out.control_rank>=0 &&
          out.control_rank<=out.count && out.context_rank>=0 &&
          out.context_rank<=out.count,"position bounds");
    check((out.control_rank==0)==(out.context_rank==0),"same candidate membership");
    return out;
}
void invalid(const float* xy,int n,const char* prefix,const char* target) {
    kb_diagnostic out{32,1,1};
    check(!kb_diagnose(xy,n,prefix,target,&out),"invalid sample rejected");
    check(!out.count && !out.control_rank && !out.context_rank,"no stale sample");
}
}

int main() {
    auto edge=path("mother");
    edge[0]=8.30f;
    edge[1]=1.30f;
    const auto before=edge;
    const auto start=trial(edge,"","mother");
    const auto call=trial(edge,"call my ","MOTHER");
    const auto other=trial(edge,"call my ","other");
    check(call.count==32 && start.count==call.count && other.count==call.count,
          "fixed depth independent of prefix and label");
    check(call.control_rank==start.control_rank && call.control_rank>1 &&
          call.context_rank==1 && start.context_rank>1,"rescue with identical geometry");
    check(other.control_rank==1 && other.context_rank>1,"harm on alternate intent");
    const auto again=trial(edge,"","mother");
    check(again.control_rank==start.control_rank && again.context_rank==start.context_rank &&
          edge==before,"no input mutation or history carryover");

    const auto unknown=trial(edge,"call my ","qzzvxqvvz");
    check(unknown.count==call.count && !unknown.control_rank && !unknown.context_rank,
          "unavailable target remains a miss");
    const auto empty=trial({-1.f,-1.f,-.4f,-1.f},"","none");
    check(!empty.count && !empty.control_rank && !empty.context_rank,"valid empty shortlist");
    const auto extra=trial(path("xylophone"),"","Xylophone");
    check(extra.control_rank==1 && extra.context_rank==1,"packed spelling bounds");
    const auto limit=trial(edge,std::string(256,' ').c_str(),std::string(24,'z').c_str());
    check(limit.count==call.count && !limit.control_rank,"valid length limits");

    // Find a rescue beyond the three display slots without pinning an exact
    // raw score or requiring a particular spelling to occupy fourth place.
    bool deep=false;
    for (int i=45;i<=110;++i) {
        auto shifted=path("rose");
        for (size_t k=0;k<shifted.size();k+=2) shifted[k]+=float(i)/100.f;
        const auto d=trial(shifted,"the price ","rose");
        deep|=d.control_rank>3 && d.context_rank==1;
    }
    check(deep,"context can rescue a target outside the display cutoff");

    const auto p=edge.data();
    const auto n=int(edge.size()/2);
    check(!kb_diagnose(p,n,"","word",nullptr),"null output");
    invalid(nullptr,n,"","word");
    invalid(p,1,"","word");
    invalid(p,1025,"","word");
    invalid(p,n,nullptr,"word");
    invalid(p,n,"",nullptr);
    invalid(p,n,"","");
    invalid(p,n,"","I");
    invalid(p,n,"","two words");
    invalid(p,n,"","tr\xff");
    invalid(p,n,"",std::string(25,'z').c_str());
    invalid(p,n,"x\n","word");
    invalid(p,n,"\xff","word");
    invalid(p,n,std::string(257,' ').c_str(),"word");
    const float shortPath[]={1.f,1.f,1.01f,1.f};
    invalid(shortPath,2,"","test");
    for (float bad:{-2.f,12.f,std::numeric_limits<float>::infinity(),
                    std::numeric_limits<float>::quiet_NaN()}) {
        edge[0]=bad;
        invalid(p,n,"","test");
    }
    char out[256]{};
    check(kb_rank(before.data(),n,"call my ",out,sizeof out)==3 &&
          std::string(out).find("mother\n")==0,"normal three-word path still works");
    std::cout<<checks<<" paired diagnostic checks passed.\n";
}
