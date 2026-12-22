from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from assets import frames,convert,specs
from color_assets import rgb565
from PIL import Image
im=Image.new('RGBA',(32,16),(255,255,255,255))
for x in range(16):
    for y in range(16):im.putpixel((x,y),(0,0,0,0))
a,b=frames(im);assert convert(a,0,16)==[15]*64 and 15 not in convert(b,0,16)
assert len(frames(im))==2
for dim in [(15,16),(16,17)]:
    try:frames(Image.new('RGBA',dim))
    except ValueError:pass
    else:raise AssertionError('accepted truncated frame')
colors=set();count=0
for name,f,c,r,lo,hi in specs():
    with Image.open(f) as im:cells=frames(im.convert('RGBA'),c,r)
    for cell in cells:
        count+=1;mono=convert(cell,lo,hi);assert len(mono)==64 and set(mono)<={0,7,15}
        colors.update(rgb565(p) for p in list(cell.getdata()) if p[3]>=128)
assert len(colors)<=239
print(f'PASS: {count} source frames, no cross-frame bleed, transparent pixels, {len(colors)} real RGB565 colors.')

