"""Player interaction tile and melee box, including the two-pixel vertical offset."""
from native_build import source_args
from pathlib import Path
import tempfile,subprocess,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from mechanics import method,J
player='entity/mob/Player.java'
source=(J/player).read_text()
java="""import java.awt.Point;
class Rectangle {
 public static void main(String[] args){Cases.main(args);}
 static final int CENTER_DIMS=2,CORNERS=1;
 int x,y,w,h;
 CTOR
 int getLeft(){return x;} int getTop(){return y;}
 int getRight(){return x+w;} int getBottom(){return y+h;}
 INTERSECTS
}
class Cases {
 int x,y,xr=4,yr=3;
 record Dir(int getX,int getY){}
 Dir dir;
 CONSTANTS
 TILE
 BOX
 BOUNDS
 TOUCH
 public static void main(String[] args) {
    var p=new Cases();var m=new Cases();
    for(var d:new Dir[]{new Dir(0,1),new Dir(0,-1),new Dir(1,0),new Dir(-1,0)}){
       p.dir=d;
       for(int x=-8;x<8;x++)for(int y=-8;y<8;y++){
         p.x=x+8;p.y=y+8;var t=p.getInteractionTile();
         System.out.println(t.x+" "+t.y);
       }
       p.x=8;p.y=8;var box=p.getInteractionBox(ATTACK_DIST);var use=p.getInteractionBox(INTERACT_DIST);
       for(m.x=-18;m.x<=34;m.x++)for(m.y=-18;m.y<=34;m.y++)
          System.out.println((m.isTouching(box)?1:0)+(m.isTouching(use)?2:0));
    }
 }
}"""
java=java.replace('CONSTANTS','\n'.join(l for l in source.splitlines() if 'int ATTACK_DIST =' in l or 'int INTERACT_DIST =' in l))
for key,file,sig in [('TILE',player,'private Point getInteractionTile('),('BOX',player,'private Rectangle getInteractionBox('),
    ('BOUNDS','entity/Entity.java','protected Rectangle getBounds('),('TOUCH','entity/Entity.java','public boolean isTouching(Rectangle'),
    ('CTOR','gfx/Rectangle.java','public Rectangle(int x,'),('INTERSECTS','gfx/Rectangle.java','public boolean intersects(')]:
    java=java.replace(key,method(file,sig))
cpp=r'''#include "domain/game.h"
#include <cstdio>
using namespace play;
int main(){
    State s{};
    int directions[][2]={{0,1},{0,-1},{1,0},{-1,0}};
    for(auto &d:directions){
        s.dx=d[0];s.dy=d[1];
        for(int i=-8;i<8;i++)for(int j=-8;j<8;j++){
            s.pixelX=i;s.pixelY=j;
            printf("%d %d\n",s.targetX(),s.targetY());
        }
        s.pixelX=s.pixelY=0;
        for(int x=-18;x<=34;x++)for(int y=-18;y<=34;y++)
            printf("%d\n",s.inReach(x,y)+2*s.inReach(x,y,12));
    }
}'''
with tempfile.TemporaryDirectory() as work:
    p=Path(work)
    (p/'Cases.java').write_text(java)
    (p/'reach.cpp').write_text(cpp)
    ref=subprocess.check_output(['java','Cases.java'],cwd=p,text=True).splitlines()
    subprocess.run(['c++','-std=c++17','-O1',*source_args()[:3],'reach.cpp','-o','reach'],cwd=p,check=True)
    got=subprocess.check_output(['./reach'],cwd=p,text=True).splitlines()
    assert len(ref)==len(got)==12260
    for i,(a,b) in enumerate(zip(ref,got)):assert a==b,(i,a,b)
    print('PASS 1024 interaction tiles and 11236 Java melee and use box pairs')
