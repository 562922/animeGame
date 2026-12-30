#include "../client/distant_forest.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace aincrad_render;
int main(){
    using namespace distant_forest;
    const auto t=makeTemplates(),t2=makeTemplates();assert(validTemplates(t)&&validTemplates(t2));
    const std::array<std::size_t,templateCount> counts{74,136,192,46,102,138};
    for(unsigned i=0;i<templateCount;i++){
        assert(t.meshes[i].size()==counts[i]*3&&t.meshes[i].size()==t2.meshes[i].size());
        assert(std::memcmp(t.meshes[i].data(),t2.meshes[i].data(),t.meshes[i].size()*sizeof(distant_forest::Vertex))==0);
    }
    const auto p=placements(t),repeat=placements(t);
    assert(p.size()==160&&repeat.size()==p.size());
    unsigned variants[2]{};
    for(std::size_t i=0;i<p.size();i++){
        const auto& a=p[i];const auto& b=repeat[i];
        assert(a.bounds.valid()&&a.variant<2&&a.variant==b.variant);
        assert(std::memcmp(&a.instance,&b.instance,sizeof(Instance))==0);
        ++variants[a.variant];
        assert(std::max(std::abs(a.instance.x),std::abs(a.instance.z))>=43);
        assert(a.bounds.lo.x>24||a.bounds.hi.x< -24||a.bounds.lo.z>24||a.bounds.hi.z< -24);
        assert(std::abs(a.instance.y+.065f-landscape::ground(a.instance.x,a.instance.z))<1e-5f);
        for(unsigned k=0;k<3;k++)for(const auto& v:t.meshes[3*a.variant+k]){
            const auto pos=scanned_rock::transform(a.instance,{v.x,v.y,v.z});
            assert(pos.x>=a.bounds.lo.x-.001f&&pos.x<=a.bounds.hi.x+.001f);
            assert(pos.y>=a.bounds.lo.y-.001f&&pos.y<=a.bounds.hi.y+.001f);
            assert(pos.z>=a.bounds.lo.z-.001f&&pos.z<=a.bounds.hi.z+.001f);
        }
        for(std::size_t j=0;j<i;j++){
            const float x=a.instance.x-p[j].instance.x,z=a.instance.z-p[j].instance.z;
            assert(x*x+z*z>=2.7f*2.7f);
        }
    }
    assert(variants[0]>20&&variants[1]>20);
    struct Camera{CullPoint eye{0,5,-8},right{1,0,0},up{0,1,0},forward{0,0,1};};
    const Camera cam;const Frustum f(cam,960,600);Selection sel;
    select(p,f,cam.eye,600,false,false,true,sel);
    assert(sel.visible[0].empty()&&sel.visible[1].empty()&&sel.visible[3].empty()&&sel.visible[4].empty()&&sel.visible[2].size()+sel.visible[5].size()==160);
    select(p,f,cam.eye,600,false,false,false,sel);
    assert(sel.visible[0].empty()&&sel.visible[2].empty()&&sel.visible[3].empty()&&sel.visible[5].empty()&&sel.visible[1].size()+sel.visible[4].size()==160);
    select(p,f,cam.eye,100,false,true,true,sel);
    assert(sel.visible[0].size()+sel.visible[3].size()==160);
    select(p,f,cam.eye,600,false,true,true,sel,true);
    assert(sel.visible[0].empty()&&sel.visible[3].empty());
    select(p,f,cam.eye,600,true,true,true,sel);
    std::size_t count=0;for(const auto& list:sel.visible)count+=list.size();
    assert(count>10&&count<160);
    const auto first=sel.visible;
    select(p,f,cam.eye,600,true,true,true,sel);
    for(unsigned i=0;i<templateCount;i++){
        assert(sel.visible[i].size()==first[i].size());
        if(!first[i].empty())assert(std::memcmp(sel.visible[i].data(),first[i].data(),first[i].size()*sizeof(Instance))==0);
    }
    std::cout<<"Forest templates/placements/cull/LOD PASS: "<<p.size()<<" trees ("<<variants[0]<<"/"<<variants[1]<<"), six shapes, "<<count<<" in fixed frustum\n";
}
