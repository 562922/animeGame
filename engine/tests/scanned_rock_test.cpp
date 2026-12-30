#include "../client/scanned_rock.hpp"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    using namespace aincrad_render;
    using namespace scanned_rock;
    assert(argc==2);
    const auto a=load(argv[1]);assert(a);
    assert(a->tiers[0].size()<a->tiers[1].size()&&a->tiers[1].size()<a->tiers[2].size());
    for(const auto& t:a->textures)assert(t.size()==textureBytes);
    assert(!load(std::string(argv[1])+".missing"));
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
    assert(decode(bytes));
    auto bad=bytes;bad.pop_back();assert(!decode(bad));bad=bytes;bad.push_back(0);assert(!decode(bad));
    bad=bytes;bad[25]^=1;assert(!decode(bad));
    const auto checksum=[](std::vector<std::uint8_t>& d){
        const auto h=groundChecksum(d.data()+12,d.size()-12);
        for(unsigned i=0;i<4;i++)d[8+i]=std::uint8_t(h>>(8*i));
    };
    bad=bytes;bad[12]=255;checksum(bad);assert(!decode(bad));
    bad=bytes;bad[24]=0;bad[25]=0;bad[26]=192;bad[27]=127;checksum(bad);assert(!decode(bad)); // NaN
    const auto placements=scenery::placements();std::vector<Placement> rocks;
    for(const auto& p:placements)if(p.kind==scenery::Kind::Boulder||p.kind==scenery::Kind::Pebble){
        auto r=placement(*a,p,2.f);
        assert(r.bounds.valid());
        for(const auto& tier:a->tiers)for(const auto& v:tier){
            const auto q=transform(r.instance,{v.x,v.y,v.z});
            assert(q.x>=r.bounds.lo.x-.0001f&&q.x<=r.bounds.hi.x+.0001f&&q.y>=r.bounds.lo.y-.0001f&&q.y<=r.bounds.hi.y+.0001f&&q.z>=r.bounds.lo.z-.0001f&&q.z<=r.bounds.hi.z+.0001f);
            if(r.caster)assert(std::max(std::abs(q.x),std::abs(q.z))>24.f);
            else assert(std::abs(q.x)>3.9f);
        }
        rocks.push_back(r);
    }
    struct Camera{CullPoint eye,right,up,forward;};
    const Camera cam{{0,2,0},{1,0,0},{0,1,0},{0,0,1}};
    const Frustum frustum(cam,960,600);Selection selection;
    select(rocks,frustum,cam.eye,600,true,true,selection);
    const auto visible=selection.visible[0].size()+selection.visible[1].size()+selection.visible[2].size();
    assert(visible<rocks.size()&&visible>0);
    const auto tiers=selection.tiers;
    select(rocks,frustum,cam.eye,600,false,true,selection);
    assert(selection.tiers==tiers&&selection.visible[0].size()+selection.visible[1].size()+selection.visible[2].size()==rocks.size());
    select(rocks,frustum,cam.eye,600,false,false,selection);
    assert(selection.visible[0].empty()&&selection.visible[1].empty()&&selection.visible[2].size()==rocks.size());
    std::cout<<"Scanned rock asset validation, finite tangent frame, placement bounds, culling and LOD PASS: "
        <<a->tiers[0].size()/3<<"/"<<a->tiers[1].size()/3<<"/"<<a->tiers[2].size()/3<<" tris, "<<rocks.size()<<" instances\n";
}
