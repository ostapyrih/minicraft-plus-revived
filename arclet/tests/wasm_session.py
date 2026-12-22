"""Replay authenticated seats through the official Studio WASM host; no network impersonation.
Usage: python arclet/tests/wasm_session.py STUDIO_DIR path/to/server.wasm
Not a Dev deployment, complete user-client session or radio test.
"""
import json,struct,subprocess,sys
from pathlib import Path
studio,wasm=map(Path,sys.argv[1:])
host=subprocess.Popen(['node',studio/'arclet_studio/runtime.cjs',wasm],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
assert json.loads(host.stdout.readline())[0]=='ready'
def call(name,*args,data=b''):
    msg=dict(id=1,name=name,args=args,data=data.hex())
    host.stdin.write(json.dumps(msg)+'\n');host.stdin.flush()
    reply=json.loads(host.stdout.readline());assert reply is not None,(name,args)
    return reply[0],bytes.fromhex(reply[1])
def command(seat,seq,a,arg=0):
    data=struct.pack('<BBIBB',0xc1,2,seq,a,arg);call('arc_event',2,seat,len(data),data=data)
def snap():
    raw={}; total=rev=0
    for _ in range(32):
        n,p=call('arc_event',3,0,0); assert n==len(p) and n<=230
        typ,ver,v,t,i=struct.unpack_from('<BBIHB',p)
        assert typ==0xc2 and ver==2
        if not i or rev!=v:raw={}
        rev,total=v,t;raw[i]=p[9:]
        if sum(map(len,raw.values()))==t:break
    b=b''.join(raw[i] for i in sorted(raw));assert len(b)==total
    assert b[0:2]==bytes((2,1)) and struct.unpack_from('<I',b,2)[0]==rev
    item_count=b[18];pos=23;players=[]
    for i in range(4):
        x,y,dx,dy,depth,hp,steps,hunger,sta,ack=struct.unpack_from('<hhbbBBBBBI',b,pos);pos+=15
        items=struct.unpack_from(f'<{item_count}H',b,pos);pos+=item_count*2;wear_count=b[pos];pos+=1+3*wear_count
        players.append((x,y,ack,items))
    hits=struct.unpack_from('<hhBBH',b,pos);pos+=8
    tiles={};
    for _ in range(hits[-1]):
        x,y,z,t=struct.unpack_from('<hhBB',b,pos);pos+=6;tiles[x,y,z]=t
    assert len(b)==pos+50
    return players,tiles
try:
    call('start');assert call('arc_init',4)[0]==1
    for i in range(4):
        assert call('arc_accept',100+i,i,data=b'\0')[0]==1
        call('arc_event',1,i,8,data=struct.pack('<Q',100+i))
    assert call('arc_accept',105,4,data=b'\0')[0]==0
    command(0,1,4);command(1,1,4)
    for n in range(2,6):command(0,n,5)
    command(1,2,5);command(1,2,5)
    ps,ts=snap();assert ts[0,2,0]==0 and ps[0][3][0]==0 and ps[1][3][0]>=1
    wood=ps[1][3][0]
    call('arc_event',4,1,0);assert call('arc_accept',101,1,data=b'\0')[0]==1
    call('arc_event',1,1,8,data=struct.pack('<Q',101))
    command(1,3,6,2);ps,ts=snap();assert ps[1][2]==3 and ps[1][3][9]==2 and ps[1][3][0]==wood-1
    print('PASS: actual Studio WASM host; 4 authenticated fixture identities, shared edit, independent loot, duplicate retry, rejoin and craft.')
finally:
    host.stdin.close();host.wait(timeout=5)
