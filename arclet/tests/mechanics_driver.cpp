#include "domain/interaction.h"
#include <iostream>
using namespace rules;
int main(){char t;int a,b,c,d,e,f;while(std::cin>>t>>a>>b>>c>>d>>e>>f){
 if(t=='T'||t=='R'||t=='K'){auto h=t=='K'?hardRockHurt(a,b,c,d==0):t=='T'?treeHurt(a,b,c,d):rockHurt(a,b,c,d,e,f);std::cout<<h.data<<" "<<h.replace<<" "<<h.woodcutter;
  for(int i=0;i<h.nd;i++)std::cout<<" "<<h.drops[i].id<<":"<<h.drops[i].min<<":"<<h.drops[i].max;
 }else if(t=='t'||t=='r'||t=='k'){bool val=recover(a);std::cout<<val<<" "<<a;}
 else if(t=='H'||t=='L'){Combat s{a,b,-3,2,bool(c)};if(t=='H')doHurt(s,d,e,f);else heal(s,d,e);std::cout<<s.hp<<" "<<s.hurtTime<<" "<<s.kx<<" "<<s.ky;}
 else if(t=='S'){bool val=payStamina(a,b,c);std::cout<<val<<" "<<a;}
 else if(t=='E'){bool val=eat(a,b,c,d,e,f);std::cout<<val<<" "<<a<<" "<<b<<" "<<c;}
 else return 2;std::cout<<"\n";
}}

