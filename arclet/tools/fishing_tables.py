"""Generate ordered contents and chances from the pinned Java rod and the four upstream loot data files."""
from pathlib import Path
import json,re,argparse
R=Path(__file__).resolve().parents[2]; J=R/'src/client/java/minicraft/item'; D=R/'src/client/resources/resources/data/fishing'
def render():
    txt=(J/'FishingRodItem.java').read_text().split('int[][] LEVEL_CHANCES = {',1)[1].split('};',1)[0]
    thresholds=[list(map(int,re.findall(r'\d+',m))) for m in re.findall(r'\{([^}]+)\}',txt)]
    assert len(thresholds)==4 and all(len(r)==4 for r in thresholds)
    choices=[];rows=[];ends=[0];names=[];secret={}
    for cat in ['fish','junk','tool','rare']:
        for line in (D/f'{cat}_loot.txt').read_text().splitlines():
            if not line.strip():continue
            percent,values=line.split(':',1);alts=values.split(',');start=len(choices)
            for raw in alts:
                if raw.startswith(';'):
                    k='message'+str(len(secret));secret[k]=raw[1:]
                else:k=''.join(raw.lower().split())
                assert re.fullmatch('[a-z0-9]+',k)
                if k not in names:names.append(k)
                choices.append(k)
            rows.append((int(percent),start,len(alts)))
        ends.append(len(rows))
    return '''// Generated from pinned Minicraft+ fishing data files. Do not edit.
#pragma once
#include <stdint.h>
namespace play::fishing {
enum class Catch:uint8_t {none,'''+','.join(names)+'''};
struct Row {uint8_t percent,first,count;};
inline constexpr uint8_t thresholds[4][4]={'''+','.join('{'+','.join(map(str,row))+'}' for row in thresholds)+'''};
inline constexpr Row rows[]={'''+','.join('{'+','.join(map(str,row))+'}' for row in rows)+'''};
inline constexpr uint8_t rowEnds[]={'''+','.join(map(str,ends))+'''};
inline constexpr Catch choices[]={'''+','.join('Catch::'+v for v in choices)+'''};
inline constexpr const char* names[]={"",'''+','.join(json.dumps(secret.get(k,k)) for k in names)+'''};
}
'''
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--check',action='store_true');path=R/'arclet/src/generated/fishing_tables.h';data=render()
    if a.parse_args().check:
        if path.read_text()!=data:raise SystemExit('Stale fishing data')
    else:path.write_text(data)
