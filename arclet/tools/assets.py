"""Shared frame manifest and dedicated 8px Mono asset compiler."""
from pathlib import Path
import argparse
from mono_art import sprites, CANOPIES, raster
from PIL import Image
ROOT = Path(__file__).resolve().parents[2]
MENU_BASE = 192
TEX = ROOT/'src/client/resources/assets/textures'
# Shared tile names and Color source files.
TILES = {
 'hole': 'hole', 'grass': 'grass', 'dirt':'dirt', 'water':'water',
 'rock':'rock','tree':'oak','sand':'sand',
 'stairsdown':'stairs_down','stairsup':'stairs_up',
 'ironore':'iron_ore','goldore':'gold_ore','gemore':'gem_ore',
 'lava':'lava','ashed':'ashed_dirt','lapis':'lapis_ore',
 'lavastone':'lava_stone','hardrock':'hardrock',
 'flower':'white_lily','cactus':'cactus',
 'farmland':'farmland','moistsoil':'farmland_moist',
 **{'potato'+str(i):'potato_stage'+str(i) for i in range(6)},
 **{'wheat'+str(i):'wheat_stage'+str(i) for i in range(6)},
 'ornateobsidian':'ornate_obsidian','obsidiandoor':'obsidian_door','openobsidiandoor':'obsidian_door_opened',
 'floorplank':'wood_floor','wallplank':'wood_wall',
 'door':'wood_door','fence':'wood_fence',
 'torch':'torch','cloud':'cloud','obsidian':'obsidian',
 'cloudcactus':'cactus','obsidianwall':'obsidian_wall',
 'rawobsidian':'obsidian_floor','fall':'cloud_background', 'sapling':'sapling'}
def frames(im, cols=None, rows=None):
    if im.width%16 or im.height%16:raise ValueError(f'expected complete frames: {im.size}')
    cols=im.width//16 if cols is None else cols;rows=im.height//16 if rows is None else rows
    if cols*16>im.width or rows*16>im.height:raise ValueError('frame window exceeds sheet')
    return [im.crop((x*16,y*16,x*16+16,y*16+16)) for y in range(rows) for x in range(cols)]
def specs():
    specs=[(name,TEX/'tile'/f'{file}.png',None,None) for name,file in TILES.items()]
    specs += [(n,TEX/'entity'/f'{n}.png',c,r) for n,c,r in
              [('obsidian_knight_armored',4,1),('obsidian_knight_broken',4,1),('knight_statue',1,1),('air_wizard',4,1),('workbench',1,1),('furnace',1,1),('anvil',1,1),('oven',1,1),('chest',1,1),('loom',1,1),('dyevat',1,1),('enchanter',1,1),('white_bed',1,1),('lantern',1,1),('iron_lantern',1,1),('gold_lantern',1,1),('skeleton',4,1),('creeper',2,1),('sheep',4,2),('cow',4,1),('zombie',4,1),('pig',4,1),('slime',2,1),('boat',1,1)]]
    specs.append(('hero',ROOT/'src/client/resources/resources/textures/skins.png',4,1))
    return specs
TREE_NAMES = ('oak','spruce','birch','ash','aspen','fir','willow')
def quadrants(pixels, side):
    half=side//2
    for y in (0,half):
        for x in (0,half):
            for row in range(y,y+half):
                yield from pixels[row*side+x:row*side+x+half]

def render():
    out=['// Generated from tools/mono_art.py by tools/assets.py. Do not edit.','#pragma once','#include <arclet/arclet.h>','namespace art {']
    for name,file,c,r in specs():
        with Image.open(file) as im: cells=frames(im,c,r)
        buf=[]
        for vals in sprites(name,len(cells)):
            buf.extend((a<<4)|b for a,b in zip(vals[::2],vals[1::2]))
        out+=[f'static const uint8_t {name}_data[]={{'+','.join(map(str,buf))+'};',
              f'static const ArcSprite {name}={{8,8,4,15,{len(buf)//32},{name}_data}};']
    assert len(CANOPIES)==len(TREE_NAMES)
    buf=[]
    for pair in CANOPIES:
        for index,mask in enumerate(pair):
            vals=list(quadrants(raster(bytes.fromhex(mask),index==0),8))
            buf.extend((a<<4)|b for a,b in zip(vals[::2],vals[1::2]))
    out+=['static const uint8_t canopy_data[]={'+','.join(map(str,buf))+'};',
          'static const ArcSprite canopy={4,4,4,15,56,canopy_data};']
    return '\n'.join(out+['}','',''])
def output(path,data,check):
    if check:
        if not path.exists() or path.read_bytes()!=data.encode():raise SystemExit(f'Stale generated file: {path.name}')
    else:path.write_bytes(data.encode())
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--check',action='store_true');args=p.parse_args()
    output(ROOT/'arclet/src/generated/art.h',render(),args.check)
