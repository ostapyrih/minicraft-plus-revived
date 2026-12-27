"""Read a save created by a real protocol-2 Studio build, then resave only after play."""
from pathlib import Path
import tempfile,subprocess,sys
H=Path(__file__).parent
before,after=(Path(s).resolve() for s in sys.argv[1:])
def run(sim,d,profile,pad,n):
    subprocess.run([sim,'--display',profile,'--frames',str(n),'--saves',d,'--input',pad],check=True)
    file=(d/(b'map_a'.hex()+'.named'));return file.read_bytes()
def shared(raw):
    n=int.from_bytes(raw[:2],'little');s=raw[2:2+n];items=s[18];p=23;actors=[]
    for i in range(4):
        inv=[int.from_bytes(s[p+15+2*j:p+17+2*j],'little') for j in range(items)];actors.append(inv)
        p+=15+items*2;p+=1+3*s[p]
    edits=int.from_bytes(s[p+6:p+8],'little');e=s[p+8:p+8+edits*6];return s[0],actors,e
with tempfile.TemporaryDirectory() as work:
    for profile in ('mono','color'):
        d=Path(work)/profile;d.mkdir();pad=d/'input'
        old=run(before,d,profile,H/'mono.input',48);ver,inv,tiles=shared(old);assert ver in (2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21) and inv[0][9]==2
        pad.write_text('2 A\n3 -\n6 A\n7 -\n');assert run(after,d,profile,pad,12)==old
        with pad.open('a') as f:f.write('10 UP\n11 -\n')
        new=run(after,d,profile,pad,20);v3,newInv,newTiles=shared(new)
        assert v3==24 and tiles==newTiles and all(a==b[:len(a)] and not any(b[len(a):]) for a,b in zip(inv,newInv))
        print(f'PASS {profile}: real v{ver} slot opens unchanged; after playing, v24 saves the same existing terrain+items.')
