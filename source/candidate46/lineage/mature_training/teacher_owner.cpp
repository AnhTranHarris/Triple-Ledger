// External causal latency teacher (NOT linked into either trading artifact).
// Each received quote resolves the four chronological delay frontiers once.
// One fixed ring + two extrema trees supplies strict 15–30s robust outcomes
// to every matured training opportunity. No per-decision historical replay.
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
namespace {
using I=int64_t;
struct Q{I t;int32_t b,a;};
static_assert(sizeof(Q)==16);
constexpr int CAP=1200;
struct Mark{int32_t b=INT32_MIN,a=INT32_MAX;};
Mark merge(Mark a,Mark b){return {std::max(a.b,b.b),std::min(a.a,b.a)};}
struct Tree{
 std::array<Mark,2*CAP> t{};
 void put(int j,Mark v){int k=CAP+j%CAP;t[k]=v;while(k>1){k/=2;t[k]=merge(t[k*2],t[k*2+1]);}}
 Mark local(int a,int b)const{Mark z{};for(a+=CAP,b+=CAP;a<b;a/=2,b/=2){if(a&1)z=merge(z,t[a++]);if(b&1)z=merge(z,t[--b]);}return z;}
 Mark range(int a,int b)const{if(b<=a)return {};int l=a%CAP,n=b-a;return l+n<=CAP?local(l,l+n):merge(local(l,CAP),local(0,l+n-CAP));}
};
struct Request{Q q{};int id=-1;int32_t minbid=INT32_MAX,maxask=INT32_MIN;I t3=-1,t4=-1;uint64_t gap=0;};
struct Oracle{
 int fd=-1;const Q*map=nullptr,*source=nullptr;size_t bytes=0;int n=0,front=0,next=0;std::array<int,4> due{};std::array<Request,CAP> r{};Tree three,four;uint64_t gaps=0,steps=0,transitions=0,queries=0,censored=0;int peak=0;
 Oracle(const char*path,I off,int count):n(count){
  fd=::open(path,O_RDONLY|O_CLOEXEC);if(fd<0)throw std::runtime_error("teacher tape open");
  struct stat st{};if(::fstat(fd,&st)||off<0||count<2||st.st_size%16||off+count>st.st_size/16){::close(fd);fd=-1;throw std::runtime_error("teacher tape range");}
  bytes=size_t(st.st_size);auto p=::mmap(nullptr,bytes,PROT_READ,MAP_PRIVATE,fd,0);if(p==MAP_FAILED){::close(fd);fd=-1;throw std::runtime_error("teacher mapping");}map=static_cast<const Q*>(p);source=map+off;
 }
 ~Oracle(){if(map)::munmap(const_cast<Q*>(map),bytes);if(fd>=0)::close(fd);}
 const Request&at(int j)const{if(j<front||j>=next||r[j%CAP].id!=j)throw std::logic_error("teacher expired/unreceived quote");return r[j%CAP];}
 void advance(int end){
  if(end<next-1||end>=n)throw std::logic_error("teacher frontier");
  constexpr int delay[]={0,250,1000,2000};
  for(;next<=end;){
   int i=next;const Q q=source[i];if(i&&q.t<at(i-1).q.t)throw std::logic_error("teacher chronology");
   if(i&&q.t-at(i-1).q.t>2000)++gaps;
   while(front<i&&r[front%CAP].q.t<q.t-120000)++front;
   if(i-front>=CAP)front=i-CAP+1;
   auto&newr=r[i%CAP];newr={q,i,INT32_MAX,INT32_MIN,-1,-1,gaps};++next;++steps;peak=std::max(peak,next-front);
   // Each delay cursor traverses each quote exactly once. Ties use the
   // first strictly later ordinal; all delayed times obey received quotes.
   for(int k=0;k<4;++k){
    due[k]=std::max(due[k],front);
    for(;due[k]<i&&r[due[k]%CAP].q.t+delay[k]<=q.t;++due[k]){
     auto&x=r[due[k]%CAP];x.minbid=std::min(x.minbid,q.b);x.maxask=std::max(x.maxask,q.a);++transitions;
     if(k==2){x.t3=q.t;three.put(x.id,{x.minbid,x.maxask});}
     if(k==3){x.t4=q.t;four.put(x.id,{x.minbid,x.maxask});}
    }
   }
  }
 }
 template<class F>int lower(int a,int b,I t,F value)const{while(a<b){int m=a+(b-a)/2;if(value(at(m))<t)a=m+1;else b=m;}return a;}
 int query(int d,int fill,int j,double*out){
  advance(j);++queries;
  if(d<front||fill!=d+1||fill>=j||at(j).q.t<=at(fill).q.t+30000||at(d).gap!=at(j).gap){++censored;return 0;}
  const auto&f=at(fill).q;int l=lower(fill+1,j,f.t+15000,[](const Request&x){return x.q.t;});
  auto calc=[&](int k,const Tree&t,bool four_delay,double*p){
   int hi=lower(l,std::max(l,due[k]),f.t+30000,[&](const Request&x){return four_delay?x.t4:x.t3;});
   Mark z=t.range(l,hi);if(z.b==INT32_MIN||z.a==INT32_MAX)return false;
   p[0]=.01*(z.b-f.a)-.02;p[1]=.01*(f.b-z.a)-.02;return true;
  };
  int mask=0;if(calc(2,three,false,out))mask|=1;if(calc(3,four,true,out+2))mask|=2;return mask;
 }
};
}
extern "C" void* tl_teacher_open(const char*path,int64_t offset,int n){try{return new Oracle(path,offset,n);}catch(...){return nullptr;}}
extern "C" int tl_teacher_query(void*h,int d,int f,int j,double*out){try{if(!h||!out)return -1;return static_cast<Oracle*>(h)->query(d,f,j,out);}catch(...){return -1;}}
extern "C" uint64_t tl_teacher_stat(void*h,int k){auto&a=*static_cast<Oracle*>(h);switch(k){case 0:return a.steps;case 1:return a.transitions;case 2:return a.queries;case 3:return a.censored;case 4:return a.peak;default:return 0;}}
extern "C" void tl_teacher_close(void*h){delete static_cast<Oracle*>(h);}
