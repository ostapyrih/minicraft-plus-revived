"""Compare the original Java tree draws and species against the handheld renderer."""
from pathlib import Path
import subprocess,sys,tempfile
from PIL import Image
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
from mechanics import method,J
from assets import TREE_NAMES,TEX
from color_assets import rgb565

ctor=method('level/LevelGen.java','public LevelGen(int xOffset, int yOffset, int w, int h, int featureSize, int layer)')
setter=method('level/LevelGen.java','private void setSample(')
kind=method('level/Level.java','public TreeTile.TreeType getTreeType(')
draw=method('level/tile/TreeTile.java','public void render(')
java='''import minicraft.util.Simplex;
class LevelGen {
    int w,h; double[] values;
    static final int NOISE_LAYER_DIFF=100;
    static Simplex noise=new Simplex(0);
    CTOR SETTER
}
class TreeTile {
    static class Sprite {
        int[][] spritePixels;
        Sprite(int n){spritePixels=new int[][]{{n,n+1},{n+2,n+3}};}
        Sprite getSprite(){return this;}
    }
    enum TreeType {
        OAK,SPRUCE,BIRCH,ASH,ASPEN,FIR,WILLOW;
        Sprite treeSprite=new Sprite(ordinal()*8),treeSpriteFull=new Sprite(ordinal()*8+4);
    }
    static class Screen {
        int pos;
        void render(int x,int y,int frame){
            if(pos<0 || x!=8*(pos%2) || y!=8*(pos/2)) throw new AssertionError();
            ++pos; System.out.print(frame+" ");
        }
    }
    static class Tiles {
        static Tiles get(String s){if(!s.equals("Grass"))throw new AssertionError();return new Tiles();}
        void render(Screen s,Level l,int x,int y){if(s.pos!=-1)throw new AssertionError();s.pos=0;}
    }
    static class Level {
        int mask, species;
        TreeTile tile;
        TreeTile getTile(int x,int y){
            int i=(y+1)*3+x+1;
            return (mask&(1<<(i>4?i-1:i)))!=0?tile:null;
        }
        TreeType getTreeType(int x,int y){return TreeType.values()[species];}
    }
    KIND
    DRAW
    public static void main(String[] args) {
        TreeTile tree=new TreeTile();
        for(long seed:new long[]{0,-1,256,Long.MIN_VALUE}){
            LevelGen.noise.setSeed(seed);
            for(int y=-32;y<128;y+=3)for(int x=-32;x<128;x+=3)
                System.out.print(tree.getTreeType(x,y).ordinal()+" ");
        }
        Level l=new Level();l.tile=tree;
        for(l.species=0;l.species<7;l.species++)for(l.mask=0;l.mask<256;l.mask++){
            Screen s=new Screen();s.pos=-1;tree.render(s,l,0,0);
            if(s.pos!=4)throw new AssertionError();
        }
    }
}'''.replace('CTOR',ctor).replace('SETTER',setter).replace('KIND',kind).replace('DRAW',draw)
cpp='''#include "domain/tree_canopy.h"
#include <cstdio>
int main(){
    uint64_t seeds[]={0,~uint64_t(0),256,1ull<<63};
    for(auto seed:seeds)for(int y=-32;y<128;y+=3)for(int x=-32;x<128;x+=3)
        printf("%u ",world::treeType(seed,x,y));
    for(unsigned t=0;t<7;t++)for(int m=0;m<256;m++)for(unsigned q=0;q<4;q++){
        unsigned diag[]={0,2,5,7};
        printf("%u ",world::treeFrame(t,q,m&(q<2?2:64),m&(q%2?16:8),m&(1<<diag[q])));
    }
}'''
with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    (d/'TreeTile.java').write_text(java)
    (d/'trees.cpp').write_text(cpp)
    subprocess.run(['javac','-d',d,J/'util/Simplex.java',d/'TreeTile.java'],check=True)
    subprocess.run(['c++','-std=c++17','-I',root/'src',d/'trees.cpp','-o',d/'trees'],check=True)
    assert subprocess.check_output(['java','-cp',d,'TreeTile'])==subprocess.check_output([d/'trees'])
def values(file,key):
    s=(root/'src/generated'/file).read_text().split(key+'[]={')[1].split('}')[0]
    return list(map(int,s.split(',')))
pal=values('colorart.h','palette')
atlas=values('colorart.h','canopy_data')
mono=[v for byte in values('art.h','canopy_data') for v in (byte>>4,byte&15)]
for i,name in enumerate(TREE_NAMES):
    for full in (0,1):
        with Image.open(TEX/'tile'/(name+('_full' if full else '')+'.png')) as im:
            src=im.convert('RGBA')
        for y in range(16):
            for x in range(16):
                px=src.getpixel((x,y))
                idx=atlas[(8*i+4*full+2*(y//8)+x//8)*64+y%8*8+x%8]
                assert idx==15 if not px[3] else idx>=16 and pal[idx-16]==rgb565(px)
    assert set(mono[i*128:i*128+64])=={0,7,15}
print('PASS Java species, 1792 canopy layouts, 3584 source pixels and seven Mono cutouts')
