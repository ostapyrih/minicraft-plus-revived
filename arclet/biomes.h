// Generated from pinned Minicraft+ Java sources; see tools/rules.py.
#pragma once
#include "noise.h"
namespace world{
enum Tile:uint8_t{grass,dirt,water,rock,tree,sand,stairsdown,ironore,goldore,gemore,lava,asheddirt,lapis,lavastone,hardrock,flower,cactus,cloud,cloudcactus,infinitefall,obsidian,obsidianwall,rawobsidian,stairsup,workbench,floorplank,wallplank,door,fence,torch,opendoor,TILE_COUNT};
enum Biome:uint8_t{BSurface,BDesert,BForest,BOcean,BRiver,BRiverBank,BRock,BIronCave,BGoldCave,BGemCave,BLavaStoneCave,BSky};
struct Field{
Noise noise; int x,y;
double n(int scale,int layer){
static constexpr int scales[]={1,4,8,16,32,64,128,512,2048,8192};
int i=0;while(scales[i]!=scale)++i;return noise.sample(double(x)/scale,double(y)/scale,(layer+10*i)*100);}
double octave(int layer,const double *c){constexpr int scales[]={1,4,8,16,32,64,128,512,2048,8192};double v=0;for(int i=0;i<10;i++)v+=n(scales[i],layer)*c[i];return v;}
};
struct Climate{float t,h,u;};
inline Climate climate(Field& f){static constexpr double w0[]={ 0.01, 0.02, 0.04, 0.08, 0.16, 0.32, 0.64, 0.05, 0.04, 0.01};
static constexpr double w1[]={ 0.005, 0.01, 0.02, 0.01, 0.02, 0.05, 0.1, 0.2, 0.7, 0.2};
static constexpr double w2[]={ 0.02, 0.04, 0.07, 0.1, 0.4, 0.3, 0.1, 0.05, 0.02, 0.01};
return {float(f.octave(9,w0)),float(f.octave(8,w1)),float(f.octave(7,w2))};}
inline double ab(double x){return x<0?-x:x;} inline float mn(float a,float b){return a<b?a:b;}
inline float weight(int b,Field &f,Climate cl){switch(b){
case BSurface:{float a=cl.t-float(-0.25),c=cl.h-float(0.0),d=cl.u-float(0.3);return float(1.0)/(a*a+c*c+d*d);}
case BDesert:{float a=cl.t-float(0.3),c=cl.h-float(0.0),d=cl.u-float(-0.6);return float(1.0)/(a*a+c*c+d*d);}
case BForest:{float a=cl.t-float(-0.1),c=cl.h-float(0.0),d=cl.u-float(0.5);return float(1.0)/(a*a+c*c+d*d);}
case BOcean:{
		return (float)(((-cl.h*4)*(-cl.h*4))*((-cl.h*4)*(-cl.h*4))*(-cl.h*4));
	}
case BRiver:{
		int l = 10;
		return mn(0.5f / (float) ab(f.n(128,l - 1) - f.n(128,l - 2)), 10.f);
	}
case BRiverBank:{
		int l = 10;
		return mn(0.55f / (float) ab(f.n(128,l - 1) - f.n(128,l - 2)), 3.0f);
	}
case BRock:{
		float a = (float)cl.h * 3.f - 1.f;
		return a * a * a * a * a * a * a * a * a * a * a * a * a;
	}
case BIronCave:{float a=cl.t-float(0.5),c=cl.h-float(0.1),d=cl.u-float(0.1);return float(1.0)/(a*a+c*c+d*d);}
case BGoldCave:{float a=cl.t-float(0.3),c=cl.h-float(0.1),d=cl.u-float(0.3);return float(1.0)/(a*a+c*c+d*d);}
case BGemCave:{float a=cl.t-float(-0.2),c=cl.h-float(0.0),d=cl.u-float(0.3);return float(1.0)/(a*a+c*c+d*d);}
case BLavaStoneCave:{float a=cl.t-float(0.3),c=cl.h-float(0.0),d=cl.u-float(0.6);return float(1.0)/(a*a+c*c+d*d);}
case BSky:{float a=cl.t-float(0.0),c=cl.h-float(0.0),d=cl.u-float(0.0);return float(1.0)/(a*a+c*c+d*d);}
}return 0;}
inline Tile biomeTile(int b,Field &f,Climate cl,double roll){switch(b){
case BSurface:{Tile result=grass;
		

		double val = ab(f.n(64,0) - f.n(64,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));

		if(val > 0.75 && mval < 0.35) {
			result=rock;

			if (val > 0.85 && mval < 0.25 && roll < 0.005)
				result=stairsdown;
		}
		else if(f.n(16,2) < -0.6 && f.n(1,0) < 0.4)
			result=tree;
		else if(f.n(32,2) + f.n(8,0) < -0.6 && f.n(1,1) < -0.4)
			result=flower;
		else
			result=grass;
	return result;}
case BDesert:{Tile result=grass;
		
		double val = ab(f.n(64,0) - f.n(64,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));

		 if(val > 0.5 && mval < 0.5) {
			result=rock;

			if (val > 0.65 && mval < 0.35 && roll < 0.005)
				result=stairsdown;
		}
		else if(f.n(8,0) < -0.25 && f.n(1,1) < -0.4)
			result=cactus;
		else
			result=sand;
	return result;}
case BForest:{Tile result=grass;
		

		double val = ab(f.n(64,0) - f.n(64,1));

		 if(f.n(1,0) < 0.6)
			result=tree;
		else
			result=grass;
	return result;}
case BOcean:{Tile result=grass;
		result=water;
	return result;}
case BRiver:{Tile result=grass;
		result=water;
	return result;}
case BRiverBank:{Tile result=grass;
		result=sand;
	return result;}
case BRock:{Tile result=grass;
		
		if (cl.h > 0.35 && roll < 0.002)
			result=stairsdown;
		else
			result=rock;
	return result;}
case BIronCave:{Tile result=grass;
		

		double val = ab(f.n(16,0) - f.n(16,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.35)
			result=water;
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result=dirt;
		else if(f.n(16,9) > 0.65)
			result=ironore;
		else if(f.n(32,3) > 0.8)
			result=lapis;
		else if (roll < 0.003)
			result=stairsdown;
		else
			result=rock;
	return result;}
case BGoldCave:{Tile result=grass;
		

		double val = ab(f.n(16,0) - f.n(16,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.45)
			result=water;
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result=dirt;
		else if(f.n(16,9) > 0.675)
			result=goldore;
		else if(f.n(32,3) > 0.825)
			result=lapis;
		else if (roll < 0.0025)
			result=stairsdown;
		else
			result=rock;
	return result;}
case BGemCave:{Tile result=grass;
		

		double val = ab(f.n(16,0) - f.n(16,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.45)
			result=lava;
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result=dirt;
		else if(f.n(16,9) > 0.7)
			result=gemore;
		else if(f.n(32,3) > 0.85)
			result=lapis;
		else if (roll < 0.002)
			result=stairsdown;
		else
			result=rock;
	return result;}
case BLavaStoneCave:{Tile result=grass;
		

		double val = ab(f.n(16,0) - f.n(32,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.45)
			result=lava;
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result=asheddirt;
		else if(f.n(16,9) > 0.7)
			result=gemore;
		else if(f.n(32,3) > 0.85)
			result=lavastone;
		else if (roll < 0.002)
			result=stairsdown;
		else
			result=hardrock;
	return result;}
case BSky:{Tile result=grass;
		
		double val = ab(f.n(8,0) - f.n(8,1));

		if(val < 0.15)
			result=infinitefall;
		else if (f.n(8,3) < -0.65)
			result=cloudcactus;
		else if (roll < 0.0001 * 5)
			result=stairsdown;
		else
			result=cloud;
	return result;}
}return grass;}
}
