from native_build import source_args
"""Real Arclet Studio Mono + Color simulation, six-button controls and portable saves."""
from pathlib import Path
import tempfile,subprocess,sys
from PIL import Image
here=Path(__file__).resolve().parent
sim=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp);exe=t/'probe'
    subprocess.run(['c++','-std=c++17',*source_args(),str(here/'save_probe.cpp'),'-o',exe],check=True)
    records=[]
    for profile,W,H in [('mono',128,64),('color',160,120)]:
        work=t/profile;work.mkdir();saves=work/'saves';saves.mkdir()
        def run(out,frames,extra):
            out.mkdir()
            subprocess.run([sim,'--display',profile,'--buttons','core','--frames',str(frames),'--saves',saves,'--snap',extra[0],'--out',out,*extra[1:]],check=True)
        run(work/'first',80,('8,20,23,44,65,80','--input',here/'collect.input'))
        files=sorted((work/'first').glob('*.png'))
        assert len(files)==6 and len({f.read_bytes() for f in files})>=5
        with Image.open(files[0]) as im:
            panel=(W,H) if profile=='mono' else (320,240)
            assert im.size==panel,(profile,im.size)
            if profile=='color':
                # 160x120 logical canvas appears on the 320x240 panel using exact 2x scaling.
                a=im.convert('RGB'); small=a.resize((W,H),Image.Resampling.NEAREST)
                assert a.tobytes()==small.resize(panel,Image.Resampling.NEAREST).tobytes()
            unique=len(set(im.convert('RGB').getdata()))
            assert (unique==2 if profile=='mono' else unique>=10),(profile,unique)
        assert (saves/(b"award_history".hex()+".named")).read_bytes()==(3).to_bytes(2,"little")
        state=(saves/(b'map_a'.hex()+'.named'));prior=state.read_bytes();records.append(prior)
        for key in (b'#ach-woodcutter',b'#ach-planks'):
            assert (saves/(key.hex()+'.named')).read_bytes()==(1).to_bytes(4,'little')
        subprocess.run([exe,state],check=True)
        (work/'open.in').write_text('2 LEFT\n3 -\n5 A\n6 -\n');run(work/'again',9,('8','--input',work/'open.in'))
        from resume import check_resume
        check_resume(prior, state.read_bytes(), 9)
        for key in (b'#ach-woodcutter',b'#ach-planks'):
            assert (saves/(key.hex()+'.named')).read_bytes()==(1).to_bytes(4,'little')
        subprocess.run([exe,state],check=True)
        control=work/'continuous'
        control.mkdir()
        subprocess.run([sim,'--display',profile,'--buttons','core','--frames','82','--saves',control,
                        '--snap','82','--out',control,'--input',here/'collect.input'],check=True)
        assert Image.open(work/'again/frame_00008.png').tobytes()==Image.open(control/'frame_00082.png').tobytes()
        print(f'PASS: {profile}, {W}x{H}, {unique} colors in world frame, harvest/craft and resume')
    assert records[0]==records[1], 'different gameplay/save results between profiles'
    print('PASS: identical save bytes from the same input on both profiles.')

