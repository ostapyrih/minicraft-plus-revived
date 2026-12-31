#include "collect_fixture.h"
#include "domain/chests.h"
#include "fake_world_services.h"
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
 assert(!live.session.players[1].items[play::Iwood] && live.session.g.s.ground.count);
 collectFixture(live.session,1);
 ++live.revision;assert(publish(api,live,live.revision-1,7)==Status::OK);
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
