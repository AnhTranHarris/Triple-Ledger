// Exact integer moments, bounded chronological interval extrema and direct ranks.
// Include inside namespace rolling_broad, after DyadicReference.
struct PrefixOwner {
 static constexpr int N=1024,P=N+1,B=16,NB=128,LEVELS=7;
 enum Field {BRV,BPOS,BNEG,BWEIGHT,BUP,BDOWN,BRISE,BFALL,ARV,APOS,ANEG,AWEIGHT,AUP,ADOWN,ARISE,AFALL,LAG,SPREAD,BA,BT,AT,UP2,DOWN2,SC,EP,EM,RUNS,FIELDS};
 struct Prefix {array<uint64_t,FIELDS> v{};int8_t sign[3]{};};
 struct Ext {int64_t bl=-1,bh=-1,al=-1,ah=-1,ml=-1,mh=-1;};
 array<Prefix,P> prefix{};array<array<Ext,NB>,LEVELS> block{};
 // A single disjoint order-statistics summary per 16-quote rank block.
 // The rank authority needs at most 512 increments, not all 1,024 path moments.
 // No timestamps, trade identities or overlapping sorted tree nodes.
 // Non-overlapping blocks at each level; sorted bid/ask counts are
 // materialized only when the exact range straddles the current threshold.
 // Every level has 1024 slots of rank values total, never an unbounded cache.
 static constexpr int RN=64,RL=5;
 struct RankLevel{array<int64_t,RN> ordinal{};array<int32_t,RN*B> b{},a{};};
 array<RankLevel,RL> rank_index{};
 // One slot per 16 received quotes, shared between rank edge fragments and
 // full-rank block builds. No time, identity, or quote archive: two bounded
 // price coordinates per row, authorized on first query only.
 struct RankEdge{int64_t ordinal=-1;uint32_t valid=0;array<int32_t,B> bid{},ask{};int32_t last_bid=0,last_ask=0;uint32_t bm=0,am=0;bool bid_valid=false,ask_valid=false;};
 array<RankEdge,RN> rank_edges{};
 uint64_t edge_reads=0,edge_deliveries=0,edge_reuses=0;
 RankEdge& edge(int64_t l,int64_t r){
  int64_t id=l/B;auto&z=rank_edges[id%RN];if(z.ordinal!=id){z.ordinal=id;z.valid=0;z.bid_valid=z.ask_valid=false;}
  uint32_t mask=((1u<<int(r-l))-1u)<<int(l%B);auto missing=mask&~z.valid;
  auto prior=edge_reads;if(missing)z.bid_valid=z.ask_valid=false;
  while(missing){int k=std::countr_zero(missing);missing&=missing-1;auto v=data[id*B+k];z.bid[k]=v.b;z.ask[k]=v.a;++edge_reads;}
  edge_reuses+=uint64_t(r-l)-(edge_reads-prior);
  z.valid|=mask;return z;
 }
 void edge_rank(int64_t l,int64_t r,Q cur,int&bc,int&ac){
  if(l>=r)return;auto&z=edge(l,r);uint32_t mask=((1u<<int(r-l))-1u)<<int(l%B);
  if(r-l<=4){for(int k=int(l%B);k<int(l%B+r-l);++k){bc+=z.bid[k]>=cur.b;ac+=z.ask[k]<=cur.a;}}
  else{
  #if defined(__x86_64__)
  bool nb=!z.bid_valid||z.last_bid!=cur.b,na=!z.ask_valid||z.last_ask!=cur.a;
  if(nb){__m128i x=_mm_set1_epi32(cur.b);unsigned bm=0;for(int k=0;k<B;k+=4){auto y=_mm_loadu_si128(reinterpret_cast<const __m128i*>(z.bid.data()+k));bm|=unsigned(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(x,y))))<<k;}z.bm=bm;z.last_bid=cur.b;z.bid_valid=true;}
  if(na){__m128i x=_mm_set1_epi32(cur.a);unsigned am=0;for(int k=0;k<B;k+=4){auto y=_mm_loadu_si128(reinterpret_cast<const __m128i*>(z.ask.data()+k));am|=unsigned(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(y,x))))<<k;}z.am=am;z.last_ask=cur.a;z.ask_valid=true;}
  auto pop16=[](uint32_t x){x=x-((x>>1)&0x5555u);x=(x&0x3333u)+((x>>2)&0x3333u);x=(x+(x>>4))&0x0f0fu;return ((x+(x>>8))&31u);};
  bc+=pop16(mask&~z.bm);ac+=pop16(mask&~z.am);
  #else
  for(uint32_t m=mask;m;m&=m-1){int k=std::countr_zero(m);bc+=z.bid[k]>=cur.b;ac+=z.ask[k]<=cur.a;}
  #endif
  }
  ++edge_deliveries;
 }

 uint64_t rank_builds=0,rank_summary_queries=0,rank_build_visits=0;
 array<array<uint64_t,16>,3> nonzero{};
 const Q* data=nullptr;int64_t frontier=-1,first=-1;Ext forming{};
 TransitionOwner transition;unique_ptr<DyadicReference> exceptional;
 uint64_t raw=0,builds=0,hits=0,queries=0,deliveries=0,rank_visits=0,rank_blocks=0,fall_back=0;
 const Prefix& at(int64_t i)const{return prefix[i%P];}
 static int sgn(int64_t x){return (x>0)-(x<0);}
 static uint64_t u(int64_t x){return uint64_t(x);}
 static int64_t signed64(uint64_t x){return std::bit_cast<int64_t>(x);}
 int64_t val(Field k,int64_t l,int64_t i)const{return signed64(at(i).v[k]-at(l).v[k]);}
 int64_t mid2(int64_t i)const{return int64_t(data[i].b)+data[i].a;}
 Ext one(int64_t i)const{return {i,i,i,i,i,i};}
 Ext join(Ext a,Ext b)const{
  if(a.bl<0)return b;if(b.bl<0)return a;
  auto mn=[](auto x,auto y,int64_t i,int64_t j){return x<y?i:y<x?j:min(i,j);};
  auto mx=[](auto x,auto y,int64_t i,int64_t j){return x>y?i:y>x?j:min(i,j);};
  return {mn(data[a.bl].b,data[b.bl].b,a.bl,b.bl),mx(data[a.bh].b,data[b.bh].b,a.bh,b.bh),
          mn(data[a.al].a,data[b.al].a,a.al,b.al),mx(data[a.ah].a,data[b.ah].a,a.ah,b.ah),
          mn(mid2(a.ml),mid2(b.ml),a.ml,b.ml),mx(mid2(a.mh),mid2(b.mh),a.mh,b.mh)};
 }
 void reset(const Q*q,int64_t i){data=q;first=i;frontier=i-1;forming={};for(auto&b:nonzero)b.fill(0);for(auto&b:rank_index)b.ordinal.fill(-1);for(auto&e:rank_edges){e.ordinal=-1;e.valid=0;e.bid_valid=e.ask_valid=false;}}
 void receive_one(int64_t j){
  auto& z=prefix[j%P];
  if(j==first){z={};}
  else{
   z=at(j-1);auto&v=z.v;
   auto x=data[j-1],y=data[j];int64_t db=int64_t(y.b)-x.b,da=int64_t(y.a)-x.a,m=db+da,dt=y.t-x.t;
   auto side=[&](int o,int64_t d,int sigidx){
    v[o]+=u(d)*u(d);v[o+1]+=u(max<int64_t>(d,0));v[o+2]+=u(max<int64_t>(-d,0));v[o+3]+=u(j)*u(d);
    int s=sgn(d);v[o+4]+=s>0;v[o+5]+=s<0;
    if(s){v[o+6]+=z.sign[sigidx]<0&&s>0;v[o+7]+=z.sign[sigidx]>0&&s<0;z.sign[sigidx]=s;}
   };
   side(0,db,0);side(8,da,1);
   if(j>first+1){int64_t pb=int64_t(x.b)-data[j-2].b,pa=int64_t(x.a)-data[j-2].a;v[LAG]+=u(pb)*u(da)-u(pa)*u(db);}
   v[SPREAD]+=u(int64_t(y.a)-y.b);v[BA]+=u(x.b)*u(da)-u(x.a)*u(db);
   v[BT]+=u(x.b)*u(dt)-u(x.t)*u(db);v[AT]+=u(x.a)*u(dt)-u(x.t)*u(da);
   v[UP2]+=u(max<int64_t>(m,0));v[DOWN2]+=u(max<int64_t>(-m,0));
   v[SC]+=u(abs(da-db));v[EP]+=db>0&&da<=0;v[EM]+=da<0&&db>=0;
   auto s=sgn(m);if(s){v[RUNS]+=z.sign[2]&&z.sign[2]!=s;z.sign[2]=s;}
   uint64_t pos=uint64_t(j)&1023,bit=uint64_t(1)<<(pos%64);
   for(int k=0;k<3;k++){auto& word=nonzero[k][pos/64];word=(word&~bit)|((k==0?db!=0:k==1?da!=0:m!=0)?bit:0);}
   ++raw;
  }
  if(j==first||j%B==0)forming=one(j);else forming=join(forming,one(j));
  if(j%B==B-1 && j-first>=B-1){
   int64_t a=j/B;block[0][a%NB]=forming;
   // Full block only when all of its rows have arrived.
   for(int k=1;k<LEVELS;k++){int64_t d=1LL<<(k-1);if((a-2*d+1)*B<first)break;block[k][a%NB]=join(block[k-1][(a-d)%NB],block[k-1][a%NB]);++builds;}
  }
  frontier=j;
 }
 void receive(const Q*q,int64_t base,int64_t i){
  if(q!=data||frontier>i||frontier<i-N||base>frontier)reset(q,max(base,i-N));
  while(frontier<i)receive_one(frontier+1);
 }
 // First nonzero increment in (l,i], by bounded ring bitset.
 int64_t first_change(int k,int64_t l,int64_t i)const{
  int64_t p=l+1;while(p<=i){int o=int(p&1023),shift=o%64;int n=int(min<int64_t>(64-shift,i-p+1));uint64_t w=nonzero[k][o/64]>>shift;if(n<64)w&=(uint64_t(1)<<n)-1;if(w)return p+std::countr_zero(w);p+=n;}return -1;
 }
 int first_sign(int k,int64_t l,int64_t i)const{
  int64_t j=first_change(k,l,i);if(j<0)return 0;
  int64_t db=int64_t(data[j].b)-data[j-1].b,da=int64_t(data[j].a)-data[j-1].a;return sgn(k==0?db:k==1?da:db+da);
 }
 Ext extrema(int64_t l,int64_t r)const{
  Ext e;while(l<r&&l%B)e=join(e,one(l++));while(l<r&&r%B)e=join(e,one(--r));
  if(l<r){int64_t n=(r-l)/B;int k=63-std::countl_zero(uint64_t(n));int64_t bl=l/B+(1LL<<k)-1,bh=r/B-1;e=join(e,join(block[k][bl%NB],block[k][bh%NB]));}return e;
 }
 // Build a received rank summary by merging already ordered children.
 // Unlike the old fixed 16-row loop, a long aligned span uses its largest
 // exact block. Both directional counts, all threshold ties and independent
 // V9 windows are preserved. No raw quotes are kept here.
 void rank_build(int64_t l,int level){
  int len=B<<level;int64_t ordinal=l/len;int slot=int(ordinal% (RN>>level));
  auto&z=rank_index[level];if(z.ordinal[slot]==ordinal)return;
  int off=slot*len;
  if(level==0){auto before=edge_reads;auto&e=edge(l,l+B);copy_n(e.bid.begin(),B,z.b.begin()+off);copy_n(e.ask.begin(),B,z.a.begin()+off);rank_build_visits+=edge_reads-before;sort(z.b.begin()+off,z.b.begin()+off+B);sort(z.a.begin()+off,z.a.begin()+off+B);}
  else{
   int h=len/2;rank_build(l,level-1);rank_build(l+h,level-1);
   auto&c=rank_index[level-1];int a=int((l/h)%(RN>>(level-1)))*h,b=int(((l+h)/h)%(RN>>(level-1)))*h;
   merge(c.b.begin()+a,c.b.begin()+a+h,c.b.begin()+b,c.b.begin()+b+h,z.b.begin()+off);
   merge(c.a.begin()+a,c.a.begin()+a+h,c.a.begin()+b,c.a.begin()+b+h,z.a.begin()+off);
  }
  z.ordinal[slot]=ordinal;++rank_builds;
 }
 void rank(int64_t l,int64_t r,Q cur,int& bc,int& ac){
  if(l<r&&l%B){auto end=min(r,((l+B-1)/B)*B);auto prior=edge_reads;edge_rank(l,end,cur,bc,ac);rank_visits+=edge_reads-prior;l=end;}
  while(l+B<=r){
   int k=0;while(k+1<RL&&l%(B<<(k+1))==0&&l+(B<<(k+1))<=r)++k;
   int len=B<<k;auto e=block[k][((l+len)/B-1)%NB];bool bfull=data[e.bl].b>=cur.b,bnone=data[e.bh].b<cur.b;bool afull=data[e.ah].a<=cur.a,anone=data[e.al].a>cur.a;
   bc+=bfull?len:0;ac+=afull?len:0;++rank_blocks;
   if((!bfull&&!bnone)||(!afull&&!anone)){
    rank_build(l,k);auto&z=rank_index[k];int off=int((l/len)%(RN>>k))*len;
    if(!bfull&&!bnone)bc+=z.b.begin()+off+len-lower_bound(z.b.begin()+off,z.b.begin()+off+len,cur.b);
    if(!afull&&!anone)ac+=upper_bound(z.a.begin()+off,z.a.begin()+off+len,cur.a)-(z.a.begin()+off);++rank_summary_queries;
   }l+=len;
  }if(l<r){auto prior=edge_reads;edge_rank(l,r,cur,bc,ac);rank_visits+=edge_reads-prior;}
 }
 bool safe(int64_t l,int64_t i)const{
  // All local integer path products and sums must be exactly representable
  // as binary64; otherwise retain the original dyadic arithmetic.
  int64_t vb=val(BPOS,l,i)+val(BNEG,l,i),va=val(APOS,l,i)+val(ANEG,l,i);
  return vb>=0&&va>=0&&vb< (1LL<<22)&&va<(1LL<<22)&&data[i].t-data[l].t>=0&&data[i].t-data[l].t<(1LL<<26);
 }
 Path path(int64_t l,int64_t i,int bc,int ac)const{
  Path z;Q x=data[l],y=data[i];auto e=extrema(l,i+1);
  z.n=int(i-l);z.b.lo=data[e.bl].b;z.b.hi=data[e.bh].b;z.b.ilo=e.bl;z.b.ihi=e.bh;
  z.a.lo=data[e.al].a;z.a.hi=data[e.ah].a;z.a.ilo=e.al;z.a.ihi=e.ah;z.lo=.5*mid2(e.ml);z.hi=.5*mid2(e.mh);
  if(l==i)return z;
  int64_t db=int64_t(y.b)-x.b,da=int64_t(y.a)-x.a,dt=y.t-x.t;
  auto side=[&](Side&s,int o,int64_t delta,int occ,int k){
   auto v=[&](int t){return val(Field(o+t),l,i);};
   s.rv=v(0);s.pos=v(1);s.neg=v(2);s.delta=delta;s.weight=signed64(u(v(3))-u(l)*u(delta));s.up=v(4);s.down=v(5);
   s.first=first_sign(k,l,i);s.last=s.first?at(i).sign[k]:0;s.rise=v(6)-(s.first>0&&at(l).sign[k]<0);s.fall=v(7)-(s.first<0&&at(l).sign[k]>0);s.occ=occ;
  };
  side(z.b,0,db,bc,0);side(z.a,8,da,ac,1);
  z.B=db;z.A=da;z.Tm=dt;z.fb=int64_t(data[l+1].b)-x.b;z.fa=int64_t(data[l+1].a)-x.a;z.lb=int64_t(y.b)-data[i-1].b;z.la=int64_t(y.a)-data[i-1].a;
  uint64_t lag=u(val(LAG,l,i));if(l>first){int64_t pb=int64_t(x.b)-data[l-1].b,pa=int64_t(x.a)-data[l-1].a;lag-=u(pb)*u(int64_t(z.fa))-u(pa)*u(int64_t(z.fb));}
  z.lag=signed64(lag);z.spread=val(SPREAD,l,i);z.ba=signed64(u(val(BA,l,i))-u(x.b)*u(da)+u(x.a)*u(db));
  z.bt=signed64(u(val(BT,l,i))-u(x.b)*u(dt)+u(x.t)*u(db));z.at=signed64(u(val(AT,l,i))-u(x.a)*u(dt)+u(x.t)*u(da));
  z.up=.5*val(UP2,l,i);z.down=.5*val(DOWN2,l,i);z.sc=val(SC,l,i);z.ep=val(EP,l,i);z.em=val(EM,l,i);
  z.first=first_sign(2,l,i);z.last=z.first?at(i).sign[2]:0;z.runs=val(RUNS,l,i)-(z.first&&at(l).sign[2]&&z.first!=at(l).sign[2]);
  return z;
 }
 void features(const Q*q,int64_t base,int64_t i,float*v8,float*v9,float*v10,float*v11trans){
  ++queries;receive(q,base,i);int64_t oldest=max(base,i-N);
  if(v11trans)transition.features(q,base,i,v11trans);
  if(!safe(oldest,i)){++fall_back;if(!exceptional)exceptional=make_unique<DyadicReference>();exceptional->features(q,base,i,v8,v9,v10,nullptr);return;}
  Q cur=q[i];int bc=0,ac=0;int64_t left=i;
  for(int n:{8,16,32,64,128,256,512,1024}){
   int64_t l=max(base,i-n);
   if(n==8||n==32||n==128||n==512){rank(l+1,left+1,cur,bc,ac);left=l;}
   auto z=path(l,i,bc,ac);if(n==8||n==32||n==128||n==512)DyadicReference::emit89(z,cur,q[l],i,l,v8,v9);else DyadicReference::emit10(z,cur,q[l],i,l,v10);++deliveries;
  }
 }
};
