#include "../client/ground_asset.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
int main(int argc,char** argv){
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
    if(argc==2){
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
    std::cout<<"Ground asset fixed layout, integrity, fallback and real texel tests passed\n";
}
