#include "domain/tool_rules.h"
#include <iostream>
using namespace rules;
int main(){char op;int a,b,c,d,e,f,g;while(std::cin>>op>>a>>b>>c>>d>>e>>f>>g){
 if(op=='O'){auto h=oreHurt(a,b,c,d,e,f%10,g%2);std::cout<<h.data<<" "<<h.replace<<" "<<h.drop<<" "<<h.gemAchievement;}
 else if(op=='D'){std::cout<<depleted(a,b);}
 else if(op=='P'){auto ok=spend(a,c);std::cout<<ok<<" "<<a;}
 else if(op=='G'){std::cout<<damage(a,f%5);}
 else if(op=='T'||op=='A'){auto kind=Tool(a);int roll=f%bonusBound(kind,b);int hit=attackBonus(kind,b,d,c,e,roll);std::cout<<(op=='T'?hit:playerDamage(g%2,hit))<<" "<<d;}
 else return 2;std::cout<<"\n";
}}
