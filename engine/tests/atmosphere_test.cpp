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
    // No near fog in the clear tier, monotonic movement toward the
    // common sky horizon, and restrained dark-surface haze.
    const std::array<float,3> dark{.08f,.18f,.10f},bright{.93f,.86f,.72f},horizon{.65f,.765f,.82f};
    for(const auto color:{dark,bright}){
        for(float z:{-1.f,0.f,1.f,3.f})assert(aerialColor(color,z,2)==color);
        auto prior=color;
        for(unsigned z=4;z<=180;z++){
            const auto current=aerialColor(color,float(z),2);
            for(unsigned c=0;c<3;c++){
                assert(std::isfinite(current[c])&&current[c]>=std::min(color[c],horizon[c])-.00001f&&current[c]<=std::max(color[c],horizon[c])+.00001f);
                assert(std::abs(current[c]-horizon[c])<=std::abs(prior[c]-horizon[c])+.00001f);
            }
            prior=current;
        }
    }
    for(float z:{5.f,10.f,20.f})for(unsigned c=0;c<3;c++)
        assert(aerialColor(dark,z,2)[c]<aerialColor(dark,z,1)[c]);
    const auto remote=aerialColor(dark,180.f,2);
    for(unsigned c=0;c<3;c++)assert(std::abs(remote[c]-horizon[c])<.06f);
    std::cout<<"Deterministic, periodic cloud fields and bounded aerial response passed\n";
}
