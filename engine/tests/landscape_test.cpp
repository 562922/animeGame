#include "../client/landscape.hpp"
#include "../client/scenery.hpp"
#include <cassert>
#include <iostream>
#include <map>
#include <tuple>
using namespace aincrad_render;
using namespace landscape;
int main(){
    const auto mesh=topology(),repeat=topology();
    assert(mesh.size()==2088&&repeat.size()==mesh.size());
    using Edge=std::pair<std::pair<int,int>,std::pair<int,int>>;
    std::map<Edge,unsigned> edges;
    double areaSum=0;float peak=0;
    for(std::size_t i=0;i<mesh.size();i++){
        const auto& t=mesh[i];
        const int area=(t[1].x-t[0].x)*(t[2].z-t[0].z)-(t[1].z-t[0].z)*(t[2].x-t[0].x);
        assert(area>0);areaSum+=area*.5;
        float y=0,x=0,z=0;
        for(unsigned k=0;k<3;k++){
            const auto a=t[k],b=t[(k+1)%3];assert(a.x==repeat[i][k].x&&a.z==repeat[i][k].z);
            auto pair=std::make_pair(a.x,a.z),other=std::make_pair(b.x,b.z);
            if(pair>other)std::swap(pair,other);
            ++edges[{pair,other}];
            assert(std::abs(a.x)<=extent&&std::abs(a.z)<=extent);
            assert(std::max(std::abs(a.x),std::abs(a.z))>=playable);
            auto u=sample(a),v=sample(a);
            assert(std::isfinite(u.p.y)&&u.p.y>=0&&u.p.y<60);
            assert(std::abs(flora::dot(u.n,u.n)-1.f)<1e-5f&&u.n.y>0);
            assert(u.rgb==v.rgb&&u.p.y==v.p.y&&u.n.y==v.n.y);
            assert(std::abs(ground(u.p.x,u.p.z)-u.p.y)<1e-4f);
            if(std::max(std::abs(a.x),std::abs(a.z))==playable)
                assert(u.p.y==0&&(u.rgb==flora::Rgb{94,126,65}));
            peak=std::max(peak,u.p.y);x+=u.p.x/3;y+=u.p.y/3;z+=u.p.z/3;
        }
        assert(std::abs(ground(x,z)-y)<1e-4f);
    }
    assert(areaSum==double(2*extent)*double(2*extent)-double(2*playable)*double(2*playable));
    for(const auto& e:edges){
        const auto a=e.first.first,b=e.first.second;
        const auto boundary=[&](int s){
            return ((a.first==b.first&&std::abs(a.first)==s&&std::abs(a.second)<=s&&std::abs(b.second)<=s)||
                    (a.second==b.second&&std::abs(a.second)==s&&std::abs(a.first)<=s&&std::abs(b.first)<=s));
        };
        assert(e.second==(boundary(playable)||boundary(extent)?1u:2u));
    }
    // All existing small and large decoration anchors are on the same
    // exact heightfield triangles used to render the backdrop.
    for(const auto& p:scenery::placements()){
        assert(std::isfinite(ground(p.x,p.z)));
        if(std::max(std::abs(p.x),std::abs(p.z))<=playable)assert(ground(p.x,p.z)==0);
    }
    for(int r:{48,80})for(int sign:{-1,1})for(int i=-r+1;i<r;i++){
        for(bool x:{true,false}){
            const float a=float(sign*r),b=float(i);
            const auto f=[&](float d){return x?ground(a+d,b):ground(b,a+d);};
            assert(std::abs(f(.0001f)-f(-.0001f))<.001f);
        }
    }
    assert(peak>22.f);
    std::cout<<"Stitched landscape "<<mesh.size()<<" faces; exact area, shared edges, unit normals, height interpolation and seam continuity; peak "<<peak<<" m\n";
}
