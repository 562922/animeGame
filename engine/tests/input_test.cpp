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
    assert(analogAxis(0)==0&&analogAxis(1000)==0&&analogAxis(-32768)==-1.f&&analogAxis(32767)==1.f);
    c=combineControls({1,-1,.8f,true,false,false},{1,-1,.8f,false,true,true});
    assert(c.forward==1&&c.strafe==-1&&c.orbit==1&&c.attack&&c.sprint&&c.respawn);
    std::cout<<"Input tests passed\n";
}
