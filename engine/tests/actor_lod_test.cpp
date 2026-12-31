#include "../client/actor_lod.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
struct Camera {CullPoint eye{},right{1,0,0},up{0,1,0},forward{0,0,1};};
int main(){
    Camera cam;
    DrawEnemy e{{0,20},{},40,true};
    const auto bounds=boarEnvelope(e);
    const float middle=actorPixels(bounds,cam,600);
    assert(middle>0&&std::isfinite(middle));
    e.position.z=40;
    const float far=actorPixels(boarEnvelope(e),cam,600);
    assert(far<middle&&far<100);
    assert(actorPixels(boarEnvelope(e),cam,1200)>far);
    e.maxHp=60;
    assert(actorPixels(boarEnvelope(e),cam,600)>far);
    e.position.z=1;
    assert(std::isinf(actorPixels(boarEnvelope(e),cam,600)));
    e.position.z=-10;
    assert(std::isinf(actorPixels(boarEnvelope(e),cam,600)));
    assert(std::isinf(actorPixels({},cam,600)));
    assert(std::isinf(actorPixels(bounds,cam,0)));
    assert(fullActor(100,true)&&!fullActor(99.99f,true));
    assert(!fullActor(124.99f,false)&&fullActor(125,false));
    assert(fullActor(110,true)&&!fullActor(110,false));
    assert(fullActor(std::numeric_limits<float>::quiet_NaN(),false));
    assert(fullActor(std::numeric_limits<float>::infinity(),false));
    DrawSnapshot s;
    s.enemies[0]={{0,40},{},40,true};
    s.enemies[1]={{0,8},{},60,true};
    s.enemies[2]={{0,40},{},60,false};
    ActorLod state;
    state.select(s,cam,600,true);
    assert((state.full==ActorDetail{{false,true,true}}));
    s.enemies[0].visible=false;
    state.select(s,cam,600,true);
    assert(state.full==fullActors);
    s.enemies[0].visible=true;
    state.select(s,cam,600,true);
    assert(!state.full[0]);
    state.select(s,cam,600,false);
    assert(state.full==fullActors);
    // Off-axis perspective extent includes perspective enlargement;
    // camera vectors and height are the actual projection, not world distance.
    e={{30,40},{},40,true};
    assert(actorPixels(boarEnvelope(e),cam,600)>far);
    HeadLod head;
    s.position={0,9};
    head.select(s,cam,600,true);
    assert(!head.full);
    head.select(s,cam,1200,true);
    assert(head.full);
    assert(fullHead(44,true)&&!fullHead(43.99f,true));
    assert(!fullHead(53.99f,false)&&fullHead(54,false));
    assert(fullHead(49,true)&&!fullHead(49,false));
    assert(fullHead(std::numeric_limits<float>::quiet_NaN(),false));
    s.position={0,.25f};head.select(s,cam,600,true);assert(head.full);
    s.position={0,50};head.select(s,cam,600,true);assert(!head.full);
    head.select(s,cam,600,false);assert(head.full);
    std::cout<<"Actor projected envelope, size scaling, hysteresis, visibility and reset PASS\n";
}
