#include "cardinal/input.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace cardinal;
int main(){
    TouchInput a;
    a.down(1,.19f,.78f);a.motion(1,.33f,.60f);
    a.down(2,.9f,.8f);a.down(3,.67f,.83f);
    auto c=a.controls();assert(c.strafe>.95f&&c.forward>.95f&&c.attack&&c.sprint);
    a.up(2);c=a.controls();assert(!c.attack&&c.sprint&&c.forward>.95f);
    a.down(4,.7f,.4f);a.motion(4,.76f,.4f);
    assert(a.controls().orbit>.8f);assert(a.controls().orbit==0);
    a.down(5,.94f,.07f);assert(a.consumeMenu());assert(!a.consumeMenu());
    a.clear();c=a.controls();assert(c.forward==0&&!c.attack&&!c.sprint);
    a.down(6,std::numeric_limits<float>::quiet_NaN(),.8f);
    assert(a.controls().forward==0);
    // Second thumb/palm cannot overwrite or inherit the first owner's stick.
    a.down(10,.19f,.78f);a.motion(10,.33f,.60f);
    a.down(11,.20f,.79f);c=a.controls();assert(c.strafe>.95f&&c.forward>.95f);
    a.motion(11,.35f,.60f);c=a.controls();assert(c.strafe>.95f&&c.forward>.95f);
    a.down(10,.22f,.79f);assert(a.controls().forward>.95f); // duplicate down
    a.up(10);assert(a.controls().forward==0);
    a.motion(11,.2f,.6f);assert(a.controls().forward==0);
    a.up(11);a.down(11,.19f,.78f);a.motion(11,.19f,.60f);assert(a.controls().forward>.95f);
    a.down(12,.89f,.16f);assert(!a.consumeMenu());
    a.down(13,.7f,.4f);a.down(14,.66f,.4f);a.motion(14,.8f,.4f);assert(a.controls().orbit==0);
    a.motion(13,.76f,.4f);assert(a.controls().orbit>.8f);
    for(auto dimensions:{std::array<int,2>{960,600},std::array<int,2>{2340,1080},std::array<int,2>{1080,2340}}){
        const int w=dimensions[0],h=dimensions[1];
        const TouchLayout layout(w,h,{72,38,100,24});
        for(auto action:{TouchAction::Move,TouchAction::Attack,TouchAction::Sprint,TouchAction::Respawn,TouchAction::Menu,TouchAction::View}){
            const auto b=layout.button(action);
            assert(b.x-b.radius>=72&&b.y-b.radius>=38&&b.x+b.radius<=w-100&&b.y+b.radius<=h-24);
            assert(layout.region(b.x/w,b.y/h)==action);
        }
        const auto menu=layout.button(TouchAction::Menu);
        assert(layout.region((menu.x-menu.radius-2)/w,menu.y/h)!=TouchAction::Menu);
        assert(layout.region(0,0)==TouchAction::None);
        a.setLayout(layout);assert(a.controls().forward==0&&a.controls().orbit==0);
        a.down(15,menu.x/w,menu.y/h);assert(a.consumeMenu());a.clear();
        const auto view=layout.button(TouchAction::View);
        a.down(16,view.x/w,view.y/h);a.up(16);
        assert(a.consumeView()&&!a.consumeView()&&!a.consumeMenu());
        c=a.controls();assert(!c.attack&&!c.respawn&&!c.sprint&&c.orbit==0&&c.forward==0&&c.strafe==0);
        a.down(16,view.x/w,view.y/h);assert(a.consumeView());
        a.down(16,view.x/w,view.y/h);assert(!a.consumeView());
        a.up(16);a.down(16,view.x/w,view.y/h);a.clear();assert(!a.consumeView());
    }
    // A press/release before any real tick survives exactly one sample.
    // Releasing a held action after consumption does not replay it.
    a.setLayout(TouchLayout{});
    a.down(20,.90f,.80f);a.up(20);
    a.down(21,.51f,.91f);a.up(21);
    c=a.controls();assert(c.attack&&c.respawn);
    c=a.controls();assert(!c.attack&&!c.respawn);
    a.down(20,.90f,.80f);assert(a.controls().attack);
    a.down(20,.90f,.80f);a.up(20);assert(!a.controls().attack); // duplicate
    a.down(20,.90f,.80f);a.up(20);a.clear();assert(!a.controls().attack);
    a.down(21,.51f,.91f);a.up(21);a.setLayout(TouchLayout(800,600));assert(!a.controls().respawn);
    a.setLayout(TouchLayout{});
    for(int i=0;i<10;i++)a.down(100+i,.2f,.2f);
    a.down(200,.90f,.80f);a.up(200);assert(!a.controls().attack); // no free slot
    a.clear();
    ActionEdges edges;ControlFrame held{};
    edges.attack();edges.attack();edges.respawn();edges.consume(held);
    assert(held.attack&&held.respawn);
    held={};edges.consume(held);assert(!held.attack&&!held.respawn);
    held.attack=true;edges.consume(held);assert(held.attack);
    edges.respawn();edges.clear();held={};edges.consume(held);assert(!held.respawn);
    assert(analogAxis(0)==0&&analogAxis(1000)==0&&analogAxis(-32768)==-1.f&&analogAxis(32767)==1.f);
    c=combineControls({1,-1,.8f,true,false,false},{1,-1,.8f,false,true,true});
    assert(c.forward==1&&c.strafe==-1&&c.orbit==1&&c.attack&&c.sprint&&c.respawn);
    std::cout<<"Input tests passed\n";
}
