"""Both screen profiles, all three raw-material recipes, hand light, physical placement and return to pack."""
from pathlib import Path
import tempfile,subprocess,sys
from PIL import Image,ImageChops
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def scroll(i,n):return ['DOWN']*i if i<=n//2 else ['UP']*(n-i)
def run(d,tag,profile,keys):
    keys=['LEFT','A',*keys]; pad=d/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    out=d/tag;out.mkdir();end=len(keys)*3+6
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',d,'--frames',str(end),'--snap',str(end),'--out',out],check=True)
    return Image.open(next(out.glob('*.png'))).convert('RGB')
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'lantern_route.cpp','-o',exe],check=True)
    for k in ('1','2','3'):
        records=[]
        for profile in ('mono','color'):
            d=t/(profile+k);d.mkdir();f=d/(b'map_a'.hex()+'.named')
            r,i,n,ni=map(int,subprocess.check_output([exe,'seed',f,k]).split())
            equip=['B','RIGHT',*scroll(i,ni),'A','B']
            before=run(d,'before',profile,[])
            after=run(d,'held',profile,['B',*scroll(r,n),'A','B',*equip]);subprocess.run([exe,'held',f,k],check=True)
            w,h=after.size
            # Exclude HUD, character, wall and bottom hints. The previously dim floor outside base radius visibly changes.
            area=(0,h//4,w//4,h*2//3)
            assert ImageChops.difference(before.crop(area),after.crop(area)).getbbox(),(k,profile,'no light change')
            prior=f.read_bytes();again=run(d,'again',profile,[]);assert prior==f.read_bytes() and again.crop(area).tobytes()==after.crop(area).tobytes()
            run(d,'placed',profile,['A']);subprocess.run([exe,'placed',f,k],check=True)
            run(d,'stowed',profile,['A',*equip]);subprocess.run([exe,'stowed',f,k],check=True);records.append(f.read_bytes())
        assert records[0]==records[1];print(f'PASS both profiles: tier {k} crafted from materials, actual brighter cave footprint, same held lamp across reopen, place/pick/stow and identical post-save.')
