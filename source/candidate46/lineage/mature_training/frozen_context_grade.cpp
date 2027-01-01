#include <sstream>
// External frozen-anchor profit-authority diagnostic only. No teacher outcomes
// are passed to the decision function. Actual sequential replay remains separate.
#include "../reciprocal/clean_geometry.hpp"
#include "../native_trailing/shared_hft.hpp"
#include "../native_lifecycle/profit_cooperation.hpp"
#include <iostream>
using namespace std;
int main(int argc,char**argv){
 if(argc!=5)return 2;
 const int offset=stoi(argv[2]),n=stoi(argv[3]);vector<Q>q(n);ifstream in(argv[1],ios::binary);
 in.seekg(int64_t(offset)*sizeof(Q));if(!in.read((char*)q.data(),n*sizeof(Q)))return 3;
 int f,s;float anchor;string line;
 while(getline(cin,line)){
  if(line.empty())continue;std::istringstream in(line);if(!(in>>f>>s>>anchor))return 8;
  int64_t expiry=-1;float ctx[8]{};if(in>>expiry){for(float&v:ctx)if(!(in>>v))return 9;}
  if(f<1||f>=n||s<0||s>1)return 4;
  UniqueHft h(q.data(),argv[4],"/dev/null",nullptr,9);
  for(int j=0;j<=f;j++)h.advance(j,-1,-1,-1);
  int ex=-1,req=-1;const int64_t hard=tl_profit::deadline(q.data(),f),cap=q[f].t+30000;
  for(int j=f+1;j<n;j++){
   // Market timer: execute only against a subsequently received quote.
   if(q[j].t>hard){ex=j;break;}
   h.advance(j,f,s,2*f+s,anchor,ctx,expiry);
   if(!(h.delivery_mask()&1))continue;
   HftMenu a{},b{};int z=UniqueHft::select(&h,7,2*f+s,f,s,j,&a);
   if(z<0)return 5;if(!z)continue;
   int k=UniqueHft::select(&h,9,2*f+s,f,s,j,&b);if(k<0)return 6;
   auto v=tl_profit::cooperate(a.native_anchor,a.native_ref,a.native_immediate,a.native_continuation,b.native_ref,b.native_immediate,b.native_continuation,k>0,a.native_stop,b.native_stop,a.native_stop_ready>0&&b.native_stop_ready>0);
   int mark=hftgeom::cash(q.data(),f,j,s);
   if(tl_profit::advice(v,mark*.01f,q[j].t-q[f].t,true,2)==2){req=j;ex=j+1;break;}
  }
  if(ex<0||ex>=n)return 7;
  cout<<f<<' '<<s<<' '<<ex<<' '<<q[ex].t-q[f].t<<' '<<hftgeom::cash(q.data(),f,ex,s)<<' '<<req<<' '<<(q[ex].t<=cap)<<'\n';
 }
}
