"""Reproduce the two unmodified Java seed/coordinate/loot goldens used in village_controller_studio."""
import struct, subprocess, tempfile
from pathlib import Path
from initial_surface_pairs import build_pinned_oracle
from village_oracle import build, DATA

SEEDS=[(0x80000001000004BE,(3,-2),{'torch':2,'string':1}),
       (0x8000000100000707,(3,2),{'book':1})]
NAMES=['book','gunpowder','torch','bread','wood','string','cloth','steak']

def main():
    with tempfile.TemporaryDirectory() as work:
        d=Path(work);classes=build_pinned_oracle(d)
        j=d/'VillageOracle.java';j.write_text(build())
        subprocess.run(['java','-m','jdk.compiler/com.sun.tools.javac.Main','-d',classes,j],check=True)
        for seed,where,expected in SEEDS:
            s=seed-(1<<64)
            base=subprocess.check_output(['java','-cp',classes,'minicraft.level.LevelGen'],
                                         input=f'{s} 0 0 0 0\n'.encode())
            assert len(base)==48+128*128*2
            layer=struct.unpack_from('>q',base,8)[0]
            raw=subprocess.check_output(['java','-cp',classes,'VillageOracle',DATA],
                                        input=struct.pack('>qB',layer,0)+base[48::2])
            i=1+4*raw[0]+144*144;n=raw[i];i+=1;match=[]
            for _ in range(n):
                x,y,k=raw[i:i+3];i+=3;loot={}
                for z in range(k):
                    item,amt=raw[i:i+2];i+=2;loot[NAMES[item]]=amt
                if (x-64,y-64)==where:match.append(list(loot.items()))
            assert len(raw)==i+8 and match==[list(expected.items())],(where,match)
            print(f'PASS Java seed {seed:016x}: chest {where}, {expected}')
if __name__=='__main__':main()
