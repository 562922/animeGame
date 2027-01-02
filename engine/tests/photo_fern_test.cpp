#include "../client/photo_fern.hpp"
#include "../client/instanced_index.hpp"
#include <cassert>
#include <iostream>
#include <iterator>
using namespace aincrad_render;
int main(int argc,char** argv){
    assert(argc==2);
    const auto asset=photo_fern::load(argv[1]);assert(asset);
    assert(asset->meshes[0].size()==300&&asset->meshes[1].size()==777);
    assert(asset->meshes[2].size()==300&&asset->meshes[3].size()==777);
    constexpr std::array<std::size_t,4> fernUnique{{104,215,106,214}};
    for(unsigned tier=0;tier<4;++tier){
        const auto mesh=instanced_index::pack(asset->meshes[tier]);
        assert(mesh&&instanced_index::exact(asset->meshes[tier],*mesh)&&mesh->vertices.size()==fernUnique[tier]);
    }
    auto bad=asset->meshes[0];bad[0].u=std::numeric_limits<float>::quiet_NaN();
    assert(!instanced_index::pack(bad));bad.resize(4098);assert(!instanced_index::pack(bad));
    std::cout<<"Photo fern exact indexed tiers 300/777/300/777 -> 104/215/106/214; normal/UV and malformed controls PASS\n";
    assert(leaf_cards::mipChain(asset->atlas,true).size()==9);
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    const auto fix=[&]{
        const auto check=groundChecksum(bytes.data()+12,bytes.size()-12);
        for(unsigned k=0;k<4;k++)bytes[8+k]=std::uint8_t(check>>(8*k));
    };
    assert(!photo_fern::decode({}));
    bytes.back()^=1;assert(!photo_fern::decode(bytes));bytes.back()^=1;
    const auto orig=bytes;
    bytes[12]=255;bytes[13]=255;fix();assert(!photo_fern::decode(bytes));bytes=orig;
    bytes[28]=0;bytes[29]=0;bytes[30]=192;bytes[31]=127;fix();assert(!photo_fern::decode(bytes));bytes=orig;
    bytes.pop_back();fix();assert(!photo_fern::decode(bytes));bytes=orig;
    std::fill(bytes.end()-leaf_cards::photoBytes,bytes.end(),0);fix();assert(!photo_fern::decode(bytes));
    struct Camera{CullPoint eye{0,0,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
    const Frustum frustum(Camera{},960,600);
    photo_fern::Selection sel;
    std::vector<photo_fern::Placement> ferns;
    unsigned variants[2]{};
    for(const auto& p:scenery::placements())if(p.kind==scenery::Kind::Fern){
        const auto fern=photo_fern::placement(*asset,p,0);++variants[fern.variant];
        assert(fern.bounds.valid());
        assert(fern.bounds.lo.x>3.7f||fern.bounds.hi.x< -3.7f);
        for(unsigned tier=0;tier<2;tier++)for(const auto& v:asset->meshes[fern.variant*2+tier]){
            const auto q=scanned_rock::transform(fern.instance,{v.x,v.y,v.z});
            assert(q.x>=fern.bounds.lo.x-.001f&&q.x<=fern.bounds.hi.x+.001f);
            assert(q.y>=fern.bounds.lo.y-.001f&&q.y<=fern.bounds.hi.y+.001f);
            assert(q.z>=fern.bounds.lo.z-.001f&&q.z<=fern.bounds.hi.z+.001f);
        }
        ferns.push_back(fern);
    }
    assert(ferns.size()==26&&variants[0]&&variants[1]);
    photo_fern::select(ferns,frustum,{0,0,0},600,false,false,sel);
    assert(sel.visible[0].empty()&&sel.visible[2].empty()&&sel.visible[1].size()+sel.visible[3].size()==26);
    photo_fern::select(ferns,frustum,{0,0,-100},600,false,true,sel);
    assert(sel.visible[1].empty()&&sel.visible[3].empty()&&sel.visible[0].size()+sel.visible[2].size()==26);
    photo_fern::select(ferns,frustum,{0,0,0},600,true,true,sel);
    std::size_t count=0;for(const auto& v:sel.visible)count+=v.size();assert(count>0&&count<26);
    std::cout<<"Validated fern 4 bounded templates, photo atlas, placements and projected LOD\n";
}
