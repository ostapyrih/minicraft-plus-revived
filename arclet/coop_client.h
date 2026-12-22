// GPL-3.0. One game command protocol; two official Arclet transports.
#pragma once
#include "coop.h"
#include <arclet/arclet.h>
#include <arclet/sessions.h>
#include <stdio.h>
#include <string.h>
namespace coop {
struct LocalFile{uint16_t size=0;uint8_t bytes[MAX_IMAGE]{};};
struct Client {
 enum Step {Solo,Nearby,Creating,Starting,Finding,Joining,Resuming,Inviting,Online,Closing,Failed};
 Step step=Solo;bool host=false,playing=false,wasOnline=false,waiting=false;
 ArcLocal link{};arc::Sessions sessions;Session authority{};Publisher pub{};Subscriber sub{};
 LocalFile disk{};State solo{};bool soloDirty=false;
 uint32_t seq=0,sendAt=0,frame=0,diskRev=0;uint8_t key=0,arg=0;
 uint8_t priorMask=0;uint16_t nextGuest=10;
 int pick=0;char note[40]="",room[13]{};
 void set(const char*s){snprintf(note,sizeof note,"%s",s);}
 void resetView(){sub={};pub={};link={};priorMask=0;frame=0;playing=waiting=false;seq=sendAt=0;pick=0;}
 bool begin(Game&g,int option){
  if(step!=Solo)return false;solo=g.s;soloDirty=g.dirty;resetView();host=option==0;wasOnline=option>=2;set("");
  if(option<2){
   if((host?arc::local::host(link,WIRE):arc::local::scan(link,WIRE))<0){step=Failed;set("Nearby unavailable");return false;}
   step=Nearby;if(host){authority.open(0x100);diskRev=0;nextGuest=10;
    if(arc::saveRead("nearby_world",disk)){
     View old;if(!decode(disk.bytes,disk.size,old)){step=Failed;set("Bad host save; not replaced");return false;}
     // Nearby SDK identifies peer slots only for this room. Never grant a new
     // person an old guest's bag. Host and shared world resume; guests start fresh.
     authority.g.s=old.state;authority.g.cache.clear();authority.players[0]=old.players[0];authority.players[0].ack=0;authority.rev=old.rev;authority.ids[0]=1;
    }
   }return true;
  }
  bool ok=false;
  if(option==2){arc::SessionOptions o;o.maxPlayers=4;o.isPublic=false;o.allowLateJoin=true;o.mode=ARC_SESSION_WASM;o.tag="minicraft";ok=sessions.create(o);step=Creating;}
  else if(option==3){ok=sessions.find("minicraft",ARC_SESSION_WASM);step=Finding;}
  else{if(!arc::saveRead("last_room",room)||!room[0]||room[12]){set("No previous online room");step=Failed;return false;}ok=sessions.resume(room);step=Resuming;}
  if(!ok){set("Online unavailable");step=Failed;}return ok;
 }
 bool store(){if(authority.rev==diskRev)return true;int n=encode(authority,disk.bytes,MAX_IMAGE);if(!n)return false;disk.size=uint16_t(n);if(!arc::saveWrite("nearby_world",disk))return false;diskRev=authority.rev;return true;}
 void done(Game&g){if(!wasOnline)arc::local::leave(link);g.s=solo;g.cache.clear();g.dirty=soloDirty;resetView();step=Solo;host=false;set("");}
 void stop(Game&g){if(step==Solo)return;if(wasOnline&&room[0]&&!sessions.busy()&&sessions.leave(room)){step=Closing;playing=false;return;}if(sessions.busy()){set("Wait for request");return;}done(g);}
 void hostCommand(unsigned seat,const uint8_t*p,int n){
  if(!applyPacket(authority,seat,p,n))return;
  if(!store()){set("Host save failed; stopped");step=Failed;playing=false;} // Don't emit a snapshot ACK before save succeeds.
 }
 void poll(Game&g){
  if(step==Solo||step==Failed)return;++frame;
  if(wasOnline&&sessions.busy()){
   int code=sessions.poll();if(!code)return;
   if(code!=200){snprintf(note,sizeof note,"Arclet error %d",code);step=Failed;playing=false;return;}
   if(step==Closing){done(g);return;}auto&r=sessions.result;
   if(step==Finding){if(!r.count||!sessions.join(r.entries[0].code)){step=Failed;set("No invited room");return;}step=Joining;return;}
   if(step==Creating||step==Joining||step==Resuming){
    snprintf(room,sizeof room,"%.12s",r.code);if(!room[0]){step=Failed;set("No room code");return;}
    arc::saveWrite("last_room",room);
    if(step==Creating){if(!sessions.start(room)){step=Failed;set("Start failed");return;}step=Starting;return;}
   }
   step=Online;
  }
  if(step!=Online&&step!=Nearby)return;
  if((wasOnline?arc::match::poll(link):arc::local::poll(link))<0){step=Failed;set("Transport unavailable");playing=false;return;}
  if(link.state==ARC_LOCAL_LOST){step=Failed;set("Lost link; no solo switch");playing=false;return;}
  if(link.state!=ARC_LOCAL_PLAYING)return;
  if(link.slot>=4){step=Failed;set("Invalid player seat");return;}
  if(host){
   for(unsigned i=0;i<4;i++){unsigned bit=1u<<i;if((priorMask&bit)&&!(link.players&bit)){authority.leave(i);
      if(i)for(unsigned j=1;j<4;j++){bool mapped=false;for(auto ix:authority.seatMap)if(ix==j)mapped=true;if(!mapped){authority.ids[j]=0;authority.players[j]=Actor{};}}}
    if((link.players&bit)&&!(priorMask&bit))authority.join(i,i?++nextGuest:1);}
   priorMask=link.players;
   if(link.size&&link.sender>0&&link.sender<4)hostCommand(link.sender,link.data,link.size);
   if(step!=Nearby)return;
   int n=pub.next(authority,link.data);if(n){sub.recv(link.data,n);link.size=n;arc::local::send(link);}
  }else if(link.size&&link.sender==(wasOnline?255:0))sub.recv(link.data,link.size);
  unsigned seat=link.slot;if(!sub.view.forSeat(seat,g.s))return;
  g.dirty=false;playing=true;auto &actor=sub.view.players[sub.view.map[seat]];
  if(waiting&&actor.ack>=seq)waiting=false;
  if(waiting&&(!sendAt||frame-sendAt>=4)){
   int n=commandPacket(link.data,seq,Action(key),arg);link.size=n;
   if(host)hostCommand(seat,link.data,n);else if(wasOnline)arc::match::send(link);else arc::local::send(link);
   sendAt=frame;
  }
 }
 bool send(Action a,uint8_t argument=0){if(!playing||waiting||sub.view.map[link.slot]>=4)return false;seq=sub.view.players[sub.view.map[link.slot]].ack+1u;if(!seq)return false;key=a;arg=argument;waiting=true;sendAt=0;return true;}
 void lobbyAction(){if(step!=Nearby)return;if(link.state==ARC_LOCAL_SEARCH&&link.rooms[pick])arc::local::join(link,link.rooms[pick]);
  else if(link.state==ARC_LOCAL_LOBBY){if(host)arc::local::start(link);else arc::local::ready(link);}}
 const char* status()const{if(*note)return note;if(step!=Nearby)return step==Online?"Sync online game":"Contacting Arclet...";
  switch(link.state){case ARC_LOCAL_SEARCH:return link.rooms[pick]?"A: join listed room":"Looking for host...";case ARC_LOCAL_LOBBY:return host?"A: start when ready":"A: mark ready";case ARC_LOCAL_PLAYING:return "Sync nearby game";default:return "Joining nearby...";}}
};
}
