"""Non-boss v23 snapshot suffix: permit real hostile spawns, arrows and invulnerability while replaying."""
def check_plain_tail(b,pos,slimes):
    assert b[pos:pos+6]==bytes(6) # no wizard, farm or knight in this route
    pos+=6
    assert max(b[pos:pos+16])<=83;pos+=16
    for _ in range(slimes):
        heading,wander=b[pos:pos+2];assert heading<=8 and wander<=60;pos+=2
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
    assert pos==len(b)
