"""Both profiles: earn an acorn, plant, stand on the sprout, leave and chop the grown tree."""
import gzip,subprocess,tempfile,sys
from pathlib import Path
from PIL import Image,ImageChops
from seeded_world_studio import creation,solo,SLOT
from native_build import source_args
H=Path(__file__).parent
def run(sim,t,seed=256):
    exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'sapling_route.cpp','-o',exe],check=True)
    for gen,seed in [(2,seed),(3,0x80000001000004be)]:
        sub=t/str(gen);sub.mkdir();world(sim,sub,exe,seed,gen)
def world(sim,t,exe,seed,gen):
    records=subprocess.check_output([exe,t,str(seed),str(gen)],text=True).splitlines()
    legacy=gzip.decompress((H/'fixtures/acorn-tree-v23.save.gz').read_bytes())
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();keys=creation(seed);images={}
        if gen==3:keys[1]='RIGHT' # opt into villages in the real world picker
        for line in records:
            if not line.startswith('@'): keys.append(line);continue
            tag=line[1:]
            img=solo(sim,d,profile,keys,d/tag);images[tag]=Image.open(img).convert('RGB')
            recorded=(d/SLOT).read_bytes()
            assert recorded==(t/tag).read_bytes(),(profile,gen,tag)
            # Networking remains protocol 26; the representation of a slot depends on its content.
            assert recorded[2:4]==bytes((26 if tag in ('planted','held') else 25 if gen==3 else 24,gen))
            solo(sim,d,profile,['LEFT','A']);assert (d/SLOT).read_bytes()==(t/tag).read_bytes()
            keys=['LEFT','A']
        # The adjacent tile on camera is in the same position before/after planting;
        # crop its center to avoid UI notices and exclude unrelated map changes.
        im=images['grass'];cell=8 if profile=='mono' else 16
        cx=im.width//cell//2
        cy=(im.height-8)//cell//2+1
        box=(cx*cell,cy*cell,(cx+1)*cell,(cy+1)*cell)
        assert ImageChops.difference(im.crop(box),images['planted'].crop(box)).getbbox(), 'grass and visible sapling identical'
        old=t/('legacy-'+profile);old.mkdir();(old/SLOT).write_bytes(legacy)
        solo(sim,old,profile,['LEFT','A']);assert (old/SLOT).read_bytes()==legacy
        solo(sim,old,profile,['LEFT','A','LEFT']);subprocess.run([exe,'legacy',old/SLOT],check=True)
        print(f'PASS {profile} generator {gen}: natural tree/acorn -> sprout -> 128 turns standing on it -> mature on departure -> multi-hit tree/wood; four full cold reopens; genuine v23 planted tree remains an adult after migration.')
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as work:run(Path(sys.argv[1]).resolve(),Path(work))
