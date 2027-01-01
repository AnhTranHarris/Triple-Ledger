#include "forest.hpp"
#include <cassert>
#include <iostream>
#include <iomanip>
#include <random>
using namespace tl_structural;
int main(){
 std::mt19937 rng(952);unsigned n=0;
 for(int j=0;j<10000;++j){
  float x=(int(rng()%100000)-50000)/997.0f;float upper=std::nextafter(x,std::numeric_limits<float>::infinity());
  double fraction=double(rng()%1025)/1024;double threshold=double(x)+(double(upper)-x)*fraction;
  std::ostringstream s;s<<std::setprecision(17)<<"num_class=1\nobjective=regression\nnum_tree_per_iteration=1\nTree=0\nsplit_feature=0\nthreshold="<<threshold<<"\nleft_child=-1\nright_child=-2\nleaf_value=3.25 -8.75\ndecision_type=2\nis_linear=0\nend of trees\n";std::istringstream in(s.str());
  Forest<float> f;assert(f.bind(in,1));
  for(float y:{std::nextafter(x,-std::numeric_limits<float>::infinity()),x,upper,std::nextafter(upper,std::numeric_limits<float>::infinity())}){assert(f.eval(&y)==(double(y)<=threshold?3.25:-8.75));++n;}
  float nan=std::numeric_limits<float>::quiet_NaN();assert(!f.finite(&nan));
 }
 std::cout<<"FOREST exact_threshold_checks="<<n<<"\n";
}
