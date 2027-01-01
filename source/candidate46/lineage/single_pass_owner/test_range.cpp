#include <cstdint>
#include <vector>
#include <fstream>
#include <random>
#include <iostream>
struct Q{int64_t t;int32_t b,a;};
#include "../frontier_constraints/recovery_source/range_path.hpp"
#include "range_path_reference.hpp"
int main(int argc,char**argv){std::ifstream in(argv[1],std::ios::binary);in.seekg(5015135LL*16);std::vector<Q>q(450000);if(!in.read((char*)q.data(),q.size()*16))return 3;std::mt19937 g(129);tl_range_ref::Owner a;tl_range_path::Owner b;tlevidence::MaturityBlocks m;uint64_t fields=0;for(int j=1;j<(int)q.size();j+=1+g()%5){int f=std::max(0,j-int(g()%500));if(a.path(q.data(),j,f)!=b.path(q.data(),j,f,&m)){std::cerr<<"mismatch "<<j<<" "<<f;return 4;}fields+=12;}std::cout<<"exact_fields="<<fields<<" original_raw_reads="<<a.raw_visits<<" new_edge_raw_reads="<<b.raw_visits<<" new_shared_block_raw_reads="<<m.build_visits<<" shared_deliveries="<<b.shared_blocks<<"\n";}
