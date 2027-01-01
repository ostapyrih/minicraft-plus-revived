"""Non-boss v23 snapshot suffix: permit real hostile spawns, arrows and invulnerability while replaying."""
def check_plain_tail(b,pos,slimes,slots=None):
    assert b[pos:pos+6]==bytes(6) # no wizard, farm or knight in this route
    pos+=6
    clocks=b[pos:pos+16];pos+=16
    assert all(c<=83 or 128<=c<=143 for c in clocks)
    for _ in range(slimes):
        heading,wander=b[pos:pos+2];assert heading<=8 and wander<=60;pos+=2
    for c in clocks:
        if c&128:
            offsets,gait=b[pos:pos+2];pos+=2
            assert (offsets or gait) and gait>>4<=8
    for i in range(6): # two world-owned hostile shots, then four player kits
        equipped,life=b[pos:pos+2];pos+=2
        assert equipped<=(0 if i<2 else 5) and life<=24
        if life:pos+=12
    for _ in range(4):
        active,level,ticks=b[pos:pos+3];pos+=3
        assert active<=1 and level<4 and 0<ticks<=120
    assert b[pos:pos+5]==bytes(5);pos+=5 # no beds in this controlled scenario
    assert b[pos]==1;pos+=1
    for _ in range(4):
        rank,points,buffer,invuln=b[pos:pos+4];pos+=4
        assert rank==points==buffer==0 and invuln<=30
    assert b[pos:pos+5]==bytes(5);pos+=5 # zero placed/held lamps in these plain fixtures
    if b[0]&128:
        mask=b[pos];pos+=1
        assert mask<32
        if mask&16:
            for _ in range(4):
                assert b[pos]<207 and b[pos+1]<=60
                pos+=2
                for limit in [4200,6000,4800,8400,1800,7200,4800]:
                    assert int.from_bytes(b[pos:pos+2],"little")<=limit
                    pos+=2
        def stack():
            nonlocal pos
            item,qty=b[pos:pos+2];pos+=2
            assert item<b[18] and 1<=qty&127<=100
            if qty&128:
                assert int.from_bytes(b[pos:pos+2],"little")>0
                pos+=2
            return item,qty&127
        for seat in range(4):
            if mask&(1<<seat):
                flags=b[pos];pos+=1
                assert flags&127<=27
                for _ in range((flags&127)+(flags>>7)):
                    item,n=stack()
                    if slots and seat in slots:slots[seat][item]+=n
        flags=b[pos];pos+=1;drops=flags&127
        if drops==127:
            drops=b[pos];pos+=1
            assert drops>=127
        assert drops<=192 and (mask or flags)
        for _ in range(drops):
            stack()
            assert b[pos+4]<=6 and (int.from_bytes(b[pos+8:pos+10],"little")&32767)<670
            pos+=10
        if flags&128:
            waiting=b[pos];pos+=1
            assert 0<waiting<=32
            for _ in range(waiting):
                assert int.from_bytes(b[pos+4:pos+6],"little") and b[pos+6]<207 and b[pos+7]<=6
                pos+=8
    assert pos==len(b)
