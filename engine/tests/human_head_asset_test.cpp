#include "../client/human_head_asset.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
namespace hh=aincrad_render::human_head;
int main(int argc,char** argv){
    assert(argc==2);
    const auto a=hh::load(argv[1]);assert(a);
    assert(a->parts[0].vertices.size()==913&&a->parts[0].indices.size()/3==1799);
    assert(a->parts[1].vertices.size()==224&&a->parts[1].indices.size()/3==359);
    assert(a->parts[2].vertices.size()==370&&a->parts[2].indices.size()/3==576);
    std::ifstream in(argv[1],std::ios::binary|std::ios::ate);assert(in);
    std::vector<std::uint8_t> bytes(std::size_t(in.tellg()));in.seekg(0);
    assert(in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())));
    const auto set32=[](auto& b,std::size_t offset,std::uint32_t x){
        for(unsigned j=0;j<4;j++)b[offset+j]=std::uint8_t(x>>(8*j));
    };
    const auto sign=[&](auto& b){set32(b,4,groundChecksum(b.data()+8,b.size()-8));};
    auto bad=bytes;bad[0]='Z';assert(!hh::decode(bad));
    bad=bytes;bad.back()^=1;assert(!hh::decode(bad));
    bad=bytes;bad.pop_back();sign(bad);assert(!hh::decode(bad));
    bad=bytes;bad.push_back(0);sign(bad);assert(!hh::decode(bad));
    bad=bytes;set32(bad,8,4);sign(bad);assert(!hh::decode(bad));
    bad=bytes;set32(bad,12,1);sign(bad);assert(!hh::decode(bad)); // wrong part order
    bad=bytes;set32(bad,16,0xffffffffu);sign(bad);assert(!hh::decode(bad)); // bounded count
    bad=bytes;set32(bad,24,0x7f800000u);sign(bad);assert(!hh::decode(bad)); // inf position
    bad=bytes;set32(bad,24,0x3f800000u);sign(bad);assert(!hh::decode(bad)); // out of envelope
    bad=bytes;set32(bad,24+12,0x7fc00000u);sign(bad);assert(!hh::decode(bad)); // NaN normal
    bad=bytes;bad[24+35]=0;sign(bad);assert(!hh::decode(bad)); // transparent vertex
    const auto offset=24+913*hh::vertexBytes;
    bad=bytes;bad[offset]=255;bad[offset+1]=255;sign(bad);assert(!hh::decode(bad));
    bad=bytes;bad[offset+2]=bad[offset];bad[offset+3]=bad[offset+1];sign(bad);assert(!hh::decode(bad));
    assert(!hh::load("/nonexistent/invalid-head.human"));
    std::cout<<"CC0 head asset: 3 bounded parts, 1507 vertices, 2734 valid triangles; corruption/geometry/index/size checks PASS\n";
}
