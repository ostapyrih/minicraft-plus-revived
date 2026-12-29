"""Controller test: craft with materials+bench, fire, close in flight, restart and receive one slain slime's loot."""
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
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'ranged_route.cpp','-o',exe],check=True)
    records=[]
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        bow,ammo,bowitem,nr,ni=map(int,subprocess.check_output([exe,'seed',f]).split())
        make=lambda i:['B',*scroll(i,nr),'A','B']; use=lambda i:['B','RIGHT',*scroll(i,ni),'A','B']
        run(sim,d,profile,[*make(bow),*make(ammo),*use(bowitem),'A']);subprocess.run([exe,'flight',f],check=True)
        old=f.read_bytes();run(sim,d,profile,[]);assert old==f.read_bytes()
        run(sim,d,profile,['A']);subprocess.run([exe,'hit',f],check=True)
        records.append(f.read_bytes());run(sim,d,profile,[]);assert records[-1]==f.read_bytes()
        print(f'PASS {profile}: crafted bow and three arrows, equipped, fired, real in-flight save/reload then one hit, one wear and one slime loot.')
    assert records[0]==records[1]
