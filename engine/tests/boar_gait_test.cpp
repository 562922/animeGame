#include "../client/boar_gait.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace aincrad_render;
static float distance(BoarJoint a,BoarJoint b){
    return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));
}
int main(){
    constexpr float tol=2e-5f;
    unsigned samples=0;
    for(float scale:{1.f,1.32f})for(float stride:{0.f,.05f,.25f,.5f,.625f,1.f})
        for(int k=-720;k<=720;++k){
            const auto g=boarGait({0,float(k)*poseTau/360.f,stride,1},scale);
            assert(g.bob>=-.12f&&g.bob<=.00001f);
            assert(g.legs[0].planted==g.legs[3].planted&&g.legs[1].planted==g.legs[2].planted);
            assert(g.legs[0].planted||g.legs[1].planted);
            for(const auto& l:g.legs){
                assert(std::abs(distance(l.hip,l.knee)-boarUpperLength)<tol);
                assert(std::abs(distance(l.knee,l.hoof)-boarLowerLength)<tol);
                assert(l.hip.y==g.legs[0].hip.y&&std::abs(l.knee.x)<.30f);
                assert(l.knee.y<l.hip.y&&l.knee.y>l.hoof.y-.025f);
                assert(l.hoof.y>=boarHoofGround&&l.hoof.y<=boarHoofGround+.080001f);
                assert(std::abs(l.hoof.z)<.71f);
                if(l.planted||stride==0.f)assert(l.hoof.y==boarHoofGround);
                assert(l.hoof.y-boarHoofGround>=0.f);
            }
            ++samples;
        }
    // Steady stance travels exactly opposite root advancement in world
    // units even when a large boar's local geometry is scaled by 1.32.
    for(float scale:{1.f,1.32f})for(float stride:{.5f,.625f,1.f})for(unsigned i=0;i<4;++i){
        const float initial=i==0||i==3?0.f:.5f;
        const auto a=boarGait({0,initial*poseTau,stride,1},scale).legs[i];
        assert(a.planted);
        for(unsigned k=1;k<100;++k){
            const float t=k*.0054f;
            const auto b=boarGait({0,(initial+t)*poseTau,stride,1},scale).legs[i];
            assert(b.planted);
            assert(std::abs(t*boarCycleDistance+scale*(b.hoof.z-a.hoof.z))<tol);
        }
    }
    // Position and first-derivative continuity through both contacts.
    constexpr float eps=.0001f;
    for(float scale:{1.f,1.32f})for(float t:{0.f,boarStanceFraction,1.f}){
        const auto a=boarGait({0,(t-eps)*poseTau,.625f,1},scale).legs[0];
        const auto b=boarGait({0,t*poseTau,.625f,1},scale).legs[0];
        const auto c=boarGait({0,(t+eps)*poseTau,.625f,1},scale).legs[0];
        assert(distance(a.hoof,b.hoof)<.001f&&distance(c.hoof,b.hoof)<.001f);
        assert(std::abs(scale*(b.hoof.z-a.hoof.z)/eps+boarCycleDistance)<.015f);
        assert(std::abs(scale*(c.hoof.z-b.hoof.z)/eps+boarCycleDistance)<.015f);
    }
    const auto safe=boarGait({0,std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),1},std::numeric_limits<float>::quiet_NaN());
    for(const auto& l:safe.legs)assert(l.hoof.y==boarHoofGround&&std::isfinite(l.knee.y));
    // Actual fixed simulation distance/heading, using a stationary player
    // approached in a straight line by the first ordinary boar.
    cardinal::VerticalSlice game(false);ScenePose pose;pose.reset(game);
    unsigned planted=0;float maxDrift=0;
    auto old=pose.enemies[0];auto before=game.enemies()[0].position;
    for(unsigned tick=0;tick<145;++tick){
        game.tick({},1.f/60);pose.tick(game,1.f/60);
        const auto current=pose.enemies[0];const auto after=game.enemies()[0].position;
        if(old.stride>=.5f&&current.stride>=.5f&&std::hypot(after.x-before.x,after.z-before.z)>.01f){
            const auto a=boarGait(old,1.f),b=boarGait(current,1.f);
            const auto world=[](BoarJoint p,cardinal::Vec2 center,float h){
                return cardinal::Vec2{center.x+std::cos(h)*p.x+std::sin(h)*p.z,
                    center.z-std::sin(h)*p.x+std::cos(h)*p.z};};
            for(unsigned i=0;i<4;++i)if(a.legs[i].planted&&b.legs[i].planted){
                const auto x=world(a.legs[i].hoof,before,old.heading),y=world(b.legs[i].hoof,after,current.heading);
                const float drift=std::hypot(x.x-y.x,x.z-y.z);
                assert(drift<.0002f);maxDrift=std::max(maxDrift,drift);++planted;
            }
        }
        old=current;before=after;
    }
    assert(planted>100);
    std::cout<<"Boar gait: "<<samples<<" geometry samples; "<<planted
        <<" actual consecutive steady contact pairs, max drift "<<maxDrift<<" m; fixed lengths, scales and continuity PASS\n";
}
