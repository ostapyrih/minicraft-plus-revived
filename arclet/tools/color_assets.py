"""Lossless 16px source pixels up to the device's RGB565 output quantization.
Reserve the first 16 SDK palette entries for UI, 15 for transparent image pixels.
Fail rather than silently quantizing when future art exceeds the palette.
"""
from pathlib import Path
from PIL import Image
from assets import ROOT, specs, frames, output, TEX, TREE_NAMES, quadrants, MENU_BASE
import argparse
def rgb565(p):return (p[0]>>3)<<11|(p[1]>>2)<<5|(p[2]>>3)
def render():
    sprites=[];colors=set()
    for name,file,c,r in specs():
        with Image.open(file) as im:cells=frames(im.convert('RGBA'),c,r)
        buf=[rgb565(p) if p[3]>=128 else None for cell in cells for p in (cell.get_flattened_data() if hasattr(cell, "get_flattened_data") else cell.getdata())]
        colors.update(x for x in buf if x is not None);sprites.append((name,len(cells),buf))
    buf=[]
    for tree in TREE_NAMES:
        for suffix in ('','_full'):
            with Image.open(TEX/'tile'/f'{tree}{suffix}.png') as im:
                assert im.size==(16,16)
                rgba=im.convert('RGBA')
                buf.extend(quadrants([rgb565(p) if p[3]>=128 else None for p in (rgba.get_flattened_data() if hasattr(rgba, 'get_flattened_data') else rgba.getdata())],16))
    colors.update(v for v in buf if v is not None)
    sprites.append(('canopy',56,buf))
    pal=sorted(colors)
    if len(pal)>MENU_BASE-16:raise ValueError(f'{len(pal)} RGB565 colors would exceed target palette')
    ix={v:i+16 for i,v in enumerate(pal)}
    out=['// Generated from full-size source pixels by tools/color_assets.py.','#pragma once','#include <arclet/arclet.h>','namespace colorart {','static constexpr uint16_t palette[]={'+','.join(map(str,pal))+'};']
    for name,n,buf in sprites:
        out.append(f'static constexpr uint8_t {name}_data[]={{'+','.join(str(ix[v]) if v is not None else '15' for v in buf)+'};')
        size=8 if name=="canopy" else 16
        out.append(f'static constexpr ArcSprite {name}={{{size},{size},8,15,{n},{name}_data}};')
    return '\n'.join(out+['}','',''])
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--check',action='store_true');a=p.parse_args()
    output(ROOT/'arclet/src/generated/colorart.h',render(),a.check)
