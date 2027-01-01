#include "../client/scenery.hpp"
#include "../client/understory.hpp"
#include <cassert>
#include <iostream>
#include <map>
#include <set>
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
                const auto economical=mesh(p,2.f,true,false,true),repeatEconomy=mesh(p,2.f,true,false,true);
                assert(economical.size()==economyFlowerFaces&&economical.size()==old.size());
                using Key=std::array<float,3>;
                using E=std::pair<Key,Key>;
                const auto key=[](Point q){return Key{q.x,q.y,q.z};};
                const auto edge=[](Key x,Key y){if(x>y)std::swap(x,y);return E{x,y};};
                std::map<E,unsigned> petalEdges,centerEdges;
                std::array<unsigned,2> economyMaterials{};
                for(unsigned j=0;j<economical.size();++j){
                    const auto& f=economical[j];const auto& r=repeatEconomy[j];
                    const auto n=unit(cross(f.points[2]-f.points[0],f.points[1]-f.points[0]));
                    assert(!f.castsShadow&&f.smooth&&f.color==r.color&&f.surface==r.surface&&f.uv==r.uv);
                    for(unsigned k=0;k<3;++k){
                        const auto q=f.points[k];assert(key(q)==key(r.points[k]));
                        assert(dot(n,f.normals[k])>.999f);
                        assert(q.y>=2.f-.0001f&&q.y<=2.f+.60f*p.scale);
                        assert(std::hypot(q.x-p.x,q.z-p.z)<=.27f*p.scale);
                        if(j>=5&&j<15)++petalEdges[edge(key(q),key(f.points[(k+1)%3]))];
                        if(j>=15)++centerEdges[edge(key(q),key(f.points[(k+1)%3]))];
                    }
                    economyMaterials[0]+=f.surface==Surface::Foliage;
                    economyMaterials[1]+=f.surface==Surface::Flat;
                }
                assert((economyMaterials==std::array<unsigned,2>{5,15}));
                unsigned connected=0,spokes=0;
                for(const auto& e:centerEdges){if(e.second==1){assert(petalEdges[e.first]==1);++connected;}
                    else{assert(e.second==2);++spokes;}}
                assert(connected==5&&spokes==5);
                // Seven authored quads use identical normals and UVs on
                // the shared diagonal; no arbitrary per-triangle seam.
                for(unsigned j:{0u,2u,5u,7u,9u,11u,13u}){
                    const auto& x=economical[j];const auto& y=economical[j+1];
                    assert(x.color==y.color&&key(x.normals[0])==key(y.normals[0]));
                    assert(key(x.points[0])==key(y.points[0])&&key(x.points[2])==key(y.points[1]));
                    assert(x.uv[0]==y.uv[0]&&x.uv[2]==y.uv[1]);
                }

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
    std::cout<<"Economy flowers: 72 x 20 faces, connected five-sector pollen caps, exact material split and seven shared planar diagonals PASS\n";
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
    const auto scrub=understory::patches(),repeatScrub=understory::patches();
    assert(scrub.size()==understory::patchCount&&scrub.size()==repeatScrub.size());
    unsigned roots=0,raised=0,seatSamples=0;float closest=100.f,maxRimGap=-1.f;
    for(unsigned i=0;i<scrub.size();++i){
        const auto& p=scrub[i];const auto& q=repeatScrub[i];
        assert(p.x==q.x&&p.z==q.z&&p.scale==q.scale&&p.seed==q.seed);
        for(unsigned j=0;j<i;++j)assert(std::hypot(p.x-scrub[j].x,p.z-scrub[j].z)>=
            1.4f*(p.scale+scrub[j].scale)+1.4f-.00001f);
        const auto m=understory::mesh(p),n=understory::mesh(q);
        assert(m.size()==understory::facesPerPatch&&m.size()==n.size());
        for(unsigned j=0;j<m.size();++j){
            const auto& f=m[j];const auto& g=n[j];
            const auto normal=cross(f.points[2]-f.points[0],f.points[1]-f.points[0]);
            assert(dot(normal,normal)>1e-8f&&f.surface==Surface::Foliage&&!f.castsShadow&&f.smooth);
            assert(f.color==g.color&&f.uv==g.uv);
            for(unsigned k=0;k<3;++k){
                const auto low=f.points[k],next=f.points[(k+1)%3];
                if(low.y<landscape::ground(low.x,low.z)&&next.y<landscape::ground(next.x,next.z)){
                    for(unsigned b=1;b<8;++b){
                        const auto sample=low*(1.f-float(b)/8.f)+next*(float(b)/8.f);
                        const float delta=sample.y-landscape::ground(sample.x,sample.z);
                        assert(delta<0.f&&delta>-.12f);maxRimGap=std::max(maxRimGap,delta);++seatSamples;
                    }
                }
                const auto pos=f.points[k],same=g.points[k],direction=f.normals[k];
                assert(pos.x==same.x&&pos.y==same.y&&pos.z==same.z);
                assert(std::abs(dot(direction,direction)-1.f)<.001f&&dot(normal,direction)>-.015f);
                assert(std::isfinite(f.uv[k][0])&&std::isfinite(f.uv[k][1]));
                const float edge=std::max(std::abs(pos.x),std::abs(pos.z));
                closest=std::min(closest,edge);
                assert(edge>26.f&&edge<42.f&&std::abs(pos.x)>5.8f);
                const float gap=pos.y-landscape::ground(pos.x,pos.z);
                assert(gap>=-.046f&&gap<1.8f);
                if(gap<0.f){assert(std::abs(gap+.045f)<.00001f);++roots;}
                else {assert(gap>.05f);++raised;}
                for(const auto& rock:a)if(rock.kind==Kind::Boulder)
                    assert(std::hypot(pos.x-rock.x,pos.z-rock.z)>rock.scale*2.f);
                for(unsigned l=0;l<backdrop_woodland::count;++l){
                    const auto tree=backdrop_woodland::plot(l,true);
                    assert(std::hypot(pos.x-tree.x,pos.z-tree.z)>tree.scale*.95f);
                }
            }
        }
    }
    assert(roots==scrub.size()*understory::lobes*understory::sides*3&&
        raised==scrub.size()*understory::facesPerPatch*3-roots);
    assert(seatSamples==scrub.size()*understory::lobes*understory::sides*7);
    std::cout<<"Understory: "<<scrub.size()<<" original scenic patches, "<<roots<<" seated basal corners, "
        <<raised<<" elevated corners, "<<seatSamples<<" rim samples (max gap "<<maxRimGap
        <<" m), boundary clearance "<<closest<<" m, rock/tree clearance and repeatability PASS\n";
    assert(casters[0]<casters[1]&&casters[1]<total[1]);
    std::cout<<"Deterministic scenery, road/boundary clearance, material/caster policy, normals and budgets PASS: "<<total[0]<<"/"<<total[1]<<" faces, "<<casters[0]<<"/"<<casters[1]<<" casters\n";
}
