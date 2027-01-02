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
    const auto group=makeRangeGroups(ranges);assert(group.size()==1&&group[0].span.count==12);
    std::vector<DrawSpan> grouped;
    visibleSpans(ranges,f,spans,true);visibleSpansGrouped(ranges,group,f,grouped,true);
    const auto same=[](const auto& a,const auto& b){
        return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),[](auto p,auto q){return p.first==q.first&&p.count==q.count;});
    };
    assert(same(spans,grouped)&&makeRangeGroups(invalid).empty());
    assert(f.classifyGroup(box(0,0,5))==FrustumGroup::Inside);
    assert(f.classifyGroup(box(0,0,-5))==FrustumGroup::Outside);
    assert(f.classifyGroup(box(0,0,.42f,.2f))==FrustumGroup::Partial);
    assert(f.classifyGroup(Bounds{})==FrustumGroup::Partial);
    std::vector<SpatialRange> grid;
    std::size_t next=0;
    for(int x=-120;x<=120;x+=8)for(int z=-120;z<=120;z+=8){
        const auto b=box(float(x),float((x+z)%7),float(z),1.f);grid.push_back({next,3,b});next+=3;
    }
    const auto coarse=makeRangeGroups(grid);assert(!coarse.empty());
    unsigned checks=0;
    for(float x:{-55.f,0.f,49.f})for(float z:{-55.f,0.f,49.f})for(unsigned yaw=0;yaw<64;yaw++){
        const auto a=6.2831853f*float(yaw)/64.f;
        const Camera c{{x,3.f,z},{std::cos(a),0,-std::sin(a)},{0,1,0},{std::sin(a),0,std::cos(a)}};
        for(const auto dims:std::array<std::array<int,2>,3>{{{960,600},{390,844},{1920,1080}}}){
            Frustum view(c,dims[0],dims[1]);visibleSpans(grid,view,spans,true);visibleSpansGrouped(grid,coarse,view,grouped,true);
            assert(same(spans,grouped));++checks;
        }
    }
    const Camera broken{{std::numeric_limits<float>::infinity(),0,0},{1,0,0},{0,1,0},{0,0,1}};
    Frustum brokenView(broken,960,600);visibleSpans(grid,brokenView,spans,true);visibleSpansGrouped(grid,coarse,brokenView,grouped,true);assert(same(spans,grouped));
    const Camera extreme{{0,0,0},{1e35f,0,0},{0,1e35f,0},{0,0,1e35f}};
    Frustum extremeView(extreme,960,600);visibleSpans(grid,extremeView,spans,true);visibleSpansGrouped(grid,coarse,extremeView,grouped,true);assert(same(spans,grouped));
    const Camera remote{{-1e33f,1e33f,1e33f},{1,0,0},{0,1,0},{0,0,1}};
    Frustum remoteView(remote,960,600);visibleSpans(grid,remoteView,spans,true);visibleSpansGrouped(grid,coarse,remoteView,grouped,true);assert(same(spans,grouped));
    Frustum invalidView(cam,0,0);visibleSpans(grid,invalidView,spans,true);visibleSpansGrouped(grid,coarse,invalidView,grouped,true);assert(same(spans,grouped));
    visibleSpans(grid,f,spans,false);visibleSpansGrouped(grid,coarse,f,grouped,false);assert(same(spans,grouped));
    std::cout<<"Grouped frustum: "<<checks<<" exact grid/camera spans, clip boundary and invalid camera fail-open PASS\n";
    std::cout<<"Contiguous static refinement: exact partitions, conservative bounds, overlap no-split and bounded recursion PASS\n";
    std::cout<<"Conservative frustum and contiguous draw-range tests passed\n";
}
