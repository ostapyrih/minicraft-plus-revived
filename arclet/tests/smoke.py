from native_build import source_args
"""Fresh Mono launch -> harvest/craft -> exit -> second process with same save."""
from pathlib import Path
import tempfile,subprocess,sys
from PIL import Image
here=Path(__file__).resolve().parent
sim=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp);saves=t/'saves';saves.mkdir()
    def run(out,frames,extra):
        out.mkdir()
        subprocess.run([sim,'--display','mono','--buttons','core','--frames',str(frames),'--saves',saves,'--snap',extra[0],'--out',out,*extra[1:]],check=True)
    run(t/'first',80,('8,20,23,44,65,80','--input',here/'collect.input'))
    files=sorted((t/'first').glob('*.png'))
    assert len(files)==6 and len({f.read_bytes() for f in files})>=5
    with Image.open(files[0]) as im:assert im.size==(128,64) and len(im.convert('L').getcolors(256))==2
    state=(saves/(b'map_a'.hex()+'.named'));prior=state.read_bytes()
    exe=t/'probe';subprocess.run(['c++','-std=c++17',*source_args(),str(here/'save_probe.cpp'),'-o',exe],check=True)
    subprocess.run([exe,state],check=True)
    (t/'open.in').write_text('2 LEFT\n3 -\n5 A\n6 -\n')
    run(t/'again',9,('8','--input',t/'open.in'))
    from resume import check_resume
    check_resume(prior,state.read_bytes(),9)
    subprocess.run([exe,state],check=True)
    saves=t/'control'
    saves.mkdir()
    run(t/'continuous',82,('82','--input',here/'collect.input'))
    assert Image.open(t/'again/frame_00008.png').tobytes()==Image.open(t/'continuous/frame_00082.png').tobytes()
    print('PASS: 128x64, harvest, craft, inventory, persisted state and identical reopened frame.')
