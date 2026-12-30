#include "../client/dense_grass.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using namespace dense_grass;
int main(){
    const auto high=tuft(true),low=tuft(false);
    assert(high.size()==highBlades*9&&low.size()==lowBlades*3);
    for(const auto& list:{high,low})for(std::size_t i=0;i<list.size();i+=3){
        const auto area=flora::cross(list[i+1]-list[i],list[i+2]-list[i]);
        assert(flora::dot(area,area)>1e-10f);
        for(std::size_t k=i;k<i+3;k++){
            const auto v=list[k];assert(v.y>=0&&v.y<=1&&std::hypot(v.x,v.z)<=localRadius);
        }
    }
    for(unsigned i=0;i<lowBlades;i++){
        const auto equal=[](Point a,Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
        assert(equal(low[i*3],high[i*9])&&equal(low[i*3+1],high[i*9+1])&&equal(low[i*3+2],high[i*9+8]));
    }
    const auto field=makeField(),again=makeField();assert(validField(field)&&validField(again));
    assert(field.instances.size()==again.instances.size()&&field.instances.size()>patchCount*maxLow*2);
    for(const auto& patch:field.patches){
        for(std::size_t i=patch.first;i<patch.first+patch.high;i++){
            const auto& a=field.instances[i],&b=again.instances[i];
            assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.cs==b.cs&&a.sn==b.sn&&a.width==b.width&&a.height==b.height&&a.r==b.r&&a.g==b.g&&a.b==b.b);
            for(const auto v:high){
                const auto p=transformed(a,v);
                assert(p.x-windRadius>=patch.bounds.lo.x-.0001f&&p.x+windRadius<=patch.bounds.hi.x+.0001f);
                assert(p.z-windRadius>=patch.bounds.lo.z-.0001f&&p.z+windRadius<=patch.bounds.hi.z+.0001f);
                assert(p.y>=patch.bounds.lo.y&&p.y<=patch.bounds.hi.y+.0001f);
                assert(std::abs(p.x)-windRadius>=4.05f-.001f&&std::abs(p.x)+windRadius<=24.f);
                assert(std::abs(p.z)+windRadius<=24.f);
            }
        }
    }
    struct Camera{CullPoint eye,right,up,forward;} cam{{0,3,-8},{1,0,0},{0,1,0},{0,0,1}};
    const Frustum fr(cam,960,600);
    Selection on,off;on.initialize(field.instances.size());off.initialize(field.instances.size());
    select(field,fr,cam.eye,600,true,on);select(field,fr,cam.eye,600,false,off);
    for(unsigned i=0;i<2;i++){assert(on.visible[i].size()<=off.visible[i].size());assert(off.visible[i].size()<=field.instances.size());}
    assert(on.previous==off.previous&&on.visible[0].size()+on.visible[1].size()>0);
    const auto c=on.visible[0].capacity();const auto revisions=on.revision;select(field,fr,cam.eye,600,true,on);assert(on.visible[0].capacity()==c&&on.revision==revisions);
    std::cout<<"Dense grass shared silhouette, deterministic patch packing, wind bounds and culling passed ("<<field.instances.size()<<" tufts)\n";
}
