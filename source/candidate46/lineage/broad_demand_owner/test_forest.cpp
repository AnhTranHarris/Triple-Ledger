#include "clean_geometry.hpp"
#include "inherited_r123.hpp"
#include <random>
#include <cstring>
#include <chrono>
uint64_t digest=14695981039346656037ULL;
void hash_bytes(const void*p,size_t n){auto*b=(const unsigned char*)p;while(n--){digest^=*b++;digest*=1099511628211ULL;}}
int main(int argc,char**argv){if(argc!=3)return 2;Tape tape(argv[1]);R123Geometry g;vector<array<float,228>>x;std::mt19937 rng(17);for(int i=0;i<90000;i++){g.advance(tape.q[5015135+i]);if(i%7==0)x.push_back(g.feature());}auto real=x.size();
 for(int j=0;j<3000;j++){auto a=x[j%real];for(int k=0;k<228;k+=17)a[k]=j%3==0?numeric_limits<float>::quiet_NaN():j%3==1?numeric_limits<float>::infinity():-numeric_limits<float>::infinity();x.push_back(a);}
 // Exact identity of every individual model output, including boundary cases
 // at every original split and the two adjacent representable floats.
 InheritedBank b(argv[2]);size_t tested=0;
 #ifdef PACKED_CANDIDATE
 size_t cb=0,wb=0;for(auto&a:b.m)for(auto&v:a)for(auto&h:v){cb+=h.compact.size()*sizeof(LegacyBooster::Packed);wb+=h.nodes.size()*sizeof(LegacyBooster::Node);}
 cout<<"compact_node_bytes="<<cb<<" wide_node_bytes="<<wb<<"\n";
 #endif
 uint64_t boundary=0;
 for(int group=0;group<3;group++)for(int side=0;side<2;side++)for(int kind=0;kind<2;kind++){
  string path=string(argv[2])+(group<2?"/r"+to_string(group+1)+"_"+to_string(side)+(kind?"_peak.txt":"_prob.txt"):"/r3_"+to_string(side)+"_"+to_string(kind)+"_execution.txt");
  ifstream in(path);string line;vector<int> features;vector<double> thresholds;
  while(getline(in,line)){if(line.rfind("split_feature=",0)==0){auto z=LegacyBooster::vals<int>(line.substr(14));features.insert(features.end(),z.begin(),z.end());}if(line.rfind("threshold=",0)==0){auto z=LegacyBooster::vals<double>(line.substr(10));thresholds.insert(thresholds.end(),z.begin(),z.end());}}
  if(features.size()!=thresholds.size())return 5;
  for(size_t node=0;node<features.size();node++){array<float,228> a{};float t=float(thresholds[node]);for(float probe:{t,nextafter(t,-numeric_limits<float>::infinity()),nextafter(t,numeric_limits<float>::infinity()),numeric_limits<float>::quiet_NaN(),numeric_limits<float>::infinity(),-numeric_limits<float>::infinity()}){a[features[node]]=probe;int v=b.m[group][side][kind].advance(node,a.data());hash_bytes(&v,sizeof v);++boundary;}}
 }
 cout<<"BOUNDARY checks="<<boundary<<" digest="<<digest<<"\n";
 auto start=chrono::steady_clock::now();
 for(int k=0;k<3;k++)for(auto&a:x){auto y=b.predict(a.data());hash_bytes(y.data(),sizeof y);++tested;}
 double sec=chrono::duration<double>(chrono::steady_clock::now()-start).count();
 cout<<"FOREST queries="<<tested<<" digest="<<digest<<" seconds="<<sec<<"\n";
}
