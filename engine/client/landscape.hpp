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
inline float height(float x,float z){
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
struct Sample {flora::Point p,n;flora::Rgb rgb;};
inline Sample sample(GridPoint g){
    const float x=float(g.x),z=float(g.z),y=height(x,z);
    const auto n=normal(x,z);
    return {{x,y,z},n,color(x,z,y,n)};
}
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
