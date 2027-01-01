#include "../client/armor_palette.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>

using namespace aincrad_render;
int main(){
    {
        const flora::Rgb metal{132,143,146},hide{88,56,36};
        unsigned checks=0;int maxDelta=0;
        const auto check=[&](auto original,auto result){
            for(unsigned k=0;k<3;++k){const auto delta=std::abs(int(original[k])-result[k]);maxDelta=std::max(maxDelta,delta);assert(delta<=48);}
            ++checks;
        };
        for(unsigned row=0;row<10;++row)for(unsigned j=0;j<=16;++j){
            const auto c=armor_palette::cuirass(metal,row,j);check(metal,c);
            assert(c==armor_palette::cuirass(metal,row,j+16));
            if(j<=8)assert(c==armor_palette::cuirass(metal,row,8-j));
        }
        assert(armor_palette::cuirass(metal,8,4)[0]>armor_palette::cuirass(metal,8,0)[0]+15);
        assert(armor_palette::cuirass(metal,1,4)[0]>armor_palette::cuirass(metal,0,4)[0]+15);
        for(unsigned row=0;row<4;++row)for(float x:{-.084f,-.04f,0.f,.04f,.084f})for(float z:{-.088f,0.f,.10f,.202f}){
            const auto c=armor_palette::boot(hide,row,x,z);check(hide,c);
            assert(c==armor_palette::boot(hide,row,-x,z));
            if(row<2)assert(c==hide);
        }
        for(unsigned row=0;row<4;++row)for(unsigned j=0;j<=12;++j){
            const auto c=armor_palette::greave(hide,row,j,false);check(hide,c);
            assert(c==armor_palette::greave(hide,row,j+12,false));
            const auto plate=armor_palette::greave(metal,row,j,true);check(metal,plate);
        }
        std::cout<<"Authored armor colors: "<<checks<<" bounded, deterministic sample comparisons, maximum delta "<<maxDelta<<" PASS\n";
    }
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
    assert(mapping(Surface::HumanEye).roughness==mapping(Surface::Skin).roughness);
    assert(mapping(Surface::HumanEye).repeats==mapping(Surface::Skin).repeats);
    for(float repeat:{mapping(Surface::WovenCloth).repeats*2.f,mapping(Surface::ForgedSteel).repeats*2.f,mapping(Surface::TannedLeather).repeats*1.5f})
        assert(repeat==std::floor(repeat));
    const float furPeriod=mapping(Surface::Fur).repeats*2.f;
    assert(furPeriod==std::floor(furPeriod));
    for(float u:{.01f,.27f,.89f})for(float v:{.11f,.56f,.97f})
        assert(std::abs(materialTexel(u,v)[3]-materialTexel(u+furPeriod,v)[3])<.0001f);
    // The hammered-metal shader uses periodic forward differences of
    // the existing isotropic gravel/G field with the quantized texture
    // values. Check its signed, bounded and approximately balanced
    // orthogonal slope distributions over the entire tile.
    double sumX=0,sumY=0,energyX=0,energyY=0;
    unsigned maxedX=0,maxedY=0;
    constexpr int tileSize=materialTextureSize;
    static_assert(tileSize==256,"Hammered GLSL one-texel offset requires the 256px material tile.");
    const auto green=[&](int x,int y){
        return texture[(std::size_t((y+tileSize)%tileSize)*tileSize+(x+tileSize)%tileSize)*4+1]/255.f;
    };
    for(int y=0;y<tileSize;y++)for(int x=0;x<tileSize;x++){
        const float s=green(x,y);
        const float dx=std::clamp((green(x+1,y)-s)*4.2f,-.105f,.105f);
        const float dy=std::clamp((green(x,y+1)-s)*4.2f,-.105f,.105f);
        assert(std::abs(dx)<=.105001f&&std::abs(dy)<=.105001f);
        sumX+=dx;sumY+=dy;energyX+=dx*dx;energyY+=dy*dy;
        maxedX+=std::abs(dx)>=.10499f;maxedY+=std::abs(dy)>=.10499f;
    }
    const double cells=double(tileSize)*tileSize;
    assert(std::abs(sumX/cells)<.002&&std::abs(sumY/cells)<.002);
    assert(energyX/cells>.0003&&energyY/cells>.0003);
    assert(energyX/energyY>.85&&energyX/energyY<1.15);
    assert(maxedX<cells*.60&&maxedY<cells*.60);
    std::cout<<"Hammered forge slopes RMS X/Y="<<std::sqrt(energyX/cells)<<"/"<<std::sqrt(energyY/cells)
        <<" clipped "<<maxedX<<"/"<<maxedY<<" of "<<cells<<"\n";
    // Both leather sampling scales repeat at integer profile seams.
    constexpr float repeat=mapping(Surface::TannedLeather).repeats;
    static_assert(repeat==2.f);
    for(float u:{.01f,.27f,.89f})for(float v:{.11f,.56f,.97f}){
        const auto a=materialTexel(u*repeat+.417f,v*repeat*2.f+.193f);
        const auto b=materialTexel((u+1.f)*repeat+.417f,v*repeat*2.f+.193f);
        assert(std::abs(a[1]-b[1])<.0001f);
    }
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
