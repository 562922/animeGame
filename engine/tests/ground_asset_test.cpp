#include "../client/ground_asset.hpp"
#include "../client/terrain_filter.hpp"
#include <limits>
#include <cassert>
#include <iostream>
using namespace aincrad_render;
int main(int argc,char** argv){
    using terrain_filter::select;using terrain_filter::valid;
    assert(valid(1)&&valid(2)&&valid(4)&&valid(8)&&valid(16));
    for(unsigned n:{0u,3u,5u,6u,7u,9u,15u,17u,1000u})assert(!valid(n)&&select(n,true,16.f)==1.f);
    for(unsigned n:{1u,2u,4u,8u,16u}){
        assert(select(n,false,16.f)==1.f);
        for(float m:{-1.f,0.f,1.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
            assert(select(n,true,m)==1.f);
        assert(select(n,true,16.f)==float(n));
        assert(select(n,true,3.5f)==std::min(float(n),3.5f));
        assert(select(n,true,2.f)==std::min(float(n),2.f));
    }
    using terrain_filter::next;
    assert(next(1,16)==2&&next(2,16)==4&&next(4,16)==8&&next(8,16)==16&&next(16,16)==1);
    assert(next(1,3.5f)==2&&next(2,3.5f)==4&&next(4,3.5f)==1);
    assert(next(1,1.5f)==2&&next(2,1.5f)==1);
    assert(next(1,1)==1&&next(3,16)==1&&next(1,std::numeric_limits<float>::quiet_NaN())==1);
    std::cout<<"Optional terrain anisotropy: strict discrete request, finite implementation cap, unsupported and invalid fallbacks PASS\n";
    assert(!decodeGroundAsset({}));
    std::vector<std::uint8_t> raw(photoGroundBytes+12);
    std::copy(photoGroundMagic.begin(),photoGroundMagic.end(),raw.begin());
    for(std::size_t i=12;i<raw.size();i++)raw[i]=std::uint8_t(i%251);
    auto sum=groundChecksum(raw.data()+12,photoGroundBytes);
    for(unsigned i=0;i<4;i++)raw[8+i]=std::uint8_t(sum>>(8*i));
    auto asset=decodeGroundAsset(raw);
    assert(asset&&asset->diffuse.size()==photoGroundPixels*3&&asset->detail.size()==photoGroundPixels*4);
    assert(asset->diffuse.front()==raw[12]&&asset->detail.front()==raw[12+photoGroundPixels*3]);
    std::vector<std::uint8_t> original(photoGroundPixels*4);
    for(std::size_t i=0;i<original.size();i++)original[i]=std::uint8_t((i*17)%253);
    auto meadow=packMeadow(*asset,original);
    assert(meadow&&meadow->colorAO.size()==original.size()&&meadow->groundRelief.size()==original.size());
    for(std::size_t i=0;i<photoGroundPixels;i++){
        for(unsigned c=0;c<3;c++)assert(meadow->colorAO[4*i+c]==asset->diffuse[3*i+c]);
        assert(meadow->colorAO[4*i+3]==asset->detail[4*i+3]);
        assert(meadow->groundRelief[4*i]==asset->detail[4*i]&&meadow->groundRelief[4*i+1]==asset->detail[4*i+1]);
        assert(meadow->groundRelief[4*i+2]==original[4*i+2]&&meadow->groundRelief[4*i+3]==original[4*i+3]);
    }
    original.pop_back();assert(!packMeadow(*asset,original));
    raw[0]^=1;assert(!decodeGroundAsset(raw));raw[0]^=1;
    raw.back()^=1;assert(!decodeGroundAsset(raw));raw.back()^=1;
    raw.pop_back();assert(!decodeGroundAsset(raw));
    raw.push_back(0);raw.push_back(0);assert(!decodeGroundAsset(raw));
    assert(!loadGroundAsset("nonexistent-aincrad-ground-asset.ground"));
    if(argc>=2){
        auto real=loadGroundAsset(argv[1]);assert(real);
        assert(real->diffuse.size()==photoGroundPixels*3&&real->detail.size()==photoGroundPixels*4);
        const auto minmax=std::minmax_element(real->diffuse.begin(),real->diffuse.end());
        assert(int(*minmax.second)-int(*minmax.first)>40);
        unsigned normalVariation=0,roughVariation=0,aoVariation=0;
        for(std::size_t i=0;i<photoGroundPixels*4;i+=4){
            normalVariation+=std::abs(int(real->detail[i])-128)>5||std::abs(int(real->detail[i+1])-128)>5;
            roughVariation+=real->detail[i+2]!=real->detail[2];
            aoVariation+=real->detail[i+3]!=real->detail[3];
        }
        assert(normalVariation>photoGroundPixels/10&&roughVariation>photoGroundPixels/10&&aoVariation>photoGroundPixels/10);
    }
    if(argc==3){
        const auto turf=chooseMeadowAsset(argv[1],argv[2],true);
        const auto legacy=chooseMeadowAsset(argv[1],argv[2],false);
        const auto missing=chooseMeadowAsset("nonexistent-turf.ground",argv[2],true);
        const auto none=chooseMeadowAsset("nonexistent-turf.ground","nonexistent-ground.ground",true);
        assert(turf.asset&&turf.source==MeadowSource::Turf&&legacy.asset&&legacy.source==MeadowSource::Ground037);
        assert(missing.asset&&missing.source==MeadowSource::Ground037&&none.source==MeadowSource::None&&!none.asset);
        assert(turf.asset->diffuse!=legacy.asset->diffuse&&turf.asset->detail!=legacy.asset->detail);
        assert(missing.asset->diffuse==legacy.asset->diffuse&&missing.asset->detail==legacy.asset->detail);
        std::vector<std::uint8_t> original(photoGroundPixels*4);
        for(std::size_t i=0;i<original.size();i++)original[i]=std::uint8_t(i%239);
        const auto newPacked=packMeadow(*turf.asset,original),oldPacked=packMeadow(*legacy.asset,original);
        assert(newPacked&&oldPacked&&newPacked->colorAO.size()==oldPacked->colorAO.size()&&newPacked->groundRelief.size()==oldPacked->groundRelief.size());
        unsigned rgbChanges=0,normalChanges=0,aoChanges=0;
        for(std::size_t j=0;j<photoGroundPixels;j++){
            const auto k=j*4;
            rgbChanges+=newPacked->colorAO[k]!=oldPacked->colorAO[k]||newPacked->colorAO[k+1]!=oldPacked->colorAO[k+1]||newPacked->colorAO[k+2]!=oldPacked->colorAO[k+2];
            normalChanges+=newPacked->groundRelief[k]!=oldPacked->groundRelief[k]||newPacked->groundRelief[k+1]!=oldPacked->groundRelief[k+1];
            aoChanges+=newPacked->colorAO[k+3]!=oldPacked->colorAO[k+3];
            assert(newPacked->groundRelief[k+2]==oldPacked->groundRelief[k+2]&&newPacked->groundRelief[k+3]==oldPacked->groundRelief[k+3]);
        }
        assert(rgbChanges>photoGroundPixels*9/10&&normalChanges>photoGroundPixels*9/10&&aoChanges>photoGroundPixels/2);
        // Across each channel, a repeated edge should not produce a
        // visible discontinuity larger than ordinary neighboring texels.
        // The 1.25 bound uses the two-dimensional mean pair difference.
        const auto seamless=[](const std::vector<std::uint8_t>& data,unsigned channels){
            const std::size_t n=photoGroundSize;
            for(unsigned c=0;c<channels;c++){
                std::uint64_t edge=0,inside=0;
                const auto v=[&](std::size_t x,std::size_t y){return int(data[(y*n+x)*channels+c]);};
                for(std::size_t j=0;j<n;j++){
                    edge+=std::abs(v(0,j)-v(n-1,j))+std::abs(v(j,0)-v(j,n-1));
                    for(std::size_t k=1;k<n;k++)
                        inside+=std::abs(v(k,j)-v(k-1,j))+std::abs(v(j,k)-v(j,k-1));
                }
                assert(inside>0&&edge*(n-1)*4<=inside*5);
            }
        };
        seamless(turf.asset->diffuse,3);seamless(turf.asset->detail,4);
        for(std::size_t i=0;i<photoGroundPixels;i++){
            const auto x=int(turf.asset->detail[i*4])-128,y=int(turf.asset->detail[i*4+1])-128;
            assert(x*x+y*y<=128*128);
        }
        std::cout<<"Turf and Ground037: same packed size, exact legacy/missing fallback, repeat edge/normal bounds and original earth BA; changed RGB/normal/AO "<<rgbChanges<<"/"<<normalChanges<<"/"<<aoChanges<<" PASS\n";
    }
    std::cout<<"Ground asset fixed layout, integrity, fallback and real texel tests passed\n";
}
