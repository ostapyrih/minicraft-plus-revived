// GPL-3.0. Shared single-writer rules, independent of screen, transport, or radio.
#pragma once
#include "game.h"
namespace coop {
using namespace play;
constexpr unsigned MAX_PLAYERS=4,GENERATOR=1;
enum Action:unsigned char {Left=1,Right,Up,Down,Use,Craft,Place};
struct Actor {
 int16_t x=0,y=0;int8_t dx=0,dy=1;uint8_t depth=0,hp=10,steps=0,hunger=10,stamina=10;
 uint16_t items[ITEM_COUNT]{},wear[ITEM_COUNT]{};uint32_t ack=0;
 void read(const State&s){x=s.x;y=s.y;dx=s.dx;dy=s.dy;depth=s.depth;hp=s.hp;steps=s.steps;hunger=s.hunger;stamina=s.stamina;for(int i=0;i<ITEM_COUNT;i++){items[i]=s.items[i];wear[i]=s.wear[i];}}
 void apply(State&s)const{s.x=x;s.y=y;s.dx=dx;s.dy=dy;s.depth=depth;s.hp=hp;s.steps=steps;s.hunger=hunger;s.stamina=stamina;for(int i=0;i<ITEM_COUNT;i++){s.items[i]=items[i];s.wear[i]=wear[i];}}
 bool valid()const{return x>=-32000&&x<=32000&&y>=-32000&&y<=32000&&dx*dx+dy*dy==1&&depth<=3&&hp&&hp<=10&&stamina<=10&&hunger<=10;}
};
struct Session {
 play::Game g{};Actor players[4]{};uint64_t ids[4]{};uint8_t seatMap[4]={255,255,255,255};uint32_t rev=0;
 void open(uint32_t seed){g.start(seed);for(auto&p:players)p=Actor{};for(auto&i:ids)i=0;for(auto&m:seatMap)m=255;rev=1;}
 bool join(unsigned seat,uint64_t id){
  if(seat>=4||!id||rev==UINT32_MAX)return false;
  unsigned index=4;for(unsigned i=0;i<4;i++)if(ids[i]==id){index=i;break;}
  if(index==4)for(unsigned i=0;i<4;i++)if(!ids[i]){index=i;break;}
  if(index==4)return false;
  if(seatMap[seat]==index)return true;
  if(seatMap[seat]!=255)return false;
  for(unsigned i=0;i<4;i++)if(seatMap[i]==index)return false;
  ids[index]=id;seatMap[seat]=index;++rev;return true;
 }
 void leave(unsigned seat){if(seat<4&&seatMap[seat]!=255&&rev<UINT32_MAX){seatMap[seat]=255;++rev;}}
 bool cmd(unsigned seat,uint32_t seq,Action key,unsigned arg=0){
  if(seat>=4||seatMap[seat]>=4||!seq||rev==UINT32_MAX||key<Left||key>Place||
     (key==Craft?arg>=unsigned(NR):key==Place?arg>=ITEM_COUNT:arg!=0))return false;
  auto&p=players[seatMap[seat]];if(seq!=p.ack+1u)return false;
  p.apply(g.s);
  switch(key){case Left:g.move(-1,0);break;case Right:g.move(1,0);break;case Up:g.move(0,-1);break;case Down:g.move(0,1);break;case Use:g.action();break;case Craft:g.make(arg);break;case Place:g.useItem(Item(arg));break;}
  p.read(g.s);p.ack=seq;++rev;return true; // Rejected gameplay actions still ACK; no repeated spend/drop.
 }
};
// Wire format is explicit little-endian, not object layout. A snapshot holds one
// revision of shared edits, entities and four inventories, no account IDs.
enum {WIRE=2,COMMAND=0xc1,SNAPSHOT=0xc2,CHUNK=211,MAX_IMAGE=2300,MAX_PAGE=(MAX_IMAGE+CHUNK-1)/CHUNK};
struct Write {
 uint8_t*p;int cap,n=0;bool ok=true;
 void u8(unsigned v){if(n==cap){ok=false;return;}p[n++]=uint8_t(v);}
 void u16(unsigned v){u8(v);u8(v>>8);}
 void u32(uint32_t v){u16(v);u16(v>>16);}
};
struct Read {
 const uint8_t*p;int n,pos=0;bool ok=true;
 unsigned u8(){if(pos==n){ok=false;return 0;}return p[pos++];}
 unsigned u16(){unsigned a=u8();return a|(u8()<<8);}
 uint32_t u32(){uint32_t a=u16();return a|(uint32_t(u16())<<16);}
};
struct View {
 State state{};Actor players[4]{};uint8_t map[4]={255,255,255,255};uint32_t rev=0;
 bool forSeat(unsigned seat,State&out)const{if(seat>=4||map[seat]>=4)return false;out=state;players[map[seat]].apply(out);return true;}
};
inline int encode(const Session&t,uint8_t*out,int limit){
 Write w{out,limit};auto&s=t.g.s;w.u8(WIRE);w.u8(GENERATOR);w.u32(t.rev);w.u32(s.seed);w.u32(s.turn);w.u32(s.rng);
 w.u8(ITEM_COUNT);for(auto i:t.seatMap)w.u8(i);
 for(const auto&p:t.players){w.u16(p.x);w.u16(p.y);w.u8(p.dx);w.u8(p.dy);w.u8(p.depth);w.u8(p.hp);w.u8(p.steps);w.u8(p.hunger);w.u8(p.stamina);w.u32(p.ack);for(auto q:p.items)w.u16(q);unsigned used=0;for(auto q:p.wear)if(q)++used;w.u8(used);for(int i=0;i<ITEM_COUNT;i++)if(p.wear[i]){w.u8(i);w.u16(p.wear[i]);}}
 w.u16(s.hitX);w.u16(s.hitY);w.u8(s.hitD);w.u8(s.damage);w.u16(s.count);
 for(unsigned i=0;i<s.count;i++){auto&e=s.edits[i];w.u16(e.x);w.u16(e.y);w.u8(e.depth);w.u8(e.tile);}
 for(auto&m:s.mobs){w.u16(m.x);w.u16(m.y);w.u8(m.depth);w.u8(m.kind);w.u8(m.hp);w.u8(m.hurtTime);w.u8(m.kx);w.u8(m.ky);}
 return w.ok?w.n:0;
}
inline bool decode(const uint8_t*p,int size,View&out){
 if(size<2||size>MAX_IMAGE)return false;
 Read r{p,size};unsigned schema=r.u8();if((schema!=1&&schema!=WIRE)||r.u8()!=GENERATOR)return false;
 View v{};auto&s=v.state;s.version=3;v.rev=r.u32();s.seed=r.u32();s.turn=r.u32();s.rng=r.u32();
 unsigned itemN=schema==1?22:r.u8();if(itemN>ITEM_COUNT||itemN<22)return false;unsigned used=0;for(auto&i:v.map){i=r.u8();if(i!=255){if(i>=4||(used&(1u<<i)))return false;used|=1u<<i;}}
 for(auto&a:v.players){a.x=int16_t(r.u16());a.y=int16_t(r.u16());a.dx=int8_t(r.u8());a.dy=int8_t(r.u8());a.depth=r.u8();a.hp=r.u8();a.steps=r.u8();a.hunger=r.u8();a.stamina=r.u8();a.ack=r.u32();for(unsigned i=0;i<itemN;i++)a.items[i]=r.u16();if(schema>=2){unsigned ct=r.u8();if(ct>itemN)return false;for(unsigned i=0;i<ct;i++){unsigned k=r.u8();auto val=r.u16();if(k>=itemN||!a.items[k]||a.wear[k]||!val||val>=unsigned(rules::maxDur(gear(Item(k)).t,gear(Item(k)).level)))return false;a.wear[k]=val;}}if(!a.valid())return false;}
 s.hitX=int16_t(r.u16());s.hitY=int16_t(r.u16());s.hitD=r.u8();s.damage=r.u8();s.count=r.u16();if(s.count>MAX_EDITS||s.hitD>3)return false;
 for(unsigned i=0;i<s.count;i++){auto&e=s.edits[i];e.x=int16_t(r.u16());e.y=int16_t(r.u16());e.depth=r.u8();e.tile=world::Tile(r.u8());}
 for(auto&m:s.mobs){m.x=int16_t(r.u16());m.y=int16_t(r.u16());m.depth=r.u8();m.kind=r.u8();m.hp=r.u8();m.hurtTime=r.u8();m.kx=int8_t(r.u8());m.ky=int8_t(r.u8());}
 v.players[0].apply(s);if(!v.rev||!r.ok||r.pos!=size||!play::valid(s))return false;out=v;return true;
}
inline int commandPacket(uint8_t*p,uint32_t seq,Action a,uint8_t arg){Write w{p,8};w.u8(COMMAND);w.u8(WIRE);w.u32(seq);w.u8(a);w.u8(arg);return w.n;}
inline bool applyPacket(Session&s,unsigned actualSeat,const uint8_t*p,int n){
 if(n!=8||p[0]!=COMMAND||p[1]!=WIRE)return false;Read r{p+2,6};auto seq=r.u32();auto action=Action(r.u8());return s.cmd(actualSeat,seq,action,r.u8());
}
struct Publisher {
 uint8_t bytes[MAX_IMAGE]{};int length=0,page=0;uint32_t rev=0;
 int next(const Session&s,uint8_t*p){if(!page&&s.rev!=rev){length=encode(s,bytes,MAX_IMAGE);rev=length?s.rev:0;}if(!length)return 0;
  Write w{p,230};int count=(length+CHUNK-1)/CHUNK,off=CHUNK*page;w.u8(SNAPSHOT);w.u8(WIRE);w.u32(rev);w.u16(length);w.u8(page);for(int i=off;i<length&&i<off+CHUNK;i++)w.u8(bytes[i]);page=(page+1)%count;return w.n;
 }
};
struct Subscriber {
 View view{};uint8_t bytes[MAX_IMAGE]{};unsigned mask=0;int len=0;uint32_t assembling=0;
 bool recv(const uint8_t*p,int n){
  if(n<10||n>230||p[0]!=SNAPSHOT||p[1]!=WIRE)return false;
  Read r{p+2,n-2};auto rev=r.u32();int total=r.u16(),pg=r.u8();
  if(!rev||rev<=view.rev||rev<assembling||total<1||total>MAX_IMAGE||pg>=(total+CHUNK-1)/CHUNK)return false;
  int off=pg*CHUNK,sz=(total-off)>CHUNK?CHUNK:total-off;
  if(n!=9+sz)return false;
  if(assembling!=rev){assembling=rev;mask=0;len=total;}if(len!=total)return false;
  for(int i=0;i<sz;i++)bytes[off+i]=p[9+i];mask|=1u<<pg;
  if(mask!=(1u<<((total+CHUNK-1)/CHUNK))-1u)return false;
  Read head{bytes+2,total-2};if(head.u32()!=rev||!decode(bytes,total,view)){mask=0;return false;}return true;
 }
};
}
