"""Real, local four-player Studio rooms from a genuinely earned sapling at its maturity threshold.
The host moves away first; only the last guest stepping away can let it grow."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
from seeded_world_studio import SLOT, pad,HERE
from seeded_world_nearby import isolated_sim
def room(sim,d,exe,held,leave):
    d.mkdir();procs=[]
    try:
        for i in range(4):
            path=d/str(i);path.mkdir();saves=path/'saves';saves.mkdir()
            if i==0: (saves/SLOT).write_bytes(held)
            keys=[(3,'DOWN'),(6,'A'),(9,'DOWN'),(12,'A')]
            if not i:keys.extend([(15,'A'),(18,'A'),(76,'A'),(162,'UP')])
            else:keys.extend([(15,'DOWN'),(18,'A'),(28+i*5,'A'),(59,'A')])
            if i==1:
                keys.extend([(101,'DOWN'),(127,'DOWN')])
                if leave:keys.append((225,'UP'))
            elif i>=2:keys.append((176+i*9,'RIGHT'))
            infile=path/'pad';pad(infile,keys)
            log=(path/'log').open('w');cmd=[sim,'--realtime','--frames','265','--display',('mono','color')[i%2],'--input',infile,'--saves',saves]
            procs.append((subprocess.Popen(cmd,stdout=log,stderr=subprocess.STDOUT),log))
        for proc,_ in procs:assert proc.wait(timeout=45)==0
    finally:
        for proc,log in procs:
            if proc.poll() is None:proc.kill();proc.wait()
            log.close()
    subprocess.run([exe,'room-left' if leave else 'room-held',d/'0'/'saves'/SLOT],check=True)
    for i in range(1,4):assert not (d/str(i)/'saves'/SLOT).exists()
def main(studio,sdk,t):
    sim=isolated_sim(t,studio,sdk);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),HERE/'sapling_route.cpp','-o',exe],check=True)
    subprocess.run([exe,t,'256'],stdout=subprocess.DEVNULL,check=True)
    held=(t/'held').read_bytes()
    for leave in (False,True):room(sim,t/('left' if leave else 'held-room'),exe,held,leave)
    print('PASS 4 actual Mono/Color Studio peers in both rooms; while the owner leaves and two other seats act the guest holds age 110; leaving matures the tree only once. No guest saved the owner world.',flush=True)
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as work:main(Path(sys.argv[1]),Path(sys.argv[2]),Path(work))
