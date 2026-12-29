"""Public Studio controller path. Exercise named worlds and profile settings."""
from pathlib import Path
import tempfile,subprocess,sys,zlib
from PIL import Image

sim=Path(sys.argv[1]).resolve()
def run(path,keys):
    pad=path/'controller'
    pad.write_text('1 -\n'+''.join(f'{3*i} {key}\n{3*i+1} -\n' for i,key in enumerate(keys.split(),1)))
    n=3*len(keys.split())+3
    subprocess.run([sim,'--display',display,'--buttons','core','--frames',str(n),
                    '--saves',path,'--input',pad,'--snap',str(n),'--out',path],
                    stdout=subprocess.DEVNULL,check=True)
    with Image.open(path/f'frame_{n:05d}.png') as im:return im.convert('RGB').tobytes()

with tempfile.TemporaryDirectory() as work:
    for display in ('mono','color'):
        d=Path(work)/display;d.mkdir()
        def named(key):return d/(key.encode().hex()+'.named')
        def check(slot):
            raw=named('map_'+slot).read_bytes()
            assert zlib.crc32(raw[:-4],ord(slot))==int.from_bytes(raw[-4:],'little')
            return raw[:-4]
        gen=run(d,'A')
        # Append A to the default name, then enter A as the textual seed.
        letter='RIGHT RIGHT RIGHT A LEFT LEFT LEFT A'
        edit=f'A A {letter} DOWN A {letter}'
        run(d,edit+' DOWN RIGHT DOWN RIGHT DOWN RIGHT DOWN RIGHT DOWN A')
        assert named('title_a').read_bytes().split(b'\0')[0]==b'World AA'
        raw=check('a')
        assert raw[3]==73,raw[:10] # Forest, Box, villages
        assert int.from_bytes(raw[8:12],'little')==(1125899906842597*31+65)&0xffffffff
        assert run(d,'A')!=gen
        assert run(d,'A DOWN A')!=gen
        manage='A A RIGHT'
        run(d,manage+' DOWN A A') # duplicate name
        assert not named('map_b').exists()
        run(d,manage+' DOWN A '+letter)
        assert check('b')==raw
        assert named('title_b').read_bytes().split(b'\0')[0]==b'World AAA'
        # Rename B, verify the world is unchanged and reload via the public list.
        other='A A DOWN RIGHT'
        run(d,other+' A '+letter)
        assert named('title_b').read_bytes().split(b'\0')[0]==b'World AAAA'
        assert check('b')==raw
        run(d,'A A DOWN A DOWN')
        assert check('b')!=raw and check('a')==raw
        saved=check('b')
        run(d,other+' DOWN DOWN A A')
        assert check('b')==saved
        run(d,other+' DOWN DOWN A DOWN A')
        assert not named('map_b').exists() and not named('title_b').exists()
        assert check('a')==raw
        # Reopen beyond slot C and scroll past both viewport boundaries.
        for letter in 'bcdefg':
            run(d,'A DOWN A UP A')
            assert check(letter)
        before=check('g')
        host="RIGHT DOWN A A UP A"
        assert run(d,host)!=run(d,host+" UP")
        assert run(d,host+" UP")==run(d,host+" UP RIGHT")
        run(d,'A A UP A DOWN')
        assert check('g')!=before and check('a')==raw
        # Pass the one-letter key boundary and reopen the new file.
        for index in range(7,27):
            run(d,'A DOWN A UP A')
        def extended():
            raw=named('map_z26').read_bytes()
            assert zlib.crc32(b'26'+raw[:-4],ord('z'))==int.from_bytes(raw[-4:],'little')
            return raw
        initial=extended()
        run(d,'A A UP A DOWN')
        assert extended()!=initial and check('a')==raw
        run(d,'DOWN A DOWN DOWN A DOWN A DOWN A B')
        assert named('preferences').read_bytes()==bytes([28])
        assert run(d,'A A A A')!=run(d,'A A A B')
        print(display,'PASS name, textual seed, presets, load, copy, rename, delete, settings')
