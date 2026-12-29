"""Craft, wear and use armour through the real Mono/Color controls and a disclosed midgame slot."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def scroll(i,n):return ['DOWN']*i if i<=n//2 else ['UP']*(n-i)
def run(sim,profile,root,actions):
    rows=[]
    for f,k in enumerate(actions,1):rows.extend((f'{3*f} {k}',f'{3*f+1} -'))
    pad=root/'pad';pad.write_text('\n'.join(rows)+'\n')
    subprocess.run([sim,'--display',profile,'--frames',str(len(actions)*3+5),'--saves',root,'--input',pad],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'seed'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'armor_fixture.cpp','-o',exe],check=True)
    for profile in ('mono','color'):
        root=t/profile;root.mkdir();path=root/(b'map_a'.hex()+'.named')
        i,n,j,m=map(int,subprocess.check_output([exe,'seed',path]).split())
        run(sim,profile,root,['LEFT','A','B',*scroll(i,n),'A','RIGHT',*scroll(j,m),'A','B'])
        subprocess.run([exe,'equipped',path],check=True)
        before=path.read_bytes();run(sim,profile,root,['LEFT','A']);assert path.read_bytes()==before
        run(sim,profile,root,['LEFT','A',*['UP']*16]);subprocess.run([exe,'hurt',path],check=True)
        print(f'PASS {profile}: 10 leather at bench -> craft armour -> equip in bag -> reopen -> two hostile contacts, 28 armour and 9 HP.')
