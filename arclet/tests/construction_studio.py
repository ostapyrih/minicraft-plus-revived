"""Controller-only craft, build, walk through a doorway and demolish a wood enclosure after a cold reopen."""
from pathlib import Path
import tempfile, subprocess, sys
from native_build import source_args
H = Path(__file__).parent
sim = Path(sys.argv[1]).resolve()

def scroll(i,n):
    return ["DOWN"]*i if i<=n//2 else ["UP"]*(n-i)
def run(d,mode,keys):
    keys=["A","A",*keys]
    pad=d/"pad"
    pad.write_text("".join(f"{3*i} {key}\n{3*i+1} -\n" for i,key in enumerate(keys,1)))
    subprocess.run([sim,"--display",mode,"--input",pad,"--saves",d,"--frames",str(3*len(keys)+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/"route";records=[]
    subprocess.run(["c++","-std=c++17","-O2",*source_args(),H/"construction_route.cpp","-o",exe],check=True)
    for mode in ("mono","color"):
        d=t/mode;d.mkdir();f=d/(b"map_a".hex()+".named")
        pl,wa,do,fe,p,w,door,fence,axe,nr,ni=map(int,subprocess.check_output([exe,"seed",f],text=True).split())
        craft=lambda i,k=1:["B",*scroll(i,nr),*(["A"]*k),"B"]
        use=lambda i:["B","RIGHT",*scroll(i,ni),"A","B"]
        run(d,mode,[*craft(pl,7),*craft(wa),*craft(do),*craft(fe),*use(p),*use(door),
                    "A","A","A","DOWN","UP",*use(p),*use(w),"RIGHT",*use(fence)])
        subprocess.run([exe,"built",f],check=True)
        old=f.read_bytes();run(d,mode,[]);assert old==f.read_bytes()
        run(d,mode,[*use(axe),"LEFT","DOWN","UP","A","A","A","A","UP","DOWN",*use(axe),*use(axe)])
        subprocess.run([exe,"dismantled",f],check=True);records.append(f.read_bytes())
        print(f"PASS {mode}: crafted planks, wall, fence and door; operated and crossed door; cold reopen; axe restored sand, plank floor and hole with counted loot/wear.")
    assert records[0]==records[1]
