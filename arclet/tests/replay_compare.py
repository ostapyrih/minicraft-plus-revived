"""Replay a fixed controller trace in two Studio executables, compare decoded pixels and all save bytes."""
from pathlib import Path
import tempfile,subprocess,sys
from PIL import Image
trace=Path(__file__).with_name('mono.input')
def record(sim,root,profile):
    saves=root/'saves';frames=root/'frames'
    saves.mkdir(parents=True);frames.mkdir()
    subprocess.run([sim,'--display',profile,'--buttons','core','--frames','48','--input',trace,
                    '--saves',saves,'--snap','8,20,23,29,32,48','--out',frames],check=True)
    pixels={p.name:Image.open(p).convert('RGB').tobytes() for p in frames.glob('*.png')}
    data={p.name:p.read_bytes() for p in saves.glob('*.named')}
    assert len(pixels)==6 and data
    return pixels,data
if __name__=='__main__':
    old,new=map(lambda p:Path(p).resolve(),sys.argv[1:])
    with tempfile.TemporaryDirectory() as work:
        for mode in ('mono','color'):
            root=Path(work)/mode
            assert record(old,root/'old',mode)==record(new,root/'new',mode),mode
            print(f'PASS: {mode}, six pre/post refactor frames and complete save bytes match.')
