// GPL-3.0. Universal Sessions wasm authority. No device storage or client tokens.
#include <arclet/server.h>
#include "generated_domain.inc"
static coop::Session realm;
static coop::Publisher snapshots;
static play::TileWindow regions[4];
ARC_SESSION_INIT(unsigned n) {
 if(!n||n>coop::MAX_PLAYERS)return 0;
 realm.open(0x100);snapshots.page=0;snapshots.rev=0;return 1;
}
ARC_SESSION_ACCEPT(unsigned long long account,unsigned seat) {
 if(!account||seat>=4)return 0;
 for(unsigned i=0;i<4;i++)if(!realm.ids[i]||realm.ids[i]==account)return 1;
 return 0;
}
int arc_event(int event,int seat,int size){
 if(event==ARC_TICK){realm.advance(6);return snapshots.nextWorld(realm,regions,packet);}
 if(seat<0||seat>=4)return 0;
 if(event==ARC_JOIN&&size==8){unsigned long long account=0;for(int i=0;i<8;i++)account|=static_cast<unsigned long long>(packet[i])<<(8*i);realm.join(seat,account);}
 else if(event==ARC_LEAVE)realm.leave(seat);
 else if(event==ARC_PACKET&&size>=0&&size<=230)coop::applyPacket(realm,seat,packet,size);
 return 0;
}
