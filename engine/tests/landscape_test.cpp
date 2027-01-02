#include "../client/landscape.hpp"
#include "../client/scenery.hpp"
#include "../client/woodland_floor.hpp"
#include "../client/scenic_mosaic.hpp"
#include "../client/rock_apron.hpp"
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
void testRockApron(){
    using namespace aincrad_render;
    const auto rocks=rock_apron::anchors();assert(rocks.size()==42);
    for(const auto& a:rocks){
        const auto f=rock_apron::influence(a.x,a.z,rocks);
        assert(f.soil>.50f&&f.soil<=.72f&&f.skyLoss>.25f&&f.skyLoss<=.42f);
    }
    for(float x:{-24.f,0.f,24.f,45.f,90.f})for(float z:{-24.f,0.f,24.f}){
        const auto f=rock_apron::influence(x,z,rocks);assert(f.soil==0.f&&f.skyLoss==0.f);
    }
    const auto mesh=topology();SampleCache samples(true,true);SurfaceNormals normals(mesh,samples);
    unsigned split=0,changed=0,unchanged=0,oldShared=0,newFaces=0,skyChanges=0;
    float maxGroundError=0.f,maxAreaError=0.f,maxNormalError=0.f;
    std::map<std::pair<float,float>,Sample> seen;
    const auto samePoint=[](flora::Point a,flora::Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    for(const auto& face:mesh){
        const auto get=[&](GridPoint p){auto q=samples.get(p);q.n=normals.get(p,q.n);return scenic_mosaic::pigment(q);};
        const rock_apron::Face raw{get(face[0]),get(face[1]),get(face[2])};
        const auto refined=rock_apron::refine(raw,rocks,true),again=rock_apron::refine(raw,rocks,true);
        assert(refined.count==again.count&&(refined.count==1||refined.count==3));
        split+=refined.count==3;newFaces+=refined.count;
        const auto normal=flora::cross(raw[1].p-raw[0].p,raw[2].p-raw[0].p);
        float area=0.f;
        for(unsigned i=0;i<refined.count;++i){
            const auto& f=refined.faces[i];
            const auto n=flora::cross(f[1].p-f[0].p,f[2].p-f[0].p);
            assert(flora::dot(n,normal)>0.f);
            area+=std::sqrt(flora::dot(n,n));
            for(unsigned j=0;j<3;++j){
                const auto& q=f[j];const auto& r=again.faces[i][j];
                assert(samePoint(q.p,r.p)&&samePoint(q.n,r.n)&&q.rgb==r.rgb&&q.sky==r.sky);
                const auto w=rock_apron::barycentric(raw,q.p.x,q.p.z);
                assert(std::min({w[0],w[1],w[2]})>=-1e-5f);
                const auto base=rock_apron::interpolate(raw,w);
                maxGroundError=std::max(maxGroundError,std::abs(q.p.y-ground(q.p.x,q.p.z)));
                maxNormalError=std::max(maxNormalError,std::abs(flora::dot(q.n,q.n)-1.f));
                assert(std::abs(q.p.y-base.p.y)<1e-4f&&q.sky<=base.sky);
                const auto at=seen.emplace(std::make_pair(q.p.x,q.p.z),q);
                if(!at.second){assert(samePoint(at.first->second.p,q.p)&&samePoint(at.first->second.n,q.n)&&at.first->second.rgb==q.rgb&&at.first->second.sky==q.sky);++oldShared;}
                bool original=false;
                for(const auto& old:raw)if(samePoint(q.p,old.p)){
                    assert(samePoint(q.n,old.n));
                    const auto expected=rock_apron::pigment(old,rock_apron::influence(old.p.x,old.p.z,rocks),true);
                    assert(expected.rgb==q.rgb&&expected.sky==q.sky);
                    const bool diff=q.rgb!=old.rgb||q.sky!=old.sky;
                    changed+=diff;unchanged+=!diff;
                    skyChanges+=q.sky!=old.sky;original=true;
                }
                if(!original){
                    assert(refined.count==3&&j==2&&std::min({w[0],w[1],w[2]})>.07f);
                    assert(q.rgb==rock_apron::pigment(base,rock_apron::influence(q.p.x,q.p.z,rocks),true).rgb);
                }
            }
        }
        maxAreaError=std::max(maxAreaError,std::abs(area-std::sqrt(flora::dot(normal,normal))));
        if(refined.count==3){
            const auto off=rock_apron::refine(raw,rocks,false);
            for(unsigned j=0;j<off.count;++j)for(const auto& q:off.faces[j]){
                const auto w=rock_apron::barycentric(raw,q.p.x,q.p.z);
                assert(q.sky==rock_apron::interpolate(raw,w).sky);
            }
        }
    }
    assert(split>=25&&split<=110&&changed>100&&unchanged>5000&&oldShared>5000&&skyChanges>80);
    assert(newFaces==mesh.size()+2*split&&maxGroundError<.0001f&&maxAreaError<.001f&&maxNormalError<.02f);
    std::cout<<"Rock apron: "<<split<<" split faces, "<<newFaces<<" total, "<<changed<<" tinted shared corners, "
        <<skyChanges<<" diffuse-sky changes, "<<unchanged<<" exact original corners, "<<oldShared<<" exact shared repeats; ground/area/normal errors "
        <<maxGroundError<<"/"<<maxAreaError<<"/"<<maxNormalError<<" PASS\n";
}
int main(int argc,char** argv){
    if(argc>2||(argc==2&&std::string_view(argv[1])!="--benchmark"))return 2;
    testRockApron();
    // Independent original Gram-Schmidt vs analytical X/Z frame.
    // The shader's meadow branch requires n.y>.15, so yz² is bounded.
    unsigned normalChecks=0;float maxNormalError=0.f;
    for(float y:{1.f,.999999f,.95f,.8f,.6f,.38f,.16f,.151f})
        for(unsigned k=0;k<64;k++){
            const float a=2.f*flora::pi*float(k)/64.f;
            const float radial=std::sqrt(std::max(0.f,1.f-y*y));
            const auto n=flora::unit({radial*std::cos(a),y,radial*std::sin(a)});
            const auto T=flora::unit(flora::Point{1,0,0}-n*n.x),B=flora::unit(flora::cross(T,n));
            const float yz2=n.y*n.y+n.z*n.z;assert(yz2>.0225f);
            const flora::Point t{yz2,-n.x*n.y,-n.x*n.z},b{0,-n.z,n.y};
            for(float x:{-.66f,-.22f,0.f,.21f,.66f})for(float v:{-.66f,-.11f,0.f,.31f,.66f}){
                const float h=std::sqrt(std::max(.02f,1.f-x*x-v*v));
                const auto original=flora::unit(T*x+B*v+n*h);
                const auto fast=flora::unit((t*x+b*v)*(1.f/std::sqrt(yz2))+n*h);
                const auto d=original-fast;const float error=std::sqrt(flora::dot(d,d));
                maxNormalError=std::max(maxNormalError,error);++normalChecks;
                assert(std::isfinite(error)&&error<.00001f&&std::abs(flora::dot(fast,fast)-1.f)<.00001f);
            }
        }
    std::cout<<"Analytical meadow frame: "<<normalChecks<<" normal comparisons; maximum difference "<<maxNormalError<<" PASS\n";
    const auto mesh=topology(),repeat=topology();
    assert(mesh.size()==2088&&repeat.size()==mesh.size());
    using Edge=std::pair<std::pair<int,int>,std::pair<int,int>>;
    std::map<Edge,unsigned> edges;
    double areaSum=0;float peak=0,oldPeak=0;unsigned newRidgeSamples=0,nearSamples=0;
    std::set<std::pair<int,int>> paletteSamples;
    SampleCache oldCache(false),newCache(true),skyCache(true,true);
    unsigned changed=0,steepCount=0,gentleCount=0,skyChanged=0,minSky=255,geologyChanged=0,geologyNear=0;
    unsigned geologyMax=0; double geologyDelta=0.;
    double skyTotal=0;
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
            const auto eroded=sample(a,true),again=newCache.get(a),original=oldCache.get(a),sky=skyCache.get(a);
            const auto same=[](const Sample& s,const Sample& t){return s.p.x==t.p.x&&s.p.y==t.p.y&&s.p.z==t.p.z&&
                s.n.x==t.n.x&&s.n.y==t.n.y&&s.n.z==t.n.z&&s.rgb==t.rgb&&s.sky==t.sky;};
            assert(same(u,original)&&same(eroded,again));
            assert(eroded.p.x==u.p.x&&eroded.p.y==u.p.y&&eroded.p.z==u.p.z);
            assert(eroded.n.x==u.n.x&&eroded.n.y==u.n.y&&eroded.n.z==u.n.z);
            assert(eroded.rgb==again.rgb);
            // The only changed component is the baked 8-bit sky factor,
            // loaded into the existing vertex alpha. Cache seam samples
            // must match a direct evaluation byte for byte.
            assert(same(sky,sample(a,true,true)));
            auto unbaked=sky;unbaked.sky=255;
            assert(same(unbaked,eroded)&&eroded.sky==255&&original.sky==255);
            assert(sky.sky>=89);
            if(std::max(std::abs(a.x),std::abs(a.z))==playable)assert(sky.sky==255);
            if(std::max(std::abs(a.x),std::abs(a.z))==playable)
                assert(eroded.rgb==u.rgb);
            if(paletteSamples.insert({a.x,a.z}).second){
                const auto priorHeight=legacyHeight(float(a.x),float(a.z));
                oldPeak=std::max(oldPeak,priorHeight);
                if(std::max(std::abs(a.x),std::abs(a.z))<=60){
                    assert(priorHeight==u.p.y);++nearSamples;
                }else newRidgeSamples+=std::abs(priorHeight-u.p.y)>2.f;
                const auto previousColor=weatheredColor(u.p.x,u.p.z,u.p.y,u.n);
                if(std::max(std::abs(a.x),std::abs(a.z))<=60){
                    assert(previousColor==eroded.rgb);++geologyNear;
                }else if(previousColor!=eroded.rgb){
                    ++geologyChanged;
                    for(unsigned c=0;c<3;c++){
                        const auto delta=unsigned(std::abs(int(previousColor[c])-int(eroded.rgb[c])));
                        geologyMax=std::max(geologyMax,delta);geologyDelta+=delta;
                    }
                }
                changed+=eroded.rgb!=u.rgb;skyChanged+=sky.sky!=255;minSky=std::min(minSky,unsigned(sky.sky));skyTotal+=sky.sky;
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
    // Authored mosaic is deterministic at the exact shared sample,
    // changes only exterior lowland RGB, and leaves the full playable
    // seam, geological distance, normals and sky visibility intact.
    unsigned mosaicChanged=0,mosaicDry=0,mosaicWet=0,mosaicExact=0,mosaicDelta=0;
    for(const auto& g:paletteSamples){
        const auto old=sample({g.first,g.second},true,true);
        const auto cover=scenic_mosaic::cover(old);
        const auto a=scenic_mosaic::pigment(old),b=scenic_mosaic::pigment(old);
        for(float f:{cover.wet,cover.dry,cover.growth,cover.weight})assert(std::isfinite(f)&&f>=0.f&&f<=1.f);
        assert(a.rgb==b.rgb&&a.sky==old.sky&&a.p.x==old.p.x&&a.p.y==old.p.y&&a.p.z==old.p.z);
        assert(a.n.x==old.n.x&&a.n.y==old.n.y&&a.n.z==old.n.z);
        const float edge=std::max(std::abs(old.p.x),std::abs(old.p.z));
        if(edge<=24.f||edge>=98.f){assert(a.rgb==old.rgb);++mosaicExact;}
        if(a.rgb!=old.rgb){
            ++mosaicChanged;mosaicDry+=cover.dry>.55f&&cover.weight>.4f;
            mosaicWet+=cover.wet>.55f&&cover.weight>.4f;
            for(unsigned c=0;c<3;++c)mosaicDelta=std::max(mosaicDelta,unsigned(std::abs(int(a.rgb[c])-old.rgb[c])));
        }
    }
    assert(mosaicChanged>300&&mosaicExact>100&&mosaicDry>10&&mosaicWet>10&&mosaicDelta>15&&mosaicDelta<100);
    std::cout<<"Scenic mosaic: "<<mosaicChanged<<" changed unique grid samples, "<<mosaicWet
        <<" damp / "<<mosaicDry<<" dry and "<<mosaicExact<<" exact boundary/outer controls; max channel "<<mosaicDelta<<" PASS\n";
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
    assert(peak>38.f&&peak<55.f&&peak>oldPeak+10.f);
    assert(nearSamples>500&&newRidgeSamples>100);
    assert(geologyNear==nearSamples&&geologyChanged>130&&geologyMax>20&&geologyMax<100);
    std::cout<<"Outer geology: "<<geologyNear<<" exact near vertex colors; "<<geologyChanged
        <<" weathered outer samples changed; max channel "<<geologyMax<<", mean absolute changed channel "
        <<geologyDelta/(3*geologyChanged)<<" PASS\n";
    // The ridge envelope fades smoothly from the exact prior near field,
    // without a discontinuity. Sampling root heights on either side
    // still lands on the stitched mesh rather than an analytic surface.
    for(float side:{-1.f,1.f})for(int j=-59;j<=59;j++){
        for(bool axis:{false,true}){
            auto eval=[&](float d){return axis?height(side*(60.f+d),float(j)):height(float(j),side*(60.f+d));};
            assert(std::abs(eval(.001f)-eval(-.001f))<.005f);
            const float x=axis?side*60.001f:float(j),z=axis?float(j):side*60.001f;
            const auto n=normal(x,z);const auto y=height(x,z);
            const auto prior=weatheredColor(x,z,y,n),strata=erodedColor(x,z,y,n);
            for(unsigned c=0;c<3;c++)assert(std::abs(int(prior[c])-int(strata[c]))<=1);
        }
    }
    std::cout<<"Outer watershed: "<<nearSamples<<" exact near-field samples, "<<newRidgeSamples
        <<" materially reshaped outer samples; old/new peak "<<oldPeak<<"/"<<peak<<" m PASS\n";
    assert(oldCache.evaluations==paletteSamples.size()&&newCache.evaluations==paletteSamples.size()&&skyCache.evaluations==paletteSamples.size());
    assert(paletteSamples.size()==1104&&changed>900&&steepCount>20&&gentleCount>200);
    assert(steepChroma/steepCount+8.<gentleChroma/gentleCount);
    std::cout<<"Eroded palette "<<changed<<"/"<<paletteSamples.size()<<" unique samples changed; steep/gentle green-red contrast "
        <<steepChroma/steepCount<<"/"<<gentleChroma/gentleCount<<"; cached unique evaluations "<<newCache.evaluations<<" vs "<<mesh.size()*3<<"; exact geometry/inner boundary and deterministic shared colors PASS\n";
    // Shared, angle-weighted normal field of the actual stitched mesh.
    // Compare against independent adjacent face normals, weighted by the
    // corner angle rather than by the size of the coarse outer triangles.
    SampleCache coherentCache(true,true);
    const SurfaceNormals coherent(mesh,coherentCache),repeatNormals(mesh,coherentCache),disabled;
    std::map<std::pair<int,int>,flora::Point> shared;
    unsigned relit=0,edgeExact=0,duplicate=0;double analyticError=0,newError=0,maxAngle=0;
    for(const auto& t:mesh){
        const std::array<Sample,3> v{{coherentCache.get(t[0]),coherentCache.get(t[1]),coherentCache.get(t[2])}};
        const auto geometric=flora::unit(flora::cross(v[2].p-v[0].p,v[1].p-v[0].p));
        for(unsigned i=0;i<3;++i){
            const auto g=t[i];const auto original=v[i].n;
            const auto n=coherent.get(g,original),again=repeatNormals.get(g,original);
            const auto no=disabled.get(g,original);
            const auto exact=[](flora::Point a,flora::Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
            assert(exact(n,again)&&exact(no,original)&&std::abs(flora::dot(n,n)-1.f)<1e-5f&&n.y>.15f);
            const auto entry=shared.emplace(std::make_pair(g.x,g.z),n);
            if(!entry.second){assert(exact(entry.first->second,n));++duplicate;}
            else{
                if(!exact(n,original))++relit;
                if(std::max(std::abs(g.x),std::abs(g.z))==playable){assert(exact(n,original));++edgeExact;}
                maxAngle=std::max(maxAngle,std::acos(double(std::clamp(flora::dot(n,original),-1.f,1.f))));
            }
            const auto a=v[(i+1)%3].p-v[i].p,b=v[(i+2)%3].p-v[i].p;
            const double weight=std::acos(double(std::clamp(flora::dot(flora::unit(a),flora::unit(b)),-1.f,1.f)));
            analyticError+=weight*(1.-flora::dot(original,geometric));
            newError+=weight*(1.-flora::dot(n,geometric));
        }
    }
    assert(shared.size()==paletteSamples.size()&&coherentCache.evaluations==shared.size()&&relit>800&&edgeExact>40&&duplicate==mesh.size()*3-shared.size());
    assert(newError<analyticError*.82&&newError>0&&maxAngle<.8);
    assert(coherent.get({1,1},{0,1,0}).y==1.f);
    std::cout<<"Stitched hill normals: "<<relit<<" unique relit, "<<edgeExact<<" exact playable-edge samples, "<<duplicate
        <<" shared repeats; angle-weighted face mismatch "<<analyticError<<" -> "<<newError
        <<"; maximum turn "<<maxAngle<<" radians PASS\n";
    // A horizontal and a tilted plane must not occlude their own sky
    // hemisphere; a concave bowl must obscure more than a convex ridge.
    const auto level=[](float,float){return 3.f;};
    const auto plane=[](float x,float z){return 3.f+.21f*x-.17f*z;};
    const auto bowl=[](float x,float z){return .018f*(x*x+z*z);};
    const auto ridge=[](float x,float z){return -.018f*(x*x+z*z);};
    const float flat=horizonOcclusion(0,0,3,{0,1,0},level,144);
    const float tilted=horizonOcclusion(0,0,3,flora::unit({-.21f,1,.17f}),plane,144);
    const float closed=horizonOcclusion(0,0,0,{0,1,0},bowl,144);
    const float open=horizonOcclusion(0,0,0,{0,1,0},ridge,144);
    assert(flat==0&&tilted<1e-12f&&open==0&&closed>.3f&&closed<.5f);
    assert(skyChanged>850&&minSky>=100&&minSky<140&&skyTotal/paletteSamples.size()>185);
    std::cout<<"Baked sky visibility "<<skyChanged<<"/"<<paletteSamples.size()<<" changed, range "<<minSky
        <<"/255, mean "<<skyTotal/paletteSamples.size()<<"; flat/tilted/ridge/bowl obstruction "<<flat<<"/"
        <<tilted<<"/"<<open<<"/"<<closed<<"; exact geometry, alpha seam and cache PASS\n";
    // The grove floor uses only existing stitched vertices. It cannot
    // alter the playfield, distant mineral palette, or the direct light.
    unsigned groveChanged=0,groveSky=0,groveExact=0,groveShared=0;int maxTint=0,maxLoss=0;
    std::map<std::pair<int,int>,Sample> groveSamples;
    for(const auto& t:mesh)for(const auto g:t){
        const auto prior=sample(g,true,true);
        const auto q=woodland_floor::pigment(prior,true,true);
        const auto noSky=woodland_floor::pigment(prior,true,false);
        const auto again=woodland_floor::pigment(prior,true,true);
        const auto f=woodland_floor::influence(prior.p.x,prior.p.z,true);
        assert(q.rgb==again.rgb&&q.sky==again.sky&&q.rgb==noSky.rgb&&noSky.sky==prior.sky);
        assert(q.p.x==prior.p.x&&q.p.y==prior.p.y&&q.p.z==prior.p.z&&q.n.x==prior.n.x&&q.n.y==prior.n.y&&q.n.z==prior.n.z);
        assert(f.litter>=0.f&&f.litter<=1.f&&f.understory>=0.f&&f.understory<=1.f&&f.skyLoss>=0.f&&f.skyLoss<=.46f);
        assert(q.sky<=prior.sky&&q.sky>=std::lround(float(prior.sky)*.54f));
        const int edge=std::max(std::abs(g.x),std::abs(g.z));
        if(edge<=24||edge>=52)assert(q.rgb==prior.rgb&&q.sky==prior.sky);
        const auto cell=groveSamples.emplace(std::make_pair(g.x,g.z),q);
        if(!cell.second){assert(cell.first->second.rgb==q.rgb&&cell.first->second.sky==q.sky);++groveShared;continue;}
        groveChanged+=q.rgb!=prior.rgb;groveSky+=q.sky!=prior.sky;groveExact+=q.rgb==prior.rgb&&q.sky==prior.sky;
        for(unsigned c=0;c<3;++c)maxTint=std::max(maxTint,std::abs(int(q.rgb[c])-int(prior.rgb[c])));
        maxLoss=std::max(maxLoss,int(prior.sky)-int(q.sky));
    }
    assert(groveSamples.size()==paletteSamples.size()&&groveChanged>80&&groveSky>60&&groveExact>750&&maxTint<=70&&maxLoss<=118);
    for(unsigned i=0;i<backdrop_woodland::count;++i){
        const auto p=backdrop_woodland::plot(i,true);
        const auto at=woodland_floor::influence(p.x,p.z,true);
        assert(at.litter>.55f&&at.skyLoss>.15f);
        const auto uniform=woodland_floor::influence(p.x,p.z,false);
        assert(uniform.litter==at.litter);
    }
    std::cout<<"Grove floor: "<<groveChanged<<" unique pigment and "<<groveSky<<" ambient changes, "<<groveExact<<" exact controls, "
        <<groveShared<<" exact shared repeats; maximum RGB/sky delta "<<maxTint<<"/"<<maxLoss<<" PASS\n";
    // Optional static-generation timing; assertions and digests do not
    // depend on timing. Keep this outside the default CI runtime.
    if(argc==2){
        const auto run=[&](bool eroded,bool horizon,bool cache,int repetitions){
            std::uint64_t digest=1469598103934665603ull;
            const auto add=[&](Sample p){
                std::uint32_t bits{};std::memcpy(&bits,&p.p.y,4);
                digest=(digest^bits)*1099511628211ull;
                for(auto channel:p.rgb)digest=(digest^channel)*1099511628211ull;
                digest=(digest^p.sky)*1099511628211ull;
            };
            const auto begin=std::chrono::steady_clock::now();
            for(int i=0;i<repetitions;i++){
                if(cache){SampleCache samples(eroded,horizon);for(const auto& t:mesh)for(auto p:t)add(samples.get(p));}
                else{for(const auto& t:mesh)for(auto p:t)add(sample(p,eroded,horizon));}
            }
            return std::pair{std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()/repetitions,digest};
        };
        std::cout<<std::fixed<<std::setprecision(4);
        for(const auto options:std::array<std::array<bool,2>,3>{{{{false,false}},{{true,false}},{{true,true}}}}){
            const bool eroded=options[0],horizon=options[1];
            (void)run(eroded,horizon,false,3);(void)run(eroded,horizon,true,3);
            std::uint64_t prior=0;
            for(bool cache:{false,true,true,false}){
                const auto [ms,digest]=run(eroded,horizon,cache,12);
                assert(!prior||digest==prior);prior=digest;
                std::cout<<"eroded="<<eroded<<" horizon="<<horizon<<" cache="<<cache<<" average ms/build="<<ms<<" digest="<<digest<<"\n";
            }
        }
    }
    std::cout<<"Stitched landscape "<<mesh.size()<<" faces; exact area, shared edges, unit normals, height interpolation and seam continuity; peak "<<peak<<" m\n";
}
