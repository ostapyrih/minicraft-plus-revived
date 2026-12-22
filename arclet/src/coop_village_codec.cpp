#include "coop/village_codec.h"
namespace coop {
// One mandatory presence mask even for an untouched village world. Nonzero row/column/value
// encodings are canonical; omission cannot silently restore consumed loot.
void writeVillage(Write &w,const world::village::VillageLedger &l) {
    uint8_t rows=0,cols[8]{};
    for(unsigned i=0;i<8;i++)for(unsigned j=0;j<8;j++)if(l.taken[i][j]){
        rows|=1u<<i;cols[i]|=1u<<j;
    }
    w.u8(rows);
    for(unsigned i=0;i<8;i++)if(rows&(1u<<i)){
        w.u8(cols[i]);
        for(unsigned j=0;j<8;j++)if(cols[i]&(1u<<j))w.u8(l.taken[i][j]);
    }
}
bool readVillage(Read &r,world::village::VillageLedger &l) {
    unsigned rows=r.u8();
    for(unsigned i=0;i<8;i++)if(rows&(1u<<i)){
        unsigned cols=r.u8();if(!cols)return false;
        for(unsigned j=0;j<8;j++)if(cols&(1u<<j)){
            l.taken[i][j]=uint8_t(r.u8());if(!l.taken[i][j])return false;
        }
    }
    return r.ok;
}
}
