#include "../client/material.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>

using namespace aincrad_render;
int main(){
    const auto texture=makeMaterialTexture(),copy=makeMaterialTexture();
    assert(texture==copy);
    assert(texture.size()==std::size_t(materialTextureSize)*materialTextureSize*4);
    std::array<int,4> lo{255,255,255,255},hi{};
    for(std::size_t i=0;i<texture.size();i++){
        lo[i%4]=std::min(lo[i%4],int(texture[i]));
        hi[i%4]=std::max(hi[i%4],int(texture[i]));
    }
    for(unsigned i=0;i<4;i++)assert(hi[i]-lo[i]>30);
    for(int y=0;y<12;y++)for(int x=0;x<12;x++){
        const float u=(x+.23f)/12,v=(y+.37f)/12;
        const auto a=materialTexel(u,v),b=materialTexel(u+1,v),c=materialTexel(u,v-1);
        for(unsigned i=0;i<4;i++){
            assert(std::abs(a[i]-b[i])<.0001f);
            assert(std::abs(a[i]-c[i])<.0001f);
            assert(a[i]>=0&&a[i]<=1);
        }
    }
    assert(mapping(Surface::Steel).roughness<mapping(Surface::Grass).roughness);
    assert(mapping(Surface::Cloth).repeats>mapping(Surface::Masonry).repeats);
    std::cout<<"Material generation and periodicity tests passed\n";
}
