// Generated from pinned Minicraft+ Java sources; see tools/rules.py.
#pragma once
#include <stdint.h>
namespace play{
enum Item:uint8_t{Iwood,Istone,Icoal,Iacorn,Iapple,Iironore,Igoldore,Igem,Islime,Iplank,Iworkbench,Itorch,Iplankwall,Iwooddoor,Iwoodfence,Iwoodpickaxe,Iwoodsword,Iwoodaxe,Iwoodshovel,Iboat,Irockpickaxe,Irocksword,Ifurnace,Ianvil,Iiron,Igold,Irockaxe,Iironpickaxe,Iironaxe,Iironsword,Igoldpickaxe,Igoldaxe,Igoldsword,Igempickaxe,Igemaxe,Igemsword,Ilapis,Irawpork,Icookedpork,Irawbeef,Isteak,Ileather,Ioven,Ichest,Icloudore,Iobsidianbrick,Iwoodhoe,Iwheatseeds,Iwheat,Ibread,Ishard,Iobsidianheart,Ileatherarmor,Iironarmor,Igoldarmor,Igemarmor,Iwhitewool,Istring,Iloom,Ishears,ITEM_COUNT};
struct Recipe{Item out;uint8_t qty;Item a;uint8_t qa;Item b;uint8_t qb;uint8_t station;};
inline constexpr Recipe recipes[]={{Iworkbench,1,Iwood,10,Iwood,0,0},
{Itorch,2,Iwood,1,Icoal,1,0},
{Iplank,2,Iwood,1,Iwood,0,0},
{Iplankwall,1,Iplank,3,Iwood,0,0},
{Iwooddoor,1,Iplank,5,Iwood,0,0},
{Iwoodfence,1,Iplank,3,Iwood,0,0},
{Ifurnace,1,Istone,20,Iwood,0,1},
{Ianvil,1,Iiron,5,Iwood,0,1},
{Iboat,1,Iwood,10,Iwoodshovel,1,1},
{Iwoodsword,1,Iwood,5,Iwood,0,1},
{Iwoodaxe,1,Iwood,5,Iwood,0,1},
{Iwoodpickaxe,1,Iwood,5,Iwood,0,1},
{Iwoodshovel,1,Iwood,5,Iwood,0,1},
{Irocksword,1,Iwood,5,Istone,5,1},
{Irockaxe,1,Iwood,5,Istone,5,1},
{Irockpickaxe,1,Iwood,5,Istone,5,1},
{Iironsword,1,Iwood,5,Iiron,5,3},
{Iironaxe,1,Iwood,5,Iiron,5,3},
{Iironpickaxe,1,Iwood,5,Iiron,5,3},
{Igoldsword,1,Iwood,5,Igold,5,3},
{Igoldaxe,1,Iwood,5,Igold,5,3},
{Igoldpickaxe,1,Iwood,5,Igold,5,3},
{Igemsword,1,Iwood,5,Igem,50,3},
{Igemaxe,1,Iwood,5,Igem,50,3},
{Igempickaxe,1,Iwood,5,Igem,50,3},
{Iiron,1,Iironore,3,Icoal,1,2},
{Igold,1,Igoldore,3,Icoal,1,2},
{Ioven,1,Istone,15,Iwood,0,1},
{Icookedpork,1,Irawpork,1,Icoal,1,4},
{Isteak,1,Irawbeef,1,Icoal,1,4},
{Ichest,1,Iwood,20,Iwood,0,1},
{Iwoodhoe,1,Iwood,5,Iwood,0,1},
{Ibread,1,Iwheat,4,Iwood,0,4},
{Ileatherarmor,1,Ileather,10,Iwood,0,1},
{Iironarmor,1,Iiron,10,Iwood,0,3},
{Igoldarmor,1,Igold,10,Iwood,0,3},
{Igemarmor,1,Igem,65,Iwood,0,3},
{Iloom,1,Iwood,10,Iwhitewool,5,1},
{Istring,2,Iwhitewool,1,Iwood,0,5},
{Iwhitewool,1,Istring,3,Iwood,0,5},
{Ishears,1,Iiron,4,Iwood,0,3}};
inline constexpr const char* names[]={"wood","stone","coal","acorn","apple","ironore","goldore","gem","slime","plank","workbench","torch","plankwall","wooddoor","woodfence","woodpickaxe","woodsword","woodaxe","woodshovel","boat","rockpickaxe","rocksword","furnace","anvil","iron","gold","rockaxe","ironpickaxe","ironaxe","ironsword","goldpickaxe","goldaxe","goldsword","gempickaxe","gemaxe","gemsword","lapis","rawpork","cookedpork","rawbeef","steak","leather","oven","chest","cloudore","obsidianbrick","woodhoe","wheatseeds","wheat","bread","shard","obsidianheart","leatherarmor","ironarmor","goldarmor","gemarmor","whitewool","string","loom","shears"};
}
