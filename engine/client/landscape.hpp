#pragma once
#include "flora.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aincrad_render::landscape {
// Original scenic backdrop only. The playable 48 m square remains flat;
// no terrain here adds collision, paths, encounters or documented lore.
inline constexpr int playable=24,extent=144;
struct Ring{int inner,outer,step;};
inline constexpr std::array<Ring,3> rings{{{24,48,4},{48,80,8},{80,144,16}}};
struct GridPoint {int x,z;};
using GridTriangle=std::array<GridPoint,3>;
struct Cell {std::array<GridTriangle,6> faces{};unsigned count{};};
inline float smooth(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline float valueNoise(float x,float z,std::uint32_t seed){
    const int ix=int(std::floor(x)),iz=int(std::floor(z));
    const auto value=[&](int a,int b){
        return float(hash(std::uint32_t(a)*0x9e3779b9u^std::uint32_t(b)*0x85ebca77u^seed)&65535u)/65535.f;
    };
    const float u=smooth(x-ix),v=smooth(z-iz);
    return mix(mix(value(ix,iz),value(ix+1,iz),u),mix(value(ix,iz+1),value(ix+1,iz+1),u),v);
}
inline float legacyHeight(float x,float z){
    if(!std::isfinite(x)||!std::isfinite(z))return 0;
    x=std::clamp(x,-160.f,160.f);z=std::clamp(z,-160.f,160.f);
    const float edge=std::max(std::abs(x),std::abs(z))-playable;
    if(edge<=0)return 0;
    // Domain-warped rolls and distant asymmetric ridges at independent
    // scales. No sharp lattice or repetitive checkerboard in the skyline.
    const float warpX=(valueNoise(x*.018f,z*.018f,181)-.5f)*28.f;
    const float warpZ=(valueNoise(x*.021f,z*.021f,607)-.5f)*24.f;
    const float a=valueNoise((x+warpX)*.035f,(z+warpZ)*.035f,93);
    const float b=valueNoise(x*.075f,z*.075f,799);
    const float c=valueNoise((x-warpZ)*.018f,(z+warpX)*.022f,1997);
    const float crest=1.f-std::abs(2.f*valueNoise((x+warpX)*.041f,(z+warpZ)*.033f,419)-1.f);
    const float rolling=1.15f+4.8f*a+1.75f*b+.65f*valueNoise(x*.13f,z*.13f,721);
    const float far=smooth((edge-30.f)/90.f)*(4.5f+11.f*crest*crest+8.f*c+2.f*b);
    return smooth(edge/24.f)*rolling+far;
}
// A broad original outer watershed, shaped from oblique ridge bands
// with asymmetric flanks and weathered saddle breaks. Each band tapers
// in both directions; the near field and its transition remain the
// original terrain. The common height and triangulated-ground queries
// ensure the static mesh, tree/rock placement and all render paths agree.
inline float ridgeBand(float x,float z,float cx,float cz,float dx,float dz,
                       float length,float windward,float lee,float lift){
    const float u=(x-cx)*dx+(z-cz)*dz,v=-(x-cx)*dz+(z-cz)*dx;
    const float bend=7.f*std::sin(u*.043f)+3.f*std::sin(u*.085f+.65f);
    const float side=v-bend;
    const float along=smooth(1.f-std::abs(u)/length);
    const float flank=smooth(1.f-std::abs(side)/(side<0.f?windward:lee));
    const float notch=.72f+.28f*valueNoise(u*.060f,0.f,6139);
    return lift*along*flank*notch;
}
inline float height(float x,float z){
    const float previous=legacyHeight(x,z);
    if(!std::isfinite(x)||!std::isfinite(z))return previous;
    x=std::clamp(x,-160.f,160.f);z=std::clamp(z,-160.f,160.f);
    const float edge=std::max(std::abs(x),std::abs(z))-playable;
    if(edge<=36.f)return previous;
    const float ridge=std::max({
        ridgeBand(x,z,-60.f,105.f,.9396926f,.3420201f,115.f,56.f,74.f,35.f),
        ridgeBand(x,z,102.f,44.f,.3420201f,.9396926f,120.f,64.f,47.f,37.f),
        ridgeBand(x,z,34.f,-114.f,.9063078f,-.4226183f,129.f,57.f,77.f,34.f),
        ridgeBand(x,z,-112.f,-25.f,.4226183f,.9063078f,106.f,51.f,64.f,32.f)
    });
    const float foothill=previous*.62f;
    const float target=foothill+ridge;
    return mix(previous,target,smooth((edge-36.f)/35.f));
}
inline flora::Point normal(float x,float z){
    constexpr float h=.5f;
    return flora::unit({height(x-h,z)-height(x+h,z),2*h,height(x,z-h)-height(x,z+h)});
}
inline flora::Rgb color(float x,float z,float y,flora::Point n){
    const float edge=std::max(0.f,std::max(std::abs(x),std::abs(z))-playable);
    const float macro=valueNoise(x*.027f,z*.027f,881),fine=valueNoise(x*.10f,z*.10f,511);
    const float patches=smooth((macro-.18f)/.65f);
    const float ridge=smooth((y-7.f)/19.f);
    const float stone=smooth((.91f-n.y)/.45f)*smooth(edge/30.f);
    const float blend=smooth(edge/12.f);
    const std::array<float,3> grass{{mix(66,119,patches),mix(89,136,patches),mix(46,79,patches)}};
    const std::array<float,3> high{{102,116,106}},rock{{117,119,107}};
    const std::array<float,3> flat{{94,126,65}};
    flora::Rgb rgb{};
    for(unsigned i=0;i<3;i++){
        float c=mix(grass[i],high[i],ridge*.65f);
        c=mix(c,rock[i],stone*.7f);
        c*=.89f+.22f*fine;
        rgb[i]=std::uint8_t(std::clamp(std::round(mix(flat[i],c,blend)),0.f,255.f));
    }
    return rgb;
}
// Authored, deterministic scenic palette. The extra work happens only
// during static high-tier mesh creation; no new shader or texture fetch.
// Concave folds collect darker vegetation; convex sun-facing ridges are
// drier, and steep slopes expose warm mineral and weathered scree.
inline float curvatureAt(float x,float z,float y){
    constexpr float h=3.f;
    return (height(x+h,z)+height(x-h,z)+height(x,z+h)+height(x,z-h)-4.f*y)/(h*h);
}
inline flora::Rgb weatheredColor(float x,float z,float y,flora::Point n,float curvature){
    const float edge=std::max(0.f,std::max(std::abs(x),std::abs(z))-playable);
    if(edge<=0.f)return {94,126,65};
    const float warp=(valueNoise(x*.024f,z*.021f,5309)-.5f)*19.f;
    const float soil=valueNoise((x+warp)*.047f,(z-warp)*.040f,3289);
    const float moisture=valueNoise((x-warp)*.026f,(z+warp)*.029f,947);
    const float mottling=valueNoise(x*.125f,z*.119f,3121);
    // Discrete curvature, in metre coordinates, distinguishes a concave
    // hollow from the exposed spine of a hill without changing its height.
    const float hollow=smooth((curvature+.045f)/.155f);
    const float aspect=std::clamp((-n.x*.64f-n.z*.77f+.5f),0.f,1.f);
    const float dry=smooth((.62f-.52f*moisture-.24f*hollow+.22f*aspect)/.75f);
    const float slope=smooth((.975f-n.y)/.245f);
    const float ridge=smooth((y-9.f)/18.f);
    const float exposed=smooth((slope*(.72f+.50f*soil)+.18f*ridge-.15f)/.77f);
    const float scree=smooth((slope+.26f*soil-.43f)/.69f);
    const float wear=smooth(edge/14.f);
    const auto base=color(x,z,y,n);
    const std::array<float,3> lush{{58.f,91.f,45.f}},dryGrass{{141.f,144.f,78.f}},
        scrub{{95.f,113.f,91.f}},ochre{{139.f,123.f,92.f}},mineral{{150.f,149.f,139.f}};
    flora::Rgb rgb{};
    for(unsigned i=0;i<3;i++){
        float c=mix(lush[i],dryGrass[i],dry);
        c=mix(c,scrub[i],ridge*(.42f+.21f*moisture));
        c=mix(c,mix(ochre[i],mineral[i],scree),exposed);
        c*=.89f+.22f*mottling;
        rgb[i]=std::uint8_t(std::clamp(std::round(mix(float(base[i]),c,wear)),0.f,255.f));
    }
    return rgb;
}
inline flora::Rgb weatheredColor(float x,float z,float y,flora::Point n){
    return weatheredColor(x,z,y,n,curvatureAt(x,z,y));
}
// Original scenic bedrock, not a source-derived map or new gameplay area.
// The upper watershed exposes tilted, weathered mineral bands while
// concave moist slopes retain their prior vegetation. This is evaluated
// per shared static sample, so it adds neither a render pass nor a
// texture lookup. The prior near-field material is kept exactly.
inline flora::Rgb erodedColor(float x,float z,float y,flora::Point n){
    const float edge=std::max(std::abs(x),std::abs(z))-playable;
    if(edge<=0.f)return {94,126,65};
    const float curvature=curvatureAt(x,z,y);
    const auto prior=weatheredColor(x,z,y,n,curvature);
    if(edge<=36.f)return prior;
    const float far=smooth((edge-36.f)/30.f);
    const float upland=smooth((y-9.f)/19.f);
    const float grade=smooth((.985f-n.y)/.20f);
    const float hollow=smooth((curvature+.028f)/.13f);
    const float weather=valueNoise(x*.037f,z*.034f,9907);
    // One oblique continuous stratigraphic coordinate avoids the false
    // checkerboard of unrelated horizontal height bands and XZ noise.
    // Slow variation in the coordinate breaks perfectly parallel seams.
    const float strata=.068f*y+.011f*x-.014f*z+.42f*weather;
    const float phase=strata-std::floor(strata);
    const float vein=smooth((1.f-std::abs(2.f*phase-1.f)-.25f)/.60f);
    const float exposed=smooth((.72f*grade+.59f*upland-.29f*hollow+.18f*weather-.29f)/.66f);
    const float coverage=far*exposed*(.70f+.30f*upland);
    const std::array<float,3> shaded{{79.f,88.f,93.f}},exposedStone{{154.f,149.f,131.f}};
    flora::Rgb rgb{};
    for(unsigned i=0;i<3;i++){
        const float stone=mix(shaded[i],exposedStone[i],.22f+.60f*vein+.16f*weather);
        rgb[i]=std::uint8_t(std::clamp(std::round(mix(float(prior[i]),stone,coverage)),0.f,255.f));
    }
    return rgb;
}
inline GridPoint midpoint(GridPoint a,GridPoint b){return {(a.x+b.x)/2,(a.z+b.z)/2};}
inline Cell cell(const Ring& r,int x,int z){
    const int s=r.step,inside=r.inner;
    const std::array<GridPoint,4> p{{{x,z},{x+s,z},{x+s,z+s},{x,z+s}}};
    // Each joined edge gets the same midpoint as the next finer ring.
    // All other edges remain coarse; the center fan triangulates the
    // stitched cell without introducing T-junctions on its neighbors.
    const bool inX=x>=-inside&&x+s<=inside,inZ=z>=-inside&&z+s<=inside;
    const std::array<bool,4> stitch{{r.step>4&&z==inside&&inX,
        r.step>4&&x+s==-inside&&inZ,r.step>4&&z+s==-inside&&inX,r.step>4&&x==inside&&inZ}};
    Cell out;
    if(!stitch[0]&&!stitch[1]&&!stitch[2]&&!stitch[3]){
        out.faces[0]={p[0],p[1],p[2]};out.faces[1]={p[0],p[2],p[3]};out.count=2;return out;
    }
    const GridPoint center{x+s/2,z+s/2};
    for(unsigned i=0;i<4;i++){
        const auto a=p[i],b=p[(i+1)%4];
        if(stitch[i]){
            const auto m=midpoint(a,b);
            out.faces[out.count++]={center,a,m};out.faces[out.count++]={center,m,b};
        }else out.faces[out.count++]={center,a,b};
    }
    return out;
}
inline std::vector<GridTriangle> topology(){
    std::vector<GridTriangle> out;out.reserve(2100);
    for(const auto& r:rings)for(int x=-r.outer;x<r.outer;x+=r.step)for(int z=-r.outer;z<r.outer;z+=r.step){
        if(x>=-r.inner&&x<r.inner&&z>=-r.inner&&z<r.inner)continue;
        const auto tile=cell(r,x,z);
        for(unsigned i=0;i<tile.count;i++)out.push_back(tile.faces[i]);
    }
    return out;
}
// Estimate obstruction of the local sky hemisphere using the actual
// triangulated ground, rather than a second procedural lighting noise.
// Each azimuth keeps the highest terrain angle above the local tangent.
// Its squared sine is the cosine-weighted blocked sky contribution.
inline float ground(float x,float z);
template<class Height>
inline float horizonOcclusion(float x,float z,float y,flora::Point n,const Height& terrain,float limit){
    constexpr float diagonal=.70710678118f;
    constexpr std::array<flora::Point,8> directions{{{1,0,0},{diagonal,0,diagonal},
        {0,0,1},{-diagonal,0,diagonal},{-1,0,0},{-diagonal,0,-diagonal},{0,0,-1},{diagonal,0,-diagonal}}};
    float total=0.f;
    for(const auto d:directions){
        float horizon=0.f;
        for(float radius:{4.f,8.f,16.f,32.f,48.f}){
            const float px=x+d.x*radius,pz=z+d.z*radius;
            if(std::max(std::abs(px),std::abs(pz))>limit)continue;
            const float dy=terrain(px,pz)-y;
            const float above=std::max(0.f,n.x*d.x*radius+n.y*dy+n.z*d.z*radius);
            horizon=std::max(horizon,above*above/(radius*radius+dy*dy));
        }
        total+=horizon;
    }
    return std::clamp(total/float(directions.size()),0.f,1.f);
}
inline std::uint8_t skyVisibility(float x,float z,float y,flora::Point n){
    const float edge=std::max(std::abs(x),std::abs(z))-playable;
    if(edge<=0.f)return 255;
    // Art-directed amplification of the small broad-scale horizon term.
    // Leave direct sun to the renderer, preserve a smooth field seam,
    // and retain at least 35 percent of the diffuse sky contribution.
    const float occluded=horizonOcclusion(x,z,y,n,ground,float(extent));
    const float loss=.65f*occluded/(.035f+occluded)*smooth(edge/14.f);
    return std::uint8_t(std::lround(255.f*(1.f-loss)));
}
struct Sample {flora::Point p,n;flora::Rgb rgb;std::uint8_t sky{255};};
inline Sample sample(GridPoint g,bool eroded=false,bool horizon=false){
    const float x=float(g.x),z=float(g.z),y=height(x,z);
    const auto n=normal(x,z);
    return {{x,y,z},n,eroded?erodedColor(x,z,y,n):color(x,z,y,n),horizon?skyVisibility(x,z,y,n):std::uint8_t(255)};
}
// Every stitched-ring vertex is on the even-coordinate grid; adjacent
// faces reuse the exact authored sample rather than evaluating the
// same height/normal/curvature repeatedly. This short-lived CPU cache
// is only used when building the static meshes, not during rendering.
class SampleCache{
    static constexpr int width=extent+1; // [-144,144] at 2 m spacing
    std::vector<Sample> values=std::vector<Sample>(width*width);
    std::vector<unsigned char> valid=std::vector<unsigned char>(width*width);
    bool eroded,horizon;
public:
    unsigned evaluations{};
    explicit SampleCache(bool weathered,bool sky=false):eroded(weathered),horizon(sky){}
    Sample get(GridPoint g){
        if(g.x<-extent||g.x>extent||g.z<-extent||g.z>extent||g.x%2||g.z%2){
            ++evaluations;return sample(g,eroded,horizon);
        }
        const auto i=std::size_t((g.z+extent)/2)*width+std::size_t((g.x+extent)/2);
        if(!valid[i]){values[i]=sample(g,eroded,horizon);valid[i]=1;++evaluations;}
        return values[i];
    }
};
// Lighting normals of the actual stitched scenic mesh. Angle weighting
// avoids the larger triangles of a coarse ring dominating its seam with
// a fine ring. One shared normal per grid point; geometry, colors, sky
// visibility, placements and the analytic terrain remain unchanged.
class SurfaceNormals {
    static constexpr int width=extent+1;
    std::vector<flora::Point> sums;
    static bool onGrid(GridPoint g){
        return g.x>=-extent&&g.x<=extent&&g.z>=-extent&&g.z<=extent&&g.x%2==0&&g.z%2==0;
    }
    static std::size_t index(GridPoint g){return std::size_t((g.z+extent)/2)*width+std::size_t((g.x+extent)/2);}
public:
    SurfaceNormals()=default;
    SurfaceNormals(const std::vector<GridTriangle>& mesh,SampleCache& samples):sums(width*width){
        for(const auto& t:mesh){
            if(!onGrid(t[0])||!onGrid(t[1])||!onGrid(t[2]))continue;
            const std::array<flora::Point,3> p{{samples.get(t[0]).p,samples.get(t[1]).p,samples.get(t[2]).p}};
            auto n=flora::cross(p[2]-p[0],p[1]-p[0]); // XZ winding faces downward
            const float length=flora::dot(n,n);
            if(!(length>1e-8f)||!std::isfinite(length))continue;
            n=n*(1.f/std::sqrt(length));
            if(n.y<0)n=n*(-1.f);
            for(unsigned i=0;i<3;++i){
                const auto a=p[(i+1)%3]-p[i],b=p[(i+2)%3]-p[i],cross=flora::cross(a,b);
                const float angle=std::atan2(std::sqrt(flora::dot(cross,cross)),flora::dot(a,b));
                if(std::isfinite(angle))sums[index(t[i])]=sums[index(t[i])]+n*angle;
            }
        }
    }
    flora::Point get(GridPoint g,flora::Point analytic)const{
        if(sums.empty()||!onGrid(g))return analytic;
        const int edge=std::max(std::abs(g.x),std::abs(g.z))-playable;
        if(edge<=0)return analytic;
        const auto n=sums[index(g)];
        if(!(flora::dot(n,n)>1e-8f))return analytic;
        // Keep the playable seam exactly flat and retain a little of the
        // original analytic detail on the more distant, coarser slopes.
        const float weight=.90f*smooth(float(edge)/14.f);
        return flora::unit(analytic*(1.f-weight)+flora::unit(n)*weight);
    }
};
// Sample the *triangulated* backdrop, including joined cells. A scenery
// root must not hover on the analytic height field between mesh vertices.
inline float ground(float x,float z){
    if(!std::isfinite(x)||!std::isfinite(z))return 0;
    const float edge=std::max(std::abs(x),std::abs(z));
    if(edge<=playable)return 0;
    if(edge>extent)return height(x,z);
    const auto& r=edge<=rings[0].outer?rings[0]:edge<=rings[1].outer?rings[1]:rings[2];
    const int gx=std::clamp(int(std::floor(x/r.step))*r.step,-r.outer,r.outer-r.step);
    const int gz=std::clamp(int(std::floor(z/r.step))*r.step,-r.outer,r.outer-r.step);
    const auto tile=cell(r,gx,gz);
    for(unsigned i=0;i<tile.count;i++){
        const auto& t=tile.faces[i];
        const float ax=float(t[0].x),az=float(t[0].z);
        const float bx=float(t[1].x-t[0].x),bz=float(t[1].z-t[0].z);
        const float cx=float(t[2].x-t[0].x),cz=float(t[2].z-t[0].z);
        const float dx=x-ax,dz=z-az,det=bx*cz-bz*cx;
        const float u=(dx*cz-dz*cx)/det,v=(bx*dz-bz*dx)/det,w=1-u-v;
        if(u>=-1e-5f&&v>=-1e-5f&&w>=-1e-5f)
            return w*height(ax,az)+u*height(float(t[1].x),float(t[1].z))+v*height(float(t[2].x),float(t[2].z));
    }
    return height(x,z);
}
} // namespace aincrad_render::landscape
