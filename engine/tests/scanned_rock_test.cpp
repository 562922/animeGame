#include "../client/scanned_rock.hpp"
#include "../client/instanced_index.hpp"
#include <cassert>
#include <iostream>
void testContact(const aincrad_render::scanned_rock::Asset& asset){
    using namespace aincrad_render::scanned_rock;
    assert(rockContactWeight(-.2f)==1.f&&rockContactWeight(.035f)==1.f);
    assert(rockContactWeight(.425f)==0.f&&rockContactWeight(.8f)==0.f);
    float prev=1.f;
    for(unsigned i=0;i<=500;++i){
        const float q=rockContactWeight(float(i)*.001f);assert(q<=prev&&q>=0.f);prev=q;
    }
    const auto field=rockContactField(asset),again=rockContactField(asset);
    assert(field.heights==again.heights&&field.covered==again.covered&&field.gutter==again.gutter);
    assert(field.heights.size()==std::size_t(textureSize)*textureSize);
    const auto color=rockContactColor(asset);assert(color.size()==asset.textures[0].size()&&color==rockContactColor(asset));
    unsigned changed=0,exact=0,upper=0,unmapped=0,maxRgb=0,maxAo=0,basal=0;
    for(std::size_t k=0;k<field.heights.size();++k){
        bool diff=false;
        for(unsigned c=0;c<4;++c){
            const unsigned src=asset.textures[0][k*4+c],dst=color[k*4+c];
            assert(dst<=src&&float(dst)>=float(src)*(c==3?.48f:.81f)-.51f);
            diff|=src!=dst;
            if(c==3)maxAo=std::max(maxAo,src-dst);else maxRgb=std::max(maxRgb,src-dst);
        }
        if(field.heights[k]<-.5f){assert(!diff);++unmapped;}
        else if(field.heights[k]>=.425f){assert(!diff);++upper;}
        else if(field.heights[k]<=.035f&&diff)++basal;
        changed+=diff;exact+=!diff;
    }
    assert(field.covered>39000&&field.covered<42000&&field.gutter>2000&&field.gutter<19000);
    assert(changed>20000&&changed<40000&&exact>25000&&upper>10000&&basal>4000&&unmapped>1000&&maxRgb>=15&&maxRgb<=49&&maxAo>=60&&maxAo<=133);
    // Synthetic overlapped UV: an upper surface wins on every mapped
    // texel, independent of LOD order and triangle winding.
    Asset overlap;
    const Vertex a{0,.0f,0,0,1,0,1,0,0,1,.2f,.2f},
        b{1,.0f,0,0,1,0,1,0,0,1,.4f,.2f},c{0,.0f,1,0,1,0,1,0,0,1,.2f,.4f};
    auto A=a,B=b,C=c;A.y=B.y=C.y=.75f;
    overlap.tiers[0]={a,b,c};overlap.tiers[1]={A,C,B};
    overlap.textures[0].assign(textureBytes,255);
    const auto protectedField=rockContactField(overlap);
    assert(protectedField.covered>1000&&protectedField.gutter>100);
    assert(rockContactColor(overlap)==overlap.textures[0]);
    overlap.tiers[1].clear();
    const auto darkened=rockContactColor(overlap);assert(darkened!=overlap.textures[0]);
    overlap.tiers[0][0].u=std::numeric_limits<float>::quiet_NaN();
    assert(rockContactColor(overlap)==overlap.textures[0]);
    std::cout<<"Rock root pigment: "<<field.covered<<" mapped + "<<field.gutter<<" gutter texels, "
        <<changed<<" darkened, "<<basal<<" full-contact, "<<upper<<" exact upper, "
        <<unmapped<<" exact unmapped; maximum RGB/AO "<<maxRgb<<"/"<<maxAo<<" PASS\n";
}
int main(int argc,char** argv){
    using namespace aincrad_render;
    using namespace scanned_rock;
    assert(argc==2);
    const auto a=load(argv[1]);assert(a);
    constexpr std::array<std::size_t,3> rockUnique{{130,435,967}};
    for(unsigned tier=0;tier<3;++tier){
        const auto packed=aincrad_render::instanced_index::pack(a->tiers[tier]);
        assert(packed&&aincrad_render::instanced_index::exact(a->tiers[tier],*packed)&&packed->vertices.size()==rockUnique[tier]);
        auto bad=*packed;bad.indices[0]=std::uint16_t(bad.vertices.size());
        assert(!aincrad_render::instanced_index::exact(a->tiers[tier],bad));
    }
    // Attribute seams remain separate even when positions coincide;
    // signed zero is a different bit pattern. First-occurrence order
    // survives a repeated triangle list.
    auto seed=a->tiers[0].front();seed.x=0.f;
    std::array<scanned_rock::Vertex,6> seam{};seam.fill(seed);
    seam[1].x=-0.f;seam[2].hand=-seed.hand;seam[3].u+=.001f;seam[4].tx+=.001f;seam[5].ny+=.001f;
    std::vector<scanned_rock::Vertex> synthetic(seam.begin(),seam.end());
    assert(!instanced_index::pack(synthetic)); // no storage saving
    synthetic.insert(synthetic.end(),seam.begin(),seam.end());
    const auto packedSeam=instanced_index::pack(synthetic);
    assert(packedSeam&&packedSeam->vertices.size()==seam.size()&&instanced_index::exact(synthetic,*packedSeam));
    for(unsigned j=0;j<synthetic.size();++j)assert(packedSeam->indices[j]==j%seam.size());
    auto malformed=a->tiers[2];malformed[0].hand=std::numeric_limits<float>::infinity();
    assert(!aincrad_render::instanced_index::pack(malformed));malformed.pop_back();assert(!aincrad_render::instanced_index::pack(malformed));
    std::cout<<"Photo rock exact indexed tiers 180/780/2400 -> 130/435/967; tangent/UV/signed-bit order and malformed controls PASS\n";
    assert(a->tiers[0].size()<a->tiers[1].size()&&a->tiers[1].size()<a->tiers[2].size());
    for(const auto& t:a->textures)assert(t.size()==textureBytes);
    assert(!load(std::string(argv[1])+".missing"));
    testContact(*a);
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
    unsigned deformed=0,frameChecks=0;float minHeight=2.f,maxHeight=0.f;
    for(const auto& p:placements)if(p.kind==scenery::Kind::Boulder||p.kind==scenery::Kind::Pebble){
        auto r=placement(*a,p,2.f);
        assert(r.bounds.valid());
        for(const auto& tier:a->tiers)for(const auto& v:tier){
            const auto q=transform(r.instance,{v.x,v.y,v.z});
            assert(q.x>=r.bounds.lo.x-.0001f&&q.x<=r.bounds.hi.x+.0001f&&q.y>=r.bounds.lo.y-.0001f&&q.y<=r.bounds.hi.y+.0001f&&q.z>=r.bounds.lo.z-.0001f&&q.z<=r.bounds.hi.z+.0001f);
            if(r.caster)assert(std::max(std::abs(q.x),std::abs(q.z))>24.f);
            else assert(std::abs(q.x)>3.9f);
        }
        const auto v=placement(*a,p,2.f,true),repeat=placement(*a,p,2.f,true);
        assert(std::memcmp(&r.instance,&v.instance,sizeof(Instance))==0&&
               std::memcmp(&v.instance,&repeat.instance,sizeof(Instance))==0);
        assert(v.caster==r.caster&&v.bounds.valid()&&repeat.bounds.valid());
        const auto f=rockFactors(v.instance);minHeight=std::min(minHeight,f.y);maxHeight=std::max(maxHeight,f.y);assert(f.x>=.8f&&f.x<=1.2f&&f.y>=.66f&&f.y<=1.16f&&f.z>=.8f&&f.z<=1.2f);
        assert(v.bounds.lo.x==repeat.bounds.lo.x&&v.bounds.hi.y==repeat.bounds.hi.y&&v.bounds.hi.z==repeat.bounds.hi.z);
        const auto origin=rockTransform(v.instance,{0,0,0},true);
        assert(origin.x==p.x&&origin.y==2.f&&origin.z==p.z);
        for(const auto& tier:a->tiers)for(const auto& vertex:tier){
            const auto q=rockTransform(v.instance,{vertex.x,vertex.y,vertex.z},true);
            const auto old=rockTransform(v.instance,{vertex.x,vertex.y,vertex.z},false);
            deformed+=q.x!=old.x||q.y!=old.y||q.z!=old.z;
            assert(q.x>=v.bounds.lo.x-.0001f&&q.x<=v.bounds.hi.x+.0001f&&q.y>=v.bounds.lo.y-.0001f&&q.y<=v.bounds.hi.y+.0001f&&q.z>=v.bounds.lo.z-.0001f&&q.z<=v.bounds.hi.z+.0001f);
            if(v.caster)assert(std::max(std::abs(q.x),std::abs(q.z))>24.f);
            else assert(std::abs(q.x)>3.9f);
            const flora::Point n{vertex.nx*f.y*f.z,vertex.ny*f.x*f.z,vertex.nz*f.x*f.y},
                t{vertex.tx*f.x,vertex.ty*f.y,vertex.tz*f.z};
            const float originalDot=vertex.nx*vertex.tx+vertex.ny*vertex.ty+vertex.nz*vertex.tz;
            assert(std::abs(flora::dot(n,t)-f.x*f.y*f.z*originalDot)<.00001f);
            const auto N=flora::unit(n),T=flora::unit(t-N*flora::dot(N,t));
            assert(std::abs(flora::dot(N,T))<.0001f&&std::abs(flora::dot(N,N)-1.f)<.0001f&&
                   std::abs(flora::dot(T,T)-1.f)<.0001f);
            ++frameChecks;
        }
        rocks.push_back(v);
    }
    assert(deformed>100000&&frameChecks>100000&&maxHeight-minHeight>.45f);
    std::cout<<"Varied rocks: "<<deformed<<" shaped corners, "<<frameChecks<<" finite orthogonal tangent frames, exact 24-byte instances and bounded anchors PASS\n";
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
