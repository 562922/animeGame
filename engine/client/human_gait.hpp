#pragma once
#include "pose.hpp"

namespace aincrad_render {
// Presentation-only gait, driven by the existing distance-phased pose.
// No input, simulation position, collision, attack reach or timing changes.
struct GaitJoint {float x{},y{},z{};};
struct GaitLeg {GaitJoint hip,knee,ankle;float pitch{};bool planted{};};
struct HumanGait {std::array<GaitLeg,2> legs;float bob{};};
inline constexpr float thighLength=.432f,shinLength=.443f;
inline constexpr float ankleGround=.105f;
inline constexpr float gaitReach=thighLength+shinLength-.006f;

inline float gaitCycle(float phase)noexcept{
    if(!std::isfinite(phase))return 0.f;
    const float cycles=std::fmod(phase,poseTau)/poseTau;
    const float c=cycles<0.f?cycles+1.f:cycles;
    return c>=1.f?0.f:c;
}
inline HumanGait humanGait(const ActorPose& pose)noexcept{
    HumanGait gait;
    const float stride=std::isfinite(pose.stride)?std::clamp(pose.stride,0.f,1.f):0.f;
    const float cycle=gaitCycle(pose.phase);
    // Contact poses are low and mid-stance is high; bounds remain within
    // the existing nonnegative bob range used by the head/caster LOD.
    const float rise=std::sin(cycle*poseTau);
    gait.bob=.020f*stride*rise*rise;
    constexpr float halfTravel=humanCycleDistance*.25f; // 0.75 m stance travel
    float pelvis=.970f-.080f*stride+gait.bob;
    for(unsigned i=0;i<2;++i){
        const float side=i?1.f:-1.f;
        const bool first=cycle<.5f;
        const float t=i?(first?cycle+.5f:cycle-.5f):cycle;
        auto& leg=gait.legs[i];
        leg.planted=first!=(i==1);
        leg.hip.x=side*.11f;
        leg.ankle={side*.115f,ankleGround,0};
        if(leg.planted){
            // The foot travels backwards exactly as far as the root
            // advances in a straight full-stride half-cycle.
            leg.ankle.z=halfTravel*(1.f-4.f*t)*stride;
        }else{
            const float s=2.f*t-1.f,s2=s*s,s3=s2*s;
            // Cubic Hermite swing, matching the stance phase's velocity
            // at both contacts instead of stopping or teleporting there.
            const float z=halfTravel*(-(2*s3-3*s2+1)+(-2*s3+3*s2)
                -2*(s3-2*s2+s)-2*(s3-s2));
            leg.ankle.z=z*stride;
            const float wave=std::sin(.5f*poseTau*s);
            const float lift=wave*wave*stride;
            leg.ankle.y+=.145f*lift;
            leg.pitch=.20f*std::sin(poseTau*s)*lift;
        }
        // Lower the pelvis if either target approaches the leg's reach.
        // This keeps both knees articulated without stretching or
        // silently shifting a contact point.
        const float dx=leg.ankle.x-leg.hip.x,dz=leg.ankle.z;
        const float maxVertical=std::sqrt(std::max(0.f,gaitReach*gaitReach-dx*dx-dz*dz));
        pelvis=std::min(pelvis,leg.ankle.y+maxVertical);
    }
    for(auto& leg:gait.legs){
        leg.hip.y=pelvis;
        const float dx=leg.ankle.x-leg.hip.x,dy=leg.ankle.y-pelvis,dz=leg.ankle.z;
        const float d=std::sqrt(dx*dx+dy*dy+dz*dz),inv=1.f/d;
        const GaitJoint dir{dx*inv,dy*inv,dz*inv};
        // Two-bone analytic IK. The projected forward axis chooses a
        // consistent forward-facing knee plane for every contact/swing.
        const float along=(thighLength*thighLength-shinLength*shinLength+d*d)*.5f*inv;
        const float bend=std::sqrt(std::max(0.f,thighLength*thighLength-along*along));
        const float normalLength=std::sqrt(std::max(1e-8f,1.f-dir.z*dir.z));
        const GaitJoint forward{-dir.x*dir.z/normalLength,-dir.y*dir.z/normalLength,
            (1.f-dir.z*dir.z)/normalLength};
        leg.knee={leg.hip.x+dir.x*along+forward.x*bend,pelvis+dir.y*along+forward.y*bend,
            dir.z*along+forward.z*bend};
    }
    return gait;
}
} // namespace aincrad_render
