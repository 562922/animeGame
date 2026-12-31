#pragma once
#include "human_arms.hpp"
#include "human_gait.hpp"

namespace aincrad_render {
// Upper-body rotation in the existing root's local frame. Angles do
// not modify simulation heading, position, collisions or hit timing.
struct HumanTorso {float yaw{},pitch{},headYaw{},headPitch{};};
inline HumanTorso humanTorso(const ActorPose& pose,bool strikeEnabled=true)noexcept{
    const float stride=std::isfinite(pose.stride)?std::clamp(pose.stride,0.f,1.f):0.f;
    const float phase=gaitCycle(pose.phase)*poseTau;
    const auto strike=strikeEnabled?humanStrike(pose.attackAge):HumanStrike{};
    const float w=strike.weight;
    // As the left foot reaches forward, its shoulder counter-rotates
    // backward. The strike smoothly borrows that torso rotation,
    // loading on the weapon side then following through across center.
    const float yaw=-.115f*stride*std::cos(phase)*(1.f-.7f*w)
        +(.235f-.45f*strike.sweep)*w;
    const float pitch=.045f*stride*(1.f-.6f*w)+w*(.020f+.045f*strike.wave);
    // Retain a root-directed gaze without detaching the head from its
    // translated neck pivot. These are local counter rotations.
    return {yaw,pitch,-.78f*yaw,-.72f*pitch};
}
} // namespace aincrad_render
