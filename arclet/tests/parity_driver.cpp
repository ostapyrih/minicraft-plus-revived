#include "generated/biomes.h"
#include "domain/game.h"
#include <iostream>
#include <iomanip>
#include <cstring>
using namespace world;
using namespace play;
static double javaRoll(int s,int skip=0){uint64_t st=(uint64_t(s)^0x5deece66dULL)&((1ULL<<48)-1);auto next=[&](int bits){st=(st*0x5deece66dULL+11)&((1ULL<<48)-1);return st>>(48-bits);};while(skip--){next(26);next(27);}uint64_t a=next(26),b=next(27);return ((a<<27)+b)/9007199254740992.0;}
int main(){std::cout<<std::setprecision(17);std::string op;
 while(std::cin>>op){
  if(op=="G"){int seed,x,y,b,clock;std::cin>>seed>>x>>y>>b>>clock;Field f{{uint64_t(seed)},x,y};auto c=climate(f);auto g=biomeCell(b,f,c,javaRoll(clock),javaRoll(clock,1));std::cout<<f.noise.sample(x/7.,y/9.,3.25)<<' '<<c.t<<' '<<c.h<<' '<<c.u<<' '<<weight(b,f,c)<<' '<<int(g.t)<<' '<<g.data<<' '<<int(g.decor)<<'\n';}
  else if(op=="C"){int id;std::cin>>id;State s{};for(auto&i:s.items){int v;std::cin>>v;i=v;}bool had=craftable(s,recipes[id]);bool made=craft(s,recipes[id]);std::cout<<had<<' '<<made;for(auto i:s.items)std::cout<<' '<<i;std::cout<<'\n';}
  else return 2;
 }
}
