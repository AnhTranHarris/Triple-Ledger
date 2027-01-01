#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>
// Compact exact immutable numeric forests. Unsupported objectives, categorical
// or explicit missing types, average_output and linear leaves stay in LightGBM.
// No refitting, approximate tree, threshold quantization or reassociated sum.
namespace tl_structural {
template<class T> struct Forest {
 struct Node {T threshold;int32_t feature,left,right;};
 struct Tree {std::vector<int> feature,left,right,types;std::vector<double> threshold,leaf;bool linear=false;};
 std::vector<Node> nodes;std::vector<int> roots;std::vector<double> leaves;bool binary=false,ready=false;int features=0;
 template<class V>static std::vector<V> parse(const std::string&s){std::istringstream in(s);std::vector<V> v;V a;while(in>>a)v.push_back(a);return v;}
 bool bind(std::istream& in,int width){
  Forest fresh;fresh.features=width;std::string line;Tree tree;bool active=false,objective=false,ended=false;
  auto flush=[&](){if(!active)return true;size_t n=tree.feature.size();if(tree.linear||n!=tree.threshold.size()||n!=tree.left.size()||n!=tree.right.size()||n!=tree.types.size()||tree.leaf.size()!=n+1)return false;
   int base=int(fresh.nodes.size()),lb=int(fresh.leaves.size());fresh.roots.push_back(n?base:-lb-1);
   for(size_t k=0;k<n;k++){if(tree.feature[k]<0||tree.feature[k]>=width||tree.types[k]!=2||!std::isfinite(tree.threshold[k]))return false;
    int a=tree.left[k],b=tree.right[k];if(a>=int(n)||a< -int(n+1)||b>=int(n)||b< -int(n+1))return false;
    T th=T(tree.threshold[k]);if constexpr(sizeof(T)==4){if(double(th)>tree.threshold[k])th=std::nextafter(th,-std::numeric_limits<T>::infinity());}
    fresh.nodes.push_back({th,tree.feature[k],a<0?a-lb:a+base,b<0?b-lb:b+base});}
   for(auto x:tree.leaf)if(!std::isfinite(x))return false;fresh.leaves.insert(fresh.leaves.end(),tree.leaf.begin(),tree.leaf.end());tree={};return true;};
  while(std::getline(in,line)){
   if(line=="end of trees"){if(!flush())return false;ended=true;break;}
   if(line=="average_output")return false;
   if(line.rfind("objective=",0)==0){auto s=line.substr(10);fresh.binary=s=="binary sigmoid:1";objective=fresh.binary||s=="regression";if(!objective)return false;}
   if(line.rfind("num_class=",0)==0&&line!="num_class=1")return false;
   if(line.rfind("num_tree_per_iteration=",0)==0&&line!="num_tree_per_iteration=1")return false;
   if(line.rfind("Tree=",0)==0){if(!flush())return false;active=true;continue;}
   if(!active)continue;auto k=line.find('=');if(k==std::string::npos)continue;auto a=line.substr(0,k),b=line.substr(k+1);
   if(a=="split_feature")tree.feature=parse<int>(b);else if(a=="threshold")tree.threshold=parse<double>(b);else if(a=="left_child")tree.left=parse<int>(b);else if(a=="right_child")tree.right=parse<int>(b);else if(a=="leaf_value")tree.leaf=parse<double>(b);else if(a=="decision_type")tree.types=parse<int>(b);else if(a=="is_linear"&&b!="0")tree.linear=true;
  }
  if(!ended||!objective||fresh.roots.empty())return false;fresh.ready=true;*this=std::move(fresh);return true;
 }
 bool bind_file(const std::string&p,int width){std::ifstream in(p);return in&&bind(in,width);}
 // decision_type=2 uses missing type None. LightGBM transforms NaN to 0;
 // route nonfinite input to original library instead of assuming behavior.
 bool finite(const T*x)const {for(int k=0;k<features;k++)if(!std::isfinite(x[k]))return false;return true;}
 inline int step(int i,const T*x)const{auto&v=nodes[i];return x[v.feature]<=v.threshold?v.left:v.right;}
 double eval(const T*x)const{
  double v=0;size_t k=0;for(;k+4<=roots.size();k+=4){int a=roots[k],b=roots[k+1],c=roots[k+2],d=roots[k+3];while(a>=0||b>=0||c>=0||d>=0){if(a>=0)a=step(a,x);if(b>=0)b=step(b,x);if(c>=0)c=step(c,x);if(d>=0)d=step(d,x);}v+=leaves[-a-1];v+=leaves[-b-1];v+=leaves[-c-1];v+=leaves[-d-1];}for(;k<roots.size();k++){int a=roots[k];while(a>=0)a=step(a,x);v+=leaves[-a-1];}return binary?1/(1+std::exp(-v)):v;
 }
 size_t bytes()const{return nodes.capacity()*sizeof(Node)+roots.capacity()*sizeof(int)+leaves.capacity()*sizeof(double);}
};
}
