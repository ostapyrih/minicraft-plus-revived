"""Generate genuine v24 classic/seeded and v25 village (already-looted chest) saves in their old Studio simulators.
Prove a v26 game opens them without rewriting and its next ordinary control produces identical old-body bytes."""
import subprocess,sys,tempfile
from pathlib import Path
from seeded_world_studio import SLOT,solo,creation
from village_controller_studio import new_world,SOLO,SOLO_WALK
def run(v24,v25,sim):
    with tempfile.TemporaryDirectory() as work:
        root=Path(work)
        for profile in ('mono','color'):
            for gen in (1,2,3):
                d=root/(profile+str(gen)+'-old');d.mkdir();new=root/(profile+str(gen)+'-new');new.mkdir()
                old=v24 if gen!=3 else v25
                if gen==3:
                    solo(old,d,profile,new_world(SOLO)+SOLO_WALK)
                    solo(old,d,profile,['A','A','A','DOWN','UP','A']) # actually withdraw one torch from the Java village chest
                else:
                    init=['A','A'] if gen==1 else creation(SOLO)
                    solo(old,d,profile,init+['DOWN']+['A']*6)
                original=(d/SLOT).read_bytes();identity=bytes((25 if gen==3 else 24,gen))
                assert original[2:4]==identity
                (new/SLOT).write_bytes(original)
                solo(sim,new,profile,['A','A']);assert (new/SLOT).read_bytes()==original
                for directory,engine in [(d,old),(new,sim)]:solo(engine,directory,profile,['A','A','LEFT'])
                final=(new/SLOT).read_bytes()
                assert original!=final and final==(d/SLOT).read_bytes() and final[2:4]==identity
                print(f'PASS {profile}: genuine body{identity[0]} generator {gen} cold opens intact; subsequent move and all saved state byte-identical to prior program.')
if __name__=='__main__':run(*map(Path,sys.argv[1:]))
