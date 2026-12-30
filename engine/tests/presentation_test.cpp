#include "../client/presentation.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace cardinal;
using namespace aincrad_render;
int main(){
    // Same input sequence at identical 60 Hz ticks; 120 Hz presentation
    // samples cannot mutate or advance either simulation.
    VerticalSlice sim(false),reference(false);
    ScenePose pose;pose.reset(sim);Presentation display;display.reset(sim,pose);
    SimulationClock clock;unsigned ticks=0,samples=0;float prevZ=0;
    for(unsigned frame=0;frame<360;frame++){
        const auto steps=clock.advance(frame%2?SimulationClock::tickNs-SimulationClock::tickNs/2:SimulationClock::tickNs/2);
        for(unsigned i=0;i<steps;i++){
            ControlFrame input{};input.forward=ticks<60?1.f:0.f;input.attack=ticks>=60;
            sim.tick(input,1.f/60.f);reference.tick(input,1.f/60.f);
            pose.tick(sim,1.f/60.f);display.advance(sim,pose);ticks++;
        }
        const auto p=display.sample(float(clock.interpolation()));
        assert(sim.position().x==reference.position().x&&sim.position().z==reference.position().z&&sim.defeats()==reference.defeats());
        assert(sim.player().health==reference.player().health&&sim.player().life==reference.player().life&&
            sim.player().xp==reference.player().xp&&sim.player().level==reference.player().level);
        for(unsigned e=0;e<sim.enemies().size();e++)assert(sim.enemies()[e].hp==reference.enemies()[e].hp);
        if(frame>4&&frame<117){
            const float dt=p.position.z-prevZ;
            assert(dt>.03f&&dt<.04f);++samples;
        }
        prevZ=p.position.z;
        const auto latest=display.sample(1);
        assert(latest.position.x==sim.position().x&&latest.position.z==sim.position().z&&latest.yaw==sim.yaw());
    }
    assert(ticks==180&&samples>100&&sim.defeats()>0);
    DrawSnapshot a{},b{};
    constexpr float deg=3.14159265358979323846f/180.f;
    a.yaw=179*deg;a.player.heading=179*deg;a.player.phase=poseTau-.10f;a.windPhase=poseTau-.08f;
    b=a;b.yaw=-179*deg;b.player.heading=-179*deg;b.player.phase=.10f;b.windPhase=.08f;b.position={.08f,.08f};
    a.enemies[0]={{2,4},{},40,true};b.enemies[0]={{2,4.04f},{},40,true};
    display.reset(a);display.advance(b);auto half=display.sample(.5f);
    assert(std::abs(std::abs(half.yaw)-3.14159265f)<.01f&&std::abs(std::abs(half.player.heading)-3.14159265f)<.01f);
    assert(std::abs(std::sin(half.player.phase))<.01f&&std::abs(std::sin(half.windPhase))<.01f);
    assert(std::abs(half.enemies[0].position.z-4.02f)<.001f);
    // Discrete hit and death: no backward attack animation or ghost.
    a=b;a.player.attackAge=.9f;b.player.attackAge=0;b.enemies[0].visible=false;
    display.reset(a);display.advance(b);half=display.sample(.5f);
    assert(half.player.attackAge==0&&!half.enemies[0].visible);
    a.position={8,10};a.life=Life::Defeated;
    b=a;b.position={0,0};b.life=Life::Alive;
    display.reset(a);display.advance(b);assert(display.sample(0).position.x==0&&display.sample(.5f).life==Life::Alive);
    a=b;b.position={15,15};display.reset(a);display.advance(b);assert(display.sample(0).position.x==15);
    // Exercise a real defeat/respawn through the rules rather than only
    // synthetic snapshots. The display must never glide from the defeated
    // location to the new spawn or resurrect a retired character.
    for(bool permanent:{false,true}){
        VerticalSlice death(permanent);ScenePose deathPose;deathPose.reset(death);display.reset(death,deathPose);
        for(int i=0;i<2400&&death.player().life==Life::Alive;i++){
            death.tick({i<160?1.f:0.f,0,0,false,false,false},1.f/60.f);
            deathPose.tick(death,1.f/60.f);display.advance(death,deathPose);
        }
        assert(death.player().life==(permanent?Life::Retired:Life::Defeated));
        assert(display.sample(0).life==death.player().life);
        death.tick({0,0,0,false,false,true},1.f/60.f);deathPose.tick(death,1.f/60.f);display.advance(death,deathPose);
        if(permanent)assert(death.player().life==Life::Retired&&display.sample(.5f).life==Life::Retired);
        else assert(death.player().life==Life::Alive&&display.sample(0).position.x==0&&display.sample(.5f).position.z==0&&display.sample(0).player.attackAge==1);
    }
    // Reset and invalid fractions do not propagate NaN into geometry.
    display.clear();display.advance(a);assert(display.sample(0).position.x==a.position.x);
    assert(display.sample(std::numeric_limits<float>::quiet_NaN()).position.x==a.position.x);
    std::cout<<"Presentation interpolation: "<<samples<<" advancing half-tick samples; angle wrap, discrete events, reset and authoritative combat state PASS\n";
}
