from pathlib import Path
import sys
p=Path(sys.argv[1])/'lineage/chronological_prefix_owner/prefix.hpp'
s=p.read_text()
def sub(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
sub('struct RankBlock {int64_t ordinal=-1;array<int32_t,B> b{},a{};};\n static constexpr int RN=64;\n array<RankBlock,RN> rank_index{};',
'''// Non-overlapping blocks at each level; sorted bid/ask counts are
 // materialized only when the exact range straddles the current threshold.
 // Every level has 1024 slots of rank values total, never an unbounded cache.
 static constexpr int RN=64,RL=5;
 struct RankLevel{array<int64_t,RN> ordinal{};array<int32_t,RN*B> b{},a{};};
 array<RankLevel,RL> rank_index{};''')
sub('for(auto&b:rank_index)b.ordinal=-1;','for(auto&b:rank_index)b.ordinal.fill(-1);')
a=s.index(' // Exact rank from one lazily built');b=s.index(' bool safe(',a)
s=s[:a]+''' // Build a received rank summary by merging already ordered children.
 // Unlike the old fixed 16-row loop, a long aligned span uses its largest
 // exact block. Both directional counts, all threshold ties and independent
 // V9 windows are preserved. No raw quotes are kept here.
 void rank_build(int64_t l,int level){
  int len=B<<level;int64_t ordinal=l/len;int slot=int(ordinal% (RN>>level));
  auto&z=rank_index[level];if(z.ordinal[slot]==ordinal)return;
  int off=slot*len;
  if(level==0){for(int k=0;k<B;k++){auto q=data[l+k];z.b[off+k]=q.b;z.a[off+k]=q.a;}sort(z.b.begin()+off,z.b.begin()+off+B);sort(z.a.begin()+off,z.a.begin()+off+B);rank_build_visits+=B;}
  else{
   int h=len/2;rank_build(l,level-1);rank_build(l+h,level-1);
   auto&c=rank_index[level-1];int a=int((l/h)%(RN>>(level-1)))*h,b=int(((l+h)/h)%(RN>>(level-1)))*h;
   merge(c.b.begin()+a,c.b.begin()+a+h,c.b.begin()+b,c.b.begin()+b+h,z.b.begin()+off);
   merge(c.a.begin()+a,c.a.begin()+a+h,c.a.begin()+b,c.a.begin()+b+h,z.a.begin()+off);
  }
  z.ordinal[slot]=ordinal;++rank_builds;
 }
 void rank(int64_t l,int64_t r,Q cur,int& bc,int& ac){
  auto visit=[&](int64_t i){bc+=data[i].b>=cur.b;ac+=data[i].a<=cur.a;++rank_visits;};
  while(l<r&&l%B)visit(l++);
  while(l+B<=r){
   int k=0;while(k+1<RL&&l%(B<<(k+1))==0&&l+(B<<(k+1))<=r)++k;
   int len=B<<k;auto e=block[k][((l+len)/B-1)%NB];bool bfull=data[e.bl].b>=cur.b,bnone=data[e.bh].b<cur.b;bool afull=data[e.ah].a<=cur.a,anone=data[e.al].a>cur.a;
   bc+=bfull?len:0;ac+=afull?len:0;++rank_blocks;
   if((!bfull&&!bnone)||(!afull&&!anone)){
    rank_build(l,k);auto&z=rank_index[k];int off=int((l/len)%(RN>>k))*len;
    if(!bfull&&!bnone)bc+=z.b.begin()+off+len-lower_bound(z.b.begin()+off,z.b.begin()+off+len,cur.b);
    if(!afull&&!anone)ac+=upper_bound(z.a.begin()+off,z.a.begin()+off+len,cur.a)-(z.a.begin()+off);++rank_summary_queries;
   }l+=len;
  }while(l<r)visit(l++);
 }
'''+s[b:]
p.write_text(s)
