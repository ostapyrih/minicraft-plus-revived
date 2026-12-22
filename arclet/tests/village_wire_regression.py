"""Generate real classic / seeded snapshots using the source immediately before v3. No checked-in saves or deployment."""
from pathlib import Path
import subprocess,tempfile,tarfile,sys
from native_build import source_args
ROOT=Path(__file__).resolve().parents[2]
BASE='77fb19fb42746cf77cab2cb922d85d4fa56ab524'
DRIVER=r'''
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
int main(int argc,char**argv){
    Session s;s.open(0x4242);if(*argv[1]=='2')s.g.startSeeded(0xfedcba9800004242ULL);
    assert(s.join(0,77)&&s.join(2,177));assert(set(s.g.s,102,-56,IronCave,torch));
    s.players[1].items[Iplank]=5;s.players[0].items[Iwood]=11;
    #ifdef LAMPS
    s.players[1].heldLamp=Lamp::Iron;
    s.g.s.lamps.count=1;s.g.s.lamps.entries[0]={102,58,IronCave,Lamp::Gold};
    #endif
    assert(s.cmd(2,1,Left));uint8_t b[MAX_IMAGE];int n=encode(s,b,sizeof b);assert(n>0);
    if(argc==3){
        uint8_t old[MAX_IMAGE];FILE*f=fopen(argv[2],"rb");assert(f);int k=fread(old,1,sizeof old,f);
        assert(k==n&&!memcmp(old,b,n));View v;assert(decode(old,k,v)&&v.state.generator==*argv[1]-'0');
        assert(v.state.fullSeed()==s.g.s.fullSeed()&&v.players[1].items[Iplank]==5);
        assert(v.players[1].ack==1&&findEdit(v.state,102,-56,IronCave)>=0);
        assert(v.players[1].heldLamp==Lamp::Iron&&v.state.lamps.count==1&&v.state.lamps.entries[0].kind==Lamp::Gold);
        fclose(f);return 0;
    } assert(fwrite(b,1,n,stdout)==size_t(n));
}'''
with tempfile.TemporaryDirectory() as d:
    d=Path(d);f=d/'check.cpp';f.write_text(DRIVER)
    subprocess.run(['git','-C',ROOT,'archive','-o',d/'source.tar',BASE,'arclet/src'],check=True)
    with tarfile.open(d/'source.tar') as arc: arc.extractall(d,filter='data')
    old=d/'arclet/src'
    subprocess.run(['c++','-DLAMPS','-O2','-std=c++17','-ffp-contract=off','-I',old,*sorted(old.glob('domain_*.cpp')),*sorted(old.glob('coop_*.cpp')),f,'-o',d/'old'],check=True)
    subprocess.run(['c++','-DLAMPS','-O2','-std=c++17',*source_args(),f,'-o',d/'current'],check=True)
    for gen in ('1','2'):
        img=d/('world'+gen)
        img.write_bytes(subprocess.check_output([d/'old',gen]));subprocess.run([d/'current',gen,img],check=True)
        print(f'PASS generator {gen}: historical v24 edit, placed/carried lamps, independent bags, ack and map identity decode; {img.stat().st_size} bytes identical.')
