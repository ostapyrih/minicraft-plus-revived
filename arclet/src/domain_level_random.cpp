#include "domain/level_random.h"
namespace world {
LevelRandom::LevelRandom(uint64_t seed):v((seed^0x5deece66dULL)&0xffffffffffffULL) {}
uint32_t LevelRandom::bits(unsigned n){
    v=(v*0x5deece66dULL+11)&0xffffffffffffULL;
    return uint32_t(v>>(48-n));
}
uint64_t LevelRandom::nextLong(){
    uint64_t high=bits(32);
    uint32_t low=bits(32);
    return (high<<32)+low-((low>>31)?(uint64_t(1)<<32):0);
}
double LevelRandom::nextDouble(){
    uint64_t a=bits(26),b=bits(27);
    return double((a<<27)+b)/9007199254740992.0;
}
int LevelRandom::bound(uint32_t n){
    if (!(n&(n-1)))return int(uint64_t(n)*bits(31)>>31);
    for(;;){
        uint32_t b=bits(31),r=b%n;
        if(b-r+n-1<0x80000000u)return int(r);
    }
}
int LevelRandom::diff(int n){int a=bound(n);return a-bound(n);}
}
