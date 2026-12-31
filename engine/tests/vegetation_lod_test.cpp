#include "../client/vegetation_lod.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using Tier=VegetationTier;
struct Camera{CullPoint eye,right,up,forward;};
VegetationObject tree(float z,std::size_t first,bool backdrop=false){
    VegetationObject o;o.backdrop=backdrop;
    o.bounds.include({-2,0,z-2});o.bounds.include({2,5,z+2});
    o.levels={{{first,90},{first+90,120},{first+210,backdrop?0u:500u}}};
    return o;
}
int main(){
    const auto o=tree(17,0);
    const auto far=tree(60,710,true);
    const auto behind=tree(-17,920);
    const std::vector<VegetationObject> objects{o,far,behind};
    assert(completeVegetation(objects,1630));
    auto bad=objects;bad[0].levels[1].first++;assert(!completeVegetation(bad,1630));
    assert(!completeVegetation(objects,1629));
    auto empty=objects;empty[0].levels[2].count=0;assert(!completeVegetation(empty,1630));
    assert(projectedExtent(o.bounds,{0,0,0},600)>projectedExtent(o.bounds,{0,0,-20},600));
    assert(projectedExtent(o.bounds,{0,0,0},300)<projectedExtent(o.bounds,{0,0,0},600));
    assert(projectedExtent(o.bounds,{0,2,20},600)>1000);
    assert(std::isinf(projectedExtent(Bounds{},{0,0,0},600)));
    assert(selectTier(o,200,true,Tier::Low)==Tier::High);
    assert(selectTier(o,180,true,Tier::High)==Tier::High);
    assert(selectTier(o,180,true,Tier::Low)==Tier::Low);
    assert(selectTier(o,154,true,Tier::High)==Tier::Low);
    assert(selectTier(o,80,true,Tier::Low)==Tier::Low);
    assert(selectTier(o,80,true,Tier::Distant)==Tier::Distant);
    assert(selectTier(o,67,true,Tier::Low)==Tier::Distant);
    assert(selectTier(o,999,false,Tier::High)==Tier::Low);
    assert(selectTier(far,999,true,Tier::High)==Tier::Low);
    assert(selectTier(far,999,false,Tier::High)==Tier::Distant);
    Camera c{{0,2,0},{1,0,0},{0,1,0},{0,0,1}};
    VegetationSelection state;std::vector<DrawSpan> spans;
    vegetationSpans(objects,Frustum(c,960,600),c.eye,600,true,true,true,state,spans);
    assert(state.visibleByTier[2]==1&&state.visibleByTier[0]==1&&state.submitted==590);
    const auto visible=state.tiers;
    vegetationSpans(objects,Frustum(c,960,600),c.eye,600,true,true,false,state,spans);
    assert(state.tiers==visible&&state.submitted==1090); // hidden object's selected tier does not change
    // Camera rotation affects culling but not the projected-distance selection.
    c.forward={0,0,-1};c.right={-1,0,0};
    vegetationSpans(objects,Frustum(c,960,600),c.eye,600,true,true,true,state,spans);
    assert(state.tiers==visible&&state.submitted==500);
    c.eye={0,2,15};c.forward={0,0,1};c.right={1,0,0};
    vegetationSpans(objects,Frustum(c,960,600),c.eye,600,true,true,true,state,spans);
    assert(state.tiers[0]==Tier::High);
    c.eye={0,2,-80};
    vegetationSpans(objects,Frustum(c,960,600),c.eye,600,true,true,false,state,spans);
    assert(state.tiers[0]==Tier::Distant);
    vegetationSpans(objects,Frustum(c,960,600),c.eye,600,true,false,false,state,spans);
    assert(state.submitted==1090&&state.baseline==1090);
    vegetationSpans(objects,Frustum(c,960,600),c.eye,600,false,false,false,state,spans);
    assert(state.submitted==330&&state.baseline==330);
    VegetationObject patch;patch.groundCover=true;patch.bounds.include({4,0,3});patch.bounds.include({8,.4f,7});
    patch.levels={{{0,0},{0,18},{18,250}}};
    const std::vector<VegetationObject> grass{patch};
    assert(completeVegetation(grass,268));
    patch.groundCover=false;assert(!completeVegetation({patch},268));
    patch.groundCover=true;
    assert(baselineTier(patch,true)==Tier::Distant);
    assert(selectTier(patch,165,true,Tier::Low)==Tier::High);
    assert(selectTier(patch,145,true,Tier::High)==Tier::High);
    assert(selectTier(patch,145,true,Tier::Low)==Tier::Low);
    assert(selectTier(patch,51,true,Tier::Low)==Tier::Distant);
    assert(selectTier(patch,999,false,Tier::High)==Tier::Distant);
    c.eye={6,1,4};c.right={1,0,0};c.forward={0,0,1};state.reset();
    vegetationSpans(grass,Frustum(c,960,600),c.eye,600,true,true,false,state,spans);
    assert(state.coverSubmitted==250&&state.coverByTier[2]==1&&state.baseline==0&&state.submitted==250);
    vegetationSpans(grass,Frustum(c,960,600),c.eye,600,true,true,false,state,spans,false);
    assert(state.coverSubmitted==0&&spans.empty());
    // Flower clusters share the vegetation draw path, not its tree
    // thresholds, tree counters or ground-cover switch. No tier exists
    // in the lower scene. The high scene always retains the far bloom.
    VegetationObject flowers;
    flowers.flower=true;flowers.detailExtent=.55f;
    flowers.bounds.include({-.4f,0,10.f});flowers.bounds.include({.4f,.55f,10.7f});
    flowers.levels={{{0,0},{0,60},{60,180}}};
    const std::vector<VegetationObject> bouquet{flowers};
    assert(completeVegetation(bouquet,240));
    auto invalid=bouquet;invalid[0].detailExtent=0;
    assert(!completeVegetation(invalid,240));
    invalid=bouquet;invalid[0].groundCover=true;
    assert(!completeVegetation(invalid,240));
    invalid=bouquet;invalid[0].levels[1].count=0;
    assert(!completeVegetation(invalid,240));
    assert(baselineTier(flowers,true)==Tier::Low&&baselineTier(flowers,false)==Tier::Distant);
    assert(selectTier(flowers,42,true,Tier::Low)==Tier::High);
    assert(selectTier(flowers,37,true,Tier::High)==Tier::High);
    assert(selectTier(flowers,37,true,Tier::Low)==Tier::Low);
    assert(selectTier(flowers,31.9f,true,Tier::High)==Tier::Low);
    assert(selectTier(flowers,100,true,Tier::Distant)==Tier::High);
    assert(selectTier(flowers,100,false,Tier::High)==Tier::Distant);
    assert(projectedExtent(flowers.bounds,{0,0,0},600,.55f)<projectedExtent(flowers.bounds,{0,0,0},600));
    c={{0,1,0},{1,0,0},{0,1,0},{0,0,1}};state.reset();
    vegetationSpans(bouquet,Frustum(c,960,600),c.eye,600,true,true,true,state,spans,false);
    assert(state.flowerByTier[1]==1&&state.flowerSubmitted==60&&state.visibleByTier[1]==0&&state.coverSubmitted==0);
    c.eye={0,1,9};
    vegetationSpans(bouquet,Frustum(c,960,600),c.eye,600,true,true,true,state,spans,false);
    assert(state.flowerByTier[2]==1&&state.flowerSubmitted==180&&state.baseline==60);
    vegetationSpans(bouquet,Frustum(c,960,600),c.eye,600,true,false,true,state,spans,false);
    assert(state.flowerByTier[1]==1&&state.flowerSubmitted==60);
    vegetationSpans(bouquet,Frustum(c,960,600),c.eye,600,false,true,true,state,spans);
    assert(state.flowerSubmitted==0&&spans.empty());
    vegetationSpans(bouquet,Frustum(c,960,600),c.eye,600,true,true,true,state,spans,true,false);
    assert(state.flowerSubmitted==0&&spans.empty());
    std::cout<<"Flower cluster extent/tier hysteresis, low preset, visibility and independent counters passed\n";
    std::cout<<"Projected foliage LOD, hysteresis, visibility and range tests passed\n";
}
