#pragma once
// Model-bound exact scalar transform memo. Cached values are mathematical
// identities, not timestamped evidence or trading records. Each coordinate is
// keyed by its complete IEEE-754 input, the immutable model generation is
// bound by the owning head. Never reuse a score or suppress an opportunity.
struct TransformCache {
 std::array<uint32_t,216> bits{};
 std::array<float,216> z{},u{},square{};
 std::array<bool,216> valid{};
 void reset(){valid.fill(false);}
 void eval(const float*x,int n,const std::vector<float>&mu,const std::vector<float>&sd,float clip,float*out,float*bounded,float*sq=nullptr){
  for(int j=0;j<n;j++){
   uint32_t key;std::memcpy(&key,x+j,sizeof(key));
   if(!valid[j]||bits[j]!=key){bits[j]=key;valid[j]=true;z[j]=std::clamp((x[j]-mu[j])/sd[j],-clip,clip);u[j]=tanhf(z[j]);square[j]=u[j]*u[j];}
   out[j]=z[j];bounded[j]=u[j];if(sq)sq[j]=square[j];
  }
 }
};
