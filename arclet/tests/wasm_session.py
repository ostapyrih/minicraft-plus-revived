"""Replay authenticated seats through the official Studio WASM host; no network impersonation.
Usage: python arclet/tests/wasm_session.py STUDIO_DIR path/to/server.wasm
Not a Dev deployment, complete user-client session or radio test.
"""
import json,struct,subprocess,sys
from pathlib import Path
studio,wasm=map(Path,sys.argv[1:3])
check_lamp=sys.argv[3:]==["--lamp"]
check_chest=sys.argv[3:]==["--chest"]
check_skeleton=sys.argv[3:]==["--skeleton"]
check_beds=sys.argv[3:]==["--beds"]
check_potato=sys.argv[3:]==["--potato"]
check_slime=sys.argv[3:]==["--slime"]
check_creeper=sys.argv[3:]==["--creeper"]
host=subprocess.Popen(['node',studio/'arclet_studio/runtime.cjs',wasm],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
assert json.loads(host.stdout.readline())[0]=='ready'
def call(name,*args,data=b''):
    msg=dict(id=1,name=name,args=args,data=data.hex())
    host.stdin.write(json.dumps(msg)+'\n');host.stdin.flush()
    reply=json.loads(host.stdout.readline());assert reply is not None,(name,args)
    return reply[0],bytes.fromhex(reply[1])
def command(seat,seq,a,arg=0):
    data=struct.pack('<BBIBB',0xc1,29,seq,a,arg);call('arc_event',2,seat,len(data),data=data)
awards=(0,)*4
def raw_snapshot(walking=False):
    global awards,regions
    raw={}; total=rev=0
    for _ in range(2*((7168+9+4*245+210)//211)):
        n,p=call('arc_event',3,0,0); assert n==len(p) and n<=230
        typ,ver,v,t,i=struct.unpack_from('<BBIHB',p)
        assert typ==0xc2 and ver==29
        if not i or rev!=v:raw={}
        rev,total=v,t;raw[i]=p[9:]
        if sum(map(len,raw.values()))==t:break
    b=b''.join(raw[i] for i in sorted(raw));assert len(b)==total
    awards=(0,)*4
    if b[0]==35:
        awards=struct.unpack_from('<4H',b,1)
        b=b[9:]
    assert b[0]==34
    mask=b[1]
    regions={}
    b=b[2:]
    for i in range(4):
        if mask & (1<<i):
            x,y,z=struct.unpack_from('<hhB',b)
            cells=b[5:245]
            assert len(cells)==240
            regions[i]=(x,y,z,cells)
            b=b[245:]
    if walking:
        assert b[0]==33 and b[5:7]==bytes((29,1)) and struct.unpack_from('<I',b,7)[0]==rev
        return b
    assert (b[0]&63)==29 and b[1]==1 and struct.unpack_from('<I',b,2)[0]==rev
    return b
def snap():
    b=raw_snapshot()
    item_count=b[18];pos=23;players=[];slots={}
    for i in range(4):
        x,y,dx,dy,depth,hp,steps,hunger,sta,ack=struct.unpack_from('<hhbbBBBBBI',b,pos);pos+=15
        if b[0]&64:
            count=b[pos];pos+=1
            items=[0]*item_count
            if count==255:slots[i]=items
            else:
                assert count<=item_count
                for _ in range(count):
                    k,q=struct.unpack_from('<BH',b,pos);pos+=3
                    assert not items[k] and q
                    items[k]=q
        else:
            items=struct.unpack_from(f'<{item_count}H',b,pos);pos+=item_count*2
        if i not in slots:
            wear_count=b[pos];pos+=1+3*wear_count
        players.append((x,y,ack,items))
    hits=struct.unpack_from('<hhBBH',b,pos);pos+=8
    tiles={};
    for _ in range(hits[-1]):
        x,y,z,t=struct.unpack_from('<hhBB',b,pos);pos+=6;tiles[x,y,z]=t
    slimes=sum(b[pos+10*i+5]==2 for i in range(16))
    pos+=160;patches=b[pos];pos+=1+14*patches;num=b[pos];pos+=1;chests={}
    for _ in range(num):
        anchor,stacks=b[pos:pos+2];pos+=2;items={}
        for j in range(stacks):
            k,n,wear=struct.unpack_from('<BHH',b,pos);pos+=5;items[k]=items.get(k,0)+n
        chests[anchor]=items
    from wire_fixture import check_plain_tail
    check_plain_tail(b,pos,slimes,slots)
    return players,tiles,chests
try:
    call('start');assert call('arc_init',4)[0]==1
    for i in range(1 if check_lamp else 4):
        assert call('arc_accept',100+i,i,data=b'\0')[0]==1
        call('arc_event',1,i,8,data=struct.pack('<Q',100+i))
    assert call('arc_accept',105,4,data=b'\0')[0]==0
    if sys.argv[3:]==['--walk']:
        for seat in range(4):
            command(seat,1,seat+1,3)
        first=raw_snapshot(True)
        assert first[1:5]==bytes((0x85,0x8b,0x58,0xb8)), first[:7]
        command(1,1,2,3)  # retransmission
        command(1,2,2,4)  # impossible speed
        second=raw_snapshot(True)
        assert first[1:5]==second[1:5]
        for image in (first,second):
            pos=5+23
            for seat in range(4):
                assert struct.unpack_from('<I',image,pos+11)[0]==1
                pos+=15+2*image[5+18]
                pos+=1+3*image[pos]
        assert struct.unpack_from('<I',second,15)[0]>struct.unpack_from('<I',first,15)[0]
        print('PASS four independent WASM offsets, duplicate and excessive stride rejected')
        sys.exit(0)
    if check_lamp:
        from native_build import source_args
        import tempfile
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'oracle';expected=Path(work)/'expected'
            subprocess.run(['c++','-std=c++17','-O2',*source_args(),Path(__file__).with_name('survival_route.cpp'),'-o',exe],check=True)
            keys=subprocess.check_output([exe,'expectedLamp',expected],text=True).splitlines()
            snapshot=expected.read_bytes();desired=snapshot[2:2+int.from_bytes(snapshot[:2],'little')]
            nr,ni=map(int,subprocess.check_output([exe,'counts']).split())
            assert ni==desired[18]
            # Mirror only controller intent translation. Authority executes domain rules, no fixture injection.
            seq=i=0;last=()
            while i<len(keys):
                k=keys[i];i+=1
                if k.startswith('#'):continue
                if k=='B':
                    bag=keys[i]=='RIGHT'
                    if bag:i+=1
                    size=ni if bag else nr;arg=0
                    while keys[i]!='A':
                        assert keys[i] in ('UP','DOWN');arg=(arg+(1 if keys[i]=='DOWN' else -1))%size;i+=1
                    assert keys[i+1]=='B';i+=2;act=7 if bag else 6
                else:act={'LEFT':1,'RIGHT':2,'UP':3,'DOWN':4,'A':5}[k];arg=0
                seq+=1;last=(0,seq,act,arg);command(*last)
            raw=raw_snapshot()
            assert raw[19:23]==bytes([0,255,255,255]) and int.from_bytes(raw[34:38],'little')==seq
            # Solo local stores no seat bindings or acknowledgements, and always rev=1.
            norm=bytearray(raw)
            for a,b in ((2,6),(19,23),(34,38)):norm[a:b]=desired[a:b]
            assert bytes(norm)==desired,'game state or independent RNG differed'
            command(*last);assert raw_snapshot()==raw,'retry duplicated the last lamp'
            print(f'PASS official WASM: {seq} solo intents, fresh-world lamp craft/place/pick; canonical game state matches Mono/Color, retry unchanged.')
    elif check_skeleton or check_beds or check_potato or check_slime or check_creeper:
        from native_build import source_args
        import tempfile
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'oracle';expected=Path(work)/'expected'
            subprocess.run(['c++','-std=c++17','-O2',*source_args(),Path(__file__).with_name('creeper_natural.cpp' if check_creeper else 'slime_natural.cpp' if check_slime else 'potato_natural.cpp' if check_potato else 'sleep_natural.cpp' if check_beds else 'skeleton_natural.cpp'),'-o',exe],check=True)
            rows=[tuple(map(int,l.split())) for l in subprocess.check_output([exe,expected],text=True).splitlines()]
            if check_beds:
                ticks=0
                with expected.open('rb') as packets:
                    for seat,seq,op,arg in rows:
                        if op:
                            command(seat,seq,op,arg)
                            continue
                        for _ in range(arg):
                            n,packet=call('arc_event',3,0,0)
                            ticks+=1
                            assert n>0 and packets.read(1)==bytes([n]) and packets.read(n)==packet,ticks
                    assert not packets.read(1)
                print(f'PASS official WASM: gather wool, craft, place bed, unanimous sleep and duplicate vote. All {ticks} packets match native.')
                sys.exit(0)
            for row in rows:command(*row)
            assert raw_snapshot()==expected.read_bytes()
            command(*rows[-1]);assert raw_snapshot()==expected.read_bytes(), 'replayed hit twice'
            what='natural lit Creeper damages stationary seat and leaves persistent crater' if check_creeper else 'natural slime strikes stationary other player' if check_slime else 'guest-only natural zombie kill/cloth/potato' if check_potato else 'natural wool, craft/place bed and unanimous sleep' if check_beds else 'natural skeleton spawn and arrow hits idle player'
            print(f'PASS official WASM host: {len(rows)} legal commands from fresh map/empty bags, {what}; full snapshot equals independent native execution, retry unchanged.')
    elif check_chest:
        from native_build import source_args
        import tempfile
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'route'
            subprocess.run(['c++','-std=c++17','-O2',*source_args(),Path(__file__).with_name('chest_route.cpp'),'-o',exe],check=True)
            rows=[tuple(map(int,l.split())) for l in subprocess.check_output([exe],text=True).splitlines()]
        for seat,seq,a,arg in rows:
            if a==0:
                for _ in range(arg):call('arc_event',3,0,0)
                continue
            command(seat,seq,a,arg)
            if a==8:
                ps,tiles,chests=snap();assert len(chests)==1 and next(iter(chests.values()))=={0:1}
                owner_remaining=ps[0][3][0]
        command(*rows[-1]);ps,tiles,chests=snap()
        assert len(chests)==1 and not next(iter(chests.values())) and ps[0][3][0]==owner_remaining
        assert [p[3][0] for p in ps[1:]]==[1,0,0]
        print(f'PASS actual Studio WASM host: {len(rows)} real commands from empty bags in a new world, full workbench/chest craft, 3 contested withdrawals, duplicate retry; no fixture injection.')
    else:
        command(0,1,4);command(1,1,4)
        for n in range(2,6):command(0,n,5)
        command(1,2,5);command(1,2,5)
        ps,ts,_=snap();assert ts[0,2,0]==0 and ps[0][3][0]==0 and ps[1][3][0]==0
        assert awards==(0,1,0,0),awards
        assert set(regions)==set(range(4))
        for x,y,z,cells in regions.values():
            assert z==0 and cells[20*(2-y)-x]==0, 'harvest missing in player chunk'
        # The first snapshot precedes the pickup delay. Enter the cut tile.
        command(1,3,4)
        ps,ts,_=snap()
        wood=ps[1][3][0]
        assert wood>=1
        call('arc_event',4,1,0);assert call('arc_accept',101,1,data=b'\0')[0]==1
        call('arc_event',1,1,8,data=struct.pack('<Q',101))
        command(1,4,6,2);ps,ts,_=snap();assert ps[1][2]==4 and ps[1][3][9]==2 and ps[1][3][0]==wood-1
        assert awards==(0,2,0,0),awards
        print('PASS: actual Studio WASM host; 4 authenticated fixture identities, shared edit, independent loot, duplicate retry, rejoin and craft.')

finally:
    host.stdin.close();host.wait(timeout=5)
