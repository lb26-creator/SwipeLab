// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "lm_weights.h"
#include "lm_window.h"
#include <algorithm>
#include <iterator>

namespace swipelab::lm {
using Id = std::uint16_t;
using Key = std::uint64_t;

// ID zero is reserved for unknowns. Exact comparisons avoid hash collisions.
inline Id id(std::string_view word) noexcept {
    if (word.empty() || word.size() > 48) return 0;
    std::size_t lo=0, hi=std::size(weights::offsets)-1;
    while (lo < hi) {
        const auto mid = (lo+hi)/2;
        const auto off = weights::offsets[mid];
        const std::string_view token(weights::pool+off, weights::offsets[mid+1]-off);
        if (token == word) return Id(mid+1);
        if (token < word) lo=mid+1;
        else hi=mid;
    }
    return 0;
}

// Select all continuations for one context once, then binary search only
// that range for each candidate. The arrays live in the read-only image.
struct Row {
    const Key* first=weights::entries;
    const Key* last=weights::entries;

    void select(unsigned kind, Id older, Id recent) noexcept {
        if (!recent || (kind==1 && !older)) return;
        const Key start=(Key(kind)<<44) | (Key(older)<<32) | (Key(recent)<<20);
        first=std::lower_bound(std::begin(weights::entries),std::end(weights::entries),start);
        last=std::lower_bound(first,std::end(weights::entries),start+(Key(1)<<20));
    }
    float score(Id next) const noexcept {
        if (first==last) return 0.f;
        const auto target=((*first >> 20)<<12) | next;
        const auto it=std::lower_bound(first,last,target<<8);
        return it!=last && (*it>>8)==target ? float(*it & 255)/255.f : 0.f;
    }
};

class Predictor {
    // Compact inverted topic lists. Use the strongest cue, never sum
    // repeated mentions or let a word reinforce itself.
    std::array<Id,8> cues_{};
    float affinity(Id next) const noexcept {
        float strongest=0;
        for (std::size_t i=0;i<=used_;++i) {
            const auto cue=cues_[i];
            if (!cue || cue==next) continue;
            auto a=weights::starts[cue-1], b=weights::starts[next-1];
            const auto end=weights::starts[cue], limit=weights::starts[next];
            const float ambiguity=1.f+.18f*float((end-a)+(limit-b)-2);
            while (a<end && b<limit) {
                if (weights::topics[a]==weights::topics[b]) {
                    strongest=std::max(strongest,(.34f-.013f*float(i))/ambiguity);
                    break;
                }
                if (weights::topics[a]<weights::topics[b]) ++a;
                else ++b;
            }
        }
        return strongest;
    }

    Row pair_, triple_;
    std::array<Row,7> earlier_{};
    std::size_t used_=0;
    bool active_=false;
public:
    explicit Predictor(std::string_view prefix) noexcept {
        const Window window(prefix);
        if (!window.size()) return;
        const Id last=id(window.recent(0));
        cues_[0]=last;
        pair_.select(0,0,last);
        triple_.select(1,id(window.recent(1)),last);
        for (std::size_t i=1;i<window.size();++i) {
            cues_[i]=id(window.recent(i));
            earlier_[used_++].select(2,0,cues_[i]);
        }
        active_=true;
    }

    float boost(std::string_view candidate) const noexcept {
        if (!active_) return 0.f;
        const Id next=id(candidate);
        if (!next) return 0.f;
        // Favor direct evidence. Don't multiply correlated observations,
        // and cap the influence of earlier words even when several agree.
        const float local=std::max(.51f*pair_.score(next),.72f*triple_.score(next));
#ifdef SWIPELAB_NO_TOPICS
        float topic=0.f;
#else
        float topic=affinity(next);
#endif
        for (std::size_t i=0;i<used_;++i)
            topic=std::max(topic,earlier_[i].score(next)*(.43f-.027f*float(i)));
        return std::min(.68f,std::max(local,topic)+.30f*std::min(local,topic));
    }
};
} // namespace swipelab::lm
