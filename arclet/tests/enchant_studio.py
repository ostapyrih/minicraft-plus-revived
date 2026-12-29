"""A post-victory save plus bench and exact materials; craft a second boss attempt, do not seed its item/statue."""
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
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'enchant_route.cpp','-o',exe],check=True)
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        re,rp,ie,ip,nr,ni=map(int,subprocess.check_output([exe,'seed',f]).split())
        make=lambda i:['B',*scroll(i,nr),'A','B']; use=lambda i:['B','RIGHT',*scroll(i,ni),'A','B']
        run(sim,d,profile,[*make(re),*use(ie),*make(rp),*use(ip)])
        subprocess.run([exe,'crafted',f],check=True)
        old=f.read_bytes();run(sim,d,profile,[]);assert old==f.read_bytes()
        # Generated stairs, opened lock, through the north obsidian door, to statue at hall center.
        keys=['RIGHT','A',*['RIGHT']*3,'A',*['DOWN']*3,'A',*['RIGHT']*5,'A','UP','A','UP','A',*use(ip),'UP','UP','UP','A']
        run(sim,d,profile,keys);subprocess.run([exe,'summoned',f],check=True)
        old=f.read_bytes();run(sim,d,profile,[]);assert old==f.read_bytes()
        print(f'PASS {profile}: crafted/placed enchanter at home, crafted poppet, rejected surface use, walked into Hall, restored a new statue, tapped once, saved and reopened.')
