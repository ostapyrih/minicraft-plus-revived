"""Opt-in from real seed editor. Gather wood; natural cave death; cold reopen; recover on foot."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
from seeded_world_studio import solo,SLOT
sim=Path(sys.argv[1]).resolve();h=Path(__file__).parent
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),h/'recovery_route.cpp','-o',exe],check=True)
    keys=subprocess.check_output([exe],text=True).splitlines();i=keys.index('#dropped');captures=[]
    for mode in ('mono','color'):
        d=t/mode;d.mkdir();slot=d/SLOT
        solo(sim,d,mode,['LEFT','LEFT','B','DOWN','A','A',*keys[:i]])
        subprocess.run([exe,'dropped',slot],check=True);at_death=slot.read_bytes()
        solo(sim,d,mode,['LEFT','A']);assert slot.read_bytes()==at_death
        solo(sim,d,mode,['LEFT','A',*keys[i+1:]])
        subprocess.run([exe,'recovered',slot],check=True);end=slot.read_bytes()
        solo(sim,d,mode,['LEFT','A']);assert slot.read_bytes()==end
        captures.append((at_death,end));print(f'PASS {mode}: opt-in, real cave loss, grave preserved on restart, walk back and recover kit.')
    assert captures[0]==captures[1]
