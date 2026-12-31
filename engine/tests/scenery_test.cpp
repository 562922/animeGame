#include "../client/scenery.hpp"
#include <cassert>
#include <iostream>
int main(){
    using namespace aincrad_render;
    using namespace scenery;
    const auto a=placements(),b=placements();
    assert(a.size()==b.size()&&a.size()<180);
    std::size_t total[2]{},casters[2]{},legacyTotal=0,flowers=0;
    std::array<unsigned,3> families{};
    std::array<unsigned,4> kinds{};
    for(std::size_t i=0;i<a.size();i++){
        const auto& p=a[i];const auto& q=b[i];
        assert(p.kind==q.kind&&p.x==q.x&&p.z==q.z&&p.scale==q.scale&&p.seed==q.seed);
        ++kinds[std::size_t(p.kind)];
        if(p.kind==Kind::Boulder)assert(std::max(std::abs(p.x),std::abs(p.z))>28.f);
        else assert(std::abs(p.x)>4.4f&&p.scale<=1.2f);
        for(bool high:{false,true}){
            const auto faces=mesh(p,2.f,high),repeat=mesh(p,2.f,high);
            const auto old=mesh(p,2.f,high,false);
            if(high)legacyTotal+=old.size();
            if(high&&p.kind==Kind::Flower){
                ++flowers;
                const auto family=random(p.seed%91u+971u);
                ++families[family<.46f?0:family<.72f?1:2];
                assert(faces.size()==refinedFlowerFaces&&old.size()==20);
                std::array<unsigned,3> materials{};
                for(const auto& f:faces){
                    const auto n=unit(cross(f.points[2]-f.points[0],f.points[1]-f.points[0]));
                    for(const auto q:f.normals)assert(dot(n,q)>.999f);
                    materials[0]+=f.surface==Surface::Foliage;
                    materials[1]+=f.surface==Surface::GrassBlade;
                    materials[2]+=f.surface==Surface::Flat;
                    for(const auto q:f.points){
                        assert(q.y>=2.f-.0001f&&q.y<=2.f+.60f*p.scale);
                        assert(std::hypot(q.x-p.x,q.z-p.z)<=.27f*p.scale);
                    }
                }
                assert((materials==std::array<unsigned,3>{{12,12,36}}));
            }else{
                assert(faces.size()==old.size());
                for(std::size_t j=0;j<faces.size();++j){
                    assert(faces[j].color==old[j].color&&faces[j].surface==old[j].surface&&faces[j].castsShadow==old[j].castsShadow);
                    for(unsigned k=0;k<3;++k){
                        const auto a=faces[j].points[k],b=old[j].points[k];
                        assert(a.x==b.x&&a.y==b.y&&a.z==b.z);
                    }
                }
            }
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
    assert(flowers==72&&total[1]==legacyTotal+flowers*(refinedFlowerFaces-20));
    const auto groups=flowerClusters();
    assert(groups.size()==24);
    std::size_t gi=0;
    for(const auto& p:a)if(p.kind==Kind::Flower){
        const auto q=groups[gi/3][gi%3];++gi;
        assert(q.kind==p.kind&&q.seed==p.seed&&q.x==p.x&&q.z==p.z&&q.scale==p.scale);
    }
    for(const auto& group:groups)assert(group[0].seed%91==group[1].seed%91&&group[1].seed%91==group[2].seed%91);

    for(unsigned n:families)assert(n>=6);
    std::cout<<"Original wildflower families cream/gold/violet: "<<families[0]<<"/"<<families[1]<<"/"<<families[2]
        <<"; all 72 refined blooms preserve anchors and caster policy; legacy/refined high scenery="<<legacyTotal<<"/"<<total[1]<<"\n";
    assert(casters[0]<casters[1]&&casters[1]<total[1]);
    std::cout<<"Deterministic scenery, road/boundary clearance, material/caster policy, normals and budgets PASS: "<<total[0]<<"/"<<total[1]<<" faces, "<<casters[0]<<"/"<<casters[1]<<" casters\n";
}
