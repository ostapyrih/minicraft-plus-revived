"""Generate finite village stamps and rolls verbatim from the retained Java source/resources."""
import argparse,re
from pathlib import Path
R=Path(__file__).resolve().parents[2]
def render():
    java=(R/'src/client/java/minicraft/level/Structure.java').read_text()
    out=['// Generated from upstream Structure.java and villagehouse.txt; see tools/village_tables.py.',
         '#pragma once','#include "../domain/villages.h"','namespace world::village::tables {']
    for name in ('villageHouseNormal','villageHouseTwoDoor','villageRuinedOverlay1','villageRuinedOverlay2'):
        body=java.split(name+'.setData(',1)[1].split(');',1)[0]
        legend,*rows=re.findall('"([^"]*)"',body)
        assert legend in ('F:Wood Planks,W:Wood Wall,D:Wood Door,G:Grass','G:Grass,F:Wood Planks')
        rows=[s.removesuffix('\\n') for s in rows]
        assert len(rows)==5 and all(len(s)==5 and set(s)<=set('*GFDW') for s in rows)
        out.append('inline constexpr char '+name+'[]="'+''.join(rows)+'";')
    data=(R/'src/client/resources/resources/data/chestloot/villagehouse.txt').read_text().splitlines()
    out.append('struct Roll{uint8_t chance; play::Item item;uint8_t count;};')
    out.append('inline constexpr Roll rolls[]={')
    for s in data[:-1]:
        fields=s.split(',');chance,item=fields[:2];qty=fields[2] if len(fields)>2 else '1'
        assert chance.isdigit() and qty.isdigit() and item.isalpha()
        out.append('    {'+chance+',play::I'+item+','+qty+'},')
    assert data[-1].startswith(':')
    out.append('};\ninline constexpr Stack fallback[]={')
    for s in data[-1][1:].split(':'):
        item,qty=s.split(',');assert qty.isdigit() and item.isalpha()
        out.append('    {play::I'+item+','+qty+'},')
    return '\n'.join(out+['};','}'])+'\n'
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--check',action='store_true')
    file=R/'arclet/src/generated/village_tables.h'; data=render()
    if p.parse_args().check:
        if file.read_text()!=data:raise SystemExit('stale village tables')
    else:file.write_text(data)
