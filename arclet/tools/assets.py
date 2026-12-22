"""Convert upstream frames into ArcSprite data. Never resample a whole atlas."""
from pathlib import Path
import argparse, re
from PIL import Image
ROOT = Path(__file__).resolve().parents[2]
TEX = ROOT/'src/client/resources/assets/textures'
# label: source, cell size, grid window, contrast low/high by output pixel density.
# The same upstream 2-color fill is used by multiple tiles; give readable, stable tones.
TILES = {
 'hole': ('hole',0,9), 'grass': ('grass',3,9), 'dirt':('dirt',4,13), 'water':('water',0,8),
 'rock':('rock',10,16),'tree':('oak',0,15),'sand':('sand',11,16),
 'stairsdown':('stairs_down',0,16),'stairsup':('stairs_up',0,16),
 'ironore':('iron_ore',0,16),'goldore':('gold_ore',0,16),'gemore':('gem_ore',0,16),
 'lava':('lava',8,16),'ashed':('ashed_dirt',2,12),'lapis':('lapis_ore',0,16),
 'lavastone':('lava_stone',1,12),'hardrock':('hardrock',2,12),
 'flower':('white_lily',0,16),'cactus':('cactus',0,16),
 'farmland':('farmland',0,16),'moistsoil':('farmland_moist',0,16),
 **{'potato'+str(i):('potato_stage'+str(i),0,16) for i in range(6)},
 **{'wheat'+str(i):('wheat_stage'+str(i),0,16) for i in range(6)},
 'ornateobsidian':('ornate_obsidian',1,12),'obsidiandoor':('obsidian_door',0,16),'openobsidiandoor':('obsidian_door_opened',0,16),
 'floorplank':('wood_floor',0,16),'wallplank':('wood_wall',0,16),
 'door':('wood_door',0,16),'fence':('wood_fence',0,16),
 'torch':('torch',0,16),'cloud':('cloud',7,16),'obsidian':('obsidian',0,12),
 'cloudcactus':('cactus',2,16),'obsidianwall':('obsidian_wall',0,16),
 'rawobsidian':('obsidian_floor',0,13),'fall':('cloud_background',0,8), 'sapling':('sapling',0,16)}
BAYER=(0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5)
def convert(im,lo,hi):
    im=im.convert('RGBA')
    if im.size!=(16,16): raise ValueError(f'not a complete sprite: {im.size}')
    def lum(p):return 54*p[0]+183*p[1]+19*p[2]
    values=[lum(p) for p in im.getdata() if p[3]>=128]
    if not values:return [15]*64
    mn,mx=min(values),max(values)
    result=[]
    for y in range(8):
        for x in range(8):
            src=[im.getpixel((x*2+a,y*2+b)) for a,b in ((0,0),(1,0),(0,1),(1,1))]
            visible=[p for p in src if p[3]>=128]
            if len(visible)<2:result.append(15);continue
            val=sum(lum(p) for p in visible)//len(visible)
            tone=lo+(val-mn)*(hi-lo)//max(1,mx-mn)
            result.append(7 if tone>BAYER[(y%4)*4+x%4] else 0)
    return result
def frames(im, cols=None, rows=None):
    if im.width%16 or im.height%16:raise ValueError(f'expected complete frames: {im.size}')
    cols=im.width//16 if cols is None else cols;rows=im.height//16 if rows is None else rows
    if cols*16>im.width or rows*16>im.height:raise ValueError('frame window exceeds sheet')
    return [im.crop((x*16,y*16,x*16+16,y*16+16)) for y in range(rows) for x in range(cols)]
def specs():
    specs=[(name,TEX/'tile'/f'{file}.png',None,None,lo,hi) for name,(file,lo,hi) in TILES.items()]
    specs += [(n,TEX/'entity'/f'{n}.png',c,r,0,16) for n,c,r in
              [('obsidian_knight_armored',4,1),('obsidian_knight_broken',4,1),('knight_statue',1,1),('air_wizard',4,1),('workbench',1,1),('furnace',1,1),('anvil',1,1),('oven',1,1),('chest',1,1),('loom',1,1),('enchanter',1,1),('white_bed',1,1),('lantern',1,1),('iron_lantern',1,1),('gold_lantern',1,1),('skeleton',4,1),('creeper',2,1),('sheep',4,2),('cow',4,1),('zombie',4,1),('pig',4,1),('slime',2,1),('boat',1,1)]]
    specs.append(('hero',ROOT/'src/client/resources/resources/textures/skins.png',4,1,0,16))
    return specs
def render():
    out=['// Generated from upstream artwork by tools/assets.py. Do not edit.','#pragma once','#include <arclet/arclet.h>','namespace art {']
    for name,file,c,r,lo,hi in specs():
        with Image.open(file) as im: cells=frames(im,c,r)
        buf=[]
        for cell in cells:
            # The upstream twig occupies only 4x5 of a 16px cell. Halving it directly
            # makes all four remaining pixels identical to the grass underlay on Mono.
            # Retain its pixel silhouette at native size, centered in the 8px tile.
            if name=='sapling':
                glyph=cell.crop(cell.getbbox())
                scaled=Image.new('RGBA',(16,16))
                scaled.paste(glyph.resize((2*glyph.width,2*glyph.height),Image.Resampling.NEAREST),
                             (8-glyph.width,8-glyph.height))
                cell=scaled
            vals=convert(cell,6 if name=='sapling' else lo,hi)
            buf.extend((a<<4)|b for a,b in zip(vals[::2],vals[1::2]))
        out+=[f'static const uint8_t {name}_data[]={{'+','.join(map(str,buf))+'};',
              f'static const ArcSprite {name}={{8,8,4,15,{len(cells)},{name}_data}};']
    return '\n'.join(out+['}','',''])
def output(path,data,check):
    if check:
        if not path.exists() or path.read_bytes()!=data.encode():raise SystemExit(f'Stale generated file: {path.name}')
    else:path.write_bytes(data.encode())
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--check',action='store_true');args=p.parse_args()
    output(ROOT/'arclet/src/generated/art.h',render(),args.check)
