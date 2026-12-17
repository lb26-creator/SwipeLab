// SPDX-License-Identifier: Apache-2.0
// Internal helpers included within the gesture engine's anonymous namespace.
// Make the full curve only while indexing or after the coarse search passes.
bool spell(Text word, Curve& out) {
    static const auto keys=[] {
        std::array<Point,26> points{};
        for (unsigned i=0;i<26;++i) points[i]=center(char('a'+i));
        return points;
    }();
    if (word.size()<2 || word.size()>24) return false;
    std::array<Point,24> points;
    std::array<float,24> lengths;
    lengths[0]=0.f;
    for (size_t i=0;i<word.size();++i) {
        const char c=lower(word[i]);
        if (!swipelab::isLetter(c)) return false;
        points[i]=keys[c-'a'];
        if (i) lengths[i]=lengths[i-1]+std::sqrt(squared(points[i],points[i-1]));
    }
    const size_t last=word.size()-1;
    if (lengths[last]<.35f) return false;
    out.front()=points[0]; out.back()=points[last];
    size_t r=1;
    for (size_t i=1;i+1<out.size();++i) {
        const float d=lengths[last]*float(i)/float(out.size()-1);
        while (r<last && lengths[r]<d) ++r;
        const float t=(d-lengths[r-1])/(lengths[r]-lengths[r-1]);
        const auto a=points[r-1],b=points[r];
        out[i]={a.x+t*(b.x-a.x),a.y+t*(b.y-a.y)};
    }
    return true;
}

#ifndef SWIPELAB_SMALL
// Each byte encodes the centroid of four consecutive template samples.
// Mean squared distance bounds the squared distance between the means.
// Discount the full rounding interval so the bound can only reject a
// candidate that would fail the exact test or miss the current top three.
struct CoarsePath {
    std::uint32_t offset;
    std::uint8_t length, level;
    std::array<std::uint8_t,8> cells;
};

Point mean4(const Curve& line,size_t bin) {
    Point m{};
    for (size_t i=bin*4;i<bin*4+4;++i) {
        m.x+=line[i].x; m.y+=line[i].y;
    }
    return {m.x*.25f,m.y*.25f};
}

struct EnglishIndex {
    struct Bucket { std::uint32_t start=0, end=0; };
    std::array<Bucket,676> buckets{};
    std::array<Point,26> keys{};
    std::vector<CoarsePath> paths;

    EnglishIndex() {
        using namespace swipelab::english;
        paths.reserve(count);
        for (size_t i=0;i<26;++i) keys[i]=center(char('a'+i));
        for (size_t n=0;n<std::size(chunks);++n) {
            Text rest(chunks[n]);
            while (!rest.empty()) {
                const size_t stop=rest.find(' ');
                if (stop==Text::npos || stop<3) break;
                const Text word=rest.substr(1,stop-1);
                CoarsePath item{};
                item.offset=std::uint32_t(n*sizeof(chunks[0])+(word.data()-chunks[n]));
                item.length=std::uint8_t(word.size());
                item.level=std::uint8_t(rest[0]-'0');
                rest.remove_prefix(stop+1);
                Curve shape;
                if (!spell(word,shape)) continue;
                for (size_t i=0;i<8;++i) {
                    auto p=mean4(shape,i);
                    item.cells[i]=std::uint8_t(int(p.x*2+.5f)+20*int(p.y*4+.5f));
                }
                auto& range=buckets[(word.front()-'a')*26+word.back()-'a'];
                if (!range.end) range.start=std::uint32_t(paths.size());
                paths.push_back(item);
                range.end=std::uint32_t(paths.size());
            }
        }
    }

    template<class Cutoff,class Visit>
    void search(const Curve& trace,Cutoff cutoff,Visit visit) const {
        using swipelab::english::chunks;
        float bounds[8][220];
        for (size_t i=0;i<8;++i) {
            const auto p=mean4(trace,i);
            for (int j=0;j<220;++j) {
                const float x=std::max(0.f,std::fabs(p.x-.5f*(j%20))-.251f);
                const float y=std::max(0.f,std::fabs(p.y-.25f*(j/20))-.126f);
                bounds[i][j]=x*x+y*y;
            }
        }
        for (unsigned a=0;a<26;++a) {
            const auto first=squared(trace.front(),keys[a]);
            if (first>4.f) continue;
            for (unsigned b=0;b<26;++b) {
                const auto last=squared(trace.back(),keys[b]);
                if (last>4.f) continue;
                const auto range=buckets[a*26+b];
                for (auto j=range.start;j<range.end;++j) {
                    const auto& entry=paths[j];
                    const auto& c=entry.cells;
                    const float prior=entry.level==2 ? 0.f : entry.level==1 ? -.35f : -.65f;
                    // The public scorer promises a maximum bonus of 1.61.
                    float limit=(cutoff()+1.611f+prior-.34f*(first+last))/1.85f;
#ifdef SWIPELAB_ALIGNMENT
                    limit/=.35f;
#endif
                    limit=8.f*std::min(1.651f,limit);
                    float bound=bounds[2][c[2]]+bounds[5][c[5]]+bounds[1][c[1]]+bounds[6][c[6]];
                    if (bound>limit) continue;
                    bound+=bounds[0][c[0]]+bounds[3][c[3]]+bounds[4][c[4]]+bounds[7][c[7]];
                    if (bound>limit) continue;
                    const auto row=entry.offset/sizeof(chunks[0]),col=entry.offset%sizeof(chunks[0]);
                    const Text word(chunks[row]+col,entry.length);
                    Curve shape;
                    if (spell(word,shape)) visit(word,prior,shape);
                }
            }
        }
    }
};
#endif
