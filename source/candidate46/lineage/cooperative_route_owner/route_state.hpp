#pragma once
// The seven independent route states share an immutable 239-coordinate basis.
// No dense sparse suffix, repeated feature copy, or repeated common tree path.
// Preserve the original per-head, per-tree and per-coordinate addition order.
namespace route_state {
constexpr int cols[24]={1,2,5,6,8,9,10,12,15,17,22,23,26,27,30,38,40,45,54,72,89,104,121,138};
constexpr unsigned group_mask[3]={7,56,64};
template<class W> bool finite(const W&w){
 for(const auto&row:w)for(auto v:row)if(!std::isfinite(v))return false;
 return true;
}
template<class W> std::array<std::array<float,4>,7> project(const float*b,const W&w,const std::array<double,4>&prefix){
 std::array<std::array<double,4>,7>a;
 for(int st=0;st<7;++st)for(int j=0;j<4;++j){
  // The original accumulation starts at +0; skipped finite zero products
  // cannot change a nonzero result, and exact cancellation yields +0.
  a[st][j]=prefix[j]+double(w[239+st][j]);
 }
 for(int g=0;g<3;++g){
  for(int k=0;k<24;++k){
   const double v=b[cols[k]];
   for(int j=0;j<4;++j){
    const double product=v*w[246+24*g+k][j];
    a[3*g][j]+=product;
    if(g<2){a[3*g+1][j]+=product;a[3*g+2][j]+=product;}
   }
  }
 }
 std::array<std::array<float,4>,7>r{};
 for(int st=0;st<7;++st)for(int j=0;j<4;++j)r[st][j]=float(a[st][j]);
 return r;
}
template<class Tree> bool accumulate(const Tree&t,const float*b,double*out,unsigned mask,int node,bool guard){
 while(node>=0){
  const auto&s=t.splits[node];
  if(s.feature<239){
   const double v=b[s.feature];
   if(guard&&std::abs(v-s.threshold)<=5e-6)return false;
   node=v<=s.threshold?s.left:s.right;continue;
  }
  // A state-specific split takes at most TWO different values: one group
  // of routes has its original active coordinate; all other routes have 0.
  const int f=s.feature-239;
  const unsigned active=mask&(f<7?(1u<<f):group_mask[(f-7)/24]);
  const unsigned zero=mask^active;unsigned left=0;
  if(active){
   double v=f<7?1.:b[cols[(f-7)%24]];
   if(guard&&std::abs(v-s.threshold)<=5e-6)return false;
   if(v<=s.threshold)left|=active;
  }
  if(zero){
   if(guard&&std::abs(s.threshold)<=5e-6)return false;
   if(0.<=s.threshold)left|=zero;
  }
  const unsigned right=mask^left;
  if(left&&right){
   if(!accumulate(t,b,out,left,s.left,guard))return false;
   mask=right;node=s.right;
  }else node=left?s.left:s.right;
 }
 const double v=t.leaf[-node-1];
 while(mask){const int st=__builtin_ctz(mask);out[st]+=v;mask&=mask-1;}
 return true;
}
}
