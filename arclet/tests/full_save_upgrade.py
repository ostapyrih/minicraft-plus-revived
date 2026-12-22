"""A real v11 local slot, from 7,434 controls on the historical build, was full.
Regenerate the fixture: git checkout 6571bca2; run its compiled survival_route capA; replay
the emitted controls in Studio on an empty first slot. SHA256 is checked on the actual slot.
"""
from pathlib import Path
import tempfile,subprocess,sys,gzip,hashlib
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
raw=gzip.decompress((H/'full-v11-slot.bin.gz').read_bytes())
assert hashlib.sha256(raw).hexdigest()=='886bc469f2c8c9cea6dc129c7e6b6184b725770b70ea38a995ad99fc569e0b0b'
def batch(d,profile,keys):
    keys=['A','A',*keys];pad=d/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'survival_route.cpp','-o',exe],check=True)
    old=t/'old';old.write_bytes(raw);expected=t/'expected'
    keys=subprocess.check_output([exe,'growOld',old,expected],text=True).splitlines()
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named');f.write_bytes(raw)
        batch(d,profile,[]);assert f.read_bytes()==raw
        batch(d,profile,keys);assert f.read_bytes()==expected.read_bytes()
        batch(d,profile,[]);assert f.read_bytes()==expected.read_bytes()
        print(f'PASS {profile}: real full v11 slot unchanged on open; after {len(keys)} controls 193rd stone is durable, all 192 previous tile records preserved.')
