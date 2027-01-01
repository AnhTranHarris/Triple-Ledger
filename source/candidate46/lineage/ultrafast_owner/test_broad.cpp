// Independent paired reference/Candidate unit and benchmark. Does not retain quote/trade histories.
#define TL_PRODUCTION_OWNER
#include "directional.cpp"
#include <bit>
#include <random>
#include <cstring>
using Clock=std::chrono::steady_clock;
uint64_t digest=14695981039346656037ULL;
void digest_bytes(const void*p,size_t n){auto*b=static_cast<const unsigned char*>(p);while(n--){digest^=*b++;digest*=1099511628211ULL;}}
void require(bool x,const char*why){if(!x)throw std::logic_error(why);}
#ifdef NEW_OWNER
void check_directory(const Q*q,int n){
 BroadTimeDirectory clock;int base=0;uint64_t samples=0;
 for(int i=0;i<n;i++){clock.receive(q,i);while(base<i&&q[base].t<q[i].t-3600000)++base;
  if(i%19!=0&&i+1!=n)continue;
  BroadSamples s;s.build(clock,q,base,i);auto span=std::span<const Q>(q+base,i-base+1);int d=i-base;
  float a[370]{},b[370]{};inherited_V7::features(span,d,a);inherited_V7::features(span,d,b,s.v7);require(!memcmp(a,b,192*4),"V7 samples");
  inherited_V11::trajectory(span,d,a,true);inherited_V11::trajectory(span,d,b,true,s.v11);require(!memcmp(a,b,370*4),"V11 samples");++samples;
 }
 std::cout<<"DIRECTORY_ORACLE quotes="<<n<<" sample_events="<<samples<<" lookups="<<clock.queries<<" local_visits="<<clock.local_visits<<" bytes="<<sizeof(clock)<<" seeded="<<clock.seeded<<"\n";
}
void check_heads(const char*weight){
 std::ifstream in(weight,std::ios::binary);int count;in.read((char*)&count,4);
 std::mt19937 rng(1234);std::uniform_real_distribution<float> u(-2,2);
 uint64_t cases=0;for(int k=0;k<count;k++){int n;in.read((char*)&n,4);std::vector<float>w(Y*(n+1)),x(n);in.read((char*)w.data(),w.size()*4);ultrafast::CooperativeHead<Y> h;h.bind(w,n);
  for(int c=0;c<1024;c++){for(auto&v:x)v=u(rng);std::array<double,Y> r{};for(int j=0;j<Y;j++){auto*p=w.data()+j*(n+1);double v=p[0];for(int a=0;a<n;a++)v+=double(p[a+1])*x[a];r[j]=v;}auto a=h.eval(x.data(),n),b=h.portable(x.data(),n);require(!memcmp(r.data(),a.data(),sizeof(r))&&!memcmp(r.data(),b.data(),sizeof(r)),"head parity");++cases;}
 }
 std::cout<<"HEAD_ORACLE cases="<<cases<<" outputs="<<cases*Y<<" bit_identical=true\n";
}
#endif
int main(int argc,char**argv){try{
 if(argc<6)throw runtime_error("tape offset n models weights [oracle]");
 Tape t(argv[1]);int offset=atoi(argv[2]),n=atoi(argv[3]);require(offset>=0&&n>0&&size_t(offset+n)<=t.n,"range");const Q*q=t.q+offset;
 #ifdef NEW_OWNER
 if(argc>6){check_directory(q,n);std::vector<Q>x(50000);for(int mode=0;mode<3;mode++){Q p=q[0];for(int j=0;j<int(x.size());j++){if(j){p.t+=mode==0?1:(mode==1?0:((j%2000)==0?900000:64));if(j%7==0)++p.b,++p.a;else if(j%11==0)--p.b,--p.a;}x[j]=p;}check_directory(x.data(),x.size());}check_heads(argv[5]);return 0;}
 #endif
 InheritedBank bank(argv[4]);Additive model(argv[5]);DataPlane p(q);double ms[12]{};uint64_t decisions=0;auto start=Clock::now();auto st=start;
 auto mark=[&](int k){auto end=Clock::now();ms[k]+=chrono::duration<double,std::milli>(end-st).count();st=end;};
 for(int i=0;i<n;i++){
  st=Clock::now();bool use=p.next(q[i]);mark(0);if(!use)continue;++decisions;
  Frame f;f.sources=p.prior.events;f.primary=p.heritage.mask;auto h=p.heritage.feature();copy(h.begin(),h.end(),f.x.begin());mark(1);
  array<SamplePath16,8> shared{};auto g=p.prior.features(&shared);copy(g.begin(),g.end(),f.x.begin()+228);mark(2);
  auto span=std::span<const Q>(q+p.heritage.base,i-p.heritage.base+1);int d=span.size()-1;float*x=f.x.data()+552;
  #ifdef NEW_OWNER
  BroadSamples samples;samples.build(p.time_directory,q,p.heritage.base,i);
  #endif
  mark(3);inherited_V6::feat(span,d,x);x+=180;mark(4);
  #ifdef NEW_OWNER
  inherited_V7::features(span,d,x,samples.v7);
  #else
  inherited_V7::features(span,d,x);
  #endif
  x+=192;mark(5);p.path_owner.features(q,p.heritage.base,i,x,x+72,x+136,x+196+320);x+=196;mark(6);
  #ifdef NEW_OWNER
  inherited_V11::trajectory(span,d,x,false,samples.v11);
  #else
  inherited_V11::trajectory(span,d,x,false);
  #endif
  x+=370;mark(7);
  inherited_V15::feature(span,d,x,&shared,p.heritage.base,&p.v15_reuse);x+=84;inherited_V16::feature(span,d,x,&shared,p.heritage.base,&p.v16_reuse);mark(8);
  f.legacy=bank.predict(h.data());mark(9);digest_bytes(f.x.data(),sizeof(f.x));digest_bytes(f.legacy.data(),sizeof(f.legacy));st=Clock::now();auto y=model.predict(f);mark(10);digest_bytes(y.data(),sizeof(y));
 }
 const char*name[]={"advance","228_feature","324_feature","sampling","V6","V7","V8_10_path","V11","V15_16","legacy_forest","additive"};
 std::cout<<"quotes="<<n<<" decisions="<<decisions<<" digest="<<digest<<" total_s="<<chrono::duration<double>(Clock::now()-start).count()<<"\n";for(int k=0;k<11;k++)cout<<name[k]<<" ms="<<ms[k]<<"\n";
 return 0;
 }catch(const exception&e){cerr<<e.what()<<'\n';return 1;}}
