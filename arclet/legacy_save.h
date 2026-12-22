#pragma once
#include "game.h"
namespace play {
struct OldMob {int16_t x,y;uint8_t depth,kind,hp;};
struct V1State {
 uint32_t version,seed,turn,rng;int16_t x,y;int8_t dx,dy;uint8_t depth,hp;
 uint16_t items[22],count; Edit edits[MAX_EDITS];OldMob mobs[MAX_MOBS];int16_t hitX,hitY;uint8_t hitD,damage,steps;
};
static_assert(sizeof(V1State)==1272,"legacy save layout changed");
inline bool migrate(const V1State&o,State&n){
 if(o.version!=1||o.count>MAX_EDITS)return false;
 n={};n.version=3;n.seed=o.seed;n.turn=o.turn;n.rng=o.rng;n.x=o.x;n.y=o.y;n.dx=o.dx;n.dy=o.dy;n.depth=o.depth;n.hp=o.hp;
 for(int i=0;i<22;i++)n.items[i]=o.items[i];
 n.count=o.count;for(int i=0;i<o.count;i++)n.edits[i]=o.edits[i];
 for(int i=0;i<MAX_MOBS;i++){auto&m=o.mobs[i];n.mobs[i]={m.x,m.y,m.depth,m.kind,m.hp,0,0,0};}
 n.hitX=o.hitX;n.hitY=o.hitY;n.hitD=o.hitD;n.damage=o.damage;n.steps=o.steps;n.hunger=n.stamina=10;
 return valid(n);
}
struct V2State {
 uint32_t version,seed,turn,rng;int16_t x,y;int8_t dx,dy;uint8_t depth,hp;
 uint16_t items[22],count;Edit edits[MAX_EDITS];Mob mobs[MAX_MOBS];int16_t hitX,hitY;uint8_t hitD,damage,steps,hunger,stamina;
};
static_assert(sizeof(V2State)==1284);
inline bool migrate(const V2State&o,State&n){
 if(o.version!=2||o.count>MAX_EDITS)return false;n={};n.version=3;n.seed=o.seed;n.turn=o.turn;n.rng=o.rng;n.x=o.x;n.y=o.y;n.dx=o.dx;n.dy=o.dy;n.depth=o.depth;n.hp=o.hp;
 for(int i=0;i<22;i++)n.items[i]=o.items[i];n.count=o.count;for(int i=0;i<o.count;i++)n.edits[i]=o.edits[i];for(int i=0;i<MAX_MOBS;i++)n.mobs[i]=o.mobs[i];
 n.hitX=o.hitX;n.hitY=o.hitY;n.hitD=o.hitD;n.damage=o.damage;n.steps=o.steps;n.hunger=o.hunger;n.stamina=o.stamina;return valid(n);
}

}
