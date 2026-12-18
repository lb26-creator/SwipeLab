// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "language_model.h"
#include <algorithm>
#include <array>
#include <string_view>

namespace swipelab {

// Supplementary dictionary entries outnumber the original words almost
// 300 to 1. With a noisy path, incidental matches have many more chances
// to win. Ask for stronger geometry from these competitors, but leave a
// close fit unaffected. Adding a nonnegative cost preserves index bounds.
inline float competitionPenalty(std::string_view word, float prior, float geometry) noexcept {
    if (geometry<=.40f) return 0.f;
    const float uncertainty=std::min(1.f,(geometry-.40f)/.45f);
    if (prior<0.f) return uncertainty*.35f; // dictionary only, retain both existing tiers

    // Model-source entries have topical or sentence support. Use the
    // number of distinct learned continuations as a weak frequency proxy.
    // This is neither a unigram probability nor a user's typing history.
    lm::Row row;
    row.select(0,0,lm::id(word));
    const auto continuations=row.last-row.first;
    return uncertainty*.08f/(1.f+.4f*float(continuations));
}

// A diagonal cut at a corner moves the following points along the path.
// Estimate a residual to a narrow neighborhood on the template, weighting
// the aligned term most heavily. A 35% floor preserves the index bound.
template<class Curve>
inline float localResidual(const Curve& gesture,const Curve& shape,float error,
                           float start,float finish,std::size_t letters) noexcept {
    // A short template does not provide enough interior turns. Strongly
    // anchored endpoints don't need extra warping. If either endpoint
    // is off by a key, don't let a local fit excuse the mismatch.
    if (letters<=3 || error<=.10f || start+finish<=.04f || std::max(start,finish)>=1.f)
        return 0.f;
    const auto distance=[](const auto& a,const auto& b) {
        const float dx=a.x-b.x, dy=a.y-b.y;
        return dx*dx+dy*dy;
    };
    constexpr int size=32;
    static_assert(std::tuple_size_v<Curve> == size);
    float raw=0,nearest=0;
    for (int i=0;i<size;++i) {
        const float point=distance(gesture[i],shape[i]);
        raw+=point;
        // Compare alternate samples from each end symmetrically.
        if (std::min(i,size-1-i)%2!=0) continue;
        float best=point;
        for (int j=std::max(0,i-3);j<=std::min(size-1,i+3);++j)
            best=std::min(best,distance(gesture[i],shape[j]));
        nearest+=best;
    }
    const float amount=std::min({1.f,(error-.10f)/.15f,(start+finish-.04f)/.10f,
                                 (1.f-std::max(start,finish))/.20f});
    const float delta=.50f*amount*(nearest/(size/2)-error);
    return std::max(delta,1.85f*(.35f*raw/size-error));
}

} // namespace swipelab
