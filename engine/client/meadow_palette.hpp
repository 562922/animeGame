#pragma once
#include "landscape.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace aincrad_render::meadow_palette {
// Original field-only color and vegetation ecology. Not a material mask,
// collision surface, canonical geography or source of dynamic lighting.
inline constexpr flora::Rgb base{94,126,65};
inline constexpr flora::Rgb roadBase{160,142,105};
// Wear from traffic on the original gravel lane: two irregular compacted
// paths merge and break into broader gravel, not a modern painted road.
// Static RGB carries a bounded mineral/dust tint. Alpha 216 denotes
// tagged but uncompressed gravel; 104 is fully compacted. Legacy Earth
// is opaque white alpha (255), allowing the shader to leave it alone.
struct RoadSample{flora::Rgb rgb;std::uint8_t compact;};
inline constexpr std::array<float,9> roadColumns{-3.6f,-2.7f,-1.8f,-.9f,0.f,.9f,1.8f,2.7f,3.6f};
inline RoadSample road(float x,float z){
    const float fade=landscape::smooth((3.6f-std::abs(x))/.95f)*landscape::smooth((24.f-std::abs(z))/4.f);
    const float wander=(landscape::valueNoise(0.f,z*.09f,1871)-.5f)*1.15f;
    const float half=1.05f+.42f*(landscape::valueNoise(2.f,z*.12f,1793)-.5f);
    const float distance=std::min(std::abs(x-wander-half),std::abs(x-wander+half*.8f));
    const float patch=landscape::valueNoise(x*.47f,z*.18f,6637);
    const float worn=(1.f-landscape::smooth((distance-.12f)/.92f))*(.70f+.30f*patch);
    const float dust=landscape::smooth((patch-.16f)/.72f);
    const float compact=worn*fade;
    const std::array<float,3> loose{132.f,119.f,91.f},packed{177.f,153.f,111.f};
    RoadSample result{roadBase,std::uint8_t(std::round(216.f-112.f*compact))};
    for(unsigned c=0;c<3;c++){
        const float color=landscape::mix(loose[c],packed[c],worn)*(.91f+.20f*dust);
        result.rgb[c]=std::uint8_t(std::clamp(std::round(landscape::mix(float(roadBase[c]),color,fade)),0.f,255.f));
    }
    return result;
}
struct Anchor{float x,z,scale;};
inline constexpr Anchor tree(unsigned i){
    return {(i%2?-1.f:1.f)*(13.f+float(i%3)*2.f),float(i*4%36)-18.f,.88f+float(i%4)*.12f};
}
inline float boundary(float x,float z){
    return landscape::smooth((24.f-std::max(std::abs(x),std::abs(z)))/4.f);
}
inline float verge(float x,float z){
    return boundary(x,z)*(1.f-landscape::smooth((std::abs(x)-3.6f)/1.65f));
}
inline float woodland(float x,float z){
    float cover=0;
    for(unsigned i=0;i<11;i++){
        const auto a=tree(i);const float dx=x-a.x,dz=z-a.z;
        const float radius=3.8f*a.scale;
        cover=std::max(cover,1.f-landscape::smooth((dx*dx+dz*dz)/(radius*radius)));
    }
    return cover*boundary(x,z);
}
inline float moisture(float x,float z){
    return landscape::smooth((landscape::valueNoise(x*.084f,z*.084f,1931)-.18f)/.65f);
}
inline flora::Rgb ground(float x,float z){
    const float wet=moisture(x,z),leaf=woodland(x,z),edge=verge(x,z),fade=boundary(x,z);
    const std::array<float,3> dry{117,133,76},green{76,114,55},litter{82,96,55},gravel{134,122,88};
    flora::Rgb result{};
    for(unsigned i=0;i<3;i++){
        float c=landscape::mix(dry[i],green[i],wet);
        c=landscape::mix(c,litter[i],leaf*.65f);
        c=landscape::mix(c,gravel[i],edge*.82f);
        result[i]=std::uint8_t(std::clamp(std::round(landscape::mix(base[i],c,fade)),0.f,255.f));
    }
    return result;
}
struct Tuft{float height,width;flora::Rgb color;};
inline Tuft tuft(float x,float z,flora::Rgb color){
    const float fade=boundary(x,z),wet=moisture(x,z),edge=verge(x,z),leaf=woodland(x,z);
    const float height=1.f+.15f*(wet-.5f)*fade-.55f*edge-.27f*leaf;
    const float width=1.f-.18f*edge-.10f*leaf;
    const std::array<float,3> dry{127,128,73},green{76,125,48},litter{91,106,51};
    for(unsigned i=0;i<3;i++){
        float c=landscape::mix(dry[i],green[i],wet);
        c=landscape::mix(c,litter[i],leaf*.7f);
        c=landscape::mix(c,dry[i],edge*.85f);
        color[i]=std::uint8_t(std::clamp(std::round(landscape::mix(color[i],c,.50f*fade)),0.f,255.f));
    }
    return {height,width,color};
}
// Explicit shared coordinates for a flat grid. Outer edges are exactly
// the legacy 48 m square; fine cells never change elevation.
inline constexpr std::array<float,8> columns{3.6f,4.6f,6.f,9.f,12.f,16.f,20.f,24.f};
// Broad, static sky occlusion from the nearby woodland canopy and root
// zone. The radial envelope is an artistic approximation of overhead
// cover, not a directional shadow or a replacement for the live map.
// Fade at both the road and the playable boundary; no new terrain faces.
inline std::uint8_t sky(float x,float z){
    const float fade=boundary(x,z)*landscape::smooth((std::abs(x)-3.6f)/4.f);
    float blocked=0.f;
    for(unsigned i=0;i<11;i++){
        const auto a=tree(i);
        const float dx=x-a.x,dz=z-a.z;
        const float d2=(dx*dx+dz*dz)/(a.scale*a.scale);
        const float canopy=.46f*(1.f-landscape::smooth(d2/31.f));
        const float roots=.13f*(1.f-landscape::smooth(d2/4.f));
        blocked=std::max(blocked,canopy+roots);
    }
    return std::uint8_t(std::round(255.f*(1.f-blocked*fade)));
}
// Grass uses the same triangulated, quantized vertex field as the
// opaque ground. No independently sampled dark rings, seam or new
// per-instance data: the existing color alpha holds this factor.
inline std::uint8_t interpolatedSky(float x,float z){
    const float ax=std::abs(x);
    if(ax<=columns.front()||ax>=columns.back()||std::abs(z)>=24.f)return 255;
    const auto it=std::upper_bound(columns.begin(),columns.end(),ax);
    const float sign=x<0.f?-1.f:1.f;
    const float x0=std::min(sign*it[-1],sign*(*it)),x1=std::max(sign*it[-1],sign*(*it));
    const float z0=std::floor(z*.25f)*4.f;
    const float u=(x-x0)/(x1-x0),v=(z-z0)*.25f;
    // Bake the same 208 vertex values once; all 11,035 tuft lookups
    // are four byte reads rather than repeated canopy evaluations.
    static const auto grid=[]{
        std::array<std::array<std::array<std::uint8_t,13>,columns.size()>,2> values{};
        for(unsigned side=0;side<2;side++)for(unsigned col=0;col<columns.size();col++)
            for(unsigned row=0;row<13;row++)
                values[side][col][row]=sky((side?1.f:-1.f)*columns[col],-24.f+4.f*float(row));
        return values;
    }();
    const unsigned high=unsigned(it-columns.begin()),low=high-1;
    const unsigned side=x>=0.f?1u:0u,left=side?low:high,right=side?high:low;
    const unsigned row=unsigned((z0+24.f)*.25f);
    const float a=grid[side][left][row],b=grid[side][right][row],
        c=grid[side][right][row+1],d=grid[side][left][row+1];
    const float value=u>=v?a*(1.f-u)+b*(u-v)+c*v:a*(1.f-v)+c*u+d*(v-u);
    return std::uint8_t(std::clamp(std::round(value),0.f,255.f));
}
} // namespace aincrad_render::meadow_palette
