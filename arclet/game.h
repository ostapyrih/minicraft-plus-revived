#pragma once
#include "world.h"
#include "recipes.h"
#include "interaction.h"
#include "tool_rules.h"
namespace play {
using namespace world;
constexpr int MAX_EDITS=192,MAX_MOBS=5,NR=int(sizeof(recipes)/sizeof(Recipe));
struct Gear {rules::Tool t;int level;};
inline Gear gear(Item i){using namespace rules;switch(i){
 case Iwoodpickaxe:return {Pickaxe,0};case Irockpickaxe:return {Pickaxe,1};case Iironpickaxe:return {Pickaxe,2};case Igoldpickaxe:return {Pickaxe,3};case Igempickaxe:return {Pickaxe,4};
 case Iwoodsword:return {Sword,0};case Irocksword:return {Sword,1};case Iironsword:return {Sword,2};case Igoldsword:return {Sword,3};case Igemsword:return {Sword,4};
 case Iwoodaxe:return {Axe,0};case Irockaxe:return {Axe,1};case Iironaxe:return {Axe,2};case Igoldaxe:return {Axe,3};case Igemaxe:return {Axe,4};case Iwoodshovel:return {Shovel,0};default:return {NoTool,0};}}
struct Edit {int16_t x,y;uint8_t depth;Tile tile;};
struct Mob {int16_t x,y;uint8_t depth,kind,hp,hurtTime;int8_t kx,ky;};
struct State{
 uint32_t version,seed,turn,rng;int16_t x,y;int8_t dx,dy;uint8_t depth,hp;
 uint16_t items[ITEM_COUNT],wear[ITEM_COUNT],count; Edit edits[MAX_EDITS];Mob mobs[MAX_MOBS];
 int16_t hitX,hitY;uint8_t hitD,damage,steps,hunger,stamina;
};
static_assert(sizeof(State)<2048,"small persistent state");
inline bool valid(const State&s){
 if(s.version!=3||s.count>MAX_EDITS||s.depth>3||s.hp>10||s.hp==0||s.hunger>10||s.stamina>10|| (s.dx*s.dx+s.dy*s.dy)!=1)return false;
 for(unsigned i=0;i<s.count;i++)if(s.edits[i].depth>3||s.edits[i].tile>=TILE_COUNT)return false;
 for(int i=0;i<ITEM_COUNT;i++)if(s.wear[i]&&(!s.items[i]||s.wear[i]>=rules::maxDur(gear(Item(i)).t,gear(Item(i)).level)))return false;
 for(auto&m:s.mobs)if(m.depth>3||m.kind>2||m.hp>20)return false;
 return true;
}
inline bool craftable(const State&s,const Recipe&r){return s.items[r.a]>=r.qa&&s.items[r.b]>=r.qb;}
inline bool craft(State&s, const Recipe&r){
 if(!craftable(s,r)||s.items[r.out]>65535-r.qty)return false;
 s.items[r.a]-=r.qa;s.items[r.b]-=r.qb;if(r.qa)s.wear[r.a]=0;if(r.qb)s.wear[r.b]=0;s.items[r.out]+=r.qty;return true;
}
inline void give(State&s,Item i,int n){s.items[i]=uint16_t(s.items[i]>65535-n?65535:s.items[i]+n);}
inline int findEdit(const State&s,int x,int y,int d){for(int i=s.count;i--;)if(s.edits[i].x==x&&s.edits[i].y==y&&s.edits[i].depth==d)return i;return -1;}
inline bool set(State&s,int x,int y,int d,Tile t){int i=findEdit(s,x,y,d);if(i<0){if(s.count>=MAX_EDITS)return false;i=s.count++;}s.edits[i]={int16_t(x),int16_t(y),uint8_t(d),t};return true;}
inline unsigned random(State&s,unsigned bound){uint32_t a=s.rng;a^=a<<13;a^=a>>17;a^=a<<5;s.rng=a;return a%bound;}
struct Game {
 State s{};Cache cache{};
 const char* msg="D-pad move  A use  B bag";bool dirty=false;
 void start(uint32_t seed=0x100){s={};s.version=3;s.seed=seed;s.rng=seed|1;s.hp=10;s.stamina=s.hunger=10;s.dy=1;cache.clear();
 // Deterministic landing and stair link keep unlucky generation from stranding a new game.
 for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++)set(s,x,y,0,grass);
 for(int x=-1;x<=1;x++)set(s,x,2,0,tree);
 set(s,2,0,0,stairsdown);set(s,2,0,1,stairsup);
 s.mobs[0]={-2,0,0,0,3};dirty=true;}
 Tile tile(int x,int y,int d){int i=findEdit(s,x,y,d);return i>=0?s.edits[i].tile:cache.read(s.seed,x,y,d);}
 bool station(unsigned type=1){Tile target=type==1?workbench:type==2?furnacestation:anvilstation;return !type||tile(s.x+1,s.y,s.depth)==target||tile(s.x-1,s.y,s.depth)==target||tile(s.x,s.y+1,s.depth)==target||tile(s.x,s.y-1,s.depth)==target;}
 Item best(rules::Tool kind)const{Item found=ITEM_COUNT;int level=-1;for(int i=0;i<ITEM_COUNT;i++){auto a=gear(Item(i));if(s.items[i]&&a.t==kind&&a.level>level){level=a.level;found=Item(i);}}return found;}
 void finishWear(Item i,int remain){auto a=gear(i);int maximum=rules::maxDur(a.t,a.level);if(rules::depleted(remain,maximum)){--s.items[i];s.wear[i]=0;}else s.wear[i]=maximum-remain;}
 Mob* mob(int x,int y){for(auto&m:s.mobs)if(m.hp&&m.depth==s.depth&&m.x==x&&m.y==y)return &m;return nullptr;}
 bool traversable(int x,int y){return x>=-32000&&x<=32000&&y>=-32000&&y<=32000&&pass(tile(x,y,s.depth),s.items[Iboat]);}
 void tick(){
  ++s.turn;dirty=true;
  if(s.turn%4==0&&s.stamina<10)++s.stamina;
  if(s.turn%32==0&&s.hunger)--s.hunger;
  if(s.turn%16==0&&s.hunger>5&&s.hp<10){rules::Combat v{int(s.hp),0,0,0,false};rules::heal(v,1,10);s.hp=v.hp;}
  for(auto&m:s.mobs)if(m.hurtTime)--m.hurtTime;
  if(s.turn%25==0&&s.damage){int damaged=s.damage;rules::recover(damaged);s.damage=damaged;}
  if(s.turn%24==0){for(auto &m:s.mobs){if(m.hp&&m.depth==s.depth&&((m.x-s.x)*(int64_t(m.x)-s.x)+(m.y-s.y)*(int64_t(m.y)-s.y))>400)m.hp=0;
   if(!m.hp){int x=s.x+int(random(s,13))-6,y=s.y+int(random(s,9))-4;if((x!=s.x||y!=s.y)&&traversable(x,y)&&!mob(x,y)){uint8_t k=s.depth||s.turn%160>80?1+random(s,2):0;m={int16_t(x),int16_t(y),s.depth,k,uint8_t(k==0?3:6)};}break;}}}
  if(s.turn%3)return;
  for(auto&m:s.mobs){if(!m.hp||m.depth!=s.depth)continue;int dx=0,dy=0;
   if(!m.kind){const int r=random(s,5);dx=(r==1)-(r==2);dy=(r==3)-(r==4);}
   else{int ax=s.x-m.x,ay=s.y-m.y;if((ax<0?-ax:ax)+(ay<0?-ay:ay)==1){
    if(s.turn%9==0&&--s.hp==0){s.hp=10;s.x=s.y=0;s.depth=0;msg="Respawned";return;}continue;}
    if(ax&&(!ay||s.turn%2))dx=(ax>0)-(ax<0);else dy=(ay>0)-(ay<0);}
   int x=m.x+dx,y=m.y+dy;if((x!=s.x||y!=s.y)&&traversable(x,y)&&!mob(x,y)){m.x=x;m.y=y;}
  }
 }
 bool move(int dx,int dy){s.dx=dx;s.dy=dy;int x=s.x+dx,y=s.y+dy;bool ok=traversable(x,y)&&!mob(x,y);
  if(ok){s.x=x;s.y=y;++s.steps;s.damage=0;}tick();return ok;}
 bool make(unsigned i){if(i>=unsigned(NR)||(recipes[i].station&&!station(recipes[i].station))){msg=i>=unsigned(NR)?"No recipe":recipes[i].station==2?"Need furnace":recipes[i].station==3?"Need anvil":"Need workbench";return false;}if(!craft(s,recipes[i])){msg="Need materials";return false;}msg=names[recipes[i].out];tick();return true;}
 bool useItem(Item item){
  if(!s.items[item])return false;
  if(item==Iapple){int count=s.items[item],h=s.hunger,st=s.stamina;if(!rules::eat(count,h,st,1,false,false))return false;s.hunger=h;s.stamina=st;s.items[item]=count;msg="Ate apple";tick();return true;}
  else{Tile t=item==Iworkbench?workbench:item==Ifurnace?furnacestation:item==Ianvil?anvilstation:item==Iplank?floorplank:item==Iplankwall?wallplank:item==Iwooddoor?door:item==Iwoodfence?fence:item==Itorch?torch:item==Iacorn?tree:TILE_COUNT;
   if(t==TILE_COUNT)return false;int x=s.x+s.dx,y=s.y+s.dy;Tile old=tile(x,y,s.depth);
   if(mob(x,y)||(old!=grass&&old!=dirt&&old!=sand&&old!=asheddirt))return false;
   if(!set(s,x,y,s.depth,t)){msg="World edit limit";return false;}}
  --s.items[item];msg="Used";tick();return true;
 }
 bool takeStairs(Tile t,int x,int y){
  int d=s.depth+(t==stairsdown?1:-1);if(d<0||d>3)return false;
  if(!set(s,x,y,d,t==stairsdown?stairsup:stairsdown)){msg="World edit limit";return false;}
  s.depth=d;s.x=x;s.y=y;s.damage=0;msg=d?"Underground":"Surface";tick();return true;}
 bool action(){
  int x=s.x+s.dx,y=s.y+s.dy,d=s.depth;Tile t=tile(x,y,d);
  if(auto*m=mob(x,y)){int baseRoll=random(s,2),bonus=0;Item weapon=best(rules::Sword);if(weapon==ITEM_COUNT)weapon=best(rules::Axe);if(weapon!=ITEM_COUNT){auto a=gear(weapon);int left=rules::maxDur(a.t,a.level)-s.wear[weapon];
      bonus=rules::attackBonus(a.t,a.level,left,false,true,random(s,rules::bonusBound(a.t,a.level)));finishWear(weapon,left);}int hit=rules::playerDamage(baseRoll,bonus);
    rules::Combat v{m->hp,m->hurtTime,m->kx,m->ky,false};rules::doHurt(v,hit,s.dx,s.dy);
    m->hp=v.hp<0?0:v.hp;m->hurtTime=v.hurtTime;m->kx=v.kx;m->ky=v.ky;
    if(v.hurtTime==10&&v.kx+v.ky){int mx=m->x+(v.kx>0)-(v.kx<0),my=m->y+(v.ky>0)-(v.ky<0);if(traversable(mx,my)&&!mob(mx,my)){m->x=mx;m->y=my;}}if(!m->hp&&m->kind==2)give(s,Islime,1);msg=m->hp?"Hit":"Defeated";tick();return true;}
  if(t==stairsdown||t==stairsup)return takeStairs(t,x,y);
  Tile under=tile(s.x,s.y,d);if((under==stairsdown||under==stairsup)&&pass(t,false))return takeStairs(under,s.x,s.y);
  if(t==door||t==opendoor){if(!set(s,x,y,d,t==door?opendoor:door))return false;tick();return true;}
  if(t==workbench||t==furnacestation||t==anvilstation){msg="B: crafting";return false;}
  const bool wood=t==tree,stone=t==rock||t==hardrock||t==lavastone,ore=t==ironore||t==goldore||t==gemore||t==lapis;
  if(!wood&&!stone&&!ore){msg="Face a tree or rock";return false;}
  if(s.count>=MAX_EDITS&&findEdit(s,x,y,d)<0){msg="World edit limit";return false;}
  Item tool=best(wood?rules::Axe:rules::Pickaxe);if(ore&&tool==ITEM_COUNT){msg="Need pickaxe";return false;}
  if(s.hitX!=x||s.hitY!=y||s.hitD!=d){s.damage=0;s.hitX=x;s.hitY=y;s.hitD=d;}
  int hit=wood?4:2;
  if(tool!=ITEM_COUNT){auto a=gear(tool);int st=s.stamina;int left=rules::maxDur(a.t,a.level)-s.wear[tool];
    if(!rules::payStamina(st,(wood?4:ore?6:5)-a.level,false)){msg="Recovering stamina";tick();return false;}
    if(!rules::spend(left,false))return false;s.stamina=st;finishWear(tool,left);hit=rules::damage(a.level,random(s,5));}
  if(wood||stone){
   auto impact=wood?rules::treeHurt(s.damage,hit,false,random(s,100)):
     rules::rockHurt(s.damage,hit,false,tool!=ITEM_COUNT,false,random(s,3));
   if(impact.replace>=0&&!set(s,x,y,d,impact.replace==0?grass:dirt)){msg="World edit limit";return false;}
   s.damage=impact.data;
   static const Item dropItem[]={Iapple,Iwood,Iacorn,Istone,Icoal};
   for(int i=0;i<impact.nd;i++){auto e=impact.drops[i];give(s,dropItem[e.id],e.min+random(s,1+e.max-e.min));}
   msg=impact.replace>=0?(wood?"Got wood":"Got stone"):(wood?"Chopping":"Mining");
  }else{
    int h=random(s,10);int drop=random(s,2);auto impact=rules::oreHurt(s.damage,hit,false,false,t==gemore,h,drop);
    if(impact.replace>=0&&!set(s,x,y,d,dirt)){msg="World edit limit";return false;}s.damage=impact.data;
    give(s,t==ironore?Iironore:t==goldore?Igoldore:t==lapis?Ilapis:Igem,impact.drop);msg=impact.replace>=0?"Mined ore":"Mining";
  }
  tick();return true;
 }
};
}
