// GPL-3.0. All names below are GAME-SIDE types, not claims about Arclet's future wire ABI.
// The future privileged host supplies both capabilities; never a player-side arc::Files.
#pragma once
#include "coop.h"
namespace persistent {
using coop::Session;using coop::View;using coop::Action;
struct Key{uint64_t owner,world;};
inline bool same(Key a,Key b){return a.owner==b.owner&&a.world==b.world;}
struct BlobId{uint8_t opaque[32]{};};
struct Manifest{Key key{};uint64_t revision=0;uint32_t seed=0,generator=0;BlobId blob{};};
enum class Status{OK,Unavailable,NotFound,Denied,Conflict,Invalid,Replay}; 
// Storage.createImmutable chooses a collision-safe identity for the exact bytes;
// two competing revision-N candidates must NEVER alias under the same mutable path.
struct Storage {
 void*ctx=nullptr;
 Status(*createImmutable)(void*,Key,const uint8_t*,unsigned,BlobId&)=nullptr;
 Status(*read)(void*,Key,const BlobId&,uint8_t*,unsigned,unsigned&)=nullptr;
};
struct Database {
 void*ctx=nullptr;
 Status(*current)(void*,Key,Manifest&)=nullptr;
 Status(*replaceIfCurrent)(void*,Key,uint64_t /*lease*/,uint64_t /*expected revision*/,const Manifest&)=nullptr;
};
struct Services{Database db{};Storage storage{};bool available()const{return db.current&&db.replaceIfCurrent&&storage.createImmutable&&storage.read;}};
// Deliberately unavailable until the platform exposes server-realm, scoped access to BOTH stores.
inline Services productionServices(){return {};}
enum {SCHEMA=1,CAP=coop::MAX_IMAGE+100};
struct Model{Key key{};Session session{};uint8_t verb[4]{},arg[4]{};uint64_t revision=0;};
inline void u64(coop::Write&w,uint64_t v){w.u32(v);w.u32(v>>32);}
inline uint64_t u64(coop::Read&r){uint64_t a=r.u32();return a|(uint64_t(r.u32())<<32);}
inline int encode(const Model&m,uint8_t*p){
 coop::Write w{p,CAP};w.u32(0x3144574d);w.u8(SCHEMA);u64(w,m.key.owner);u64(w,m.key.world);u64(w,m.revision);
 for(int i=0;i<4;i++){u64(w,m.session.ids[i]);w.u8(m.verb[i]);w.u8(m.arg[i]);}
 int n=coop::encode(m.session,p+w.n,CAP-w.n);return n?w.n+n:0;
}
inline bool decode(const Manifest&head,const uint8_t*p,unsigned n,Model&out){
 if(n>CAP||n<69)return false;
 coop::Read r{p,int(n)};if(r.u32()!=0x3144574d||r.u8()!=SCHEMA)return false;
 Model m;m.key.owner=u64(r);m.key.world=u64(r);m.revision=u64(r);
 if(!same(m.key,head.key)||m.revision!=head.revision||head.generator!=coop::GENERATOR)return false;
 for(int i=0;i<4;i++){m.session.ids[i]=u64(r);m.verb[i]=r.u8();m.arg[i]=r.u8();for(int j=0;j<i;j++)if(m.session.ids[i]&&m.session.ids[i]==m.session.ids[j])return false;}
 View v;if(!r.ok||!coop::decode(p+r.pos,int(n)-r.pos,v)||v.state.seed!=head.seed)return false;
 m.session.rev=v.rev;m.session.g.s=v.state;m.session.g.cache.clear();
 for(int i=0;i<4;i++){m.session.players[i]=v.players[i];m.session.seatMap[i]=255;}
 out=m;return true; // new authenticated connections, not saved transient UDP seats
}
inline Status load(const Services&svc,Key key,Model&out){
 if(!svc.available())return Status::Unavailable;Manifest m;auto s=svc.db.current(svc.db.ctx,key,m);
 if(s!=Status::OK)return s;if(!same(key,m.key)||!m.revision||m.generator!=coop::GENERATOR)return Status::Invalid;
 uint8_t data[CAP];unsigned n=0;s=svc.storage.read(svc.storage.ctx,key,m.blob,data,CAP,n);
 if(s!=Status::OK)return s;return decode(m,data,n,out)?Status::OK:Status::Invalid;
}
inline Status publish(const Services&svc,const Model&next,uint64_t expected,uint64_t lease){
 if(!svc.available())return Status::Unavailable;if(!lease||next.revision!=expected+1||!next.revision)return Status::Invalid;
 uint8_t bytes[CAP];auto n=encode(next,bytes);if(!n)return Status::Invalid;
 Manifest m{next.key,next.revision,next.session.g.s.seed,coop::GENERATOR,{}};auto st=svc.storage.createImmutable(svc.storage.ctx,next.key,bytes,n,m.blob);
 if(st!=Status::OK)return st;return svc.db.replaceIfCurrent(svc.db.ctx,next.key,lease,expected,m);
}
inline Status create(const Services&svc,Key key,uint32_t seed,uint64_t lease,Model&out){
 if(!key.owner||!key.world)return Status::Invalid;Model candidate;candidate.key=key;candidate.revision=1;candidate.session.open(seed);candidate.session.join(0,key.owner);
 auto st=publish(svc,candidate,0,lease);if(st==Status::OK)out=candidate;return st;
}
inline Status apply(const Services&svc,Model&live,uint64_t lease,unsigned seat,uint32_t seq,Action key,unsigned arg=0){
 if(!svc.available())return Status::Unavailable;if(seat>=4||live.session.seatMap[seat]>=4||!seq)return Status::Denied;
 unsigned id=live.session.seatMap[seat];auto ack=live.session.players[id].ack;
 if(seq==ack)return live.verb[id]==key&&live.arg[id]==arg?Status::Replay:Status::Conflict;
 if(seq!=ack+1u||live.revision==UINT64_MAX)return Status::Conflict;
 Model next=live;if(!next.session.cmd(seat,seq,key,arg))return Status::Invalid;
 next.verb[id]=key;next.arg[id]=arg;next.revision++;
 auto st=publish(svc,next,live.revision,lease);if(st==Status::OK)live=next;return st;
}
}
