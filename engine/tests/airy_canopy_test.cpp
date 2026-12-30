#include "../client/organic_flora.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using namespace flora;
int main(){
    std::array<std::size_t,3> opaqueCounts{},cardCounts{};
    for(unsigned seed:{100u,163u,678u,9999u})for(unsigned i=0;i<3;i++){
        const auto tier=std::array<Detail,3>{Detail::Distant,Detail::Low,Detail::High}[i];
        std::vector<Face> oldCards,newCards;
        const auto old=organicBroadleaf(seed,tier,&oldCards);
        const auto airy=organicBroadleaf(seed,tier,&newCards,true);
        const auto fallback=organicBroadleaf(seed,tier,nullptr,true);
        assert(fallback.size()==old.size());
        if(i==0)assert(airy.size()==old.size()&&newCards.empty());
        else{
            assert(newCards.size()>oldCards.size()&&newCards.size()%2==0);
            if(i==2)assert(airy.size()+newCards.size()<old.size()+oldCards.size());
            else assert(airy.size()+newCards.size()<680);
        }
        opaqueCounts[i]=airy.size();cardCounts[i]=newCards.size();
        assert(opaqueCounts[i]<=1800&&cardCounts[i]<=440);
        Bounds all;
        for(const auto* mesh:std::array<const std::vector<Face>*,2>{&airy,&newCards})for(const auto& f:*mesh){
            const auto area=cross(f.points[1]-f.points[0],f.points[2]-f.points[0]);
            assert(std::isfinite(dot(area,area))&&dot(area,area)>1e-13f);
            if(mesh==&newCards)assert(!f.castsShadow&&f.surface==Surface::Foliage);
            for(unsigned v=0;v<3;v++){
                const auto& p=f.points[v];const auto& n=f.normals[v];
                assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
                assert(std::isfinite(dot(n,n))&&std::abs(dot(n,n)-1.f)<.001f);
                all.include({p.x,p.y,p.z});
            }
        }
        assert(all.valid()&&all.hi.y<8.f&&all.lo.y>=-.2f&&all.lo.x>-5.f&&all.hi.x<5.f&&all.lo.z>-5.f&&all.hi.z<5.f);
    }
    // A cover-only pass cannot resubmit alternate-tree geometry.
    VegetationObject tree,cover;
    tree.bounds.include({-1,0,2});tree.bounds.include({1,5,4});tree.levels={{{0,3},{3,3},{6,3}}};
    cover.bounds.include({-2,0,2});cover.bounds.include({2,1,4});cover.groundCover=true;cover.levels={{{9,0},{9,3},{12,3}}};
    struct Camera{CullPoint eye,right,up,forward;};
    const Frustum view(Camera{{0,2,0},{1,0,0},{0,1,0},{0,0,1}},960,600);
    VegetationSelection state;std::vector<DrawSpan> spans;
    vegetationSpans({tree,cover},view,{0,2,0},600,true,true,false,state,spans,true,false);
    assert(spans.size()==1&&spans[0].first==12&&state.submitted==3&&state.coverSubmitted==3&&state.visibleByTier[2]==0);
    std::cout<<"Airy canopy deterministic opaque/card budgets, no-card fallback, bounds, normals and cover-only filter: "
        <<opaqueCounts[0]<<"/"<<opaqueCounts[1]<<"/"<<opaqueCounts[2]<<" opaque, "
        <<cardCounts[0]<<"/"<<cardCounts[1]<<"/"<<cardCounts[2]<<" card triangles PASS\n";
}
