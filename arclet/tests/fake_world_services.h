#pragma once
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
