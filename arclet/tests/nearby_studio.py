"""Start real Mono and Color Arclet Studio host game processes over its nearby transport.
Uses Studio's loopback multicast implementation, not physical ESP-NOW.
"""
import argparse,subprocess,tempfile,struct,sys,contextlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('simulator',type=Path);p.add_argument('--players',type=int,choices=(2,4),default=4);p.add_argument('--work',type=Path);a=p.parse_args()
sim=a.simulator.resolve()
def write_input(path,actions):
    rows=['1 -']
    for frame,key in sorted(actions):rows.extend([f'{frame} {key}',f'{frame+1} -'])
    path.write_text('\n'.join(rows)+'\n')
def profile_data(raw):
    size=int.from_bytes(raw[:2],'little');b=raw[2:2+size];assert len(b)==size and b[:2]==bytes((2,1))
    players=[];item_count=b[18];pos=23
    for _ in range(4):
        x,y,dx,dy,z,hp,step,hunger,sta,ack=struct.unpack_from('<hhbbBBBBBI',b,pos);pos+=15;items=struct.unpack_from(f'<{item_count}H',b,pos);pos+=item_count*2;wear_count=b[pos];pos+=1+3*wear_count
        players.append((x,y,ack,items))
    hits=struct.unpack_from('<hhBBH',b,pos);pos+=8;tiles={}
    for _ in range(hits[-1]):
        x,y,z,t=struct.unpack_from('<hhBB',b,pos);pos+=6;tiles[x,y,z]=t
    assert len(b)==pos+50
    return players,tiles,b[19:23]
def run(root):
    root.mkdir(exist_ok=True,parents=True);procs=[]
    try:
        for i in range(a.players):
            d=root/str(i);d.mkdir();out=d/'out';out.mkdir();saves=d/'saves';saves.mkdir()
            actions=[(3,'DOWN'),(6,'A'),(9,'DOWN'),(12,'A')]
            if not i:actions.extend([(15,'A'),(18,'A'),(76,'A')])
            else:actions.extend([(15,'DOWN'),(18,'A'),(28+i*5,'A'),(59,'A')])
            if i==1:
                actions.extend([(98,'DOWN'),*[(t,'A') for t in (117,136,155,174,193)],(215,'B'),(219,'DOWN'),(223,'DOWN'),(227,'A'),(234,'B')])
            elif i>=2:actions.append((108,'RIGHT' if i==2 else 'LEFT'))
            else:actions.append((104,'UP'))
            write_input(d/'pad',actions);output=(d/'sim.log').open('w')
            procs.append((subprocess.Popen([sim,'--realtime','--frames','265','--display',('mono','color')[i%2],'--input',d/'pad','--saves',saves,'--snap','68,94,248','--out',out],stdout=output,stderr=subprocess.STDOUT),output))
        for proc,_ in procs:assert proc.wait(40)==0
    finally:
        for proc,f in procs:
            if proc.poll() is None:proc.kill();proc.wait()
            f.close()
    host=root/'0'/'saves'/('map_a'.encode().hex()+'.named')
    assert host.exists(), 'No room saved; inspect lobby frames in --work directory'
    players,tiles,mapping=profile_data(host.read_bytes());print([(x,y,ack,items[0],items[9])for x,y,ack,items in players],list(mapping),flush=True)
    assert sum(i!=255 for i in mapping)==a.players and tiles.get((0,2,0))==0
    assert players[0][2]>=1
    assert sum(p[3][9] for p in players)==2 and sum(p[2]>=7 for p in players)==1
    assert sum(p[2]>0 for p in players)==a.players
    for i in range(1,a.players):
        assert not (root/str(i)/'saves'/host.name).exists(),'guest must not own host save'
    print(f'PASS {a.players} actual Studio clients, mixed Mono/Color, nearby SDK transport, room ready/start, authoritative world edit, separate inventory and craft.')
if a.work:run(a.work)
else:
    with tempfile.TemporaryDirectory() as tmp:run(Path(tmp))

