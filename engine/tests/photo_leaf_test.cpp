#include "../client/leaf_cards.hpp"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    using namespace aincrad_render;
    using namespace leaf_cards;
    assert(argc==2);const auto im=loadPhoto(argv[1]);assert(im&&im->size==photoSize&&im->rgba.size()==photoBytes);
    const double cv=double(coverage(*im))/(photoSize*photoSize);
    assert(cv>.32&&cv<.40);
    const auto mips=mipChain(*im,true),again=mipChain(*im,true);
    assert(mips.size()==9&&mips.size()==again.size());
    for(std::size_t i=0;i<mips.size();i++){
        const auto& m=mips[i];
        assert(m.size==photoSize>>i&&m.rgba==again[i].rgba);
        if(m.size>=8)assert(std::abs(double(coverage(m))/(m.size*m.size)-cv)<.05);
    }
    Image small{4,std::vector<std::uint8_t>(64,0)};
    small.rgba[0]=81;small.rgba[1]=101;small.rgba[2]=57;small.rgba[3]=255;
    dilateRgb(small);
    for(std::size_t i=0;i<16;i++){
        assert(small.rgba[4*i]==81&&small.rgba[4*i+1]==101&&small.rgba[4*i+2]==57);
        assert(small.rgba[4*i+3]==(i?0:255));
    }
    std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
    assert(decodePhoto(bytes));assert(!loadPhoto(std::string(argv[1])+".missing"));
    auto bad=bytes;bad.pop_back();assert(!decodePhoto(bad));bad=bytes;bad.push_back(0);assert(!decodePhoto(bad));
    bad=bytes;bad[80]^=1;assert(!decodePhoto(bad));
    bad=bytes;for(std::size_t i=15;i<bad.size();i+=4)bad[i]=0;
    const auto h=groundChecksum(bad.data()+12,photoBytes);
    for(unsigned i=0;i<4;i++)bad[8+i]=std::uint8_t(h>>(8*i));
    assert(!decodePhoto(bad));
    assert(mipChain(Image{3,std::vector<std::uint8_t>(36)},true).empty());
    assert(mipChain().size()==8);
    std::cout<<"Photo leaf asset integrity, actual coverage, alpha-aware mip chain, transparent RGB dilation and procedural fallback PASS ("<<cv<<")\n";
}
