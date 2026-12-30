#pragma once
#include "material.hpp"
#include <array>
#include <vector>
#include <cmath>

namespace aincrad_render::gate_geometry {
// Original field-test architecture. All dimensions are visual, not collision.
struct Point {float x,y,z;};
inline Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Point cross(Point a,Point b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;}
struct Face {
    std::array<Point,4> p;
    Point outward;
    float tint;
    Surface material;
    bool photo{};
};
inline void face(std::vector<Face>& out,std::array<Point,4> p,Point direction,float tint,
                 Surface material=Surface::CutStone,bool photo=false){
    // Main renderer uses inward vertex winding and flips the geometric
    // cross-product to get an outward normal.
    if(dot(cross(p[2]-p[0],p[1]-p[0]),direction)<0)std::swap(p[1],p[3]);
    out.push_back({p,direction,tint,material,photo});
}
inline bool valid(const Face& f){
    for(const auto p:f.p)if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return false;
    const auto n=cross(f.p[2]-f.p[0],f.p[1]-f.p[0]),n2=cross(f.p[3]-f.p[0],f.p[2]-f.p[0]);
    return dot(n,f.outward)>1e-7f&&dot(n2,f.outward)>1e-7f&&
        dot(n,n)>1e-12f&&dot(n2,n2)>1e-12f&&std::isfinite(f.tint)&&f.tint>0&&f.tint<1.2f;
}
using Ring=std::array<Point,4>;
inline Ring rectangle(float l,float r,float b,float t,float z){return {{{l,b,z},{r,b,z},{r,t,z},{l,t,z}}};}
inline constexpr float shaftBottom=.55f,shaftTop=8.45f,shaftHalf=1.2f,gateZ=23.f;
inline constexpr float slitBottom=5.35f,slitTop=6.42f,slitHalf=.28f,slitDepth=.62f;
inline constexpr std::size_t shaftPhotoVertices=2*7*6; // two towers, seven photo quads each
inline std::vector<Face> shaft(float x){
    std::vector<Face> out;out.reserve(14);
    const float z=gateZ-shaftHalf;
    const auto front=rectangle(x-shaftHalf,x+shaftHalf,shaftBottom,shaftTop,z);
    const auto back=rectangle(x-shaftHalf,x+shaftHalf,shaftBottom,shaftTop,gateZ+shaftHalf);
    const auto opening=rectangle(x-slitHalf,x+slitHalf,slitBottom,slitTop,z);
    const auto recess=rectangle(x-.13f,x+.13f,slitBottom+.12f,slitTop-.10f,z+slitDepth);
    // Continuous trapezoids keep the front plane watertight around the
    // true opening; no underlying slab or black surface decoration.
    for(unsigned i=0;i<4;i++){
        const unsigned j=(i+1)%4;
        face(out,{front[i],front[j],opening[j],opening[i]},{0,0,-1},.91f,Surface::Masonry,true);
    }
    face(out,{front[1],back[1],back[2],front[2]},{1,0,0},.88f,Surface::Masonry,true);
    face(out,back,{0,0,1},.94f,Surface::Masonry,true);
    face(out,{front[0],back[0],back[3],front[3]},{-1,0,0},.80f,Surface::Masonry,true);
    face(out,{front[3],front[2],back[2],back[3]},{0,1,0},1.f,Surface::Masonry);
    face(out,{front[0],front[1],back[1],back[0]},{0,-1,0},.75f,Surface::Masonry);
    constexpr std::array<Point,4> inward{{{0,1,0},{-1,0,0},{0,-1,0},{1,0,0}}};
    constexpr std::array<float,4> shade{.80f,.68f,.53f,.72f};
    for(unsigned i=0;i<4;i++){
        const unsigned j=(i+1)%4;
        face(out,{opening[i],opening[j],recess[j],recess[i]},inward[i],shade[i]);
    }
    face(out,recess,{0,0,-1},.23f,Surface::Flat);
    return out;
}
inline constexpr int segments=13;
inline constexpr float pi=3.14159265359f,archBase=3.8f,inner=4.4f,outer=5.24f,halfDepth=.8f;
inline constexpr std::size_t coreFaces=segments*4+2,wedgeFaces=14;
inline Ring ring(float low,float high,float a,float b,float z){
    const auto p=[&](float r,float t){return Point{r*std::cos(t),archBase+r*std::sin(t),gateZ+z};};
    return {p(low,a),p(high,a),p(high,b),p(low,b)};
}
inline std::array<Point,4> edgeDirections(float a,float b){
    const float mid=(a+b)*.5f;
    return {{{std::sin(a),-std::cos(a),0},{std::cos(mid),std::sin(mid),0},
        {-std::sin(b),std::cos(b),0},{-std::cos(mid),-std::sin(mid),0}}};
}
inline void edge(std::vector<Face>& out,const Ring& a,const Ring& b,unsigned i,Point normal,float tint){
    const unsigned j=(i+1)%4;face(out,{a[i],a[j],b[j],b[i]},normal,tint);
}
inline std::vector<Face> arch(){
    std::vector<Face> out;out.reserve(coreFaces+segments*wedgeFaces);
    // Recessed continuous mortar bed: joints are narrow and dark but
    // never holes through the arch, so stone blocks read as masonry.
    for(int i=0;i<segments;i++){
        const float a=pi*i/segments,b=pi*(i+1)/segments;
        const auto front=ring(inner+.032f,outer-.032f,a,b,-halfDepth+.075f);
        const auto back=ring(inner+.032f,outer-.032f,a,b,halfDepth-.075f);
        const auto d=edgeDirections(a,b);
        face(out,front,{0,0,-1},.48f);face(out,back,{0,0,1},.48f);
        edge(out,front,back,1,d[1],.50f);edge(out,front,back,3,d[3],.48f);
        if(i==0)edge(out,front,back,0,d[0],.48f);
        if(i==segments-1)edge(out,front,back,2,d[2],.48f);
    }
    for(int i=0;i<segments;i++){
        const float a=pi*i/segments+.0045f,b=pi*(i+1)/segments-.0045f;
        const auto d=edgeDirections(a,b);
        const auto f=ring(inner+.045f,outer-.045f,a+.0075f,b-.0075f,-halfDepth);
        const auto s=ring(inner,outer,a,b,-halfDepth+.055f);
        const auto q=ring(inner,outer,a,b,halfDepth-.055f);
        const auto back=ring(inner+.045f,outer-.045f,a+.0075f,b-.0075f,halfDepth);
        const float tone=.9f+.17f*float(hash(unsigned(i)*137u+817u)&255u)/255.f;
        face(out,f,{0,0,-1},tone);face(out,back,{0,0,1},tone*.94f);
        for(unsigned j=0;j<4;j++){
            // Front/rear 45-ish degree chamfers, with continuous web.
            edge(out,f,s,j,d[j]+Point{0,0,-1},tone*.96f);
            edge(out,s,q,j,d[j],tone*.88f);
            edge(out,q,back,j,d[j]+Point{0,0,1},tone*.96f);
        }
    }
    return out;
}
} // namespace aincrad_render::gate_geometry
