"""Use Java StairsTile.render to select the substrate for actual Studio captures."""
import struct,subprocess,sys,tempfile,zlib
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'tools'))
from assets import TEX,TILES
from mono_art import sprites
from mechanics import method

java='''class Stairs {
    static class Level {int depth;}
    static class Screen {}
    static class Tiles {
        static Tiles get(String s){System.out.print(s+" ");return new Tiles();}
        void render(Screen screen,Level level,int x,int y){}
    }
    Tiles sprite=new Tiles();
    RENDER
    public static void main(String[] args) {
        Level level=new Level();
        for(int depth:new int[]{0,0,-1,1}){
            level.depth=depth;
            new Stairs().render(new Screen(),level,0,0);
        }
    }
}'''.replace('RENDER',method('level/tile/StairsTile.java','public void render('))

def pixels(label,mono):
    if mono:
        return [None if v==15 else (255 if v else 0,)*3 for v in next(sprites(label,1))]
    with Image.open(TEX/'tile'/(TILES[label]+'.png')) as im:
        rgba=im.convert('RGBA')
    out=[]
    for y in range(16):
        for x in range(16):
            p=rgba.getpixel((x,y))
            out.append(tuple((v>>s)<<s|v>>(8-s) for v,s in zip(p,(3,2,3))) if p[3] else None)
    return out

with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    (d/'Stairs.java').write_text(java)
    subprocess.run(['javac',d/'Stairs.java'],check=True)
    ground=subprocess.check_output(['java','-cp',d,'Stairs'],text=True).split()
    assert len(ground)==4
    for panel in ('mono','color'):
        path=d/panel
        path.mkdir()
        save=path/(b'map_a'.hex()+'.named')
        def capture():
            subprocess.run([sys.argv[1],'--display',panel,'--input',here/'mono.input','--frames','8',
                            '--snap','6','--saves',path,'--out',path],stdout=subprocess.DEVNULL,check=True)
            return Image.open(path/'frame_00006.png').convert('RGB')
        capture()
        raw=bytearray(save.read_bytes())
        assert raw[2:4]==bytes([29,1])
        mono=panel=='mono'
        side=8 if mono else 16
        scale=1 if mono else 2
        # Move the camera by editing only the first actor in a throwaway save.
        # All stairs and their terrain come from the starter map.
        scenes=[(0,0,0,2,0,'stairsdown'),(0,-4,0,0,-2,'stairsup'),
                (3,0,1,-1,0,'stairsup'),(0,-5,4,0,-1,'stairsdown')]
        for base,(x,y,depth,dx,dy,label) in zip(ground,scenes):
            struct.pack_into('<hh',raw,2+23,x,y)
            raw[2+29]=depth
            struct.pack_into('<I',raw,len(raw)-4,zlib.crc32(raw[:-4],ord('a')))
            save.write_bytes(raw)
            frame=capture()
            fg,bg=pixels(label,mono),pixels(base,mono)
            assert None in fg
            for i,v in enumerate(fg):
                expected=bg[i] if v is None else v
                left=frame.width//2+(side*dx+i%side)*scale
                top=((3+dy)*side+i//side)*scale
                for a in range(scale):
                    for b in range(scale):
                        actual=frame.getpixel((left+a,top+b))
                        assert actual==expected,(panel,depth,label,i,expected,actual)
        print(panel,'PASS both stair directions on surface, iron cave and sky')
