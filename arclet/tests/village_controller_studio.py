"""Fresh-world village routes, no state fixtures: Studio Mono/Color and four actual Nearby players.

python3 tests/village_controller_gold.py  # independently reproduce pinned-Java coordinates and contents
python3 tests/village_controller_studio.py path/to/Arclet-Studio path/to/Arclet-SDK [--work DIR]
"""
import argparse, re, socket, struct, subprocess, tempfile, threading
from contextlib import contextmanager
from pathlib import Path
from PIL import Image
from native_build import source_args
from seeded_world_studio import HERE, SLOT, solo, pad, creation
from seeded_world_nearby import isolated_sim

SOLO=0x80000001000004be
ROOM=0x8000000100000707
MODES=('mono','color')
SOLO_WALK=['UP','UP','RIGHT','RIGHT','RIGHT']
ROOM_WALK=['DOWN','RIGHT','RIGHT','DOWN','RIGHT']
OPEN=['A','A']

def new_world(seed):
    keys=creation(seed)
    assert keys[1]=='LEFT'
    keys[1]='RIGHT'
    return keys

def wheel(start,target,count):
    d=(target-start)%count
    return ['DOWN']*d if d<=count-d else ['UP']*(count-d)

def visible_rows(path,mode,expected):
    # Inspect the four list bands, not the HUD/footer. Empty bands must be blank; a
    # zero-quantity row still has label glyphs so cannot pass as a missing item.
    image=Image.open(path).convert('RGB')
    w,h,dy=(128,64,9) if mode=='mono' else (160,120,17)
    assert image.width%w==0 and image.height%h==0
    im=image.resize((w,h),Image.Resampling.NEAREST)
    visible=[len(im.crop((1,10+k*dy,w-1,10+(k+1)*dy)).getcolors(w*dy))>1 for k in range(4)]
    assert visible==[k<expected for k in range(4)],(mode,'visible item rows',visible,expected)
    return im

def solo_routes(sim,exe,t,ids):
    torch,_,_,count=ids
    traces=[]
    for mode in MODES:
        control=t/('same-seed-v2-'+mode);control.mkdir()
        solo(sim,control,mode,creation(SOLO))
        subprocess.run([exe,'v2',control/SLOT],check=True)
        d=t/('village-'+mode);d.mkdir()
        stages=[new_world(SOLO)+SOLO_WALK,
                OPEN+['A','DOWN','UP','A'], # Torch x2, String x1; select back to row 0, take ONE
                OPEN+['A','DOWN','A'],      # take the only string while on the LAST row; cursor clamps
                OPEN+['A','A'],             # remaining torch; chest disappears
                OPEN+['LEFT','B','RIGHT']+wheel(0,torch,count)+['A','B']] # place one looted torch
        trace=[]
        for i,keys in enumerate(stages):
            live=solo(sim,d,mode,keys,d/'after-last-row-taken' if i==2 else None)
            subprocess.run([exe,'solo',d/SLOT,str(i)],check=True)
            if i<3:
                shots=d/('stock-'+str(i))
                pic=solo(sim,d,mode,OPEN+['A'],shots)
                visible_rows(pic,mode,2 if i<2 else 1)
                if i==2:
                    # Removing selected row 1 makes row 0 the only valid choice in the STILL-OPEN
                    # panel. Immediately rendered pixels must equal a cold-open, row-0 selection.
                    assert visible_rows(live,mode,1).tobytes()==visible_rows(pic,mode,1).tobytes()
                if i==0:
                    nextpic=solo(sim,d,mode,OPEN+['A','DOWN'],d/'second-row-selected')
                    second=visible_rows(nextpic,mode,2)
                    assert second.tobytes()!=visible_rows(pic,mode,2).tobytes(),'second row not selectable'
            data=(d/SLOT).read_bytes();trace.append(data)
            solo(sim,d,mode,OPEN)
            assert (d/SLOT).read_bytes()==data,('non-mutating cold open changed save',mode,i)
        traces.append(trace)
    assert traces[0]==traces[1],'Mono and Color saved different worlds'
    print('PASS Mono and Color: created v2/v3 with identical full seed, walked to Java village, took two torches and string, exhausted and cold-reopened the chest, placed one looted torch; same five full saves.',flush=True)

@contextmanager
def observe_guests(port):
    """Read-only loopback observer. Count distinct guest Withdraws, not UDP retransmissions or just button ticks."""
    group='239.255.81.71';done=threading.Event();commands=set()
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
        sock.bind(('',port))
        sock.setsockopt(socket.IPPROTO_IP,socket.IP_ADD_MEMBERSHIP,socket.inet_aton(group)+socket.inet_aton('127.0.0.1'))
        sock.settimeout(.2)
        def collect():
            while not done.is_set():
                try: packet=sock.recv(512)
                except socket.timeout: continue
                # Pinned Studio engine/local_session.h: fixed 20-byte local header, Data=2.
                if len(packet)!=28:continue
                magic,_,room,sender,_,kind,_=struct.unpack_from('<IIIIHBB',packet)
                if magic!=0x01435241 or kind!=2 or room==sender:continue
                cmd,version,seq,action,item=struct.unpack_from('<BBIBB',packet,20)
                if cmd==0xc1:commands.add((sender,seq,action,item))
        thread=threading.Thread(target=collect);thread.start()
        try:yield commands
        finally:done.set();thread.join()

def nearby(sim,exe,t,ids,port):
    book=ids[2]
    open_frame=540  # Four peers share loopback: allow fragmented movement ACKs to reach every screen.
    ready=open_frame+14
    claim=ready+22;end=claim+60
    # Compare each client's pre-claim panel to a real clean solo route to the very same
    # chest on the same display. No hand-painted expected glyphs or injected guest state.
    refs={}
    for mode in MODES:
        d=t/('room-reference-'+mode);d.mkdir()
        shot=solo(sim,d,mode,new_world(ROOM)+ROOM_WALK+['A'],d/'out')
        visible_rows(shot,mode,1)  # Book is selected immediately, with no empty rows to scroll.
        refs[mode]=Image.open(shot).convert('RGB').tobytes()
    clients=[]
    for i in range(4):
        d=t/('player-'+str(i));d.mkdir();out=d/'out';out.mkdir()
        if not i:solo(sim,d,MODES[i%2],new_world(ROOM))
        keys=[(3,'DOWN'),(6,'A'),(9,'DOWN'),(12,'A')]
        keys+=([(15,'A'),(18,'A'),(76,'A')] if not i else
               [(15,'DOWN'),(18,'A'),(28+i*5,'A'),(59,'A')])
        keys+=[(115+i*10+55*k,key) for k,key in enumerate(ROOM_WALK)]+[(open_frame,'A')]
        keys.append((claim,'A'))
        pad(d/'buttons',keys);clients.append(d)
    procs=[]
    with observe_guests(port) as observed:
        try:
            for i,d in enumerate(clients):
                mode=MODES[i%2];log=(d/'sim.log').open('w')
                p=subprocess.Popen([sim,'--realtime','--saves',d,'--display',mode,
                    '--input',d/'buttons','--frames',str(end),'--snap',str(ready),'--out',d/'out'],
                    stdout=log,stderr=subprocess.STDOUT);procs.append((p,log))
            for p,_ in procs:assert p.wait(timeout=end/20+35)==0
        finally:
            for p,log in procs:
                if p.poll() is None:p.kill();p.wait()
                log.close()
    # Host applies locally, guests send on loopback. The identical six-key sequence
    # ends in Withdraw=9 + book; Use and no-op retries do not count as a contender.
    attempted={s for s,seq,action,arg in observed if (seq,action,arg)==(6,9,book)}
    assert len(attempted)==3,('expected three actual guest book requests',sorted(observed))
    for i,d in enumerate(clients):
        img=Image.open(d/'out'/f'frame_{ready:05d}.png').convert('RGB')
        assert img.tobytes()==refs[MODES[i%2]],('not viewing the untouched Book x1 page',i)
        if i:assert not list(d.glob('*.named')),'a guest wrote an independent save'
    d=clients[0]
    subprocess.run([exe,'room',d/SLOT],check=True)
    data=(d/SLOT).read_bytes()
    solo(sim,d,'mono',OPEN)
    assert (d/SLOT).read_bytes()==data,'restart lost the receipt, inventory or roster'
    subprocess.run([exe,'room',d/SLOT],check=True)
    solo(sim,d,'mono',OPEN+['UP'])  # prove an actually reopened, writable room, not just unchanged disk bytes
    subprocess.run([exe,'room-moved',d/SLOT],check=True)
    print('PASS isolated 4-player Studio Nearby: all four walked from spawn and saw the Book x1 page, three real guest Withdraw packets, four acknowledgments, one book across four actors, exhausted chest; no guest saves. Cold reopening and replaying acknowledged commands does not re-award.',flush=True)

def run(t,studio,sdk):
    sim=isolated_sim(t,studio,sdk)
    source=(t/'arclet_studio/studio/simulator/local.cpp').read_text()
    port=int(re.search(r'addr\.sin_port = htons\((\d+)\);',source)[1])
    exe=t/'read-only-observer'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),HERE/'village_controller_probe.cpp','-o',exe],check=True)
    ids=tuple(map(int,subprocess.check_output([exe,'ids'],text=True).split()))
    solo_routes(sim,exe,t,ids);nearby(sim,exe,t,ids,port)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('studio',type=Path);p.add_argument('sdk',type=Path)
    p.add_argument('--work',type=Path,help='retain traces in a fresh directory');a=p.parse_args()
    if a.work:
        a.work.mkdir(parents=True,exist_ok=False);run(a.work,a.studio.resolve(),a.sdk.resolve())
    else:
        with tempfile.TemporaryDirectory() as work:run(Path(work),a.studio.resolve(),a.sdk.resolve())
