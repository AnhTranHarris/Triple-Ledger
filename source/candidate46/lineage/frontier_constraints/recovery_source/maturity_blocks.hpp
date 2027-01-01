#pragma once
// Exact, bounded threshold-indexed path summaries. Market-neutral blocks are
// shared by all path consumers; no quote-path copies, fit, or specialist fusion.
// A block stores signed price displacement, duration-prefix and weighted-prefix
// coordinates, not complete quote or trade records. Threshold masks represent
// all strict crossings, including zero-duration quotes and repeated prices.
struct MaturityBlocks {
 static constexpr int Block=16,Slots=75;
 struct Side {
  int32_t lo=INT32_MAX,hi=INT32_MIN,pre=INT32_MAX,anchor=0;int high_at=0;int64_t weighted=0;
  alignas(16) std::array<int32_t,Block> delta{};
  std::array<int64_t,Block+1> weighted_delta{};
  std::array<std::array<int32_t,Block>,4> minimum{};
 };
 struct Geom{int32_t b=INT32_MIN,a=INT32_MAX;int64_t gap=0;void merge(const Geom&x){b=std::max(b,x.b);a=std::min(a,x.a);gap=std::max(gap,x.gap);}};
 struct Summary {int key=-1,built=0;int64_t last=0,gap=0;int duration=0;Side side[2];std::array<int,Block+1> elapsed{};std::array<Geom,Block> prefix{},suffix{};std::array<int64_t,Block> gaps{};};
 std::array<Summary,Slots> directory{};
 uint64_t block_builds=0,block_hits=0,block_deliveries=0,scalar_visits=0,build_visits=0,mixed=0,threshold_masks=0,run_groups=0,horizon_queries=0,partial_deliveries=0,partial_extrema=0,edge_censored=0;
 template<class View> const Summary& ensure(const View&q,int j,int absolute,int want){
  auto&z=directory[(absolute/Block)%Slots];int key=absolute/Block;
  if(z.key!=key){z=Summary{};z.key=key;++block_builds;z.side[0].anchor=q[j].b;z.side[1].anchor=-q[j].a;}else ++block_hits;
  if(z.built>=want)return z;
  for(int k=z.built;k<want;++k){int i=j+k;int dt=int(std::min<int64_t>(30000,q[i+1].t-q[i].t));z.duration+=dt;z.elapsed[k+1]=z.duration;z.gaps[k]=q[i].t-q[i-1].t;z.gap=std::max(z.gap,z.gaps[k]);z.prefix[k]={q[i].b,q[i].a,z.gaps[k]};if(k)z.prefix[k].merge(z.prefix[k-1]);int32_t price[2]={q[i].b,-q[i].a};
   for(int s=0;s<2;++s){auto&x=z.side[s];int v=price[s];x.lo=std::min(x.lo,v);if(v>x.hi){x.hi=v;x.high_at=k;x.pre=x.lo;}x.weighted+=int64_t(v)*dt;x.delta[k]=v-x.anchor;x.weighted_delta[k+1]=x.weighted_delta[k]+int64_t(x.delta[k])*dt;
    if(k>=1){x.minimum[0][k]=std::min(x.delta[k],x.delta[k-1]);for(int level=1;level<4&&k+1>=(1<<(level+1));++level)x.minimum[level][k]=std::min(x.minimum[level-1][k],x.minimum[level-1][k-(1<<level)]);}}
  }
  build_visits+=want-z.built;z.built=want;z.last=q[j+want-1].t;
  if(want==Block)for(int i=Block-1;i>=0;--i){z.suffix[i]={z.side[0].anchor+z.side[0].delta[i],-z.side[1].anchor-z.side[1].delta[i],z.gaps[i]};if(i+1<Block)z.suffix[i].merge(z.suffix[i+1]);}
  return z;
 }
 template<class View> const Summary& block(const View&q,int j,int absolute){return ensure(q,j,absolute,Block);}
 static int minimum(const Side&x,int l,int r){int n=r-l;if(n==1)return x.anchor+x.delta[l];int level=31-__builtin_clz(unsigned(n));int span=1<<level;return x.anchor+std::min(x.minimum[level-1][l+span-1],x.minimum[level-1][r-1]);}
 Geom geom(const Summary&z,int l,int r){if(l==0)return z.prefix[r-1];if(r==Block)return z.suffix[l];++partial_extrema;Geom out;for(int i=l;i<r;++i)out.merge({z.side[0].anchor+z.side[0].delta[i],-z.side[1].anchor-z.side[1].delta[i],z.gaps[i]});return out;}
 static constexpr unsigned Full=(1u<<Block)-1;
 static unsigned mask(const Side&x,int64_t threshold){
  if(threshold<x.lo)return Full;if(threshold>=x.hi)return 0;
  int32_t z=int32_t(threshold-x.anchor);
#if defined(__SSE2__)
  const __m128i k=_mm_set1_epi32(z);unsigned m=0;
  for(int i=0;i<Block;i+=4){auto a=_mm_loadu_si128(reinterpret_cast<const __m128i*>(x.delta.data()+i));m|=unsigned(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(a,k))))<<i;}
  return m;
#else
  unsigned m=0;for(int i=0;i<Block;++i)m|=unsigned(x.delta[i]>z)<<i;return m;
#endif
 }
 struct Crossing {int dt=0,prefix=0,suffix=0,longest=0;int64_t weighted=0;};
 template<bool Runs> Crossing crossing(const Summary&z,const Side&x,unsigned m,int offset,int start,int stop,int trim,unsigned range){
  Crossing out;if(!m)return out;const int64_t level=int64_t(x.anchor)+offset;
  if(m==range){out.dt=z.elapsed[stop]-z.elapsed[start]-trim;out.weighted=x.weighted_delta[stop]-x.weighted_delta[start]-int64_t(x.delta[stop-1])*trim+level*out.dt;if constexpr(Runs)out.prefix=out.suffix=out.longest=out.dt;return out;}
  ++mixed;++threshold_masks;
  while(m){int l=__builtin_ctz(m);unsigned tail=m>>l;int r=l+__builtin_ctz(~tail);
   int cut=r==stop?trim:0;int dt=z.elapsed[r]-z.elapsed[l]-cut;out.dt+=dt;out.weighted+=x.weighted_delta[r]-x.weighted_delta[l]-int64_t(x.delta[r-1])*cut+level*dt;
   if constexpr(Runs){if(l==start)out.prefix=dt;if(r==stop)out.suffix=dt;out.longest=std::max(out.longest,dt);}
   m&=~(((1u<<(r-l))-1u)<<l);++run_groups;
  }
  return out;
 }
 template<class View> Witness scan(const View&q,int f,int absolute){
    Witness w{};
    int peak[2]={-100000,-100000},lo[2]={},pre[2]={},len[2]={},run[2]={},tm[2]={},
        duration[2]={},margin[2]={},first[2]={30001,30001},first20[2]={30001,30001},
        p5[2]={-100000,-100000},p15[2]={-100000,-100000},
        strict_peak[2]={INT32_MIN,INT32_MIN},peak_ord[2]={-1,-1},strict_pre[2]={},strict_age[2]={},pos_count[2]={};
    double area[2]={},ex[2]={};
    const int64_t h=q[f].t+30000;int j=f+1;const int end=int(std::upper_bound(q.begin()+j,q.end(),h,[](int64_t t,const auto&v){return t<v.t;})-q.begin());int64_t gap=0;const int origin=absolute-f;
    int h1=f,h5=f,n=0,k=0;const int horizons[]={1000,3000,5000,10000,15000,20000,30000};
    const int offsets[2]={-q[f].a-2,q[f].b-2};
    auto snapshot=[&](int endpoint,const Geom*partial=nullptr){int dest=k<=3?k:k-1;
      for(int s=0;s<2;++s){int v=strict_peak[s];if(partial){int x=s==0?partial->b:-partial->a;v=std::max(v,x+offsets[s]);}
       if(k==2)p5[s]=std::max(-100000,v);if(k==4)p15[s]=std::max(-100000,v);
       else w.v18[12*s+dest]=v==INT32_MIN?float(q[f].b-q[f].a-2):float(v);}
      if(k==0)h1=endpoint;if(k==2)h5=endpoint;++k;};
    for(;j<end;){
        const int age=int(q[j].t-q[f].t);
        int start=j-((origin+j)%Block),available=std::min(Block,int(q.size())-1-start),stop=std::min(end,start+available);
        if(start>0&&stop>j){
          const auto&z=ensure(q,start,origin+start,available);int l=j-start,r=stop-start,lastage=int(q[stop-1].t-q[f].t);
          const unsigned range=((1u<<(r-l))-1u)<<l;const bool full=range==Full;
          const int trim=stop==end?z.elapsed[r]-z.elapsed[r-1]-int(std::max<int64_t>(0,std::min(h,q[stop].t)-q[stop-1].t)):0;
          Geom shape=full?z.prefix[Block-1]:geom(z,l,r);
          while(k<7&&age>horizons[k])snapshot(j-1);
          while(k<7&&lastage>horizons[k]){
           auto it=std::upper_bound(q.begin()+j,q.begin()+stop,q[f].t+horizons[k],[](int64_t t,const auto&v){return t<v.t;});
           int e=int(it-q.begin())-1;Geom g=geom(z,l,e-start+1);snapshot(e,&g);++horizon_queries;
          }
          gap=std::max(gap,shape.gap);n+=r-l;
          for(int s=0;s<2;++s){const auto&x=z.side[s];int maxp=s==0?shape.b:-shape.a;
           int yl=(full?x.lo:minimum(x,l,r))+offsets[s],y=maxp+offsets[s];
           int idx=full?x.high_at:__builtin_ctz(mask(x,int64_t(maxp)-1)&range);int i=start+idx,at=int(q[i].t-q[f].t),prior=std::min(lo[s],(full?x.pre:minimum(x,l,idx+1))+offsets[s]);
           if(y>peak[s]){peak[s]=y;pre[s]=prior;tm[s]=at;}
           if(y>strict_peak[s]){strict_peak[s]=y;peak_ord[s]=origin+i;strict_pre[s]=prior;strict_age[s]=at;}
           lo[s]=std::min(lo[s],yl);
           unsigned positive=mask(x,-int64_t(offsets[s]))&range,high=mask(x,20-int64_t(offsets[s]))&range;
           if(positive){auto a=crossing<true>(z,x,positive,offsets[s],l,r,trim,range);pos_count[s]+=__builtin_popcount(positive);duration[s]+=a.dt;first[s]=std::min(first[s],int(q[start+__builtin_ctz(positive)].t-q[f].t));area[s]+=double(a.weighted);len[s]=std::max(len[s],std::max(run[s]+a.prefix,a.longest));run[s]=positive==range?run[s]+a.dt:a.suffix;}
           else run[s]=0;
           if(high){auto a=crossing<false>(z,x,high,offsets[s]-20,l,r,trim,range);margin[s]+=a.dt;first20[s]=std::min(first20[s],int(q[start+__builtin_ctz(high)].t-q[f].t));ex[s]+=double(a.weighted);}
          }
          ++block_deliveries;if(!full)++partial_deliveries;j=stop;continue;
        }
        ++edge_censored;
        ++scalar_visits;
        gap=std::max(gap,q[j].t-q[j-1].t);
        const int v[2]={q[j].b-q[f].a-2,q[f].b-q[j].a-2};
        while(k<7&&age>horizons[k])snapshot(j-1);
        ++n;
        const int dt=int(std::max<int64_t>(0,std::min(h,q[j+1].t)-q[j].t));
        for(int side=0;side<2;++side){
            const int y=v[side];lo[side]=std::min(lo[side],y);
            if(y>peak[side]){peak[side]=y;pre[side]=lo[side];tm[side]=age;}
            if(y>strict_peak[side]){strict_peak[side]=y;peak_ord[side]=absolute+j-f;strict_pre[side]=lo[side];strict_age[side]=age;}
            if(y>0){++pos_count[side];duration[side]+=dt;first[side]=std::min(first[side],age);}
            if(y>20){margin[side]+=dt;first20[side]=std::min(first20[side],age);}
            run[side]=y>0?run[side]+dt:0;len[side]=std::max(len[side],run[side]);
            area[side]+=double(std::max(0,y))*dt;ex[side]+=double(std::max(0,y-20))*dt;
        }++j;
    }
    while(k<7)snapshot(j-1);
    const int valid=j>f+1&&j<int(q.size())&&std::max(gap,q[j].t-q[j-1].t)<=2000;
    w.v12[0]=valid;w.v12[1]=peak[0];w.v12[2]=peak[1];
    w.v19={valid,strict_peak[0]==INT32_MIN?-100000:strict_peak[0],strict_peak[1]==INT32_MIN?-100000:strict_peak[1],q[h1].b+q[h1].a-q[f].b-q[f].a,q[h5].b+q[h5].a-q[f].b-q[f].a};
    w.v16={valid,valid?strict_peak[0]:INT32_MIN,valid?strict_peak[1]:INT32_MIN,valid?peak_ord[0]:-1,valid?peak_ord[1]:-1};
    for(int s=0;s<2;++s){int v9[]={peak[s],duration[s],margin[s],first[s]};int v10[]={peak[s],pre[s],len[s],int(std::round(area[s]/30000)),int(std::round(ex[s]/30000)),tm[s]};int v12[]={first[s],first20[s],pre[s],p5[s],p15[s],duration[s]};std::copy_n(v9,4,w.v9.begin()+4*s);std::copy_n(v10,6,w.v10.begin()+6*s);std::copy_n(v12,6,w.v12.begin()+3+6*s);}
    if(!valid)w.v18.fill(0);else for(int s=0;s<2;s++){w.v18[12*s+6]=(first[s]==30001?31000:first[s])/31000.;w.v18[12*s+7]=(first20[s]==30001?31000:first20[s])/31000.;w.v18[12*s+8]=strict_age[s]/30000.;w.v18[12*s+9]=strict_pre[s];w.v18[12*s+10]=double(pos_count[s])/std::max(1,n);w.v18[12*s+11]=lo[s];}
    return w;
 }
 void report()const{std::fprintf(stderr,"MATURITY_BLOCKS builds=%llu hits=%llu deliveries=%llu scalar_visits=%llu build_visits=%llu mixed=%llu fixed_bytes=%zu\n",(unsigned long long)block_builds,(unsigned long long)block_hits,(unsigned long long)block_deliveries,(unsigned long long)scalar_visits,(unsigned long long)build_visits,(unsigned long long)mixed,sizeof(*this));std::fprintf(stderr,"MATURITY_THRESHOLD masks=%llu run_groups=%llu horizon_queries=%llu partial_deliveries=%llu partial_extrema=%llu edge_censored=%llu\n",(unsigned long long)threshold_masks,(unsigned long long)run_groups,(unsigned long long)horizon_queries,(unsigned long long)partial_deliveries,(unsigned long long)partial_extrema,(unsigned long long)edge_censored);}
};
