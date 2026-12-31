"""Check actual composed starter trees. Black corners fail even with correct atlas data."""
import subprocess,sys,tempfile
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'tools'))
from assets import TEX
from mono_art import sprites

def rgb(p):
    return tuple((v>>s)<<s | v>>(8-s) for v,s in zip(p,(3,2,3)))

grass=Image.open(TEX/'tile/grass.png').convert('RGB')
oak=Image.open(TEX/'tile/oak.png').convert('RGBA')
mask=next(sprites('tree',1))
for panel in ('color','mono'):
    with tempfile.TemporaryDirectory() as work:
        subprocess.run([sys.argv[1],'--display',panel,'--input',here/'mono.input','--frames','8',
                        '--snap','6','--saves',work,'--out',work],check=True,stdout=subprocess.DEVNULL)
        frame=Image.open(Path(work)/'frame_00006.png').convert('RGB')
        mono=panel=='mono'
        cell=8 if mono else 16
        scale=1 if mono else 2
        for dx in (-1,0,1):
            variant=((dx*0x9e3779b9+2*0x729a1b3d)&0xffffffff)>>30
            ground=list(sprites('grass',1))[variant]
            for y in range(cell):
                for x in range(cell):
                    if mono:
                        i=y*8+x
                        expected=(255 if (ground[i] if mask[i]==15 else mask[i]) else 0,)*3
                    else:
                        p=oak.getpixel((x,y))
                        expected=rgb(p if p[3] else grass.getpixel((x,y)))
                    for a in range(scale):
                        for b in range(scale):
                            pos=(frame.width//2+(dx*cell+x)*scale+a,(5*cell+y)*scale+b)
                            assert frame.getpixel(pos)==expected,(panel,pos,expected,frame.getpixel(pos))
        print(panel,'PASS three full tree tiles against ground and canopy')
