#pragma once
#include "game.h"

namespace play {
// WorldGenDisplay.getSeed accepts only ASCII through its InputEntry. The
// unsigned representation preserves Java long wraparound without signed UB.
enum class SeedResult { Random, Value, Invalid };
inline SeedResult parseSeed(const char *text, uint64_t &value) {
    if (!*text) return SeedResult::Random;
    unsigned n=0;
    bool decimal=true, negative=text[0]=='-';
    uint64_t hash=1125899906842597ull;
    for (;text[n];++n) {
        const unsigned c=static_cast<unsigned char>(text[n]);
        if (n>=20) return SeedResult::Invalid;
        if ((c<'0'||c>'9') && !(negative && n==0)) decimal=false;
        hash=31*hash+c;
    }
    if (!decimal || n==20) { value=hash; return SeedResult::Value; }
    if (negative && n==1) return SeedResult::Invalid;
    uint64_t number=0;
    for (unsigned i=negative;i<n;++i) number=number*10+unsigned(text[i]-'0');
    if (number>uint64_t(INT64_MAX)+unsigned(negative)) return SeedResult::Invalid;
    value=negative ? 0-number : number;
    return SeedResult::Value;
}

// UI rows never double as item or network command identifiers.
struct MenuRows {
    static_assert(NR<=255 && ITEM_COUNT<=255);
    uint8_t ids[NR>int(ITEM_COUNT)?NR:int(ITEM_COUNT)]{};
    int count=0;
    void inventory(const State &s) {
        count=0;
        for (int i=0;i<ITEM_COUNT;++i) if (s.items[i]) ids[count++]=i;
    }
    void crafting(const State &s,unsigned stations) {
        count=0;
        for (int ready=1;ready>=0;--ready)
            for (int i=0;i<NR;++i) {
                const auto &r=recipes[i];
                if ((stations&(1u<<r.station)) && craftable(s,r)==bool(ready)) ids[count++]=i;
            }
    }
};
}
