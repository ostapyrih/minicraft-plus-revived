"""One seeded adjacent Creeper and a wall: drive the real device game through buttons, not a debug API."""
from pathlib import Path
import gzip,tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def run(d,profile,keys):
    keys=['LEFT','A',*keys]; pad=d/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'creeper_route.cpp','-o',exe],check=True)
    records=[]
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        subprocess.run([exe,'seed',f],check=True);run(d,profile,['UP'])
        subprocess.run([exe,'lit',f],check=True);before=f.read_bytes();run(d,profile,[]);assert f.read_bytes()==before
        run(d,profile,['UP']*15);subprocess.run([exe,'burst',f],check=True);records.append(f.read_bytes())
        print(f'PASS {profile}: actual contact lights fuse, cold restart resumes it, one crater and damage without self-loot.')
        # Save was emitted by c0379f53's real Studio after first contact; frozen before adding lights.
        old=gzip.decompress((H/'fixtures/creeper-lit-v23.save.gz').read_bytes());assert old[2]==23
        f.write_bytes(old);run(d,profile,[]);assert f.read_bytes()==old
        run(d,profile,['UP']*15);subprocess.run([exe,'burst',f],check=True)
        assert f.read_bytes()==records[-1] and f.read_bytes()[2]==24
        print(f'PASS {profile}: real v23 lit Creeper cold-migrated on first action, entire resulting v24 image matches.')
    assert records[0]==records[1]
