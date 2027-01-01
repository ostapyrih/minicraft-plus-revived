"""Install a deterministic fixture. Compare both displays and persisted gameplay bytes."""
import subprocess,sys,tempfile,zlib
from pathlib import Path
from PIL import Image
from native_build import source_args,HERE
sim=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as work:
    root=Path(work)
    exe=root/'write'
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),HERE/'catalog_session.cpp','-o',exe],check=True)
    subprocess.run([exe,root/'world'],check=True)
    raw=(root/'world').read_bytes()
    body=len(raw).to_bytes(2,'little')+raw
    pad=root/'pad'
    pad.write_text('1 -\n2 LEFT\n3 -\n5 A\n6 -\n18 B\n19 -\n22 RIGHT\n23 -\n')
    saves=[]
    for panel in ['mono','color']:
        dest=(Path(sys.argv[2]) if len(sys.argv)>2 else root)/panel
        dest.mkdir(parents=True,exist_ok=True)
        save=dest/(b'map_a'.hex()+'.named')
        save.write_bytes(body+zlib.crc32(body,ord('a')).to_bytes(4,'little'))
        subprocess.run([sim,'--input',pad,'--display',panel,'--buttons','core','--frames','27',
            '--saves',dest,'--out',dest,'--snap','12,26'],check=True)
        frames=[Image.open(dest/f'frame_{n:05d}.png').convert('RGB') for n in (12,26)]
        assert frames[0].tobytes()!=frames[1].tobytes()
        assert all(len(set(f.getdata()))==2 if panel=='mono' else len(set(f.getdata()))>5 for f in frames)
        saves.append(save.read_bytes())
    assert saves[0]==saves[1] and saves[0][2:2+len(raw)]!=raw
    print("PASS Mono and Color catalog world, inventory, identical saves")
    subprocess.run([exe,root/'world','book'],check=True)
    raw=(root/'world').read_bytes()
    body=len(raw).to_bytes(2,'little')+raw
    pad.write_text('1 -\n2 LEFT\n3 -\n5 A\n6 -\n12 A\n13 -\n15 RIGHT\n16 -\n18 LEFT\n19 -\n21 B\n22 -\n24 A\n25 -\n')
    for panel in ['mono','color']:
        dest=(Path(sys.argv[2]) if len(sys.argv)>2 else root)/(panel+'-book')
        dest.mkdir(parents=True,exist_ok=True)
        save=dest/(b'map_a'.hex()+'.named')
        save.write_bytes(body+zlib.crc32(body,ord('a')).to_bytes(4,'little'))
        subprocess.run([sim,'--input',pad,'--display',panel,'--buttons','core','--frames','27',
            '--saves',dest,'--out',dest,'--snap','14,17,20,23,26'],check=True)
        title,bodypage,back,world,reopen=[(dest/f'frame_{n:05d}.png').read_bytes() for n in (14,17,20,23,26)]
        assert title==back==reopen and len({title,bodypage,world})==3
    print("PASS Antidious first page, page turn, back, close and reopen on both panels")
