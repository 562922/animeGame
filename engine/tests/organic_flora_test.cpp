#include "../client/organic_flora.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using namespace aincrad_render::flora;
void check(const std::vector<Face>& mesh,std::size_t budget,bool high){
    assert(!mesh.empty()&&mesh.size()<=budget);
    unsigned bark=0,crown=0,leaves=0;float top=0;
    for(const auto& f:mesh){
        assert(f.smooth);
        const auto n=cross(f.points[1]-f.points[0],f.points[2]-f.points[0]);
        assert(dot(n,n)>1e-10f);
        for(unsigned i=0;i<3;i++){
            const auto p=f.points[i];
            assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            assert(std::abs(p.x)<5&&std::abs(p.z)<5&&p.y>-.20f&&p.y<7.6f);
            assert(std::abs(dot(f.normals[i],f.normals[i])-1.f)<.001f);
            for(float uv:f.uv[i])assert(std::isfinite(uv));
            top=std::max(top,p.y);
        }
        if(f.surface==Surface::Bark){assert(f.castsShadow);++bark;}
        else if(f.surface==Surface::Canopy){assert(f.castsShadow);++crown;}
        else{assert(f.surface==Surface::Foliage&&!f.castsShadow);++leaves;}
    }
    assert(bark>0&&crown>0&&top>4.f);
    assert(high?leaves>100:leaves==0);
}
int main(){
    for(unsigned seed:{0u,7u,100u,638u,9999u,0xffffffffu}){
        const auto hi=organicBroadleaf(seed,Detail::High),lo=organicBroadleaf(seed,Detail::Low),far=organicBroadleaf(seed,Detail::Distant);
        check(hi,organicHighBudget,true);check(lo,organicLowBudget,false);check(far,organicFarBudget,false);
        assert(hi.size()>lo.size()&&lo.size()>far.size());
        const auto again=organicBroadleaf(seed,Detail::High);
        assert(again.size()==hi.size());
        for(std::size_t i=0;i<hi.size();i++){
            assert(hi[i].color==again[i].color&&hi[i].surface==again[i].surface&&hi[i].castsShadow==again[i].castsShadow);
            for(unsigned j=0;j<3;j++){
                const auto a=hi[i].points[j],b=again[i].points[j];
                assert(a.x==b.x&&a.y==b.y&&a.z==b.z);
                assert(hi[i].uv[j]==again[i].uv[j]);
            }
        }
    }
    std::cout<<"Organic tree triangle budgets, smooth wood, crown and fringe passed ("
        <<organicBroadleaf(7,Detail::High).size()<<"/"<<organicBroadleaf(7,Detail::Low).size()<<"/"<<organicBroadleaf(7,Detail::Distant).size()<<")\n";
}
