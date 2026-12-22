"""A/B Studio frame timing; --sdk/--studio directories, --baseline and --candidate unmodified project roots.
Builds host simulators only. Adds one store of Studio's existing monotonic timestamp per frame; dumps on exit.
Uses Studio's profiler percentile routine; not a Development/server capture or on-device FPS estimate.
"""
from pathlib import Path
import argparse, sys, os, shutil, subprocess, tempfile
from seeded_world_studio import creation, pad, SEED

def timed_stub(root,studio):
    dst=root/'instrumented-studio'
    shutil.copytree(studio/'arclet_studio',dst)
    p=dst/'studio/simulator/sim_main.cpp';s=p.read_text()
    for before,after in [
        ('void advanceFrame() {','static uint64_t frameMarks[257];\nvoid advanceFrame() {'),
        ('  g_frame++;\n  if (media) publishFrame();','  g_frame++;\n  if(g_frame<=256)frameMarks[g_frame]=g_last_frame_us.load(std::memory_order_relaxed);\n  if (media) publishFrame();'),
        ('void finish(int code) {','void finish(int code) {\n  for(int n=1;n<=g_frame && n<=256;++n) printf("[mark] %d %llu\\n",n,(unsigned long long)frameMarks[n]);')]:
        assert s.count(before)==1
        s=s.replace(before,after)
    p.write_text(s);return dst

def measure(sims,root,n):
    from arclet_studio.profiler import distribution
    for display in ('mono','color'):
        results={s:([],[]) for s in sims}
        for rep in range(n):
            keys=creation(SEED+rep);frame=3*len(keys);script=root/'input'
            pad(script,[(i*3,k) for i,k in enumerate(keys,1)])
            # Alternate process order every seed; always fresh world/save/cache.
            for sim in (sims if rep%2==0 else sims[::-1]):
                with tempfile.TemporaryDirectory(dir=root) as save:
                    text=subprocess.check_output([sim,'--input',script,'--display',display,'--frames',str(frame+20),'--saves',save],text=True)
                    marks={int(r.split()[1]):int(r.split()[2]) for r in text.splitlines() if r.startswith('[mark]')}
                    assert (Path(save)/(b'map_a'.hex()+'.named')).exists()
                    cold,warm=results[sim];cold.append(marks[frame+1]-marks[frame])
                    warm.extend(marks[f]-marks[f-1] for f in range(frame+2,frame+19))
        for sim,(cold,warm) in results.items():
            print(display,sim.parent.name,'cold_us',distribution(cold),'steady_us',distribution(warm),flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('studio','sdk','baseline','candidate'):p.add_argument('--'+k,type=Path,required=True)
    p.add_argument('--samples',type=int,default=31);o=p.parse_args()
    sys.path[:0]=[str(o.studio.resolve()),str(o.sdk.resolve())]
    with tempfile.TemporaryDirectory() as work:
        root=Path(work);stub=timed_stub(root,o.studio.resolve());sims=[]
        for tag,project in [('baseline',o.baseline),('candidate',o.candidate)]:
            out=root/tag;env=dict(os.environ,ARCLET_BUILD_DIR=str(out))
            with (root/(tag+'.log')).open('w') as log:
                subprocess.run([sys.executable,stub/'sim_build.py',o.sdk.resolve(),project.resolve()],env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
            sims.append(out/'simulator')
        measure(sims,root,o.samples)
