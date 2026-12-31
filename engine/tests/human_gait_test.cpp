#include "../client/human_gait.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace aincrad_render;
static float distance(GaitJoint a,GaitJoint b){
    return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));
}
int main(){
    constexpr float tolerance=2e-5f;
    unsigned samples=0;
    for(float stride:{0.f,.05f,.25f,.5f,.75f,1.f})for(int k=-720;k<=720;k++){
        const ActorPose p{0.f,float(k)*poseTau/360.f,stride,1.f};
        const auto g=humanGait(p);
        assert(g.bob>=0.f&&g.bob<=.020001f);
        assert(g.legs[0].hip.y==g.legs[1].hip.y);
        assert(g.legs[0].planted!=g.legs[1].planted);
        for(const auto& l:g.legs){
            assert(std::abs(distance(l.hip,l.knee)-thighLength)<tolerance);
            assert(std::abs(distance(l.knee,l.ankle)-shinLength)<tolerance);
            assert(l.knee.y<l.hip.y&&l.knee.y>l.ankle.y);
            assert(l.ankle.y>=ankleGround&&l.ankle.y<=ankleGround+.145001f);
            assert(std::abs(l.ankle.z)<.46f&&std::abs(l.pitch)<=.200001f);
            if(l.planted||stride==0.f)assert(l.ankle.y==ankleGround&&l.pitch==0.f);
            // Conservative boot profile corner envelope: sole height,
            // toe/heel extent, and local pitch never cross the ground.
            for(float y:{-.10f,.12f})for(float z:{-.10f,.205f}){
                const float worldY=l.ankle.y+y*std::cos(l.pitch)-z*std::sin(l.pitch);
                assert(worldY>=.0049f);
            }
        }
        ++samples;
    }
    // Straight full-speed root travel and stance local travel cancel
    // exactly in both contact intervals.
    for(unsigned side=0;side<2;side++){
        const float start=side?.5f:0.f;
        const auto initial=humanGait({0,start*poseTau,1,1}).legs[side];
        for(unsigned i=0;i<100;i++){
            const float t=start+i*.0049f;
            const auto l=humanGait({0,t*poseTau,1,1}).legs[side];
            assert(l.planted);
            assert(std::abs((t-start)*humanCycleDistance+l.ankle.z-initial.ankle.z)<tolerance);
        }
    }
    // Position and first derivatives at half-cycle and wrap contacts.
    constexpr float eps=.0001f;
    for(float c:{0.f,.5f,1.f}){
        const auto a=humanGait({0,(c-eps)*poseTau,1,1}).legs[0];
        const auto b=humanGait({0,c*poseTau,1,1}).legs[0];
        const auto d=humanGait({0,(c+eps)*poseTau,1,1}).legs[0];
        assert(distance(a.ankle,b.ankle)<.001f&&distance(d.ankle,b.ankle)<.001f);
        assert(std::abs((b.ankle.z-a.ankle.z)/eps+humanCycleDistance)<.01f);
        assert(std::abs((d.ankle.z-b.ankle.z)/eps+humanCycleDistance)<.01f);
    }
    const auto rest=humanGait({0,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),1});
    for(const auto& l:rest.legs)assert(l.ankle.z==0.f&&l.ankle.y==ankleGround&&std::isfinite(l.knee.y));
    std::cout<<"Human gait: "<<samples<<" pose samples; fixed bone lengths, planted contact, continuity, sole clearance and invalid-input safety PASS\n";
}
