// Generated from pinned Minicraft+ fishing data files. Do not edit.
#pragma once
#include <stdint.h>
namespace play::fishing {
enum class Catch:uint8_t {none,rawfish,message0,cloth,leather,bone,slime,wood,woodpickaxe,woodaxe,woodshovel,rockpickaxe,rockaxe,rockshovel,ironpickaxe,ironaxe,ironshovel,goldpickaxe,goldaxe,goldshovel,gempickaxe,gemaxe,gemshovel,gunpowder,gem,book,goldapple};
struct Row {uint8_t percent,first,count;};
inline constexpr uint8_t thresholds[4][4]={{44,14,9,4},{24,14,9,4},{59,49,9,4},{79,69,59,4}};
inline constexpr Row rows[]={{33,0,1},{1,1,1},{33,2,2},{20,4,1},{33,5,1},{20,6,1},{10,7,1},{50,8,3},{50,11,3},{25,14,3},{25,17,3},{25,20,3},{33,23,1},{20,24,1},{20,25,1},{15,26,1}};
inline constexpr uint8_t rowEnds[]={0,2,7,12,16};
inline constexpr Catch choices[]={Catch::rawfish,Catch::message0,Catch::cloth,Catch::leather,Catch::leather,Catch::bone,Catch::slime,Catch::wood,Catch::woodpickaxe,Catch::woodaxe,Catch::woodshovel,Catch::rockpickaxe,Catch::rockaxe,Catch::rockshovel,Catch::ironpickaxe,Catch::ironaxe,Catch::ironshovel,Catch::goldpickaxe,Catch::goldaxe,Catch::goldshovel,Catch::gempickaxe,Catch::gemaxe,Catch::gemshovel,Catch::gunpowder,Catch::gem,Catch::book,Catch::goldapple};
inline constexpr const char* names[]={"","rawfish","Fishnorris got away","cloth","leather","bone","slime","wood","woodpickaxe","woodaxe","woodshovel","rockpickaxe","rockaxe","rockshovel","ironpickaxe","ironaxe","ironshovel","goldpickaxe","goldaxe","goldshovel","gempickaxe","gemaxe","gemshovel","gunpowder","gem","book","goldapple"};
}
