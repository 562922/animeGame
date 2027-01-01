#include "../client/organic_flora.hpp"
#include "../client/static_index.hpp"
#include <cassert>
#include <iostream>
int main(){
    using namespace aincrad_render;
    const auto images=leaf_cards::mipChain(),repeat=leaf_cards::mipChain();
    assert(images.size()==8);
    const double base=double(leaf_cards::coverage(images[0]))/(128*128);
    assert(base>.12&&base<.7);
    for(std::size_t i=0;i<images.size();i++){
        const auto& m=images[i];assert(m.size==128>>i&&m.rgba.size()==std::size_t(m.size*m.size*4));
        assert(m.rgba==repeat[i].rgba);
        if(m.size>=8)assert(std::abs(double(leaf_cards::coverage(m))/(m.size*m.size)-base)<.045);
    }
    for(unsigned seed:{1u,100u,250u,9999u})for(auto tier:{flora::Detail::Distant,flora::Detail::Low,flora::Detail::High}){
        std::vector<flora::Face> cards;flora::organicBroadleaf(seed,tier,&cards);
        if(tier==flora::Detail::Distant){assert(cards.empty());continue;}
        assert(cards.size()>0&&cards.size()<=240&&cards.size()%2==0);
        for(const auto& f:cards){
            assert(!f.castsShadow&&f.smooth&&f.surface==Surface::Foliage);
            const auto a=flora::cross(f.points[1]-f.points[0],f.points[2]-f.points[0]);
            assert(std::isfinite(flora::dot(a,a))&&flora::dot(a,a)>.0001f);
            for(auto n:f.normals)assert(std::abs(flora::dot(n,n)-1.f)<.0001f);
            for(auto uv:f.uv)assert(uv[0]>=0&&uv[0]<=1&&uv[1]>=0&&uv[1]<=1);
        }
    }
    leaf_cards::Object near,behind;near.bounds.include({-2,0,10});near.bounds.include({2,5,14});
    near.levels={{{0,0},{0,6},{6,12}}};
    behind.bounds.include({-2,0,-14});behind.bounds.include({2,5,-10});behind.levels={{{18,0},{18,6},{24,12}}};
    const std::vector<leaf_cards::Object> objects{near,behind};
    assert(leaf_cards::valid(objects,36)&&!leaf_cards::valid(objects,35));
    auto malformed=objects;malformed[0].levels[1].count=5;assert(!leaf_cards::valid(malformed,36));
    struct Camera{CullPoint eye,right,up,forward;};
    const Camera camera{{0,2,0},{1,0,0},{0,1,0},{0,0,1}};
    const Frustum view(camera,960,600);
    VegetationSelection state;state.tiers={VegetationTier::High,VegetationTier::High};
    std::vector<DrawSpan> spans;
    leaf_cards::spans(objects,state,view,true,spans);
    assert(spans.size()==1&&spans[0].first==6&&spans[0].count==12);
    leaf_cards::spans(objects,state,view,false,spans);
    assert(spans.size()==2&&spans[1].first==24&&spans[1].count==12);
    // The static foliage EBO must preserve every expanded alpha/UV
    // sample at the exact selected object/tier offset. Reuse vertices
    // within each card, but not across a distinct tint/UV seam.
    std::vector<Vertex> expanded;
    for(unsigned i=0;i<6;++i){
        Vertex a{float(i/2),0,3,0,0,1,.2f,.5f,.3f,i%2?.7f:1.f,0,0,1,.7f};
        Vertex b=a,c=a,d=a;
        b.x+=.5f;b.u=1;c.x+=.5f;c.y=1;c.u=1;c.v=1;d.y=1;d.v=1;
        if(i%2){a.u=1;b.u=0;c.u=0;d.u=1;}
        expanded.insert(expanded.end(),{a,b,c,a,c,d});
    }
    const auto packed=static_index::pack(expanded);
    assert(packed&&packed->vertices.size()==24&&packed->indices.size()==36&&static_index::exact(expanded,*packed));
    assert(expanded[0].x==expanded[6].x&&expanded[0].a!=expanded[6].a&&packed->indices[0]!=packed->indices[6]);
    for(const auto span:spans){
        assert(span.first+span.count<=packed->indices.size());
        for(std::size_t i=span.first;i<span.first+span.count;++i)
            assert(static_index::key(expanded[i])==static_index::key(packed->vertices[packed->indices[i]]));
    }
    state.tiers[0]=VegetationTier::Distant;leaf_cards::spans(objects,state,view,true,spans);assert(spans.empty());
    std::cout<<"Leaf spray alpha coverage "<<base<<"; deterministic 8-level mip chain and bounded noncasting geometry PASS\n";
}
