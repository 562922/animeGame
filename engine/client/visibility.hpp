#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>
namespace aincrad_render {
struct CullPoint {float x{},y{},z{};};
inline CullPoint plus(CullPoint a,CullPoint b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline CullPoint scale(CullPoint a,float k){return {a.x*k,a.y*k,a.z*k};}
inline float product(CullPoint a,CullPoint b){return a.x*b.x+a.y*b.y+a.z*b.z;}
template<class P> CullPoint cullPoint(P p){return {p.x,p.y,p.z};}
struct Bounds {
    CullPoint lo{std::numeric_limits<float>::infinity(),std::numeric_limits<float>::infinity(),std::numeric_limits<float>::infinity()};
    CullPoint hi{-std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity()};
    void include(CullPoint p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    bool valid()const{
        return lo.x<=hi.x&&lo.y<=hi.y&&lo.z<=hi.z&&std::isfinite(lo.x)&&std::isfinite(hi.x)&&
            std::isfinite(lo.y)&&std::isfinite(hi.y)&&std::isfinite(lo.z)&&std::isfinite(hi.z);
    }
};
struct SpatialRange {std::size_t first{},count{};Bounds bounds;};
struct DrawSpan {std::size_t first{},count{};};
enum class FrustumGroup { Outside, Partial, Inside };
class Frustum {
    struct Plane {CullPoint n;float offset;};
    std::array<Plane,6> planes{};
    CullPoint eye{};
    bool usable{},groupSafe{};
public:
    // Conservative AABB test against the same asymmetric clip volume as the
    // current native world shader: x=projX*right, y=1.72*up-.04*z, w=z.
    template<class Camera>
    Frustum(const Camera& cam,int w,int h){
        if(w<=0||h<=0)return;
        eye=cullPoint(cam.eye);
        const auto r=cullPoint(cam.right),u=cullPoint(cam.up),f=cullPoint(cam.forward);
        const float x=1.72f*float(h)/float(w);
        planes={{{f,-.42f},{scale(f,-1),180.f},
            {plus(f,scale(r,x)),0},{plus(f,scale(r,-x)),0},
            {plus(scale(f,.96f),scale(u,1.72f)),0},
            {plus(scale(f,1.04f),scale(u,-1.72f)),0}}};
        usable=true;
        groupSafe=std::all_of(planes.begin(),planes.end(),[](const auto& p){
            return std::isfinite(p.n.x)&&std::isfinite(p.n.y)&&std::isfinite(p.n.z)&&
                std::max({std::abs(p.n.x),std::abs(p.n.y),std::abs(p.n.z)})<=32.f;
        });
    }
    // Classify a validated enclosing AABB. A signed support minimum
    // and maximum bound every child's original support value. Inflate
    // the margin using the largest absolute displacement on each axis
    // (two times the leaf margin) before wholesale accept/reject.
    // Uncertain/non-finite arithmetic always falls back to leaf tests.
    FrustumGroup classifyGroup(const Bounds& b,unsigned* mask=nullptr)const{
        if(mask)*mask=63u;
        if(!usable)return FrustumGroup::Inside;
        if(!groupSafe||!b.valid())return FrustumGroup::Partial;
        const CullPoint lo{b.lo.x-eye.x,b.lo.y-eye.y,b.lo.z-eye.z},
                        hi{b.hi.x-eye.x,b.hi.y-eye.y,b.hi.z-eye.z};
        const float margin=.004f+.00004f*(std::max(std::abs(lo.x),std::abs(hi.x))+
            std::max(std::abs(lo.y),std::abs(hi.y))+std::max(std::abs(lo.z),std::abs(hi.z)));
        // Keep arithmetic far from overflow, even with unusual finite
        // inputs. Legacy leaf fail-open semantics remain the fallback.
        if(!std::isfinite(margin)||margin>40.f)return FrustumGroup::Partial;
        unsigned partial=0;
        for(unsigned k=0;k<planes.size();++k){
            const auto& p=planes[k];
            const CullPoint a{p.n.x>=0?lo.x:hi.x,p.n.y>=0?lo.y:hi.y,p.n.z>=0?lo.z:hi.z};
            const float lower=product(p.n,a)+p.offset;
            if(std::isfinite(lower)&&lower>margin)continue;
            partial|=1u<<k;
            const CullPoint q{p.n.x>=0?hi.x:lo.x,p.n.y>=0?hi.y:lo.y,p.n.z>=0?hi.z:lo.z};
            const float upper=product(p.n,q)+p.offset;
            if(std::isfinite(upper)&&upper < -margin)return FrustumGroup::Outside;
        }
        if(mask)*mask=partial;
        return partial?FrustumGroup::Partial:FrustumGroup::Inside;
    }
private:
    template<bool masked>
    bool test(const Bounds& b,unsigned mask)const{
        if(!usable||!b.valid())return true; // unknown bounds never disappear
        for(unsigned k=0;k<planes.size();++k){
            if constexpr(masked)if(!(mask&(1u<<k)))continue;
            const auto& p=planes[k];
            const CullPoint q{(p.n.x>=0?b.hi.x:b.lo.x)-eye.x,
                (p.n.y>=0?b.hi.y:b.lo.y)-eye.y,(p.n.z>=0?b.hi.z:b.lo.z)-eye.z};
            const float v=product(p.n,q)+p.offset;
            // Inflate the acceptance region to tolerate floating-point
            // error near a clip plane rather than falsely dropping geometry.
            const float margin=.002f+.00002f*(std::abs(q.x)+std::abs(q.y)+std::abs(q.z));
            if(std::isfinite(v)&&v < -margin)return false;
        }
        return true;
    }
public:
    bool visible(const Bounds& b)const{return test<false>(b,63u);}
    bool visibleMasked(const Bounds& b,unsigned mask)const{return test<true>(b,mask);}
};
inline bool completeRanges(const std::vector<SpatialRange>& ranges,std::size_t size){
    std::size_t next=0;
    for(const auto& r:ranges){
        if(r.first!=next||r.count==0||r.count>size-next||!r.bounds.valid())return false;
        next+=r.count;
    }
    return next==size;
}
// Refine a coarse range into conservative contiguous subranges without
// changing mesh ordering. The cost is weighted AABB half-surface area;
// preserve small or highly overlapping groups rather than creating
// hundreds of calls. Fixed depth bounds startup work and draw metadata.
inline Bounds mergedBounds(Bounds a,const Bounds& b){
    if(b.valid()){a.include(b.lo);a.include(b.hi);}return a;
}
inline double rangeArea(const Bounds& b){
    if(!b.valid())return 0.;
    const double x=double(b.hi.x)-b.lo.x,y=double(b.hi.y)-b.lo.y,z=double(b.hi.z)-b.lo.z;
    return x*y+y*z+z*x;
}
inline std::vector<SpatialRange> refineContiguous(const std::vector<Bounds>& units){
    if(units.empty()||std::any_of(units.begin(),units.end(),[](const auto& b){return !b.valid();}))return {};
    constexpr std::size_t minimum=24,splitMinimum=64;
    constexpr unsigned maxDepth=3;
    std::vector<SpatialRange> out;out.reserve(1u<<maxDepth);
    const auto visit=[&](const auto& self,std::size_t first,std::size_t count,unsigned depth)->void{
        Bounds parent;for(std::size_t j=0;j<count;j++)parent=mergedBounds(parent,units[first+j]);
        if(depth==maxDepth||count<splitMinimum||rangeArea(parent)<=0.){
            out.push_back({first,count,parent});return;
        }
        // Prefix/suffix union scans allow candidate boundaries without
        // resampling every triangle. All actual triangle extents are
        // retained; centroid relocation and VBO reordering are forbidden.
        std::vector<Bounds> prefix(count),suffix(count);
        prefix[0]=units[first];suffix[count-1]=units[first+count-1];
        for(std::size_t j=1;j<count;j++){
            prefix[j]=mergedBounds(prefix[j-1],units[first+j]);
            suffix[count-1-j]=mergedBounds(suffix[count-j],units[first+count-1-j]);
        }
        const double original=rangeArea(parent)*double(count);
        double best=original*.80;std::size_t split=0;
        for(std::size_t j=minimum;j+minimum<=count;j+=8){
            const double cost=rangeArea(prefix[j-1])*double(j)+rangeArea(suffix[j])*double(count-j);
            if(cost<best){best=cost;split=j;}
        }
        if(!split){out.push_back({first,count,parent});return;}
        self(self,first,split,depth+1);self(self,first+split,count-split,depth+1);
    };
    visit(visit,0,units.size(),0);
    return out;
}
// Merge contiguous visible ranges into one draw, preserving buffer ordering.
inline void visibleSpans(const std::vector<SpatialRange>& ranges,const Frustum& frustum,
                         std::vector<DrawSpan>& spans,bool enabled=true){
    spans.clear();
    for(const auto& r:ranges){
        if(!r.count||(enabled&&!frustum.visible(r.bounds)))continue;
        if(!spans.empty()&&spans.back().first+spans.back().count==r.first)spans.back().count+=r.count;
        else spans.push_back({r.first,r.count});
    }
}
// Coarse groups contain consecutive already-validated leaf ranges.
// This is not a replacement culling heuristic: only unambiguous group
// classifications skip individual leaf tests, preserving span order and
// the prior conservative decisions at every near/side/far boundary.
struct RangeGroup {std::size_t first{},count{};DrawSpan span;Bounds bounds;};
inline std::vector<RangeGroup> makeRangeGroups(const std::vector<SpatialRange>& ranges){
    constexpr std::size_t groupSize=8;
    std::vector<RangeGroup> groups;groups.reserve((ranges.size()+groupSize-1)/groupSize);
    std::size_t next=0;
    for(std::size_t i=0;i<ranges.size();){
        RangeGroup g;g.first=i;g.span.first=next;
        const auto end=std::min(ranges.size(),i+groupSize);
        for(;i<end;++i){
            const auto& r=ranges[i];
            if(r.first!=next||!r.count||!r.bounds.valid()||r.count>std::numeric_limits<std::size_t>::max()-next)return {};
            next+=r.count;g.bounds=mergedBounds(g.bounds,r.bounds);++g.count;
        }
        g.span.count=next-g.span.first;groups.push_back(g);
    }
    return groups;
}
inline void visibleSpansGrouped(const std::vector<SpatialRange>& ranges,const std::vector<RangeGroup>& groups,
    const Frustum& frustum,std::vector<DrawSpan>& spans,bool enabled=true){
    if(groups.empty()||groups.back().first+groups.back().count!=ranges.size()){
        visibleSpans(ranges,frustum,spans,enabled);return;
    }
    spans.clear();
    const auto append=[&](DrawSpan span){
        if(!spans.empty()&&spans.back().first+spans.back().count==span.first)spans.back().count+=span.count;
        else spans.push_back(span);
    };
    if(!enabled){append({groups.front().span.first,
        groups.back().span.first+groups.back().span.count-groups.front().span.first});return;}
    for(const auto& g:groups){
        unsigned mask=63u;const auto state=frustum.classifyGroup(g.bounds,&mask);
        if(state==FrustumGroup::Inside){append(g.span);continue;}
        if(state==FrustumGroup::Outside)continue;
        for(std::size_t i=g.first;i<g.first+g.count;++i){
            const auto& r=ranges[i];if(frustum.visibleMasked(r.bounds,mask))append({r.first,r.count});
        }
    }
}
} // namespace aincrad_render
