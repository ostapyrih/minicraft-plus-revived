// Generated from pinned Minicraft+ Java sources; see tools/rules.py.
#pragma once
#include "noise.h"
#include "world_types.h"
namespace world{
struct Field{
Noise noise; int x,y;
double n(int scale,int layer){
static constexpr int scales[]={1,4,8,16,32,64,128,512,2048,8192};
int i=0;while(scales[i]!=scale)++i;return noise.sample(double(x)/scale,double(y)/scale,(layer+10*i)*100);}
double octave(int layer,const double *c){constexpr int scales[]={1,4,8,16,32,64,128,512,2048,8192};double v=0;for(int i=0;i<10;i++)v+=n(scales[i],layer)*c[i];return v;}
};
struct Climate{double t,h,u;};
inline Climate climate(Field& f){static constexpr double w0[]={ 0.01, 0.02, 0.04, 0.08, 0.16, 0.32, 0.64, 0.05, 0.04, 0.01};
static constexpr double w1[]={ 0.005, 0.01, 0.02, 0.01, 0.02, 0.05, 0.1, 0.2, 0.7, 0.2};
static constexpr double w2[]={ 0.02, 0.04, 0.07, 0.1, 0.4, 0.3, 0.1, 0.05, 0.02, 0.01};
return {f.octave(9,w0),f.octave(8,w1),f.octave(7,w2)};}
inline double ab(double x){return x<0?-x:x;} inline float mn(float a,float b){return a<b?a:b;}
inline float weight(int b,Field &f,Climate cl){switch(b){
case BSurface:{float a=float(cl.t)-float(-0.25),c=float(cl.h)-float(0.0),d=float(cl.u)-float(0.3);return float(1.0)/(a*a+c*c+d*d);}
case BDesert:{float a=float(cl.t)-float(0.3),c=float(cl.h)-float(0.0),d=float(cl.u)-float(-0.6);return float(1.0)/(a*a+c*c+d*d);}
case BForest:{float a=float(cl.t)-float(-0.1),c=float(cl.h)-float(0.0),d=float(cl.u)-float(0.5);return float(1.0)/(a*a+c*c+d*d);}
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
case BIronCave:{float a=float(cl.t)-float(0.5),c=float(cl.h)-float(0.1),d=float(cl.u)-float(0.1);return float(1.0)/(a*a+c*c+d*d);}
case BGoldCave:{float a=float(cl.t)-float(0.3),c=float(cl.h)-float(0.1),d=float(cl.u)-float(0.3);return float(1.0)/(a*a+c*c+d*d);}
case BGemCave:{float a=float(cl.t)-float(-0.2),c=float(cl.h)-float(0.0),d=float(cl.u)-float(0.3);return float(1.0)/(a*a+c*c+d*d);}
case BLavaStoneCave:{float a=float(cl.t)-float(0.3),c=float(cl.h)-float(0.0),d=float(cl.u)-float(0.6);return float(1.0)/(a*a+c*c+d*d);}
case BSky:{float a=float(cl.t)-float(0.0),c=float(cl.h)-float(0.0),d=float(cl.u)-float(0.0);return float(1.0)/(a*a+c*c+d*d);}
case BDungeon:{float a=float(cl.t)-float(0.0),c=float(cl.h)-float(0.0),d=float(cl.u)-float(0.0);return float(1.0)/(a*a+c*c+d*d);}
}return 0;}
struct TileCell{Tile t;int data;bool decor=false;};inline TileCell biomeCell(int b,Field &f,Climate cl,double roll,double second=0){switch(b){
case BSurface:{TileCell result={grass,0};
		

		double val = ab(f.n(64,0) - f.n(64,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));

		if(val > 0.75 && mval < 0.35) {
			result={rock,0};

			if (val > 0.85 && mval < 0.25 && roll < 0.005)
				result={stairsdown,0};
		}
		else if(f.n(16,2) < -0.6 && f.n(1,0) < 0.4)
			result={tree,0};
		else if(f.n(32,2) + f.n(8,0) < -0.6 && f.n(1,1) < -0.4)
			result={flower,(int)ab(f.n(8,1)*24) % 12};
		else
			result={grass,0};
	return result;}
case BDesert:{TileCell result={grass,0};
		
		double val = ab(f.n(64,0) - f.n(64,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));

		 if(val > 0.5 && mval < 0.5) {
			result={rock,0};

			if (val > 0.65 && mval < 0.35 && roll < 0.005)
				result={stairsdown,0};
		}
		else if(f.n(8,0) < -0.25 && f.n(1,1) < -0.4)
			result={cactus,0};
		else
			result={sand,0};
	return result;}
case BForest:{TileCell result={grass,0};
		

		double val = ab(f.n(64,0) - f.n(64,1));

		 if(f.n(1,0) < 0.6)
			result={tree,0};
		else
			result={grass,0};
	return result;}
case BOcean:{TileCell result={grass,0};
		result={water,0};
	return result;}
case BRiver:{TileCell result={grass,0};
		result={water,0};
	return result;}
case BRiverBank:{TileCell result={grass,0};
		result={sand,0};
	return result;}
case BRock:{TileCell result={grass,0};
		
		if (cl.h > 0.35 && roll < 0.002)
			result={stairsdown,0};
		else
			result={rock,0};
	return result;}
case BIronCave:{TileCell result={grass,0};
		

		double val = ab(f.n(16,0) - f.n(16,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.35)
			result={water,0};
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result={dirt,0};
		else if(f.n(16,9) > 0.65)
			result={ironore,0};
		else if(f.n(32,3) > 0.8)
			result={lapis,0};
		else if (roll < 0.003)
			result={stairsdown,0};
		else
			result={rock,0};
	return result;}
case BGoldCave:{TileCell result={grass,0};
		

		double val = ab(f.n(16,0) - f.n(16,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.45)
			result={water,0};
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result={dirt,0};
		else if(f.n(16,9) > 0.675)
			result={goldore,0};
		else if(f.n(32,3) > 0.825)
			result={lapis,0};
		else if (roll < 0.0025)
			result={stairsdown,0};
		else
			result={rock,0};
	return result;}
case BGemCave:{TileCell result={grass,0};
		

		double val = ab(f.n(16,0) - f.n(16,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.45)
			result={lava,0};
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result={dirt,0};
		else if(f.n(16,9) > 0.7)
			result={gemore,0};
		else if(f.n(32,3) > 0.85)
			result={lapis,0};
		else if (roll < 0.002)
			result={stairsdown,0};
		else
			result={rock,0};
	return result;}
case BLavaStoneCave:{TileCell result={grass,0};
		

		double val = ab(f.n(16,0) - f.n(32,1));
		double mval = ab(ab(f.n(16,0) - f.n(16,1)) - f.n(16,2));
		double nval = ab(ab(f.n(16,3) - f.n(16,4)) - f.n(16,5));
		double wval = ab(ab(f.n(16,6) - f.n(16,7)) - f.n(16,8));
		if (val > 0.25 && wval < 0.45)
			result={lava,0};
		else if(val > 0.125 && mval < 0.20 || nval < 0.25)
			result={asheddirt,0};
		else if(f.n(16,9) > 0.7)
			result={gemore,0};
		else if(f.n(32,3) > 0.85)
			result={lavastone,0};
		else if (roll < 0.002)
			result={stairsdown,0};
		else
			result={hardrock,0};
	return result;}
case BSky:{TileCell result={grass,0};
		
		double val = ab(f.n(8,0) - f.n(8,1));

		if(val < 0.15)
			result={infinitefall,0};
		else if (f.n(8,3) < -0.65)
			result={cloudcactus,0};
		else if (roll < 0.0001 * 5)
			result={stairsdown,0};
		else
			result={cloud,0};
	return result;}
case BDungeon:{TileCell result={grass,0};

		double val = ab(f.n(16,0) - f.n(16,1));



		bool generateDecor = roll < 0.001;

		if(val < 0.15)
			result={obsidianwall,0};
		else if (val < 0.18)
			result={lava,0};
		else {
			generateDecor = false;
			int selection = (int)ab(f.n(16,2) * 9) % 3;
			if (second < 0.0001)
				result={stairsdown,0};
			else if(selection == 0)
				result={obsidian,0};
			else if(selection == 1)
				result={rawobsidian,0};
			else
				result={dirt,0};
		}

		if(generateDecor)
			result.decor=true;
return result;}
}return {grass,0};}
inline Tile biomeTile(int b,Field&f,Climate c,double r){return biomeCell(b,f,c,r).t;}
}
