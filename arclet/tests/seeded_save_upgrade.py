"""Use two real Studio simulators; verify a high-bit seeded save survives a wire upgrade."""
from pathlib import Path
import struct,sys,tempfile
from seeded_world_studio import SEED,SLOT,creation,solo

def snapshot(slot):
    raw=slot.read_bytes()
    size=struct.unpack_from('<H',raw)[0]
    b=raw[2:2+size];assert b[1]==2 and len(b)==size
    tail=5 if b[0]>=24 else 0
    if tail:assert b[-5:]==bytes(5), 'this specific route has no lamps'
    seed=struct.unpack_from('<I',b,6)[0] | (struct.unpack_from('<I',b,size-4-tail)[0]<<32)
    count=b[18];p=23;bags=[]
    for _ in range(4):
        inv=struct.unpack_from('<'+'H'*count,b,p+15);bags.append(inv)
        p+=15+count*2;p+=1+3*b[p]
    count=struct.unpack_from('<H',b,p+6)[0];p+=8
    return b[0],seed,bags,b[p:p+count*6]

def test(old,new):
    upgraded=[]
    with tempfile.TemporaryDirectory() as work:
        for mode in ('mono','color'):
            d=Path(work)/mode;d.mkdir();slot=d/SLOT
            solo(old,d,mode,creation(SEED)+['DOWN']+['A']*6)
            raw=slot.read_bytes();ver,s,bags,edits=snapshot(slot)
            assert ver==21 and s==SEED and bags[0][0]>0
            solo(new,d,mode,['A','A']);assert slot.read_bytes()==raw, 'opening alone rewrote the world'
            solo(new,d,mode,['A','A','UP'])
            v,s2,bags2,edits2=snapshot(slot)
            assert v>ver and s2==s and edits2==edits
            for before,after in zip(bags,bags2):assert before==after[:len(before)] and not any(after[len(before):])
            res=slot.read_bytes();solo(new,d,mode,['A','A']);assert slot.read_bytes()==res
            upgraded.append(res)
            print(f'PASS {mode}: actual seeded v{ver} -> v{v}; retained 64-bit world, four bags and edits, no opening-time rewrite.')
    assert upgraded[0]==upgraded[1]
if __name__=='__main__':test(*[Path(p).resolve() for p in sys.argv[1:]])
