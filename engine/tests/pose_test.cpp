#include "../client/pose.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace cardinal;
using namespace aincrad_render;
int main(){
    VerticalSlice game(false);ScenePose pose;pose.reset(game);
    for(int i=0;i<60;i++){game.tick({1,0,0,false,false,false},1.f/60);pose.tick(game,1.f/60);}
    assert(pose.player.stride>.9f);assert(std::abs(pose.player.heading)<.01f);
    assert(pose.player.phase>=0&&pose.player.phase<poseTau);
    assert(std::abs(pose.windPhase-1.8f)<.001f);
    bool hit=false,animated=false;
    for(int i=0;i<120;i++){
        game.tick({0,0,0,true,false,false},1.f/60);pose.tick(game,1.f/60);
        hit=hit||pose.player.attackAge==0.f;animated=animated||pose.player.swing()>.2f;
    }
    assert(hit&&animated);assert(pose.player.stride<.01f);
    assert(game.defeats()>0);
    VerticalSlice fresh(false);pose.reset(fresh);assert(pose.player.stride==0&&pose.player.attackAge==1);
    fresh.tick({0,1,0,false,false,false},1.f/60);pose.tick(fresh,1.f/60);
    assert(pose.player.heading>0&&pose.player.heading<1.57f);
    assert(std::abs(pose.windPhase-.03f)<.0001f);
    std::cout<<"Fixed-tick visual pose tests passed\n";
}
