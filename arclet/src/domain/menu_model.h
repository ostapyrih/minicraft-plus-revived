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
    static constexpr int searchLimit=22;
    char query[searchLimit+1]{};
    int matches=0,position=0;
    bool match(int i,bool craftingList) const {
        auto fold=[](char c){ return c>='A' && c<='Z' ? c+32 : int(c); };
        const char *name=names[craftingList?int(recipes[ids[i]].out):int(ids[i])];
        for (;*name;++name) {
            unsigned j=0;
            while (query[j] && fold(query[j])==fold(name[j])) ++j;
            if (!query[j]) return true;
        }
        return false;
    }
    int search(const char *text,bool craftingList,int selected) {
        int n=0;
        while (n<searchLimit && text[n]) { query[n]=text[n]; ++n; }
        query[n]=0;
        position=matches=0;
        for (int i=0;i<count;++i)
            if (match(i,craftingList) && matches++==0) selected=i;
        return selected;
    }
    int pageMatch(int direction,bool craftingList,int selected) {
        if (!matches) return selected;
        position=(position+direction+matches)%matches;
        int index=0;
        for (int i=0;i<count;++i)
            if (match(i,craftingList) && index++==position) return i;
        return selected;
    }
    void inventory(const Pack &pack) {
        count=pack.count;
        for (int i=0;i<count;i++) ids[i]=pack.slots[i].item;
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
