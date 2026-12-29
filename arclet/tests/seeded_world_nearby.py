"""Isolated Studio loopback Nearby with two mixed real clients; compare terrain before live actors are composited."""
from pathlib import Path
import tempfile, subprocess, socket, os, shutil, sys
from PIL import Image
from seeded_world_studio import HERE,SLOT,SEED,solo,creation,pad,compile_probe

def isolated_sim(root,studio,sdk,*,ground=False):
    # This pinned Studio hardcodes its *Nearby* port (not the online matchmaking relay env var).
    project=HERE.parent
    if ground:
        # Capture the renderer immediately after terrain. Real-time mobs and
        # peer overlays otherwise obscure different pixels on a cold replay.
        project=shutil.copytree(project,root/'game',ignore=shutil.ignore_patterns('build','__pycache__'))
        src=project/'src/native_render.cpp'
        source=src.read_text()
        marker='        if(s.recoverOnDeath)for(const auto &marker:s.graves.markers)'
        assert source.count(marker)==1
        src.write_text(source.replace(marker,'        arc::sys().gfx->clip(0,0,W,H); arc::endFrame(); return;\n'+marker))
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
    copied=root/'arclet_studio';shutil.copytree(studio/'arclet_studio',copied)
    p=copied/'studio/simulator/local.cpp';s=p.read_text();assert s.count('htons(48171)')==1
    p.write_text(s.replace('htons(48171)',f'htons({port})'))
    out=root/'build'
    env=dict(os.environ,ARCLET_BUILD_DIR=str(out))
    with (root/'build.log').open('w') as log:
        subprocess.run([sys.executable,copied/'sim_build.py',sdk,project],env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
    print(f'Isolated Studio Nearby port: {port}',flush=True)
    return out/'simulator'

def room(sim,d,i,guestactions,frames):
    # First OPEN our preexisting local map and render it, then quit to Home IN THE SAME PROCESS.
    warm=['LEFT','A','B','LEFT','UP','A','DOWN','A']
    actions=[(3*k,key) for k,key in enumerate(warm,1)]
    shift=27
    controls=[(6,'RIGHT'),(9,'DOWN'),(12,'A')]
    controls+=([(15,'A'),(18,'A'),(80,'A')] if i==0 else [(15,'DOWN'),(18,'A'),(35,'A'),(61,'A')])
    controls += guestactions if i else []
    actions += [(f+shift,k) for f,k in controls]
    f=d/'room.pad';pad(f,actions);out=d/'live';out.mkdir()
    log=(d/'room.log').open('w')
    cmd=[sim,'--realtime','--saves',d,'--display',('mono','color')[i],'--input',f,'--frames',str(frames),
         '--snap',f'7,{frames-5}','--out',out]
    return subprocess.Popen(cmd,stdout=log,stderr=subprocess.STDOUT),log

def ground_frames(sim,gen,mode,name):
    # Replay every animation phase with the same cold actor and camera.
    dest=gen/name
    dest.mkdir()
    shutil.copyfile(gen/SLOT,dest/SLOT)
    pad(dest/'pad',[(3,'LEFT'),(6,'A')])
    subprocess.run([sim,'--saves',dest,'--display',mode,'--input',dest/'pad',
                    '--frames','38','--snap',','.join(map(str,range(7,39))),
                    '--out',dest],check=True,stdout=subprocess.DEVNULL)
    frames=sorted(dest.glob('*.png'))
    assert len(frames)==32
    return {Image.open(f).convert('RGB').tobytes() for f in frames}

def run(t,sim):
    probe=compile_probe(t);roomseed=SEED+2;guestseed=roomseed^(3<<32);seeds=[roomseed,guestseed];folders=[t/'host',t/'guest']
    for i,d in enumerate(folders):
        d.mkdir();solo(sim,d,('mono','color')[i],creation(seeds[i]))
        subprocess.run([probe,'check',d/SLOT,f'{seeds[i]:x}'],check=True)
        # Match the live snapshot at frame seven, without advancing the source save.
        own=d/'own';own.mkdir()
        shutil.copyfile(d/SLOT,own/SLOT)
        pad(own/'pad',[(3,'LEFT'),(6,'A')])
        subprocess.run([sim,'--saves',own,'--display',('mono','color')[i],'--input',own/'pad',
                        '--frames','7','--snap','7','--out',own],check=True,stdout=subprocess.DEVNULL)
    old=(folders[1]/SLOT).read_bytes()
    inputmap=subprocess.check_output([probe,'room-plan'],text=True).splitlines()
    # A roaming mob can block the last approach. Clear it and walk up to the tree.
    inputmap += ['RIGHT']*5+['A']*3
    keys=[(115+k*14,row) for k,row in enumerate(inputmap)];end=27+keys[-1][0]+145
    procs=[]
    try:
        for i,d in enumerate(folders):procs.append(room(sim,d,i,keys,end))
        for p,_ in procs:assert p.wait(timeout=55)==0
    finally:
        for p,log in procs:
            if p.poll() is None:p.kill();p.wait()
            log.close()
    assert (folders[1]/SLOT).read_bytes()==old,'a guest must never persist the host room over its world'
    for i,mode in enumerate(('mono','color')):
        warm=folders[i]/'live'/'frame_00007.png'
        own=next((folders[i]/'own').glob('frame_*.png'))
        assert Image.open(warm).tobytes()==Image.open(own).tobytes(),(mode,'did not load local world before joining')
        gen=t/('view'+str(i));gen.mkdir()
        # Derive a cold solo rendering of the AUTHORITY state through the same public native renderer.
        # Replayer replaces only the viewing actor; no coordinates, terrain or artwork are manufactured.
        row=subprocess.check_output([probe,'peer-view',folders[0]/SLOT,str(i),gen/SLOT,str(len(inputmap))],text=True)
        expected=ground_frames(sim,gen,mode,'reference')
        last=folders[i]/'live'/f'frame_{end-5:05d}.png'
        observed=Image.open(last).convert('RGB').tobytes()
        assert observed in expected,(mode,'live authoritative terrain mismatch')
        if i==1:
            # Warm the SAME actor/edits at the SAME camera but with the abandoned local generator.
            # Ensure this reference cannot accidentally pass when the old seed stays cached on join.
            subprocess.run([probe,'alternate',gen/SLOT,f'{guestseed:x}'],check=True)
            assert observed not in ground_frames(sim,gen,mode,'wrong')
    print('PASS mixed real Studio Nearby: two different full seeds loaded and rendered before joining. Guest cleared a natural tree; host recorded guest input/loot only. Both live terrain frames match independent cold renders of their authoritative cameras; the guest-seed control differs, and its own save is untouched.')
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as work:
        t=Path(work);sim=isolated_sim(t,Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),ground=True);run(t,sim)
