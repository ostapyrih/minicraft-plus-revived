"""New map/controller route; grant only a gem pick (not time, position, terrain, or stair state)."""
from pathlib import Path
import tempfile,subprocess,re,sys
H=Path(__file__).resolve().parent
sim=Path(sys.argv[1]).resolve()
items=re.search(r'enum Item:uint8_t\{([^}]+)',(H.parent/'src/generated/recipes.h').read_text())[1].split(',')
pick=items.index('Igempickaxe')
def play(d,profile,keys):
    path=d/'pad';rows=[]
    for i,k in enumerate(keys,1):rows.extend((f'{3*i} {k}',f'{3*i+1} -'))
    path.write_text('\n'.join(rows)+'\n')
    subprocess.run([sim,'--display',profile,'--frames',str(len(keys)*3+5),'--saves',d,'--input',path],check=True)
    file=(d/(b'map_a'.hex()+'.named'));s=file.read_bytes()[2:]
    return file,(int.from_bytes(s[23:25],'little',signed=True),int.from_bytes(s[25:27],'little',signed=True),s[29])
with tempfile.TemporaryDirectory() as w:
    for profile in ('mono','color'):
        d=Path(w)/profile;d.mkdir()
        file,pos=play(d,profile,['LEFT','A',*['UP']*5,'A','UP'])
        assert pos==(0,-4,0),(profile,pos)
        raw=bytearray(file.read_bytes());off=2+23+15+2*pick;assert raw[off:off+2]==b'\0\0'
        raw[off]=1;file.write_bytes(raw)
        file,pos=play(d,profile,['LEFT','A',*['A']*20,'UP','A'])
        assert pos==(0,-6,4),(profile,pos)
        before=file.read_bytes();assert play(d,profile,['LEFT','A'])[1]==pos and before==file.read_bytes()
        assert play(d,profile,['LEFT','A','A'])[1]==(0,-6,0)
        print(f'PASS {profile}: empty bag cannot enter, gem pick breaks the 200-HP gate; entered sky, reopened unchanged and descended.')
