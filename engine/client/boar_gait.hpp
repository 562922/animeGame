#pragma once
#include "pose.hpp"

namespace aincrad_render {
// Render-only diagonal trot. The phase is already integrated from actual
// enemy world distance; the stance counter-travel is scaled in world units
// for both ordinary and large animals. All four legs retain fixed lengths.
struct BoarJoint {float x{},y{},z{};};
struct BoarLeg {BoarJoint hip,knee,hoof;bool planted{};};
struct BoarGait {std::array<BoarLeg,4> legs;float bob{},weight{};};
inline constexpr float boarUpperLength=.222f,boarLowerLength=.221f;
inline constexpr float boarHoofGround=.09f;
inline constexpr float boarStanceFraction=.55f;
inline constexpr float boarReach=boarUpperLength+boarLowerLength-.005f;
inline float boarCycle(float phase)noexcept{
    if(!std::isfinite(phase))return 0.f;
    const float r=std::fmod(phase,poseTau)/poseTau;
    const float c=r<0.f?r+1.f:r;
    return c>=1.f?0.f:c;
}
inline BoarGait boarGait(const ActorPose& pose,float scale)noexcept{
    BoarGait gait;
    // Only valid authored scales are used by the caller. Bounding the
    // input also preserves the full-reach envelope for malformed probes.
    scale=std::isfinite(scale)?std::clamp(scale,1.f,1.32f):1.f;
    const float stride=std::isfinite(pose.stride)?std::clamp(pose.stride,0.f,1.f):0.f;
    const float ramp=std::min(1.f,stride/.5f);
    gait.weight=ramp*ramp*(3.f-2.f*ramp);
    const float cycle=boarCycle(pose.phase);
    const float rise=std::sin(cycle*poseTau);
    float hipY=.51f+gait.weight*(-.095f/scale+.012f*rise*rise);
    const float travel=boarCycleDistance/scale;
    const float half=travel*boarStanceFraction*.5f;
    constexpr float swingFraction=1.f-boarStanceFraction;
    for(unsigned i=0;i<gait.legs.size();++i){
        const float side=i%2?1.f:-1.f,front=i<2?1.f:-1.f;
        const float offset=i==0||i==3?0.f:.5f;
        const float raw=cycle+offset,t=raw>=1.f?raw-1.f:raw;
        auto& l=gait.legs[i];
        l.planted=t<boarStanceFraction;
        l.hip={side*.255f,0.f,front*.39f};
        l.hoof={side*.27f,boarHoofGround,front*.39f};
        if(l.planted){
            l.hoof.z+=gait.weight*(half-t*travel);
        }else{
            const float s=(t-boarStanceFraction)/swingFraction,s2=s*s,s3=s2*s;
            const float tangent=-travel*swingFraction;
            // Hermite interpolation matches the stance velocity at
            // lift-off and touchdown. Vertical lift has zero slope there.
            l.hoof.z+=gait.weight*(-half*(2.f*s3-3.f*s2+1.f)+half*(-2.f*s3+3.f*s2)
                +tangent*(s3-2.f*s2+s)+tangent*(s3-s2));
            const float lift=std::sin(.5f*poseTau*s);
            l.hoof.y+=.080f*gait.weight*lift*lift;
        }
        const float dx=l.hoof.x-l.hip.x,dz=l.hoof.z-l.hip.z;
        const float maxDy=std::sqrt(std::max(0.f,boarReach*boarReach-dx*dx-dz*dz));
        hipY=std::min(hipY,l.hoof.y+maxDy);
    }
    gait.bob=hipY-.51f;
    for(unsigned i=0;i<gait.legs.size();++i){
        auto& l=gait.legs[i];l.hip.y=hipY;
        const float dx=l.hoof.x-l.hip.x,dy=l.hoof.y-l.hip.y,dz=l.hoof.z-l.hip.z;
        const float d=std::sqrt(dx*dx+dy*dy+dz*dz),inv=1.f/d;
        const BoarJoint dir{dx*inv,dy*inv,dz*inv};
        const float along=(boarUpperLength*boarUpperLength-boarLowerLength*boarLowerLength+d*d)*.5f*inv;
        const float bend=std::sqrt(std::max(0.f,boarUpperLength*boarUpperLength-along*along));
        // Foreleg and hind-leg bends oppose each other toward the body,
        // with the pole projected perpendicular to the hip-to-hoof axis.
        const float pole=i<2?-1.f:1.f;
        const float k=pole/std::sqrt(std::max(1e-8f,1.f-dir.z*dir.z));
        l.knee={l.hip.x+dir.x*along-dir.x*dir.z*k*bend,
            l.hip.y+dir.y*along-dir.y*dir.z*k*bend,
            l.hip.z+dir.z*along+(1.f-dir.z*dir.z)*k*bend};
    }
    return gait;
}
} // namespace aincrad_render
