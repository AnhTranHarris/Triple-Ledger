#pragma once
// Include inside tlevidence after Witness and the scalar reference.
// One received-only microblock carries exact neutral market path aggregates.
// A uniform threshold/horizon segment can answer either directional witness
// without revisiting its quote path. Mixed segments use original scalar logic.
struct MaturityBlocks {
 static constexpr int Block=16,Slots=75;
 struct Side {int32_t lo=INT32_MAX,hi=INT32_MIN,pre=INT32_MAX;int high_at=0;int64_t weighted=0;};
 struct Geom{int32_t b=INT32_MIN,a=INT32_MAX;int64_t gap=0;void merge(const Geom&x){b=std::max(b,x.b);a=std::min(a,x.a);gap=std::max(gap,x.gap);}};
 struct Summary {int key=-1;int64_t last=0,gap=0;int duration=0;Side side[2];std::array<Geom,Block> prefix{},suffix{};};
 std::array<Summary,Slots> directory{};
 uint64_t block_builds=0,block_hits=0,block_deliveries=0,scalar_visits=0,build_visits=0,mixed=0;
 template<class View> const Summary& block(const View&q,int j,int absolute){
  auto&z=directory[(absolute/Block)%Slots];int key=absolute/Block;if(z.key==key){++block_hits;return z;}
  z=Summary{};z.key=key;z.last=q[j+Block-1].t;++block_builds;build_visits+=Block;
  std::array<Geom,Block> leaf;for(int i=j;i<j+Block;++i){int dt=int(std::min<int64_t>(30000,q[i+1].t-q[i].t));z.duration+=dt;z.gap=std::max(z.gap,q[i].t-q[i-1].t);leaf[i-j]={q[i].b,q[i].a,q[i].t-q[i-1].t};z.prefix[i-j]=leaf[i-j];if(i>j)z.prefix[i-j].merge(z.prefix[i-j-1]);int64_t price[2]={q[i].b,-int64_t(q[i].a)};
   for(int s=0;s<2;++s){auto&x=z.side[s];int v=int(price[s]);x.lo=std::min(x.lo,v);if(v>x.hi){x.hi=v;x.high_at=i-j;x.pre=x.lo;}x.weighted+=price[s]*dt;}}
  for(int i=Block-1;i>=0;--i){z.suffix[i]=leaf[i];if(i+1<Block)z.suffix[i].merge(z.suffix[i+1]);}
  return z;
 }
 template<class View> Witness scan(const View&q,int f,int absolute){
    Witness w{};
    int peak[2]={-100000,-100000},lo[2]={},pre[2]={},len[2]={},run[2]={},tm[2]={},
        duration[2]={},margin[2]={},first[2]={30001,30001},first20[2]={30001,30001},
        p5[2]={-100000,-100000},p15[2]={-100000,-100000},
        strict_peak[2]={INT32_MIN,INT32_MIN},peak_ord[2]={-1,-1},strict_pre[2]={},strict_age[2]={},pos_count[2]={};
    double area[2]={},ex[2]={};
    const int64_t h=q[f].t+30000;int j=f+1;int64_t gap=0;const int origin=absolute-f;
    int h1=f,h5=f,n=0,k=0;const int horizons[]={1000,3000,5000,10000,20000,30000};
    const int offsets[2]={-q[f].a-2,q[f].b-2};
    auto snapshot=[&](){for(int s=0;s<2;s++)w.v18[12*s+k]=strict_peak[s]==INT32_MIN?float(q[f].b-q[f].a-2):float(strict_peak[s]);++k;};
    for(;j<int(q.size())&&q[j].t<=h;){
        const int age=int(q[j].t-q[f].t);
        // All timestamps must be inside one stratum. The successor of the
        // block is received and within horizon, so duration needs no clipping.
        if((origin+j)%Block==0&&j+Block<int(q.size())&&q[j+Block].t<=h){
         int lastage=int(q[j+Block-1].t-q[f].t);bool same=true;
         for(int t:{1000,3000,5000,10000,15000,20000})if(age<=t&&lastage>t){same=false;break;}
         if(same){const auto&z=block(q,j,origin+j);bool exact=true;
          int yl[2],yh[2];for(int s=0;s<2;++s){yl[s]=z.side[s].lo+offsets[s];yh[s]=z.side[s].hi+offsets[s];if((yl[s]<=0&&yh[s]>0)||(yl[s]<=20&&yh[s]>20))exact=false;}
          if(exact){while(k<6&&age>horizons[k])snapshot();gap=std::max(gap,z.gap);if(lastage<=1000)h1=j+Block-1;if(lastage<=5000)h5=j+Block-1;n+=Block;
           for(int s=0;s<2;++s){const auto&x=z.side[s];int y=yh[s],i=j+x.high_at,at=int(q[i].t-q[f].t),prior=std::min(lo[s],x.pre+offsets[s]);
            if(y>peak[s]){peak[s]=y;pre[s]=prior;tm[s]=at;}
            if(y>strict_peak[s]){strict_peak[s]=y;peak_ord[s]=origin+i;strict_pre[s]=prior;strict_age[s]=at;}
            lo[s]=std::min(lo[s],yl[s]);int dt=z.duration;
            int64_t weighted=x.weighted+int64_t(offsets[s])*dt;
            if(yl[s]>0){pos_count[s]+=Block;duration[s]+=dt;first[s]=std::min(first[s],age);run[s]+=dt;len[s]=std::max(len[s],run[s]);area[s]+=double(weighted);}else run[s]=0;
            if(yl[s]>20){margin[s]+=dt;first20[s]=std::min(first20[s],age);ex[s]+=double(weighted-20LL*dt);}
            if(lastage<=5000)p5[s]=std::max(p5[s],y);if(lastage<=15000)p15[s]=std::max(p15[s],y);
           }++block_deliveries;j+=Block;continue;
          }++mixed;
         }
        }
        ++scalar_visits;
        gap=std::max(gap,q[j].t-q[j-1].t);
        const int v[2]={q[j].b-q[f].a-2,q[f].b-q[j].a-2};
        while(k<6&&age>horizons[k])snapshot();
        if(age<=1000)h1=j;if(age<=5000)h5=j;++n;
        const int dt=int(std::max<int64_t>(0,std::min(h,q[j+1].t)-q[j].t));
        for(int side=0;side<2;++side){
            const int y=v[side];lo[side]=std::min(lo[side],y);
            if(y>peak[side]){peak[side]=y;pre[side]=lo[side];tm[side]=age;}
            if(y>strict_peak[side]){strict_peak[side]=y;peak_ord[side]=absolute+j-f;strict_pre[side]=lo[side];strict_age[side]=age;}
            if(y>0){++pos_count[side];duration[side]+=dt;first[side]=std::min(first[side],age);}
            if(y>20){margin[side]+=dt;first20[side]=std::min(first20[side],age);}
            if(age<=5000)p5[side]=std::max(p5[side],y);
            if(age<=15000)p15[side]=std::max(p15[side],y);
            run[side]=y>0?run[side]+dt:0;len[side]=std::max(len[side],run[side]);
            area[side]+=double(std::max(0,y))*dt;ex[side]+=double(std::max(0,y-20))*dt;
        }++j;
    }
    while(k<6)snapshot();
    const int valid=j>f+1&&j<int(q.size())&&std::max(gap,q[j].t-q[j-1].t)<=2000;
    w.v12[0]=valid;w.v12[1]=peak[0];w.v12[2]=peak[1];
    w.v19={valid,strict_peak[0]==INT32_MIN?-100000:strict_peak[0],strict_peak[1]==INT32_MIN?-100000:strict_peak[1],q[h1].b+q[h1].a-q[f].b-q[f].a,q[h5].b+q[h5].a-q[f].b-q[f].a};
    w.v16={valid,valid?strict_peak[0]:INT32_MIN,valid?strict_peak[1]:INT32_MIN,valid?peak_ord[0]:-1,valid?peak_ord[1]:-1};
    for(int s=0;s<2;++s){int v9[]={peak[s],duration[s],margin[s],first[s]};int v10[]={peak[s],pre[s],len[s],int(std::round(area[s]/30000)),int(std::round(ex[s]/30000)),tm[s]};int v12[]={first[s],first20[s],pre[s],p5[s],p15[s],duration[s]};std::copy_n(v9,4,w.v9.begin()+4*s);std::copy_n(v10,6,w.v10.begin()+6*s);std::copy_n(v12,6,w.v12.begin()+3+6*s);}
    if(!valid)w.v18.fill(0);else for(int s=0;s<2;s++){w.v18[12*s+6]=(first[s]==30001?31000:first[s])/31000.;w.v18[12*s+7]=(first20[s]==30001?31000:first20[s])/31000.;w.v18[12*s+8]=strict_age[s]/30000.;w.v18[12*s+9]=strict_pre[s];w.v18[12*s+10]=double(pos_count[s])/std::max(1,n);w.v18[12*s+11]=lo[s];}
    return w;
 }
 void report()const{std::fprintf(stderr,"MATURITY_BLOCKS builds=%llu hits=%llu deliveries=%llu scalar_visits=%llu build_visits=%llu mixed=%llu fixed_bytes=%zu\n",(unsigned long long)block_builds,(unsigned long long)block_hits,(unsigned long long)block_deliveries,(unsigned long long)scalar_visits,(unsigned long long)build_visits,(unsigned long long)mixed,sizeof(*this));}
};
