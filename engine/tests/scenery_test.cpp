#include "../client/scenery.hpp"
#include <cassert>
#include <iostream>
int main(){
    using namespace aincrad_render;
    using namespace scenery;
    const auto a=placements(),b=placements();
    assert(a.size()==b.size()&&a.size()<180);
    std::size_t total[2]{},casters[2]{};
    std::array<unsigned,4> kinds{};
    for(std::size_t i=0;i<a.size();i++){
        const auto& p=a[i];const auto& q=b[i];
        assert(p.kind==q.kind&&p.x==q.x&&p.z==q.z&&p.scale==q.scale&&p.seed==q.seed);
        ++kinds[std::size_t(p.kind)];
        if(p.kind==Kind::Boulder)assert(std::max(std::abs(p.x),std::abs(p.z))>28.f);
        else assert(std::abs(p.x)>4.4f&&p.scale<=1.2f);
        for(bool high:{false,true}){
            const auto faces=mesh(p,2.f,high),repeat=mesh(p,2.f,high);
            assert(!faces.empty()&&faces.size()==repeat.size());
            if(high||p.kind==Kind::Boulder)total[high]+=faces.size();
            for(std::size_t j=0;j<faces.size();j++){
                const auto& f=faces[j];const auto& g=repeat[j];
                const auto area=cross(f.points[2]-f.points[0],f.points[1]-f.points[0]);
                assert(std::isfinite(dot(area,area))&&dot(area,area)>1e-15f);
                assert(f.castsShadow==(p.kind==Kind::Boulder));
                if(f.castsShadow)++casters[high];
                for(unsigned k=0;k<3;k++){
                    const auto x=f.points[k],y=g.points[k],n=f.normals[k];
                    assert(x.x==y.x&&x.y==y.y&&x.z==y.z);
                    assert(std::isfinite(x.x)&&std::isfinite(x.y)&&std::isfinite(x.z));
                    assert(std::isfinite(dot(n,n))&&std::abs(dot(n,n)-1.f)<.001f);
                    assert(std::isfinite(f.uv[k][0])&&std::isfinite(f.uv[k][1]));
                    if(p.kind==Kind::Boulder)assert(std::max(std::abs(x.x),std::abs(x.z))>24.f);
                    else assert(std::abs(x.x)>3.9f);
                }
            }
        }
    }
    for(unsigned n:kinds)assert(n>0);
    assert(total[0]<=maxLowFaces&&total[1]<=maxHighFaces);
    assert(casters[0]<casters[1]&&casters[1]<total[1]);
    std::cout<<"Deterministic scenery, road/boundary clearance, material/caster policy, normals and budgets PASS: "<<total[0]<<"/"<<total[1]<<" faces, "<<casters[0]<<"/"<<casters[1]<<" casters\n";
}
