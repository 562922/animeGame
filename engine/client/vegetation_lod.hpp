#pragma once
#include "visibility.hpp"
#include <array>
#include <cstdint>

namespace aincrad_render {
enum class VegetationTier : std::uint8_t { Distant, Low, High };
inline constexpr std::size_t tierIndex(VegetationTier t){return std::size_t(t);}
struct VegetationObject {
    Bounds bounds;
    std::array<DrawSpan,3> levels{}; // distant, low, high
    bool backdrop{},groundCover{},flower{};
    float detailExtent{}; // max individual plant extent inside a flower cluster
};
// Keep the earlier region/preset choices as a diagnostic baseline and as
// the fixed independent light-pass mesh. Never select a camera-dependent
// shadow caster; a tree outside the view can still cast a visible shadow.
inline VegetationTier baselineTier(const VegetationObject& object,bool high){
    if(object.flower)return high?VegetationTier::Low:VegetationTier::Distant;
    return object.groundCover||object.backdrop?VegetationTier::Distant:high?VegetationTier::High:VegetationTier::Low;
}
inline bool completeVegetation(const std::vector<VegetationObject>& objects,std::size_t size){
    std::size_t next=0;
    for(const auto& o:objects){
        if(!o.bounds.valid()||(o.flower&&(o.groundCover||o.backdrop||!std::isfinite(o.detailExtent)||o.detailExtent<=0.f||o.levels[0].count)))return false;
        for(std::size_t i=0;i<o.levels.size();i++){
            const auto s=o.levels[i];
            if(s.first!=next||s.count>size-next||(!s.count&&!(o.backdrop&&i==2)&&!((o.groundCover||o.flower)&&i==0)))return false;
            next+=s.count;
        }
    }
    return next==size;
}
// Approximate conservative on-screen extent from the nearest point of a
// shared enclosing AABB. Orientation-independent distance avoids LOD
// thrashing just because the player rotates the camera. Near/unknown
// geometry stays at its maximum allowed tier.
inline float projectedExtent(const Bounds& b,CullPoint eye,int sceneHeight,float detailExtent=0.f){
    if(!b.valid()||sceneHeight<=0||
        !std::isfinite(eye.x)||!std::isfinite(eye.y)||!std::isfinite(eye.z))
        return std::numeric_limits<float>::infinity();
    const auto d=[](float p,float l,float h){return std::max({l-p,0.f,p-h});};
    const CullPoint delta{d(eye.x,b.lo.x,b.hi.x),d(eye.y,b.lo.y,b.hi.y),d(eye.z,b.lo.z,b.hi.z)};
    const float distance=std::sqrt(product(delta,delta));
    const float extent=detailExtent>0.f?detailExtent:std::max({b.hi.x-b.lo.x,b.hi.y-b.lo.y,b.hi.z-b.lo.z});
    return .86f*sceneHeight*extent/std::max(distance,.42f);
}
inline VegetationTier selectTier(const VegetationObject& object,float pixels,bool high,VegetationTier previous){
    if(object.flower){
        // Keep the former high flower as the far tier; refine a whole
        // authored cluster only when an individual plant is large enough.
        if(!high)return VegetationTier::Distant;
        return !std::isfinite(pixels)||pixels>=(previous==VegetationTier::High?32.f:42.f)?VegetationTier::High:VegetationTier::Low;
    }
    if(object.groundCover){
        if(!high)return VegetationTier::Distant;
        if(pixels>=(previous==VegetationTier::High?135.f:165.f))return VegetationTier::High;
        if(pixels>=(tierIndex(previous)>=1?52.f:68.f))return VegetationTier::Low;
        return VegetationTier::Distant;
    }
    // Backdrop never exceeds Low; the low preset never exceeds its
    // original region budget. Threshold hysteresis prevents oscillation.
    const auto ceiling=object.backdrop?(high?VegetationTier::Low:VegetationTier::Distant):
        (high?VegetationTier::High:VegetationTier::Low);
    if(ceiling==VegetationTier::High&&pixels>=(previous==VegetationTier::High?155.f:195.f))
        return VegetationTier::High;
    if(tierIndex(ceiling)>=tierIndex(VegetationTier::Low)&&pixels>=(tierIndex(previous)>=1?68.f:92.f))
        return VegetationTier::Low;
    return VegetationTier::Distant;
}
struct VegetationSelection {
    std::vector<VegetationTier> tiers;
    std::array<std::size_t,3> visibleByTier{},coverByTier{},flowerByTier{};
    std::size_t submitted{},baseline{},coverSubmitted{},flowerSubmitted{};
    void reset(){tiers.clear();}
};
inline void vegetationSpans(const std::vector<VegetationObject>& objects,const Frustum& frustum,
                            CullPoint eye,int sceneHeight,bool high,bool lod,bool culling,
                            VegetationSelection& state,std::vector<DrawSpan>& spans,bool cover=true,bool treesEnabled=true){
    spans.clear();state.visibleByTier.fill(0);state.coverByTier.fill(0);state.flowerByTier.fill(0);state.submitted=state.baseline=state.coverSubmitted=state.flowerSubmitted=0;
    if(state.tiers.size()!=objects.size()){
        state.tiers.clear();state.tiers.reserve(objects.size());
        for(const auto& o:objects)state.tiers.push_back(baselineTier(o,high));
    }
    for(std::size_t i=0;i<objects.size();i++){
        const auto& o=objects[i];
        if(!treesEnabled&&!o.groundCover)continue;
        const auto base=baselineTier(o,high);
        state.baseline+=o.levels[tierIndex(base)].count;
        const auto selected=lod&&(!o.groundCover||cover)?selectTier(o,projectedExtent(o.bounds,eye,sceneHeight,o.flower?o.detailExtent:0.f),high,state.tiers[i]):base;
        state.tiers[i]=selected;
        if(culling&&!frustum.visible(o.bounds))continue;
        const auto span=o.levels[tierIndex(selected)];
        if(!span.count)continue;
        if(o.groundCover){++state.coverByTier[tierIndex(selected)];state.coverSubmitted+=span.count;}
        else if(o.flower){++state.flowerByTier[tierIndex(selected)];state.flowerSubmitted+=span.count;}
        else ++state.visibleByTier[tierIndex(selected)];
        state.submitted+=span.count;
        if(!spans.empty()&&spans.back().first+spans.back().count==span.first)spans.back().count+=span.count;
        else spans.push_back(span);
    }
}
} // namespace aincrad_render
