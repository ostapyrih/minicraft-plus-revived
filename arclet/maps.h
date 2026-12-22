// GPL-3.0. Local slots are not the online catalog. One committed object per slot.
#pragma once
#include "coop.h"
#include "legacy_save.h"
#include <arclet/arclet.h>
namespace localmaps {
using namespace coop;
struct File{uint16_t size=0;uint8_t bytes[MAX_IMAGE]{};};
inline const char* name(int n){static const char* names[]={"map_a","map_b","map_c"};return n>=0&&n<3?names[n]:"";}
struct Maps {
 int slot=-1;File file{};View view{};Session stage{};bool damaged=false;
 bool contains(const char*key)const{ArcSaveEntry e{};for(unsigned i=0;arc::sys().saves->list(i,&e)==1;i++)if(!__builtin_strcmp(e.name,key))return true;return false;}
 bool exists(int n)const{return contains(name(n))||(n==0&&(contains("world2")||contains("world1")));}
 bool select(int n,Game&g){
  if(n<0||n>=3)return false;damaged=false;g.start(0x100u+uint32_t(n)*0x10001u);
  if(contains(name(n))){if(arc::sys().saves->read(name(n),0,&file.size,2)!=2||file.size>MAX_IMAGE||arc::sys().saves->read(name(n),2,file.bytes,file.size)!=file.size||!decode(file.bytes,file.size,view)){damaged=true;slot=-1;return false;}g.s=view.state;view.players[0].apply(g.s);g.dirty=false;}
  else if(n==0&&contains("world2")){V2State old;State prev;if(!arc::saveRead("world2",old)||!migrate(old,prev)){damaged=true;slot=-1;return false;}g.s=prev;}
  else if(n==0&&contains("world1")){V1State old;State prev;if(!arc::saveRead("world1",old)||!migrate(old,prev)){damaged=true;slot=-1;return false;}g.s=prev;}
  slot=n;g.cache.clear();return true;
 }
 bool put(const Session&s){if(slot<0)return false;int n=encode(s,file.bytes,MAX_IMAGE);if(!n)return false;file.size=n;return arc::saveWrite(name(slot),file);}
 bool save(const Game&g){if(slot<0)return false;stage.open(g.s.seed);stage.g.s=g.s;stage.players[0].read(g.s);return put(stage);}
};
}
