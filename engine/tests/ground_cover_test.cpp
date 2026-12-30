#include "../client/ground_cover.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using namespace ground_cover;
bool equal(Point a,Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
void validate(const std::vector<Face>& faces,float x0,float x1,float z0,float z1){
    for(const auto& f:faces){
        assert(f.surface==Surface::GrassBlade&&f.smooth&&!f.castsShadow);
        const auto n=flora::cross(f.points[1]-f.points[0],f.points[2]-f.points[0]);
        assert(flora::dot(n,n)>1e-10f);
        for(unsigned i=0;i<3;i++){
            const auto p=f.points[i];
            assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            assert(p.x>=x0&&p.x<=x1&&p.z>=z0&&p.z<=z1&&p.y>=0&&p.y<.50f);
            assert(std::abs(flora::dot(f.normals[i],f.normals[i])-1.f)<.001f);
            assert(f.uv[i][0]>=0&&f.uv[i][0]<=1&&f.uv[i][1]>=0&&f.uv[i][1]<=1);
        }
    }
}
int main(){
    for(unsigned seed:{0u,1337u,373u,9839u,0xffffffffu})for(int sign:{-1,1}){
        const float x0=sign==1?4.05f:-7.25f,x1=sign==1?7.25f:-4.05f;
        const auto high=patch(x0,x1,-23.6f,-19.68f,seed,true);
        const auto low=patch(x0,x1,-23.6f,-19.68f,seed,false);
        const auto again=patch(x0,x1,-23.6f,-19.68f,seed,true);
        assert(!low.empty()&&low.size()<=maxLowFaces&&high.size()>low.size()&&high.size()<=maxHighFaces&&high.size()==again.size());
        validate(high,x0,x1,-23.6f,-19.68f);validate(low,x0,x1,-23.6f,-19.68f);
        for(std::size_t i=0;i<high.size();i++){
            assert(high[i].color==again[i].color);
            for(unsigned j=0;j<3;j++)assert(equal(high[i].points[j],again[i].points[j]));
        }
        // Low-detail blades have the same root pair and tip as a high
        // blade, preserving the dominant anchor across the hard swap.
        for(const auto& l:low){
            bool found=false;
            for(std::size_t j=0;j+2<high.size();j+=3){
                if(equal(l.points[0],high[j].points[0])&&equal(l.points[1],high[j].points[1])&&
                    equal(l.points[2],high[j+2].points[2])){found=true;break;}
            }
            assert(found);
        }
    }
    assert(patch(0,.2f,0,.2f,0,true).empty());
    assert(patch(1,0,0,1,0,true).empty());
    std::cout<<"Curved ground cover, shared anchors, geometry bounds and budgets passed\n";
}
