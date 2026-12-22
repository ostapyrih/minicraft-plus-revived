"""Create saves with the actual last v24 Studio build, open with the v25 build, and play both in lockstep."""
from pathlib import Path
import tempfile,sys
from seeded_world_studio import creation,solo,SLOT
from seeded_save_upgrade import snapshot

def run(old,new):
    seed=0x80000001000004be
    with tempfile.TemporaryDirectory() as work:
        for mode in ('mono','color'):
            for gen in (1,2):
                a=Path(work)/f'{mode}{gen}-v24';b=Path(work)/f'{mode}{gen}-v25'
                a.mkdir();b.mkdir();keys=['A','A'] if gen==1 else creation(seed)
                # The tree at spawn is genuine unmodified starter terrain in both generators.
                solo(old,a,mode,keys+['DOWN']+['A']*6)
                orig=(a/SLOT).read_bytes();assert orig[2:4]==bytes((24,gen))
                if gen==2:
                    v,s,bags,edits=snapshot(a/SLOT);assert v==24 and s==seed and bags[0][0]>0
                (b/SLOT).write_bytes(orig)
                solo(new,b,mode,['A','A']);assert (b/SLOT).read_bytes()==orig
                for d,sim in ((a,old),(b,new)):solo(sim,d,mode,['A','A','UP'])
                changed=(b/SLOT).read_bytes()
                assert changed!=orig and changed==(a/SLOT).read_bytes() and changed[2:4]==bytes((24,gen))
                if gen==2:assert snapshot(b/SLOT)[1:]==(seed,bags,edits)
                solo(new,b,mode,['A','A']);assert (b/SLOT).read_bytes()==changed
    print('PASS historical v24 Studio → v25 on Mono+Color: classic and full-seed maps reopen without rewrite; a real move and the harvested tree/bag remain byte-identical to the old game.')
if __name__=='__main__':run(*map(Path,sys.argv[1:]))
