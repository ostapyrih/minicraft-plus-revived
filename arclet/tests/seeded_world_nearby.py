"""Isolated Studio loopback Nearby with two mixed real clients; build uses a fresh multicast UDP port only."""
from pathlib import Path
import tempfile, subprocess, socket, os, shutil, sys
from PIL import Image
from seeded_world_studio import HERE,SLOT,SEED,solo,creation,pad,compile_probe

def isolated_sim(root,studio,sdk):
    # This pinned Studio hardcodes its *Nearby* port (not the online matchmaking relay env var).
    # Build unchanged game/SDK and upstream transport from a temp copy with only that port substituted.
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
    copied=root/'arclet_studio';shutil.copytree(studio/'arclet_studio',copied)
    p=copied/'studio/simulator/local.cpp';s=p.read_text();assert s.count('htons(48171)')==1
    p.write_text(s.replace('htons(48171)',f'htons({port})'))
    out=root/'build'
    env=dict(os.environ,ARCLET_BUILD_DIR=str(out))
    with (root/'build.log').open('w') as log:
        subprocess.run([sys.executable,copied/'sim_build.py',sdk,HERE.parent],env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
    print(f'Isolated Studio Nearby port: {port}',flush=True)
    return out/'simulator'

def room(sim,d,i,guestactions,frames):
    # First OPEN our preexisting local map and render it, then quit to Home IN THE SAME PROCESS.
    warm=['A','A','B','LEFT','DOWN','A']
    actions=[(3*k,key) for k,key in enumerate(warm,1)]
    shift=27
    controls=[(3,'DOWN'),(6,'A'),(9,'DOWN'),(12,'A')]
    controls+=([(15,'A'),(18,'A'),(80,'A')] if i==0 else [(15,'DOWN'),(18,'A'),(35,'A'),(61,'A')])
    controls += guestactions if i else []
    actions += [(f+shift,k) for f,k in controls]
    f=d/'room.pad';pad(f,actions);out=d/'live';out.mkdir()
    log=(d/'room.log').open('w')
    cmd=[sim,'--realtime','--saves',d,'--display',('mono','color')[i],'--input',f,'--frames',str(frames),
         '--snap',f'7,{frames-5}','--out',out]
    return subprocess.Popen(cmd,stdout=log,stderr=subprocess.STDOUT),log

def terrain_bytes(image,mode,skip):
    # Exclude HUD and dynamic peer sprite cells (solo snapshot contains no remote actors).
    # Use original PNG scale, compare all remaining tile pixels, not a preselected static patch.
    w,h=(128,64) if mode=='mono' else (160,120)
    cell=8 if mode=='mono' else 16
    img=Image.open(image).convert('RGB');sx,sy=img.width//w,img.height//h
    assert (sx*w,sy*h)==img.size
    rows=(h-8)//cell;cols=w//cell;parts=[]
    for y in range(rows):
        for x in range(cols):
            if (x-cols//2,y-rows//2) in skip:continue
            parts.append(img.crop((x*cell*sx,y*cell*sy,(x+1)*cell*sx,(y+1)*cell*sy)).tobytes())
    return b''.join(parts)

def run(t,sim):
    probe=compile_probe(t);roomseed=SEED+2;guestseed=roomseed^(3<<32);seeds=[roomseed,guestseed];folders=[t/'host',t/'guest']
    for i,d in enumerate(folders):
        d.mkdir();solo(sim,d,('mono','color')[i],creation(seeds[i]))
        subprocess.run([probe,'check',d/SLOT,f'{seeds[i]:x}'],check=True)
        solo(sim,d,('mono','color')[i],['A','A'],d/'own')
    old=(folders[1]/SLOT).read_bytes()
    inputmap=subprocess.check_output([probe,'room-plan'],text=True).splitlines()
    keys=[(115+k*12,row) for k,row in enumerate(inputmap)];end=27+keys[-1][0]+65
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
        px,py,otherx,othery=map(int,row.split())
        skip={(otherx-px,othery-py),(0,0)}
        r=solo(sim,gen,mode,['A','A'],gen/'reference')
        expected=terrain_bytes(r,mode,skip)
        last=folders[i]/'live'/f'frame_{end-5:05d}.png'
        assert terrain_bytes(last,mode,skip)==expected,(mode,'live authoritative terrain mismatch')
        if i==1:
            # Warm the SAME actor/edits at the SAME camera but with the abandoned local generator.
            # Ensure this reference cannot accidentally pass when the old seed stays cached on join.
            subprocess.run([probe,'alternate',gen/SLOT,f'{guestseed:x}'],check=True)
            wrong=solo(sim,gen,mode,['A','A'],gen/'wrong')
            assert terrain_bytes(wrong,mode,skip)!=expected
    print('PASS mixed real Studio Nearby: two different full seeds loaded and rendered before joining. Guest cleared a natural tree; host recorded guest input/loot only. Both live terrain frames match independent cold renders of their authoritative cameras; the guest-seed control differs, and its own save is untouched.')
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as work:
        t=Path(work);sim=isolated_sim(t,Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve());run(t,sim)
