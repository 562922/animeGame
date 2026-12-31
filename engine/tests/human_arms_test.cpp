#include "../client/human_arms.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace aincrad_render;
static float length(ArmJoint x){return std::sqrt(armDot(x,x));}
static float distance(ArmJoint x,ArmJoint y){return length(x-y);}
static bool finite(ArmJoint x){return std::isfinite(x.x)&&std::isfinite(x.y)&&std::isfinite(x.z);}
int main(){
    unsigned samples=0;
    for(unsigned side=0;side<2;side++)for(float step:{-1.25f,-1.f,-.5f,0.f,.5f,1.f,1.25f})
        for(float bob:{0.f,.01f,.025f})for(unsigned a=0;a<=460;a++){
            const float age=a*.001f;
            const auto arm=humanArm(side,step,bob,age);
            assert(finite(arm.shoulder)&&finite(arm.elbow)&&finite(arm.wrist)&&finite(arm.weapon));
            assert(std::abs(distance(arm.shoulder,arm.elbow)-upperArmLength)<2e-5f);
            assert(std::abs(distance(arm.elbow,arm.wrist)-forearmLength)<2e-5f);
            assert(std::abs(length(arm.weapon)-1.f)<2e-5f);
            // The actual fitted-limb basis uses +Z as its helper below
            // this threshold. Neither authored arm segment crosses it.
            assert(std::abs(armUnit(arm.elbow-arm.shoulder).z)<.93f);
            assert(std::abs(armUnit(arm.wrist-arm.elbow).z)<.93f);
            assert(arm.attackWeight>=0&&arm.attackWeight<=1.f);
            const auto rest=humanArm(side,step,bob,1.f);
            if(a==0||a>=360){
                assert(distance(arm.wrist,rest.wrist)<1e-6f&&distance(arm.elbow,rest.elbow)<1e-6f);
                assert(distance(arm.weapon,rest.weapon)<1e-6f);
            }
            if(side){
                // Existing sword dimensions: hilt from wrist-.10 and
                // tip wrist+1.10; guard/body clearance in local pose.
                const auto tip=arm.wrist+arm.weapon*1.10f;
                assert(tip.y>.10f&&arm.wrist.y>.80f);
                assert(arm.weapon.z>.15f&&std::abs(arm.weapon.y)<.80f);
            }
            ++samples;
        }
    // Smooth start and recovery, no pop when the observed age resets
    // from a finished swing. Check derivative at both blend boundaries.
    constexpr float eps=.0001f;
    for(unsigned side=0;side<2;side++)for(float step:{-1.f,0.f,1.f}){
        const auto idle=humanArm(side,step,.01f,1.f);
        const auto start=humanArm(side,step,.01f,0.f);
        const auto after=humanArm(side,step,.01f,eps);
        const auto before=humanArm(side,step,.01f,.36f-eps);
        const auto end=humanArm(side,step,.01f,.36f);
        assert(distance(idle.wrist,start.wrist)<1e-6f&&distance(idle.wrist,end.wrist)<1e-6f);
        assert(distance(after.wrist,start.wrist)/eps<.05f);
        assert(distance(before.wrist,end.wrist)/eps<.05f);
        assert(distance(after.elbow,start.elbow)/eps<.08f&&distance(before.elbow,end.elbow)/eps<.08f);
        assert(distance(after.weapon,start.weapon)/eps<.1f&&distance(before.weapon,end.weapon)/eps<.1f);
    }
    const auto straight=humanArm(1,0,0,.14f);
    assert(straight.attackWeight>.99f&&straight.wrist.z>.30f&&straight.weapon.z>.8f);
    const auto recover=humanArm(1,0,0,.26f);
    assert(recover.weapon.x<-.35f&&recover.wrist.z>.25f);
    const auto invalid=humanArm(1,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::quiet_NaN());
    assert(invalid.attackWeight==0.f&&finite(invalid.elbow)&&finite(invalid.wrist));
    std::cout<<"Human arms: "<<samples<<" pose samples; fixed two-bone length, unit blade, clearance, smooth contact/recovery and invalid-input safety PASS\n";
}
