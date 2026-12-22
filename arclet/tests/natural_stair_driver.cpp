#include "domain/natural_stairs.h"
#include <cstdio>
#include <map>
#include <set>
#include <utility>
using namespace world;
int main(){
    int z,cx,cy,n;
    while(std::scanf("%d%d%d%d",&z,&cx,&cy,&n)==4){
        std::set<std::pair<int,int>> points;std::map<std::pair<int,int>,Tile> child;
        for(int i=0,x,y;i<n;++i){if(std::scanf("%d%d",&x,&y)!=2)return 2;points.insert({x,y});}
        if(std::scanf("%d",&n)!=1)return 3;
        for(int i=0,x,y,t;i<n;++i){if(std::scanf("%d%d%d",&x,&y,&t)!=3)return 4;child[{x,y}]=Tile(t);}
        auto down=[](void *ctx,int x,int y){return static_cast<decltype(points)*>(ctx)->count({x,y})!=0;};
        for(int y=cy*64;y<cy*64+128;++y)for(int x=cx*64;x<cx*64+128;++x){
            auto p=child.find({x,y});auto raw=p==child.end()?rock:p->second;
            std::putchar(stairs::landing(z,x,y,raw,&points,down));
        }
    }
}
