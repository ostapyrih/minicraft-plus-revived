// GPL-3.0. See differential inputs in tests/ore_tools.py.
#pragma once
namespace rules {
enum Tool {Shovel,Hoe,Sword,Pickaxe,Axe,Bow,Claymore,Shears,NoTool};
inline int maxDur(Tool t,int level){constexpr int base[]={34,30,52,38,34,30,44,42,0};return base[t]*(level+1);}
inline bool depleted(int dur,int base){return dur<=0&&base>0;}
inline bool spend(int&dur,bool creative){if(dur<=0)return false;if(!creative)--dur;return true;}
inline int damage(int level,int roll5){return 10+level*5+roll5;}
inline unsigned bonusBound(Tool t,int level){return t==Axe?4:t==Sword?unsigned(2+level*level):t==Claymore?unsigned(4+level*level*3):t==Pickaxe?2:1;}
inline int attackBonus(Tool t,int level,int&dur,bool creative,bool mob,int roll){
 if(!spend(dur,creative)||!mob)return 0;
 switch(t){case Axe:return (level+1)*2+roll;case Sword:case Claymore:return (level+1)*3+roll;case Pickaxe:return level+1+roll;default:return 1;}
}
inline int playerDamage(int baseRoll,int bonus){return baseRoll+1+bonus;}
struct OreImpact{int data,replace,drop;bool gemAchievement;};
inline OreImpact oreHurt(int prior,int dmg,bool creative,bool cloud,bool gem,int hardnessRoll,int dropRoll){
 int hp=hardnessRoll*4+20,total=prior+dmg;if(creative)dmg=total=hp;
 OreImpact out{prior,-1,0,false};if(dmg>0){out.drop=dropRoll;out.gemAchievement=gem;
 if(total>=hp){out.data=0;out.replace=cloud?1:0;out.drop+=2;}else out.data=total;}return out;
}
}
