"""Official runtime with a test-only pregame world selector. No actors, resources, damage or graves injected."""
from pathlib import Path
import tempfile,subprocess,sys,json,struct
from native_build import source_args
sdk,studio=map(Path,sys.argv[1:]);h=Path(__file__).parent.resolve()
with tempfile.TemporaryDirectory() as work:
    d=Path(work); fixture=d/'selector.cpp';mod=d/'server.wasm';exe=d/'oracle'
    fixture.write_text('#include "coop.cpp"\nextern "C" int fixture_new(){if(!realm.g.startSeeded(256,2))return 0;realm.g.s.recoverOnDeath=true;return 1;}\n')
    subprocess.run(['clang++','--target=wasm32','-mbulk-memory','-Oz','-nostdlib','-fno-exceptions','-fno-rtti','-I',sdk/'sdk/include','-I',h.parent/'server','-Wl,--no-entry,--strip-all,--max-memory=262144,--export=fixture_new','-Wl,--export-if-defined=arc_instance,--export-if-defined=arc_transfer',fixture,'-o',mod],check=True)
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),h/'recovery_route.cpp','-o',exe],check=True)
    rows=subprocess.check_output([exe,'wasm'],text=True).splitlines()
    host=subprocess.Popen(['node',studio/'arclet_studio/runtime.cjs',mod],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    def call(name,*args,data=b''):
        host.stdin.write(json.dumps(dict(id=1,name=name,args=args,data=data.hex()))+'\n');host.stdin.flush()
        reply=json.loads(host.stdout.readline());return reply[0],bytes.fromhex(reply[1])
    def check(raw):
        parts={}
        for i in range(32):
            n,p=call('arc_event',3,0,0);tag,ver,rev,total,page=struct.unpack_from('<BBIHB',p)
            assert (tag,ver,total,rev)==(0xc2,27,len(raw),int.from_bytes(raw[2:6],'little'))
            parts[page]=p[9:]
            if sum(map(len,parts.values()))==total:break
        assert b''.join(parts[i] for i in sorted(parts))==raw
    try:
        assert json.loads(host.stdout.readline())[0]=='ready'
        call('start');assert call('arc_init',4)[0]==call('fixture_new')[0]==1
        for line in rows:
            op,*args=line.split()
            if op=='JOIN':
                s=int(args[0]);assert call('arc_accept',100+s,s)[0]==1
                call('arc_event',1,s,8,data=struct.pack('<Q',100+s))
            elif op=='CMD':
                s,q,a=map(int,args);packet=struct.pack('<BBIBB',0xc1,27,q,a,0)
                call('arc_event',2,s,len(packet),data=packet)
            else:
                assert op=='SNAP';raw=bytes.fromhex(args[0]);check(raw)
                call('arc_event',2,s,len(packet),data=packet);check(raw)
        print('PASS four-seat Studio WASM authority: natural cave death, full native/wasm snapshots at loss and recovery, three wood to one actor and replay stays unchanged.')
    finally:
        host.stdin.close();host.wait(timeout=5)
