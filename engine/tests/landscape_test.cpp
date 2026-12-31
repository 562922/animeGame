#include "../client/landscape.hpp"
#include "../client/scenery.hpp"
#include <cassert>
#include <chrono>
#include <cstring>
#include <iomanip>
#include <string_view>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
using namespace aincrad_render;
using namespace landscape;
int main(int argc,char** argv){
    if(argc>2||(argc==2&&std::string_view(argv[1])!="--benchmark"))return 2;
    const auto mesh=topology(),repeat=topology();
    assert(mesh.size()==2088&&repeat.size()==mesh.size());
    using Edge=std::pair<std::pair<int,int>,std::pair<int,int>>;
    std::map<Edge,unsigned> edges;
    double areaSum=0;float peak=0;
    std::set<std::pair<int,int>> paletteSamples;
    SampleCache oldCache(false),newCache(true);
    unsigned changed=0,steepCount=0,gentleCount=0;
    double steepChroma=0,gentleChroma=0;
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
            const auto eroded=sample(a,true),again=newCache.get(a),original=oldCache.get(a);
            const auto same=[](const Sample& s,const Sample& t){return s.p.x==t.p.x&&s.p.y==t.p.y&&s.p.z==t.p.z&&
                s.n.x==t.n.x&&s.n.y==t.n.y&&s.n.z==t.n.z&&s.rgb==t.rgb;};
            assert(same(u,original)&&same(eroded,again));
            assert(eroded.p.x==u.p.x&&eroded.p.y==u.p.y&&eroded.p.z==u.p.z);
            assert(eroded.n.x==u.n.x&&eroded.n.y==u.n.y&&eroded.n.z==u.n.z);
            assert(eroded.rgb==again.rgb);
            if(std::max(std::abs(a.x),std::abs(a.z))==playable)
                assert(eroded.rgb==u.rgb);
            if(paletteSamples.insert({a.x,a.z}).second){
                changed+=eroded.rgb!=u.rgb;
                const double chroma=double(eroded.rgb[1])-eroded.rgb[0];
                if(u.n.y<.84f){++steepCount;steepChroma+=chroma;}
                if(u.n.y>.98f&&std::max(std::abs(a.x),std::abs(a.z))>playable+15){
                    ++gentleCount;gentleChroma+=chroma;
                }
                assert(eroded.rgb[0]>=45&&eroded.rgb[0]<=169&&eroded.rgb[1]>=74&&eroded.rgb[1]<=169&&eroded.rgb[2]>=38&&eroded.rgb[2]<=155);
            }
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
    assert(oldCache.evaluations==paletteSamples.size()&&newCache.evaluations==paletteSamples.size());
    assert(paletteSamples.size()==1104&&changed>900&&steepCount>20&&gentleCount>200);
    assert(steepChroma/steepCount+8.<gentleChroma/gentleCount);
    std::cout<<"Eroded palette "<<changed<<"/"<<paletteSamples.size()<<" unique samples changed; steep/gentle green-red contrast "
        <<steepChroma/steepCount<<"/"<<gentleChroma/gentleCount<<"; cached unique evaluations "<<newCache.evaluations<<" vs "<<mesh.size()*3<<"; exact geometry/inner boundary and deterministic shared colors PASS\n";
    // Optional static-generation timing; assertions and digests do not
    // depend on timing. Keep this outside the default CI runtime.
    if(argc==2){
        const auto run=[&](bool eroded,bool cache,int repetitions){
            std::uint64_t digest=1469598103934665603ull;
            const auto add=[&](Sample p){
                std::uint32_t bits{};std::memcpy(&bits,&p.p.y,4);
                digest=(digest^bits)*1099511628211ull;
                for(auto channel:p.rgb)digest=(digest^channel)*1099511628211ull;
            };
            const auto begin=std::chrono::steady_clock::now();
            for(int i=0;i<repetitions;i++){
                if(cache){SampleCache samples(eroded);for(const auto& t:mesh)for(auto p:t)add(samples.get(p));}
                else{for(const auto& t:mesh)for(auto p:t)add(sample(p,eroded));}
            }
            return std::pair{std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()/repetitions,digest};
        };
        std::cout<<std::fixed<<std::setprecision(4);
        for(bool eroded:{false,true}){
            (void)run(eroded,false,3);(void)run(eroded,true,3);
            std::uint64_t prior=0;
            for(bool cache:{false,true,true,false}){
                const auto [ms,digest]=run(eroded,cache,50);
                assert(!prior||digest==prior);prior=digest;
                std::cout<<"eroded="<<eroded<<" cache="<<cache<<" average ms/build="<<ms<<" digest="<<digest<<"\n";
            }
        }
    }
    std::cout<<"Stitched landscape "<<mesh.size()<<" faces; exact area, shared edges, unit normals, height interpolation and seam continuity; peak "<<peak<<" m\n";
}
