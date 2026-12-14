// SPDX-License-Identifier: Apache-2.0
#include "swipe.h"
#include "context.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace {
struct Point { float x, y; };
using Curve = std::array<Point, 32>;
using Text = std::string_view;

using swipelab::lower;

float squared(Point a, Point b) {
    const float x = a.x - b.x, y = a.y - b.y;
    return x*x + y*y;
}

Point center(char letter) {
    constexpr Text rows[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    for (int i = 0; i < 3; ++i) {
        const auto column = rows[i].find(letter);
        if (column != Text::npos)
            return {float(column) + (11.f - float(rows[i].size()))/2.f, float(i)+0.5f};
    }
    return {0,0};
}

// Equal distance samples prevent pauses and fast moves from stretching a path.
bool resample(const std::vector<Point>& input, Curve& curve) {
    if (input.size() < 2) return false;
    std::vector<float> length(input.size());
    for (size_t i=1; i<input.size(); ++i)
        length[i] = length[i-1] + std::sqrt(squared(input[i-1], input[i]));
    if (length.back() < 0.35f) return false;
    curve.front() = input.front();
    curve.back() = input.back();
    size_t right = 1;
    for (size_t i=1; i+1<curve.size(); ++i) {
        const float d = length.back() * float(i) / float(curve.size()-1);
        while (right+1 < input.size() && length[right] < d) ++right;
        const float t = (d - length[right-1]) / (length[right] - length[right-1]);
        auto a = input[right-1], b = input[right];
        curve[i] = {a.x+t*(b.x-a.x), a.y+t*(b.y-a.y)};
    }
    return true;
}

struct Entry {
    std::string display;
    float prior;
    Curve shape;
    const swipelab::Evidence* context;
};

std::vector<Entry> vocabulary() {
    std::vector<Entry> table;
    std::unordered_map<std::string,size_t> index;
    auto add = [&](Text group, float prior) {
        while (!group.empty()) {
            const size_t offset=group.find(' ');
            const Text word=group.substr(0,offset);
            group=offset==Text::npos ? Text{} : group.substr(offset+1);
            if (word.size()<2) continue; // one-key input is a tap
            std::string normalized(word);
            std::transform(normalized.begin(),normalized.end(),normalized.begin(),lower);
            std::vector<Point> path;
            for (char c: normalized) path.push_back(center(c));
            Entry e{std::string(word),prior,{},swipelab::lookup(normalized)};
            if (resample(path,e.shape) && index.emplace(normalized,table.size()).second)
                table.push_back(std::move(e));
        }
    };
    add(seeds::frequent,0.38f);
    add(seeds::common,0.18f);
    add(seeds::occasional,0.f);
    return table;
}

bool blockedBy(Text list, Text word) {
    while(!list.empty()){
        auto end=list.find('\n');
        auto line=list.substr(0,end);
        if(!line.empty() && line.back()=='\r') line.remove_suffix(1);
        if(line.size()==word.size() && std::equal(line.begin(),line.end(),word.begin(),
            [](char a,char b){return lower(a)==lower(b);})) return true;
        if(end==Text::npos) break;
        list.remove_prefix(end+1);
    }
    return false;
}

int rankPath(const float* xy, int count, Text context, Text blocked, char* out, int capacity) {
    if (!xy || count<2 || count>1024) return 0;
    std::vector<Point> trace;
    trace.reserve(size_t(count));
    for(int i=0;i<count;++i) {
        const Point p{xy[2*i],xy[2*i+1]};
        if (!(p.x>=-1.f && p.x<=11.f && p.y>=-1.f && p.y<=4.f)) return 0;
        trace.push_back(p);
    }
    Curve gesture{};
    if(!resample(trace,gesture)) return 0;

    static const auto table=vocabulary();
    const auto history = swipelab::preceding(context);
    struct Match { float cost=1e9f; Text text{}; };
    std::array<Match,3> best{};
    for(const Entry& e : table) {
        const float start=squared(gesture.front(),e.shape.front());
        const float finish=squared(gesture.back(),e.shape.back());
        if(start>4.0f || finish>4.0f || blockedBy(blocked,e.display)) continue;
        float error=0.f;
        for(size_t i=0;i<gesture.size();++i) error+=squared(gesture[i],e.shape[i]);
        error/=float(gesture.size());
        if(error>1.65f) continue; // an implausible trace can return no candidate
        const float cost = 1.85f*error + 0.34f*(start+finish) - e.prior - (e.context ? e.context->boost(history) : 0.f);
        Match current{cost,e.display};
        for(auto& m : best) if (current.cost<m.cost) std::swap(current,m);
    }
    int total=0;
    size_t used=0;
    for(auto& match : best) {
        const size_t end=used+(total ? 1u : 0u)+match.text.size();
        if(match.text.empty() || end>=size_t(capacity)) break;
        if(total) out[used++]='\n';
        std::memcpy(out+used,match.text.data(),match.text.size());
        used=end; out[used]='\0'; ++total;
    }
    return total;
}
} // namespace

extern "C" int kb_rank_filtered(const float* xy, int count, const char* context,
                                const char* blocked, char* out, int capacity) {
    if(!out || capacity<1) return 0;
    out[0]='\0';
    try {
        return rankPath(xy,count,context?context:"",blocked?blocked:"",out,capacity);
    } catch (...) {
        out[0]='\0'; // Never propagate exceptions across the C boundary.
        return 0;
    }
}

extern "C" int kb_rank(const float* xy, int count, const char* context,
                       char* out, int capacity) {
    return kb_rank_filtered(xy,count,context,nullptr,out,capacity);
}
