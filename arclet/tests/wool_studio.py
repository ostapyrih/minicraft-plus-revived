"""A disclosed pen with sheep + stations and old wool; shears and loom must be built and yarn produced."""
import sys,tempfile,subprocess
from pathlib import Path
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def scroll(i,n):return ['DOWN']*i if i<=n//2 else ['UP']*(n-i)
def batch(profile,d,keys):
    keys=['LEFT','A',*keys];pad=d/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'wool_route.cpp','-o',exe],check=True)
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        shears,loom,string,loomItem,nr,nitems=map(int,subprocess.check_output([exe,'seed',f]).split())
        make=lambda i:['B',*scroll(i,nr),'A','B']
        batch(profile,d,[*make(shears),'A']);subprocess.run([exe,'cut',f],check=True)
        old=f.read_bytes();batch(profile,d,[]);assert old==f.read_bytes()
        batch(profile,d,['A',*make(loom),'B','RIGHT',*scroll(loomItem,nitems),'A','B',*make(string)])
        subprocess.run([exe,'woven',f],check=True)
        old=f.read_bytes();batch(profile,d,[]);assert old==f.read_bytes()
        print(f'PASS {profile}: forged shears, clipped a live sheep, reopened without its fleece, placed a loom and spun two string.')
