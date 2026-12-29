"""Real controls on both Studio profiles, using a first-day loom and raw crafting-material fixture."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def scroll(i,n):return ['DOWN']*i if i<=n//2 else ['UP']*(n-i)
def run(sim,d,profile,keys):
    keys=['LEFT','A',*keys]; pad=d/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'sleep_route.cpp','-o',exe],check=True)
    records=[]
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        recipe,item,nr,ni=map(int,subprocess.check_output([exe,'seed',f]).split())
        run(sim,d,profile,['B',*scroll(recipe,nr),'A','B','B','RIGHT',*scroll(item,ni),'A','B','A'])
        subprocess.run([exe,'early',f],check=True);old=f.read_bytes();run(sim,d,profile,[]);assert old==f.read_bytes()
        run(sim,d,profile,['DOWN','DOWN','A']);subprocess.run([exe,'dawn',f],check=True)
        records.append(f.read_bytes());run(sim,d,profile,[]);assert records[-1]==f.read_bytes()
        print(f'PASS {profile}: craft at loom, place white bed, too-early refusal, save/reopen, sleep at dusk and wake at dawn, individual spawn persisted.')
    assert records[0]==records[1]
