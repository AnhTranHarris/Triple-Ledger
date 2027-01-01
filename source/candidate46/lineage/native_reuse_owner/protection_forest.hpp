#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>
// Exact numeric leaf-index and multiclass LightGBM representation.
// Float thresholds are floored to the greatest representable float <= the
// original double split. The original tree and class accumulation order is
// preserved; unsupported templates refuse compilation, never approximate.
namespace tl_reuse {
struct ProtectionForest {
 struct Node{float threshold;int32_t feature,left,right;};
 struct Root{int node,leaf_base;};
 struct Tree{std::vector<int> feature,left,right,type;std::vector<double> threshold,leaf;bool linear=false;};
 std::vector<Node> nodes;std::vector<Root> roots;std::vector<double> leaves;
 int width=0,classes=0;bool leaf_mode=false,ready=false;
 template<class V>static std::vector<V> parse(const std::string&s){std::istringstream in(s);std::vector<V> v;V a;while(in>>a)v.push_back(a);return v;}
 bool bind(const std::string&path,int features,int output,bool indices){
  std::ifstream in(path);if(!in)return false;
  ProtectionForest z;z.width=features;z.leaf_mode=indices;
  Tree tr;bool active=false,ended=false,obj=false;int tree_per=-1;
  auto flush=[&]()->bool{
   if(!active)return true;size_t n=tr.feature.size();
   if(tr.linear||n!=tr.threshold.size()||n!=tr.left.size()||n!=tr.right.size()||n!=tr.type.size()||tr.leaf.size()!=n+1)return false;
   int base=int(z.nodes.size()),lb=int(z.leaves.size());
   z.roots.push_back({n?base:-lb-1,lb});
   for(size_t k=0;k<n;++k){
    int a=tr.left[k],b=tr.right[k];
    if(tr.feature[k]<0||tr.feature[k]>=features||tr.type[k]!=2||!std::isfinite(tr.threshold[k])||
     a>=int(n)||a< -int(n+1)||b>=int(n)||b< -int(n+1))return false;
    float th=float(tr.threshold[k]);if(double(th)>tr.threshold[k])th=std::nextafter(th,-std::numeric_limits<float>::infinity());
    z.nodes.push_back({th,tr.feature[k],a<0?a-lb:a+base,b<0?b-lb:b+base});
   }
   for(double x:tr.leaf)if(!std::isfinite(x))return false;
   z.leaves.insert(z.leaves.end(),tr.leaf.begin(),tr.leaf.end());tr={};return true;
  };
  std::string line;
  while(std::getline(in,line)){
   if(line=="end of trees"){if(!flush())return false;ended=true;break;}
   if(line=="average_output")return false;
   if(line.rfind("num_class=",0)==0)z.classes=std::stoi(line.substr(10));
   if(line.rfind("num_tree_per_iteration=",0)==0)tree_per=std::stoi(line.substr(23));
   if(line.rfind("objective=",0)==0){auto v=line.substr(10);obj=indices?(v=="regression"||v=="binary sigmoid:1"||v.rfind("multiclass num_class:",0)==0):v=="multiclass num_class:"+std::to_string(output);}
   if(line.rfind("Tree=",0)==0){if(!flush())return false;active=true;continue;}
   if(!active)continue;auto k=line.find('=');if(k==std::string::npos)continue;auto a=line.substr(0,k),b=line.substr(k+1);
   if(a=="split_feature")tr.feature=parse<int>(b);else if(a=="threshold")tr.threshold=parse<double>(b);
   else if(a=="left_child")tr.left=parse<int>(b);else if(a=="right_child")tr.right=parse<int>(b);
   else if(a=="leaf_value")tr.leaf=parse<double>(b);else if(a=="decision_type")tr.type=parse<int>(b);
   else if(a=="is_linear"&&b!="0")tr.linear=true;
  }
  if(!ended||!obj||z.classes<1||tree_per!=z.classes||z.roots.empty()||z.roots.size()%z.classes||
      (indices?int(z.roots.size())!=output:z.classes!=output||output<2))return false;
  z.ready=true;*this=std::move(z);return true;
 }
 bool finite(const float*x)const{for(int k=0;k<width;++k)if(!std::isfinite(x[k]))return false;return true;}
 inline int step(int i,const float*x)const{auto&n=nodes[i];float v=x[n.feature];if(std::abs(v)<=1e-35f)v=0.0f;return v<=n.threshold?n.left:n.right;}
 inline int leaf(int i,const float*x)const{while(i>=0)i=step(i,x);return -i-1;}
 void evaluate(const float*x,double*out)const{
  if(leaf_mode){
   size_t k=0;for(;k+4<=roots.size();k+=4){
    int a=roots[k].node,b=roots[k+1].node,c=roots[k+2].node,d=roots[k+3].node;
    while(a>=0||b>=0||c>=0||d>=0){if(a>=0)a=step(a,x);if(b>=0)b=step(b,x);if(c>=0)c=step(c,x);if(d>=0)d=step(d,x);}
    out[k]=-a-1-roots[k].leaf_base;out[k+1]=-b-1-roots[k+1].leaf_base;out[k+2]=-c-1-roots[k+2].leaf_base;out[k+3]=-d-1-roots[k+3].leaf_base;
   }
   for(;k<roots.size();++k)out[k]=leaf(roots[k].node,x)-roots[k].leaf_base;
   return;
  }
  std::fill_n(out,classes,0.0);
  // Interleave independent classes and keep each class's sum in tree order.
  for(size_t k=0;k<roots.size();k+=classes)
   for(int c=0;c<classes;++c)out[c]+=leaves[leaf(roots[k+c].node,x)];
  double mx=*std::max_element(out,out+classes),sum=0.0;
  for(int c=0;c<classes;++c){out[c]=std::exp(out[c]-mx);sum+=out[c];}
  for(int c=0;c<classes;++c)out[c]/=sum;
 }
 size_t bytes()const{return nodes.capacity()*sizeof(Node)+roots.capacity()*sizeof(Root)+leaves.capacity()*sizeof(double);}
};
}
