#pragma once
#include "flora.hpp"

namespace aincrad_render::ground_cover {
using flora::Point;
using flora::Face;
using flora::Rgb;
using flora::random;
using flora::tint;
using flora::unit;
// The same seed and tuft anchors are used by both detail tiers. High
// blades curve through a tapered midpoint; low uses fewer blades/one triangle each.
inline void blade(std::vector<Face>& out,Point root,std::uint32_t seed,Rgb color,bool detailed){
    const float a=2*flora::pi*random(seed+1);
    const Point along{std::cos(a),0,std::sin(a)},side{-along.z,0,along.x};
    const float height=.20f+.27f*random(seed+2),width=.023f+.025f*random(seed+3);
    const float lean=.045f+.115f*random(seed+4);
    const Point middle=root+Point{0,height*.58f,0}+along*(lean*.23f);
    const Point tip=root+Point{0,height,0}+along*lean;
    const Point left=root-side*width,right=root+side*width;
    const Point ml=middle-side*(width*.58f),mr=middle+side*(width*.58f);
    const Point n=unit({along.x*.30f,1,along.z*.30f});
    const auto face=[&](Point x,Point y,Point z,Rgb c,float v0,float v1,float v2){
        out.push_back({{x,y,z},c,Surface::GrassBlade,false,true,{n,n,n},
            {{{0,v0},{1,v1},{.5f,v2}}}});
    };
    if(detailed){
        face(left,right,mr,tint(color,.76f),0,0,.58f);
        face(left,mr,ml,tint(color,.80f),0,.58f,.58f);
        face(ml,mr,tip,tint(color,1.12f),.58f,.58f,1);
    }else face(left,right,tip,color,0,0,1);
}
inline constexpr unsigned maxHighFaces=4*5*5*3,maxLowFaces=20*3;
// Bounds specify a visual patch on the flat test field, not collision.
// A generous inset keeps curved blades within the patch/road exclusion.
inline std::vector<Face> patch(float x0,float x1,float z0,float z1,std::uint32_t seed,bool detailed){
    std::vector<Face> out;out.reserve(detailed?maxHighFaces:maxLowFaces);
    if(!std::isfinite(x0)||!std::isfinite(x1)||!std::isfinite(z0)||!std::isfinite(z1)||
       x1-x0<.6f||z1-z0<.6f)return out;
    constexpr float inset=.30f;
    const float xSpan=x1-x0-2*inset,zSpan=z1-z0-2*inset;
    const float density=.72f+.27f*random(seed+1107);
    for(unsigned i=0;i<20;i++){
        const auto h=seed+i*409u;
        if(i&&random(h+31)>density)continue;
        const float x=x0+inset+xSpan*(float(i%4)+.15f+.70f*random(h+9))/4.f;
        const float z=z0+inset+zSpan*(float(i/4)+.15f+.70f*random(h+16))/5.f;
        const float dry=random(h+17);
        const Rgb green=dry>.83f?Rgb{125,133,67}:dry<.22f?Rgb{71,116,46}:Rgb{91,139,57};
        for(unsigned j=0;j<(detailed?5u:3u);j++){
            const auto b=h+j*37u;
            const Point root{x+(random(b+71)-.5f)*.075f,.008f,z+(random(b+93)-.5f)*.075f};
            blade(out,root,b,tint(green,.89f+.22f*random(b+120)),detailed);
        }
    }
    return out;
}
} // namespace aincrad_render::ground_cover
