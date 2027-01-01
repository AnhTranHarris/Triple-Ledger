#define TL_PRODUCTION_OWNER
#include "../reciprocal/directional.cpp"
#include <random>
#include <cstring>
int main(int argc,char**argv){
 if(argc!=2)return 2;Additive bank(argv[1]);std::mt19937 gen(20261224);std::uniform_real_distribution<float>u(-20,20);
 uint64_t count=0;double checksum=0;std::array<Frame,1000> frames{};for(auto&f:frames){f.sources=gen()%((1<<22)-1);f.primary=gen()%2;for(auto&x:f.x)x=u(gen);}
 for(auto&f:frames){auto g=f;auto a=bank.predict(f),b=bank.predict_active(g);for(int k:{0,1,2,3,4,7,8,9,10,11,12,15}){if(memcmp(&a[k],&b[k],sizeof(double)))throw runtime_error("active score discrepancy");++count;}if(memcmp(f.x.data(),g.x.data(),sizeof(f.x)))throw runtime_error("transformed frame mismatch");checksum+=b[0];}
 std::cout<<"active_score_coordinates="<<count<<" frames="<<frames.size()<<" checksum="<<checksum<<" bit_exact=true\n";
}
