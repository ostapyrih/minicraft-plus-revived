"""A disclosed in-game encounter, saved before the impact on both real Studio displays."""
from pathlib import Path
import gzip,tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def run(sim,d,profile,keys):
    keys=['LEFT','A',*keys]; pad=d/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'slime_route.cpp','-o',exe],check=True)
    records=[]
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        subprocess.run([exe,'seed',f],check=True);run(sim,d,profile,['UP']*3)
        subprocess.run([exe,'flight',f],check=True);before=f.read_bytes();run(sim,d,profile,[]);assert f.read_bytes()==before
        run(sim,d,profile,['UP']);subprocess.run([exe,'hit',f],check=True);records.append(f.read_bytes())
        print(f'PASS {profile}: a slime rests, pursues, hops one tile, resumes midair after reopen and damages its target on the next hop step.')
    assert records[0]==records[1]
    # Original encoder from checkpoint a4d9aca2 wrote this existing 6-HP slime.
    old=gzip.decompress((H/'fixtures/slime-v20.save.gz').read_bytes());assert old[2]==20
    for profile in ('mono','color'):
        d=t/('old_'+profile);d.mkdir();f=d/(b'map_a'.hex()+'.named');f.write_bytes(old)
        run(sim,d,profile,[]);assert f.read_bytes()==old
        run(sim,d,profile,['UP']*3);subprocess.run([exe,'flight',f],check=True)
        run(sim,d,profile,['UP']);subprocess.run([exe,'hit',f],check=True)
        assert f.read_bytes()==records[0]
        print(f'PASS {profile}: real v20 slot opened byte-identically; existing 6-HP slime starts resting and its v23 slot matches a new encounter after the same inputs.')

    # The unmodified v22 encoder + Studio at commit 5afe6ef0 created this mid-flight slot.
    old=gzip.decompress((H/'fixtures/slime-flight-v22.save.gz').read_bytes());assert old[2]==22
    for profile in ('mono','color'):
        d=t/('v22_'+profile);d.mkdir();f=d/(b'map_a'.hex()+'.named');f.write_bytes(old)
        run(sim,d,profile,[]);assert f.read_bytes()==old
        run(sim,d,profile,['UP']);subprocess.run([exe,'hit',f],check=True)
        assert f.read_bytes()==records[0]
        print(f'PASS {profile}: v22 active slime clock/heading survived the v23 upgrade; same target took the next hit.')
