#include "../client/atmosphere.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace aincrad_render;
int main(){
    const auto a=makeCloudTexture(),b=makeCloudTexture();
    assert(a==b&&a.size()==std::size_t(cloudTextureSize)*cloudTextureSize*4);
    std::array<int,3> lo{255,255,255},hi{};
    std::array<unsigned,3> land{};
    for(std::size_t i=0;i<a.size();i+=4){
        for(unsigned c=0;c<3;c++){
            lo[c]=std::min(lo[c],int(a[i+c]));hi[c]=std::max(hi[c],int(a[i+c]));
            if(a[i+c]>145)++land[c];
        }
        assert(a[i+3]==255);
    }
    for(unsigned c=0;c<3;c++){
        assert(hi[c]-lo[c]>80);
        assert(land[c]>1000&&land[c]<a.size()/8);
    }
    for(int y=0;y<19;y++)for(int x=0;x<19;x++){
        const float u=(x+.21f)/19,v=(y+.61f)/19;
        const auto q=cloudFields(u,v),r=cloudFields(u+1,v-1);
        for(unsigned c=0;c<3;c++)assert(std::abs(q[c]-r[c])<.0001f&&q[c]>=0&&q[c]<=1);
    }
    std::cout<<"Deterministic, periodic and varied cloud fields passed\n";
}
