// Generated from pinned Minicraft+ Java sources; see tools/rules.py.
#pragma once
#include <stdint.h>
namespace play{
enum Item:uint8_t{Iwood,Istone,Icoal,Iacorn,Iapple,Iironore,Igoldore,Igem,Islime,Iplank,Iworkbench,Itorch,Iplankwall,Iwooddoor,Iwoodfence,Iwoodpickaxe,Iwoodsword,Iwoodaxe,Iwoodshovel,Iboat,Irockpickaxe,Irocksword,ITEM_COUNT};
struct Recipe{Item out;uint8_t qty;Item a;uint8_t qa;Item b;uint8_t qb;bool station;};
inline constexpr Recipe recipes[]={{Iworkbench,1,Iwood,10,Iwood,0,false},
{Itorch,2,Iwood,1,Icoal,1,false},
{Iplank,2,Iwood,1,Iwood,0,false},
{Iplankwall,1,Iplank,3,Iwood,0,false},
{Iwooddoor,1,Iplank,5,Iwood,0,false},
{Iwoodfence,1,Iplank,3,Iwood,0,false},
{Iboat,1,Iwood,10,Iwoodshovel,1,true},
{Iwoodsword,1,Iwood,5,Iwood,0,true},
{Iwoodaxe,1,Iwood,5,Iwood,0,true},
{Iwoodpickaxe,1,Iwood,5,Iwood,0,true},
{Iwoodshovel,1,Iwood,5,Iwood,0,true},
{Irocksword,1,Iwood,5,Istone,5,true},
{Irockpickaxe,1,Iwood,5,Istone,5,true}};
inline constexpr const char* names[]={"wood","stone","coal","acorn","apple","ironore","goldore","gem","slime","plank","workbench","torch","plankwall","wooddoor","woodfence","woodpickaxe","woodsword","woodaxe","woodshovel","boat","rockpickaxe","rocksword"};
}
