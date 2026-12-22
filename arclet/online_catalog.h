// GPL-3.0. Game-facing contracts, not invented Arclet SDK calls. The service adapter
// must bind authenticated user, environment, ACL and world ID. Nothing here creates
// a remote object until the actual trusted backend is available.
#pragma once
#include "cloud_worlds.h"
namespace persistent {
struct ListedWorld{Key key{};char label[33]{};uint64_t revision=0;uint32_t generator=0;};
struct Page{ListedWorld rows[4]{};unsigned count=0;uint64_t nextCursor=0;};
struct Catalog {
 void*context=nullptr;
 Status(*listOwned)(void*,uint64_t cursor,Page&)=nullptr;
 Status(*createOwned)(void*,const char*label,uint32_t seed,uint64_t requestId,ListedWorld&)=nullptr;
 Status(*admit)(void*,Key,bool isInvite)=nullptr;
 Status(*invite)(void*,Key,const char*friendNick)=nullptr;
 Status list(Page&out,uint64_t cursor=0)const{return listOwned?listOwned(context,cursor,out):Status::Unavailable;}
 Status make(const char*n,uint32_t seed,uint64_t id,ListedWorld&out)const{return createOwned?createOwned(context,n,seed,id,out):Status::Unavailable;}
 Status enter(Key k,bool invited=false)const{return admit?admit(context,k,invited):Status::Unavailable;}
 Status inviteFriend(Key k,const char*n)const{return invite?invite(context,k,n):Status::Unavailable;}
};
inline Catalog productionCatalog(){return {};}
}
