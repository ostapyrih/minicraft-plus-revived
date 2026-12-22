"""Actual v26 Studio active saplings stay byte-identical across cold open and the next move in v27."""
from pathlib import Path
import tempfile,sys
from seeded_world_studio import creation,solo,SLOT
old,new=map(Path,sys.argv[1:])
with tempfile.TemporaryDirectory() as work:
    for mode in ('mono','color'):
        for gen in (1,2,3):
            root=Path(work);d=root/f'{mode}{gen}old';q=root/f'{mode}{gen}new';d.mkdir();q.mkdir()
            init=['A','A'] if gen==1 else creation(256 if gen==2 else 0x80000001000004be)
            if gen==3:init[1]='RIGHT'
            # Obtain a real acorn from a tree; no native save injection or shorter replacement tile.
            solo(old,d,mode,init+['DOWN']+['A']*20+['B','RIGHT','DOWN','DOWN','DOWN','A','B'])
            original=(d/SLOT).read_bytes();assert original[2:4]==bytes((26,gen)) and len(original)==3586
            (q/SLOT).write_bytes(original);solo(new,q,mode,['A','A']);assert (q/SLOT).read_bytes()==original
            for place,engine in ((d,old),(q,new)):solo(engine,place,mode,['A','A','DOWN'])
            actual=(q/SLOT).read_bytes();assert actual[2:4]==bytes((26,gen)) and actual!=original and actual==(d/SLOT).read_bytes()
            print(f'PASS {mode}: actual v26 gen{gen} active sapling, full slot + next action byte-identical to prior Studio.')
