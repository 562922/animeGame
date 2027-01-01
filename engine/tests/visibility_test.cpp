#include "../client/visibility.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
struct Camera{CullPoint eye,right,up,forward;};
Bounds box(float x,float y,float z,float r=.1f){
    Bounds b;b.include({x-r,y-r,z-r});b.include({x+r,y+r,z+r});return b;
}
int main(){
    const Camera cam{{0,0,0},{1,0,0},{0,1,0},{0,0,1}};
    Frustum f(cam,960,600);
    assert(f.visible(box(0,0,5)));
    assert(!f.visible(box(0,0,-5)));
    assert(!f.visible(box(0,0,190)));
    assert(!f.visible(box(20,0,10)));
    assert(!f.visible(box(-20,0,10)));
    assert(!f.visible(box(0,10,10)));
    assert(!f.visible(box(0,-10,10)));
    assert(f.visible(box(0,0,.42f,.2f)));
    assert(f.visible(box(10.f/(1.72f*600.f/960.f),0,10,.1f)));
    // A large object straddling the view is not culled by its center.
    assert(f.visible(box(20,0,10,16)));
    assert(f.visible(Bounds{})); // fail open for missing extent
    const Camera turned{{0,0,0},{0,0,-1},{0,1,0},{1,0,0}};
    Frustum rotated(turned,960,600);
    assert(rotated.visible(box(10,0,0)));assert(!rotated.visible(box(0,0,10)));
    const Camera moved{{11,2,4},{1,0,0},{0,1,0},{0,0,1}};
    Frustum translated(moved,600,960);
    assert(translated.visible(box(11,2,14)));assert(!translated.visible(box(0,2,14)));
    const std::vector<SpatialRange> ranges{{0,3,box(0,0,5)},{3,3,box(0,0,6)},{6,3,box(0,0,-6)},{9,3,box(0,0,8)}};
    assert(completeRanges(ranges,12)&&!completeRanges(ranges,13));
    auto invalid=ranges;invalid[1].first=4;assert(!completeRanges(invalid,12));
    std::vector<DrawSpan> spans;
    visibleSpans(ranges,f,spans,true);
    assert(spans.size()==2&&spans[0].first==0&&spans[0].count==6&&spans[1].first==9&&spans[1].count==3);
    visibleSpans(ranges,f,spans,false);assert(spans.size()==1&&spans[0].count==12);
    // Subdivision never changes input order. Two disjoint contiguous
    // clusters split; interleaved identical extents do not multiply draws.
    std::vector<Bounds> clustered(128);
    for(unsigned i=0;i<clustered.size();i++)clustered[i]=box(i<64?-10.f:10.f,0,5.f+float(i%8)*.01f,.2f);
    const auto refined=refineContiguous(clustered);
    assert(refined.size()==2&&completeRanges(refined,clustered.size()));
    assert(refined[0].first==0&&refined[0].count==64&&refined[1].first==64&&refined[1].count==64);
    for(const auto& r:refined)for(std::size_t j=r.first;j<r.first+r.count;j++){
        const auto& b=clustered[j];assert(r.bounds.lo.x<=b.lo.x&&r.bounds.lo.y<=b.lo.y&&r.bounds.lo.z<=b.lo.z&&
            r.bounds.hi.x>=b.hi.x&&r.bounds.hi.y>=b.hi.y&&r.bounds.hi.z>=b.hi.z);
    }
    std::vector<Bounds> overlap(512,box(0,0,5,1.f));
    const auto stable=refineContiguous(overlap);assert(stable.size()==1&&stable[0].count==512);
    overlap[20]=Bounds{};assert(refineContiguous(overlap).empty()&&refineContiguous({}).empty());
    std::vector<Bounds> spaced;for(unsigned i=0;i<512;i++)spaced.push_back(box(float(i)*.1f,0,5,.03f));
    const auto bounded=refineContiguous(spaced);assert(completeRanges(bounded,spaced.size())&&bounded.size()<=8&&bounded.size()>1);
    std::cout<<"Contiguous static refinement: exact partitions, conservative bounds, overlap no-split and bounded recursion PASS\n";
    std::cout<<"Conservative frustum and contiguous draw-range tests passed\n";
}
