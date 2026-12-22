#include "domain/chests.h"
// POSIX disk-backed fake of the future two Arclet services. No SDK/network calls.
#include "storage/cloud_worlds.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <sys/file.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
namespace fs=std::filesystem;
using namespace persistent;
struct Local {
 fs::path root;bool failCAS=false;unsigned long long lease=7;
 fs::path dir(Key k)const{return root/std::to_string(k.owner)/std::to_string(k.world);}
 static Local& me(void*c){return *static_cast<Local*>(c);}
 static bool writeFile(const fs::path&p,const void*b,size_t n){int fd=open(p.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;bool ok=write(fd,b,n)==ssize_t(n)&&fsync(fd)==0;close(fd);return ok;}
 static bool syncDir(const fs::path&p){int fd=open(p.c_str(),O_RDONLY|O_DIRECTORY);if(fd<0)return false;bool b=fsync(fd)==0;close(fd);return b;}
 static Status readHead(void*c,Key k,Manifest&m){auto path=me(c).dir(k)/"catalog";FILE*f=fopen(path.c_str(),"rb");if(!f)return Status::NotFound;bool ok=fread(&m,sizeof m,1,f)==1&&fgetc(f)==EOF;fclose(f);return ok?Status::OK:Status::Invalid;}
 static Status store(void*c,Key k,const uint8_t*b,unsigned n,BlobId&id){auto d=me(c).dir(k);fs::create_directories(d);for(unsigned i=1;i<1000;i++){auto p=d/("blob-"+std::to_string(i));if(!writeFile(p,b,n))continue;memcpy(id.opaque,&i,sizeof i);return syncDir(d)?Status::OK:Status::Unavailable;}return Status::Unavailable;}
 static Status blob(void*c,Key k,const BlobId&id,uint8_t*b,unsigned cap,unsigned&n){unsigned i;memcpy(&i,id.opaque,sizeof i);auto p=me(c).dir(k)/("blob-"+std::to_string(i));FILE*f=fopen(p.c_str(),"rb");if(!f)return Status::NotFound;n=fread(b,1,cap,f);bool ok=fgetc(f)==EOF;fclose(f);return ok?Status::OK:Status::Invalid;}
 static Status cas(void*c,Key k,uint64_t lease,uint64_t expected,const Manifest&m){
  auto&l=me(c);if(l.failCAS)return Status::Unavailable;if(lease!=l.lease)return Status::Denied;auto d=l.dir(k);int fd=open((d/"lock").c_str(),O_CREAT|O_RDWR,0600);
  assert(fd>=0&&flock(fd,LOCK_EX)==0);Manifest old{};auto st=readHead(c,k,old);if(st==Status::NotFound)old.revision=0;else assert(st==Status::OK);
  if(old.revision!=expected)st=Status::Conflict;else{auto next=d/("next-"+std::to_string(getpid()));st=writeFile(next,&m,sizeof m)&&rename(next.c_str(),(d/"catalog").c_str())==0&&syncDir(d)?Status::OK:Status::Unavailable;}
  flock(fd,LOCK_UN);close(fd);return st;
 }
 Services api(){return {{this,readHead,cas},{this,store,blob}};}
};
int main(){
 char tmp[]="/tmp/minicraft-world-store-XXXXXX";assert(mkdtemp(tmp));Local local{tmp};auto api=local.api();constexpr Key a{101,80},b{202,80};Model live,other;
 assert(load(productionServices(),a,live)==Status::Unavailable);
 assert(create(api,a,0x100,7,live)==Status::OK&&create(api,b,0x213,7,other)==Status::OK);
 assert(live.session.join(1,202));assert(apply(api,live,7,0,1,coop::Down)==Status::OK&&apply(api,live,7,1,1,coop::Down)==Status::OK);
 for(int i=2;i<=5;i++)assert(apply(api,live,7,0,i,coop::Use)==Status::OK);
 Model stale=live;auto old=live.revision;
 local.failCAS=true;assert(apply(api,live,7,1,2,coop::Use)==Status::Unavailable);assert(live.revision==old&&live.session.g.tile(0,2,0)==world::tree);local.failCAS=false;
 assert(apply(api,live,99,1,2,coop::Use)==Status::Denied);
 assert(apply(api,live,7,1,2,coop::Use)==Status::OK&&live.session.g.tile(0,2,0)==world::grass);
 assert(apply(api,stale,7,1,2,coop::Use)==Status::Conflict);assert(stale.session.g.tile(0,2,0)==world::tree);
 int wood=live.session.players[1].items[play::Iwood];assert(wood>=1);auto pid=fork();assert(pid>=0);
 if(!pid){Local fresh{tmp};Model loaded;auto freshAPI=fresh.api();assert(load(freshAPI,a,loaded)==Status::OK);assert(loaded.session.join(3,202));assert(loaded.session.g.tile(0,2,0)==world::grass&&loaded.session.players[loaded.session.seatMap[3]].items[play::Iwood]==wood);
  assert(apply(freshAPI,loaded,7,3,2,coop::Use)==Status::Replay&&apply(freshAPI,loaded,7,3,2,coop::Down)==Status::Conflict);
  assert(apply(freshAPI,loaded,7,3,3,coop::Craft,2)==Status::OK);_exit(0);}
 int rc;assert(waitpid(pid,&rc,0)==pid&&WIFEXITED(rc)&&WEXITSTATUS(rc)==0);
 Model after;assert(load(api,a,after)==Status::OK&&after.session.join(1,202));assert(after.session.players[after.session.seatMap[1]].items[play::Iplank]==2);
 assert(load(api,b,other)==Status::OK&&other.session.g.tile(0,2,0)==world::tree&&other.session.players[0].items[play::Iwood]==0);// A disclosed two-user chest fixture, followed by ordinary authoritative commands.
 Key ck{303,81};Model chest;assert(create(api,ck,256,7,chest)==Status::OK);
 auto& cg=chest.session.g;cg.s.items[play::Ichest]=1;assert(cg.useItem(play::Ichest));
 chest.session.players[0].items[play::Iwood]=1;assert(chest.session.join(1,404));chest.revision++;
 assert(publish(api,chest,chest.revision-1,7)==Status::OK);
 assert(apply(api,chest,7,0,1,coop::Deposit,play::Iwood)==Status::OK);
 local.failCAS=true;assert(apply(api,chest,7,1,1,coop::Withdraw,play::Iwood)==Status::Unavailable);local.failCAS=false;
 assert(play::countInChest(chest.session.g.s.chests[0],play::Iwood)==1&&!chest.session.players[1].items[play::Iwood]);
 auto chestChild=fork();assert(chestChild>=0);if(!chestChild){Local fresh{tmp};auto services=fresh.api();Model reopened;
 assert(load(services,ck,reopened)==Status::OK&&reopened.session.join(2,404));
 assert(apply(services,reopened,7,2,1,coop::Withdraw,play::Iwood)==Status::OK);_exit(0);}
 assert(waitpid(chestChild,&rc,0)==chestChild&&WIFEXITED(rc)&&!WEXITSTATUS(rc));
 assert(load(api,ck,chest)==Status::OK&&chest.session.join(3,404));
 assert(apply(api,chest,7,3,1,coop::Withdraw,play::Iwood)==Status::Replay);
 assert(!play::countInChest(chest.session.g.s.chests[0],play::Iwood)&&chest.session.players[chest.session.seatMap[3]].items[play::Iwood]==1);
 fs::remove_all(tmp);
 puts("PASS disk-backed TEST adapter: owner isolation, immutable upload then leased DB CAS, orphan after failed CAS, stale writer, restart/rejoin another seat + lost-reply replay, no duplicate loot. NOT live Cloud Files.");
}
