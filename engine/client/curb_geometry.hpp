#pragma once
#include "flora.hpp"

namespace aincrad_render::curb_geometry {
// Original field-test roadside stones. A five-corner cross section
// creates a true long chamfer toward the path. Bottom caps are authored
// for a closed shell but buried at y=0 and omitted by the renderer.
using flora::Point;
using flora::Rgb;
struct Face{std::array<Point,3> points;Point outward;Rgb color;bool buried{};};
inline constexpr float halfWidth=.16f,halfLength=.79f,maxHeight=.125f;
inline constexpr std::size_t closedTriangles=16,visibleTriangles=14,oldTriangles=10;
inline std::vector<Face> stone(float x,float z,std::uint32_t seed){
    using flora::random;using flora::tint;
    const float side=x<0.f?-1.f:1.f; // positive local x points away from the road
    const Rgb base=tint({133,128,112},.91f+.18f*random(seed+3));
    const float height=.104f+.017f*random(seed+13);
    const float lip=.064f+.015f*random(seed+17);
    const float inset=.038f+.026f*random(seed+23);
    const float outer=.132f+.012f*random(seed+31);
    std::array<std::array<Point,5>,2> rings{};
    for(unsigned end=0;end<2;end++){
        const float sign=end?1.f:-1.f;
        const float tip=.036f+.044f*random(seed+41+end*101);
        const float pitch=(random(seed+43+end*101)-.5f)*.008f;
        const float chip=.006f+.022f*random(seed+49+end*101);
        const auto p=[&](float u,float y,float dz){return Point{x+side*u,y,z+sign*(halfLength-dz)};};
        rings[end]={p(-halfWidth,0,0),p(halfWidth,0,0),
            p(outer-chip*.30f,height+pitch-.010f,tip),
            p(-halfWidth+inset+chip,height+pitch,tip+chip),
            p(-halfWidth,lip+pitch*.5f,.012f)};
    }
    std::vector<Face> out;out.reserve(closedTriangles);
    const auto add=[&](Point a,Point b,Point c,Point outward,Rgb color,bool buried=false){
        if(flora::dot(flora::cross(c-a,b-a),outward)<0.f)std::swap(b,c);
        out.push_back({{a,b,c},outward,color,buried});
    };
    const auto quad=[&](Point a,Point b,Point c,Point d,Point outward,Rgb color,bool buried=false){
        add(a,b,c,outward,color,buried);add(a,c,d,outward,color,buried);
    };
    // The bevel is a separate inclined face, not brightly painted trim.
    // Long sides share the same stone color family and real normals.
    const std::array<Point,5> outward{{{0,-1,0},{side,0,0},{0,1,0},{-side,.7f,0},{-side,0,0}}};
    const std::array<float,5> tone{{.78f,.91f,1.f,.98f,.84f}};
    for(unsigned j=0;j<5;j++){
        const auto k=(j+1)%5;
        quad(rings[0][j],rings[0][k],rings[1][k],rings[1][j],outward[j],tint(base,tone[j]),j==0);
    }
    for(unsigned end=0;end<2;end++){
        const auto& p=rings[end];const Point n{0,0,end?1.f:-1.f};
        const auto color=tint(base,.90f+.06f*random(seed+71+end*103));
        for(unsigned j=1;j<4;j++)add(p[0],p[j],p[j+1],n,color);
    }
    return out;
}
} // namespace aincrad_render::curb_geometry
