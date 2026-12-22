// Generated from upstream Structure.java and villagehouse.txt; see tools/village_tables.py.
#pragma once
#include "../domain/villages.h"
namespace world::village::tables {
inline constexpr char villageHouseNormal[]="WWWWWWFFFWWFFFDWFFFGWWWWW";
inline constexpr char villageHouseTwoDoor[]="WWWWWWFFFWDFFFWWFFFWWWDWW";
inline constexpr char villageRuinedOverlay1[]="**FG*F*GG**G**FG*G*****G*";
inline constexpr char villageRuinedOverlay2[]="F**G*******GG**F**G**F**G";
struct Roll{uint8_t chance; play::Item item;uint8_t count;};
inline constexpr Roll rolls[]={
    {20,play::Ibook,1},
    {7,play::Igunpowder,1},
    {7,play::Itorch,3},
    {5,play::Itorch,2},
    {6,play::Ibread,2},
    {5,play::Ibread,1},
    {7,play::Iwood,5},
    {5,play::Iwood,4},
    {3,play::Iwood,1},
    {10,play::Istring,3},
    {6,play::Istring,2},
    {3,play::Istring,1},
    {6,play::Icloth,1},
};
inline constexpr Stack fallback[]={
    {play::Isteak,2},
    {play::Iwood,7},
};
}
