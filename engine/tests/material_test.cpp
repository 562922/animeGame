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
    assert(mapping(Surface::Fur).roughness>mapping(Surface::Leather).roughness);
    assert(mapping(Surface::CutStone).roughness>mapping(Surface::Masonry).roughness);
    assert(mapping(Surface::WovenCloth).roughness>mapping(Surface::Cloth).roughness);
    assert(mapping(Surface::ForgedSteel).roughness>mapping(Surface::Steel).roughness);
    assert(mapping(Surface::TannedLeather).roughness>mapping(Surface::Leather).roughness);
    assert(mapping(Surface::HumanSkin).roughness==mapping(Surface::Skin).roughness);
    assert(mapping(Surface::HumanSkin).repeats==mapping(Surface::Skin).repeats);
    for(float repeat:{mapping(Surface::WovenCloth).repeats*2.f,mapping(Surface::ForgedSteel).repeats*2.f,mapping(Surface::TannedLeather).repeats*1.5f})
        assert(repeat==std::floor(repeat));
    const float furPeriod=mapping(Surface::Fur).repeats*2.f;
    assert(furPeriod==std::floor(furPeriod));
    for(float u:{.01f,.27f,.89f})for(float v:{.11f,.56f,.97f})
        assert(std::abs(materialTexel(u,v)[3]-materialTexel(u+furPeriod,v)[3])<.0001f);
    const auto height=makeMaterialHeights();
    const auto relief=makeReliefTextures(height);
    assert(relief==makeReliefTextures(makeMaterialHeights()));
    const auto flat=makeReliefTextures(HeightField(height.size(),{.03f,.02f,.01f,.04f}));
    for(auto& t:flat)assert(std::all_of(t.begin(),t.end(),[](auto v){return v==128;}));
    assert(makeReliefTextures({})[0].empty());
    for(const auto& tile:relief){
        assert(tile.size()==std::size_t(materialTextureSize)*materialTextureSize*4);
        for(unsigned c=0;c<4;c++){
            int mn=255,mx=0;double sum=0;
            for(std::size_t i=c;i<tile.size();i+=4){mn=std::min(mn,int(tile[i]));mx=std::max(mx,int(tile[i]));sum+=tile[i]-128;}
            assert(mn<118&&mx>138);
            assert(std::abs(sum/(tile.size()/4))<2.0);
        }
    }
    // Check the wrapping central difference on both sides of the tile.
    constexpr int n=materialTextureSize;
    HeightField synthetic(std::size_t(n)*n);
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        const float v=.05f*std::sin(6.2831853f*x/n);
        synthetic[std::size_t(y)*n+x]={v,v,v,v};
    }
    auto edges=makeReliefTextures(synthetic);
    assert(edges[0][0]>160&&edges[0][(n-1)*4]>160);
    assert(edges[0][1]==128&&edges[0][(n/2)*4]<96);
    for(float u:{.01f,.27f,.89f})for(float v:{.11f,.56f,.97f}){
        auto a=materialHeight(u,v),b=materialHeight(u+1,v-1);
        for(unsigned c=0;c<4;c++)assert(std::abs(a[c]-b[c])<.0001f);
    }
    std::cout<<"Material color/height generation, signed relief and periodicity tests passed\n";
}
