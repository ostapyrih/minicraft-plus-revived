"""Official Studio WASM host: test-only pregame selector; unmodified gameplay, no save/actor injection.
Usage: PATH=/path/to/wasm-ld:$PATH python arclet/tests/village_wasm.py SDK_ROOT STUDIO_ROOT
"""
from native_build import source_args
from pathlib import Path
import tempfile,subprocess,sys,struct,json
sdk,studio=map(Path,sys.argv[1:]);here=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as d:
    d=Path(d);test=d/'world.cpp'
    # The retail server's arc_init always starts its own classic world; this selector is never in the app.
    test.write_text('#include "coop.cpp"\nextern "C" int fixture_village(){return realm.g.startSeeded(0x8000000100000707ULL,3);}\n')
    subprocess.run(['clang++','--target=wasm32','-mbulk-memory','-Oz','-nostdlib','-fno-exceptions','-fno-rtti','-I',sdk/'sdk/include','-I',here.parent/'server','-Wl,--no-entry,--strip-all,--max-memory=262144,--export=fixture_village','-Wl,--export-if-defined=arc_instance,--export-if-defined=arc_transfer',test,'-o',d/'room.wasm'],check=True)
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),here/'village_wasm_route.cpp','-o',d/'route'],check=True)
    rows=subprocess.check_output([d/'route'],text=True).splitlines()
    host=subprocess.Popen(['node',studio/'arclet_studio/runtime.cjs',d/'room.wasm'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    try:
        assert json.loads(host.stdout.readline())[0]=='ready'
        def call(name,*args,data=b''):
            host.stdin.write(json.dumps(dict(id=1,name=name,args=args,data=data.hex()))+'\n');host.stdin.flush()
            result=json.loads(host.stdout.readline());return result[0],bytes.fromhex(result[1])
        call('start');assert call('arc_init',4)[0]==1 and call('fixture_village')[0]==1
        for i in range(4):
            assert call('arc_accept',100+i,i)[0]==1
            call('arc_event',1,i,8,data=struct.pack('<Q',100+i))
        def send(line):
            seat,seq,action,item=map(int,line.split())
            packet=struct.pack('<BBIBB',0xc1,25,seq,action,item)
            call('arc_event',2,seat,len(packet),data=packet)
        for row in rows[:-1]:send(row)
        send(rows[-4]) # replay one already-accepted command, must not advance revision
        assert rows[-1].startswith('SNAP ')
        expect=bytes.fromhex(rows[-1][5:]);assert expect[:2]==bytes((25,3))
        parts={}
        for _ in range(32):
            n,p=call('arc_event',3,0,0);tag,ver,rev,total,page=struct.unpack_from('<BBIHB',p)
            assert n==len(p) and tag==0xc2 and ver==25;parts[page]=p[9:]
            if sum(map(len,parts.values()))==total:break
        assert b''.join(parts[k] for k in sorted(parts))==expect
        print(f'PASS official Studio WASM fixture: native and WASM snapshots byte-identical after {len(rows)-1} public commands from spawn, four withdrawals against the one Java book, retry unchanged.')
    finally:
        host.stdin.close();host.wait(timeout=5)
