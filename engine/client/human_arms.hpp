#pragma once
#include "pose.hpp"

namespace aincrad_render {
// A local, presentation-only two-bone arm. It never changes the hit
// event, reach, damage, player heading or authoritative combat cooldown.
struct ArmJoint {float x{},y{},z{};};
inline ArmJoint operator+(ArmJoint a,ArmJoint b)noexcept{return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline ArmJoint operator-(ArmJoint a,ArmJoint b)noexcept{return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline ArmJoint operator*(ArmJoint a,float b)noexcept{return {a.x*b,a.y*b,a.z*b};}
inline float armDot(ArmJoint a,ArmJoint b)noexcept{return a.x*b.x+a.y*b.y+a.z*b.z;}
inline ArmJoint armUnit(ArmJoint a)noexcept{
    const float d=std::sqrt(armDot(a,a));
    return d>1e-7f?a*(1.f/d):ArmJoint{0,0,1};
}
inline ArmJoint armMix(ArmJoint a,ArmJoint b,float t)noexcept{return a+(b-a)*t;}
inline float armEase(float t)noexcept{
    t=std::clamp(t,0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline constexpr float upperArmLength=.305f,forearmLength=.277f;
inline constexpr float armMaxReach=upperArmLength+forearmLength-.005f;
inline constexpr float armMinReach=.13f;
inline constexpr float armSwingDuration=.36f;
struct HumanArm {ArmJoint shoulder,elbow,wrist,weapon;float attackWeight{};};
struct HumanStrike {float weight{},sweep{},wave{};};
inline HumanStrike humanStrike(float attackAge)noexcept{
    const float age=std::isfinite(attackAge)?std::clamp(attackAge,0.f,1.f):1.f;
    const float w=armEase(age/.055f)*(1.f-armEase((age-.24f)/(armSwingDuration-.24f)));
    const float sweep=armEase((age-.045f)/.195f);
    return {w,sweep,std::sin(.5f*poseTau*sweep)};
}

inline HumanArm humanArm(unsigned sideIndex,float walkingStep,float bob,float attackAge)noexcept{
    const bool right=sideIndex!=0;
    const float side=right?1.f:-1.f;
    const float step=std::isfinite(walkingStep)?std::clamp(walkingStep,-1.25f,1.25f):0.f;
    const float lift=std::isfinite(bob)?std::clamp(bob,0.f,.025f):0.f;
    HumanArm arm;
    arm.shoulder={side*.23f,1.40f+lift,0};
    const ArmJoint walking{side*.30f,.865f+lift,-step*.23f};
    const ArmJoint restingWeapon=armUnit({.12f,-.52f,.62f});
    // The hit is still registered at age zero by the existing sim. This
    // short visible response starts and ends at the current walking
    // pose (zero blend slope), rather than popping into or out of a
    // disconnected keyframe. It does not anticipate or defer the hit.
    const auto strikePose=humanStrike(attackAge);
    const float w=strikePose.weight,sweep=strikePose.sweep,wave=strikePose.wave;
    arm.attackWeight=w;
    const float yaw=1.35f-2.4f*sweep;
    const ArmJoint strike{.46f-.32f*sweep,1.16f+lift+.11f*wave-.045f*sweep,
        .18f+.20f*std::sin(.35f*poseTau*sweep)+.08f*sweep};
    const ArmJoint counterbalance{-.40f,1.08f+lift,-.10f};
    const ArmJoint target=armMix(walking,right?strike:counterbalance,w);
    const ArmJoint dir=armUnit(target-arm.shoulder);
    const float d=std::clamp(std::sqrt(armDot(target-arm.shoulder,target-arm.shoulder)),armMinReach,armMaxReach);
    arm.wrist=arm.shoulder+dir*d;
    // The outward/backward elbow pole gives a consistent arm plane in
    // idle, walking, preparation and recovery. Avoid the singular
    // parallel case defensively before normalizing the projection.
    const ArmJoint pole{side,-.24f,-.72f+.40f*w};
    ArmJoint bendDir=pole-dir*armDot(pole,dir);
    if(armDot(bendDir,bendDir)<1e-8f){
        const ArmJoint helper=std::abs(dir.y)<.85f?ArmJoint{0,1,0}:ArmJoint{0,0,1};
        bendDir=helper-dir*armDot(helper,dir);
    }
    bendDir=armUnit(bendDir);
    const float along=(upperArmLength*upperArmLength-forearmLength*forearmLength+d*d)/(2.f*d);
    const float bend=std::sqrt(std::max(0.f,upperArmLength*upperArmLength-along*along));
    arm.elbow=arm.shoulder+dir*along+bendDir*bend;
    const auto swung=armUnit({std::sin(yaw),.12f+.14f*wave,std::cos(yaw)});
    arm.weapon=right?armUnit(armMix(restingWeapon,swung,w)):restingWeapon;
    return arm;
}
} // namespace aincrad_render
