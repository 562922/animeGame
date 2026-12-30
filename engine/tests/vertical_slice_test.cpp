#include "cardinal/vertical_slice.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
    using namespace cardinal;
    VerticalSlice s(false);
    for(int i=0;i<60;i++)s.tick({1,0,0,false,false,false},1.f/60);
    assert(s.position().z>4&&s.position().z<4.4f);
    for(int i=0;i<1200;i++)s.tick({0,0,0,true,false,true},1.f/60);
    assert(s.defeats()>0);
    VerticalSlice bounds(false);
    for(int i=0;i<900;i++)bounds.tick({-1,1,0,false,true,false},1.f/60);
    assert(std::abs(bounds.position().x)<=24.f&&std::abs(bounds.position().z)<=24.f);
    VerticalSlice p(true);
    for(int i=0;i<160;i++)p.tick({1,0,0,false,false,false},1.f/60);
    for(int i=0;i<2400;i++)p.tick({0,0,0,false,false,true},1.f/60);
    assert(p.player().life==Life::Retired);
    VerticalSlice victory(false);
    for(int i=0;i<12000&&!victory.finished();i++){
        Vec2 pos=victory.position();
        float best=1000.f; const EnemyState* target=nullptr;
        for(auto const& e:victory.enemies()) if(e.hp){
            float d=std::hypot(e.position.x-pos.x,e.position.z-pos.z);
            if(d<best){best=d;target=&e;}
        }
        ControlFrame input{}; input.attack=true;input.respawn=true;
        if(target&&best>2.2f){input.forward=(target->position.z-pos.z)/best;input.strafe=(target->position.x-pos.x)/best;}
        victory.tick(input,1.f/60);
    }
    assert(victory.finished()&&victory.defeats()==3);
    std::cout<<"Vertical slice tests passed\n";
}
