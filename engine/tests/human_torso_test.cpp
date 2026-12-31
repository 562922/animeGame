#include "../client/human_torso.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace aincrad_render;
static float difference(HumanTorso a,HumanTorso b){
    return std::max({std::abs(a.yaw-b.yaw),std::abs(a.pitch-b.pitch),
        std::abs(a.headYaw-b.headYaw),std::abs(a.headPitch-b.headPitch)});
}
int main(){
    unsigned samples=0;
    for(float stride:{0.f,.1f,.5f,1.f})for(int k=-32;k<=32;k++)
        for(unsigned j=0;j<=460;j++){
            const ActorPose p{0,float(k)*poseTau/32.f,stride,float(j)*.001f};
            const auto a=humanTorso(p),noAttack=humanTorso(p,false);
            assert(std::isfinite(a.yaw)&&std::isfinite(a.pitch));
            assert(std::abs(a.yaw)<=.271f&&a.pitch>=0.f&&a.pitch<=.084f);
            assert(std::abs(a.yaw+a.headYaw)<=.06f&&std::abs(a.pitch+a.headPitch)<=.024f);
            if(j==0||j>=360)assert(difference(a,noAttack)<1e-7f);
            ++samples;
        }
    constexpr float eps=.0001f;
    for(float stride:{0.f,.5f,1.f})for(float phase:{0.f,.5f,3.f,6.f}){
        ActorPose p{0,phase,stride,0};
        const auto idle=humanTorso(p,false);
        assert(difference(humanTorso(p),idle)==0.f);
        p.attackAge=eps;assert(difference(humanTorso(p),idle)/eps<.05f);
        p.attackAge=armSwingDuration-eps;assert(difference(humanTorso(p),idle)/eps<.05f);
        p.attackAge=armSwingDuration;assert(difference(humanTorso(p),idle)==0.f);
        p.attackAge=1.f;assert(difference(humanTorso(p),idle)==0.f);
    }
    const auto forward=humanTorso({0,0,1,1}),opposite=humanTorso({0,.5f*poseTau,1,1});
    assert(forward.yaw<-.11f&&opposite.yaw>.11f&&forward.pitch==opposite.pitch);
    const auto winding=humanTorso({0,0,0,.066f}),follow=humanTorso({0,0,0,.24f});
    assert(winding.yaw>.20f&&follow.yaw<-.20f&&winding.pitch>0);
    const auto invalid=humanTorso({0,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()});
    assert(difference(invalid,{})==0.f);
    std::cout<<"Human torso: "<<samples<<" phase/strike samples; counter rotation, bounds and smooth endpoints PASS\n";
}
