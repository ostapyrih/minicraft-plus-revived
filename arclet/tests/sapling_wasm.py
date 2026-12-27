"""Fresh four-seat sapling route through official Studio runtime (not production)."""
import json,struct,subprocess,sys,tempfile
from pathlib import Path
from native_build import source_args
H=Path(__file__).parent
def replay(studio,module,d):
    exe=d/'oracle';end=d/'native.end'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'sapling_natural.cpp','-o',exe],check=True)
    header,*lines=subprocess.check_output([exe,end],text=True).splitlines()
    assert header.startswith('wire ');proto=int(header.split()[1]);inputs=[list(map(int,r.split())) if r!='tick' else None for r in lines]
    expected=end.read_bytes();assert expected[0]==35 and expected[9:11]==bytes((34,15)) and expected[991:993]==bytes((29,1))
    p=subprocess.Popen(['node',studio/'arclet_studio/runtime.cjs',module],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    def call(name,*args,data=b''):
        p.stdin.write(json.dumps(dict(id=1,name=name,args=args,data=data.hex()))+'\n');p.stdin.flush()
        out=json.loads(p.stdout.readline());return out[0],bytes.fromhex(out[1])
    try:
        assert json.loads(p.stdout.readline())[0]=='ready'
        call('start');assert call('arc_init',4)[0]==1
        for i in range(4):
            assert call('arc_accept',100+i,i,data=b'\0')[0]==1
            call('arc_event',1,i,8,data=struct.pack('<Q',100+i))
        def send(row):
            seat,seq,key,arg=row;data=struct.pack('<BBIBB',0xc1,proto,seq,key,arg);call('arc_event',2,seat,len(data),data=data)
        def snapshot():
            parts={};n=0
            for _ in range(32):
                _,b=call('arc_event',3,0,0);typ,version,rev,n,i=struct.unpack_from('<BBIHB',b)
                assert typ==0xc2 and version==proto
                if not i: revision=rev
                assert rev==revision
                parts[i]=b[9:]
                if sum(map(len,parts.values()))==n:return b''.join(parts[k] for k in sorted(parts))
            raise AssertionError('incomplete snapshot')
        for row in inputs:
            if row is None:call('arc_event',3,0,0)
            else:send(row)
        first=snapshot()
        send(inputs[-1])
        assert first+snapshot()==expected
        print(f'PASS: {len(inputs)} WASM events; complete state identical to native after stationary peer prevents growth and leaves. Duplicate command had no effect.')
    finally:
        p.terminate();p.wait(timeout=10)
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as work:replay(Path(sys.argv[1]),Path(sys.argv[2]),Path(work))
