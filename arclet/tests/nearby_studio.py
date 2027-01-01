"""Start real Mono and Color Arclet Studio host game processes over its nearby transport.
Uses Studio's loopback multicast implementation, not physical ESP-NOW.
"""
import argparse,subprocess,tempfile,struct,sys,contextlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('simulator',type=Path);p.add_argument('--players',type=int,choices=(2,4),default=4);p.add_argument('--work',type=Path);p.add_argument('--chest',action='store_true');p.add_argument('--terrain',action='store_true');p.add_argument('--bow',action='store_true');p.add_argument('--skeleton',action='store_true');p.add_argument('--fishing',action='store_true');p.add_argument('--beds',action='store_true');p.add_argument('--potato',action='store_true');p.add_argument('--slime',action='store_true');p.add_argument('--lamp',action='store_true');p.add_argument('--paged',type=Path);a=p.parse_args();assert sum((a.chest,a.terrain,a.bow,a.skeleton,a.fishing,a.beds,a.potato,a.slime,a.lamp))<=1
sim=a.simulator.resolve()
def write_input(path,actions):
    rows=['1 -']
    for frame,key in sorted(actions):rows.extend([f'{frame} {key}',f'{frame+1} -'])
    path.write_text('\n'.join(rows)+'\n')
def profile_data(raw):
    size=int.from_bytes(raw[:2],'little');b=raw[2:2+size];assert len(b)==size
    if b[0]==33:
        assert len(b)>=7
        b=b[5:]
    assert (b[0]&63)==29 and b[1]==1
    players=[];item_count=b[18];pos=23
    for _ in range(4):
        x,y,dx,dy,z,hp,step,hunger,sta,ack=struct.unpack_from('<hhbbBBBBBI',b,pos);pos+=15;items=struct.unpack_from(f'<{item_count}H',b,pos);pos+=item_count*2;wear_count=b[pos];pos+=1+3*wear_count
        players.append((x,y,ack,items))
    hits=struct.unpack_from('<hhBBH',b,pos);pos+=8;tiles={}
    for _ in range(hits[-1]):
        x,y,z,t=struct.unpack_from('<hhBB',b,pos);pos+=6;tiles[x,y,z]=t
    slimes=sum(b[pos+10*i+5]==2 for i in range(16))
    pos+=160;patches=b[pos];pos+=1+14*patches;chests={};num=b[pos];pos+=1
    for _ in range(num):
        anchor,stacks=b[pos:pos+2];pos+=2;items={}
        for j in range(stacks):
            kind,n,wear=struct.unpack_from('<BHH',b,pos);pos+=5;items[kind]=items.get(kind,0)+n
        chests[anchor]=items
    from wire_fixture import check_plain_tail
    check_plain_tail(b,pos,slimes)
    return players,tiles,b[19:23],chests
def run(root):
    root.mkdir(exist_ok=True,parents=True);procs=[]
    if a.chest or a.terrain or a.bow or a.skeleton or a.fishing or a.beds or a.potato or a.slime or a.lamp:
        from native_build import source_args
        fixture=root/'fixture';subprocess.run(['c++','-std=c++17','-O2',*source_args(),Path(__file__).with_name('lantern_route.cpp' if a.lamp else 'slime_route.cpp' if a.slime else 'potato_route.cpp' if a.potato else 'sleep_route.cpp' if a.beds else 'fishing_route.cpp' if a.fishing else 'skeleton_route.cpp' if a.skeleton else 'ranged_route.cpp' if a.bow else 'terrain_room_fixture.cpp' if a.terrain else 'chest_fixture.cpp'),'-o',fixture],check=True)
    try:
        for i in range(a.players):
            d=root/str(i);d.mkdir();out=d/'out';out.mkdir();saves=d/'saves';saves.mkdir()
            actions=[(6,'RIGHT'),(9,'DOWN'),(12,'A')]
            if not i:actions.extend([(15,'A'),(18,'A'),(76,'A')])
            else:actions.extend([(15,'DOWN'),(18,'A'),(28+i*5,'A'),(59,'A')])
            if a.paged:
                if not i:(saves/(b'map_a'.hex()+'.named')).write_bytes(a.paged.read_bytes())
                # A guest walking down meets the persisted wall at (0,1).
                actions.extend([(110,'DOWN'),(135,'DOWN'),(160,'DOWN'),(185,'DOWN')])
            elif a.lamp:
                if not i:subprocess.run([fixture,'room',saves/(b'map_a'.hex()+'.named')],check=True)
                # Four actors use the same tile; only the first guest picks up its one lamp.
                actions.append((110 if i==1 else 152+i*7,'A'))
                if i==1:actions.extend([(190,'B'),(195,'RIGHT'),(200,'UP'),(206,'A'),(225,'B')])
            elif a.slime:
                if not i:subprocess.run([fixture,'room',saves/(b'map_a'.hex()+'.named')],check=True)
                # Guest 1 steps nearer, then stands still. Only other seats advance the three remaining actions.
                actions.append(((107,'DOWN') if i==1 else (145+i*8,'UP')))
            elif a.potato:
                if not i:subprocess.run([fixture,'room',saves/(b'map_a'.hex()+'.named')],check=True)
                # Same starting tile: guest 1 alone lands the first kill, the other players try afterwards.
                actions.append((110 if i==1 else 150+i*9,'A'))
            elif a.beds:
                if not i:subprocess.run([fixture,'room',saves/(b'map_a'.hex()+'.named')],check=True)
                # First three do not advance time. Host cancels and renews before guest 3 gives final consent.
                actions.extend([(110,'A'),(166,'A'),(189,'A')] if not i else [(212 if i==3 else 126+i*9,'A')])
            elif a.fishing:
                if not i:subprocess.run([fixture,'room',saves/(b'map_a'.hex()+'.named')],check=True)
                actions.extend([(190,'A')] if not i else [(126+i*7,'LEFT')])
            elif a.skeleton:
                if not i:subprocess.run([fixture,'seed',saves/(b'map_a'.hex()+'.named')],check=True)
                # Same spawn tile: stable actor order selects host. Other guests' inputs drive the impact.
                actions.extend([(110,'UP')] if not i else [(140+i*4,'UP')]+([(197,'UP')] if i==1 else []))
            elif a.bow:
                if not i:subprocess.run([fixture,'room',saves/(b'map_a'.hex()+'.named')],check=True)
                # Guests advance their own turns between the owner's release and impact.
                actions.extend([(110,'A'),(195,'A')] if not i else [(132+i*4,'LEFT')])
            elif a.terrain:
                if not i:subprocess.run([fixture,saves/(b'map_a'.hex()+'.named')],check=True)
                actions.extend([(141+i*3,'DOWN'),(196+i*3,'DOWN')])
            elif a.chest:
                if not i:subprocess.run([fixture,saves/(b'map_a'.hex()+'.named')],check=True)
                actions.extend([(110,'A'),(122,'RIGHT' if i else 'LEFT'),(177 if i else 147,'A')])
            elif i==1:
                # Approach within the 12-pixel use ray. Cross the entire pickup
                # area after the delay, then return to the original sub-tile position.
                actions.extend((t,'DOWN') for t in (98,101,104,107,110))
                actions.extend((t,'A') for t in (117,133,149,165,181,197))
                actions.extend((t,'DOWN') for t in range(225,316,15))
                actions.extend((t,'UP') for t in (335,355,375))
                actions.extend([(540,'B'),(735,'A'),(760,'B')])
            elif i>=2:actions.append((108,'RIGHT' if i==2 else 'LEFT'))
            else:actions.append((104,'UP'))
            write_input(d/'pad',actions);output=(d/'sim.log').open('w')
            procs.append((subprocess.Popen([sim,'--realtime','--frames','265' if any((a.lamp,a.chest,a.terrain,a.slime,a.potato,a.skeleton,a.fishing,a.bow,a.beds,a.paged)) else '860','--display',('mono','color')[i%2],'--input',d/'pad','--saves',saves,'--snap','68,94,185,248' if a.lamp else '68,94,248,635,730,755','--out',out],stdout=output,stderr=subprocess.STDOUT),output))
        for proc,_ in procs:assert proc.wait(58)==0
    finally:
        for proc,f in procs:
            if proc.poll() is None:proc.kill();proc.wait()
            f.close()
    host=root/'0'/'saves'/('map_a'.encode().hex()+'.named')
    assert host.exists(), 'No room saved; inspect lobby frames in --work directory'
    if a.paged:
        raw=host.read_bytes()
        assert len(raw)>15000 and raw[2]==33
        body=raw[7:]
        assert sorted(body[19:23])==[0,1,2,3]
        pos=23
        for i in range(4):
            x,y=struct.unpack_from('<hh',body,pos)
            ack=struct.unpack_from('<I',body,pos+11)[0]
            assert ack==4 and y==0 and raw[3+i]>>4==12,(i,x,y,ack,raw[3+i])
            pos+=15+2*body[18]
            pos+=1+3*body[pos]
        assert all(not (root/str(i)/'saves'/host.name).exists() for i in range(1,4))
        print('PASS four clients on a paged file, server collision at a reloaded wall, guest saves absent')
        return
    if a.lamp:
        assert a.players==4;subprocess.run([fixture,'roomdone',host],check=True)
        for i in range(1,4):assert not (root/str(i)/'saves'/host.name).exists()
        from PIL import Image,ImageChops
        for i in (0,2,3):
            out=root/str(i)/'out'; before=Image.open(out/'frame_00185.png').convert('RGB');after=Image.open(out/'frame_00248.png').convert('RGB');w,h=after.size
            box=(0,h//4,w//4,h*2//3);assert ImageChops.difference(before.crop(box),after.crop(box)).getbbox(),(i,'guest lamp not visible to other actors')
        print('PASS 4 Studio clients: one guest collects and stows the lamp; light changes on all three bystander displays, no duplicate, only host saves.')
        return
    if a.slime:
        assert a.players==4;subprocess.run([fixture,'roomhit',host],check=True)
        for i in range(1,4):assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 Studio clients: stationary nearest guest is hit by the slime, not host or input seat; no duplicated contact.')
        return
    if a.potato:
        subprocess.run([fixture,'roomdone',host],check=True)
        for i in range(1,a.players):assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 real Studio clients: one guest got the zombie potato, blue clothes and cloth; no competing player duplicated loot.')
        return
    if a.beds:
        assert a.players==4
        subprocess.run([fixture,'roomdone',host],check=True)
        for i in range(1,4): assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 real Studio hosts/clients on mixed displays: host withdraws, renews and waits for last guest; sunrise once and all four personal spawns saved.')
        return
    if a.fishing:
        subprocess.run([fixture,'roomcatch',host],check=True)
        for i in range(1,a.players):assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 actual mixed Studio clients: three guest turns before owner waits; exactly the owner gets the fish; no guest save or catch.')
        return
    if a.skeleton:
        subprocess.run([fixture,'nearby',host],check=True)
        for i in range(1,a.players):assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 actual Studio clients: one skeleton shot hit the host while three guests advanced the authoritative timeline; no guest HP or save affected.')
        return
    if a.bow:
        subprocess.run([fixture,'roomhit',host],check=True)
        for i in range(1,a.players):assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 actual mixed Studio clients: equipped host fired across guest movements; one spend, one wear, one loot, three guest acknowledgments.')
        return
    players,tiles,mapping,chests=profile_data(host.read_bytes());print([(x,y,ack,items[0],items[9])for x,y,ack,items in players],list(mapping),flush=True)
    if a.terrain:
        assert len(tiles)==192 and sum(i!=255 for i in mapping)==a.players
        assert all((x,y,seq)==(0,2,2) for x,y,seq,_ in players[:a.players])
        for i in range(1,a.players):assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 Studio clients: a previously harvested spawn tree permits both movements after each client receives a fragmented 2,240-cell world; no guest save.')
        return
    if a.chest:
        assert len(chests)==1 and not next(iter(chests.values()))
        assert players[0][3][0]==1 and sum(p[3][0] for p in players[1:])==1
        assert all(p[2]>=1 for p in players) and sum(i!=255 for i in mapping)==a.players
        for i in range(1,a.players):assert not (root/str(i)/'saves'/host.name).exists()
        print('PASS 4 Studio clients: one host deposit, three concurrent withdrawals, exactly one guest received the last item; no independent guest save.')
        return
    raw=host.read_bytes()
    assert raw[2]==33 and raw[3+mapping[1]]==0x38 and players[1][1]==2, raw[:10]  # walked through the drops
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

