#pragma once
#include "material.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aincrad_render::flora {
// Original deterministic broadleaf tree kit. Local metre-scaled positions
// are transformed at placement time. Core crowns supply shadow silhouettes;
// small leaf silhouettes are deliberately excluded from the shadow pass.
struct Point {float x{},y{},z{};};
inline Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Point operator*(Point a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float dot(Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Point cross(Point a,Point b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Point unit(Point p){return p*(1.f/std::sqrt(dot(p,p)));}
using Rgb=std::array<std::uint8_t,3>;
struct Face {
    std::array<Point,3> points{};
    Rgb color{};
    Surface surface{Surface::Bark};
    bool castsShadow{true};
    bool smooth{};
    std::array<Point,3> normals{};
    std::array<std::array<float,2>,3> uv{};
};
constexpr float pi=3.14159265359f;
inline float random(std::uint32_t seed){return float(hash(seed)&65535u)/65535.f;}
inline Rgb tint(Rgb color,float f){
    for(auto& c:color)c=std::uint8_t(std::clamp(float(c)*f,0.f,255.f));
    return color;
}
inline void tube(std::vector<Face>& out,Point a,Point b,float ra,float rb,int sides,Rgb color,std::uint32_t seed){
    const Point axis=unit(b-a),helper=std::abs(axis.y)<.93f?Point{0,1,0}:Point{0,0,1};
    const Point x=unit(cross(axis,helper)),z=cross(x,axis);
    for(int i=0;i<sides;i++){
        const float u=2*pi*i/sides,v=2*pi*(i+1)/sides;
        const Point r=x*std::cos(u)+z*std::sin(u),s=x*std::cos(v)+z*std::sin(v);
        const Point p=a+r*ra,q=a+s*ra,R=b+r*rb,S=b+s*rb;
        const Rgb c=tint(color,.85f+.19f*random(seed+unsigned(i)));
        out.push_back({{p,q,S},c});out.push_back({{p,S,R},c});
    }
}
struct CrownSample {Point p,n;std::array<float,2> uv;};
inline void cluster(std::vector<Face>& out,Point center,Point radius,Rgb base,std::uint32_t seed,int sides,int rings){
    const auto sample=[&](int ring,int i){
        const float az=2*pi*float(i%sides)/sides,el=-pi*.5f+pi*ring/rings;
        const float jitter=ring==0||ring==rings?1.f:.80f+.39f*random(seed+unsigned(ring*97+i%sides));
        const Point sphere{std::cos(el)*std::cos(az),std::sin(el),std::cos(el)*std::sin(az)};
        return CrownSample{center+Point{sphere.x*radius.x,sphere.y*radius.y,sphere.z*radius.z}*jitter,
            unit({sphere.x/radius.x,sphere.y/radius.y,sphere.z/radius.z}),
            {float(i)/sides,float(ring)/rings}};
    };
    const auto face=[&](const CrownSample& a,const CrownSample& b,const CrownSample& c,Rgb color){
        out.push_back({{a.p,b.p,c.p},color,Surface::Canopy,true,true,{a.n,b.n,c.n},{a.uv,b.uv,c.uv}});
    };
    for(int ring=0;ring<rings;ring++)for(int i=0;i<sides;i++){
        const auto a=sample(ring,i),b=sample(ring,i+1),c=sample(ring+1,i+1),d=sample(ring+1,i);
        const float height=float(ring)/rings;
        const Rgb col=tint(base,.78f+.28f*height+.12f*random(seed+unsigned(ring*sides+i)*13u));
        if(ring==0)face(a,c,d,col);
        else if(ring==rings-1)face(a,b,c,col);
        else{face(a,b,c,col);face(a,c,d,col);}
    }
}
inline void fringe(std::vector<Face>& out,Point center,Point radius,Rgb base,std::uint32_t seed,int count){
    // Small visible compound leaf blades, biased toward lobe sides and top,
    // with a central raised ridge. True opaque geometry, no alpha overdraw.
    for(int i=0;i<count;i++){
        const auto h=seed+unsigned(i)*179u;
        const float az=2*pi*random(h+1),sy=-.3f+1.15f*random(h+2);
        const float radial=std::sqrt(std::max(0.f,1-sy*sy));
        const Point outward{radial*std::cos(az),sy,radial*std::sin(az)};
        const Point p=center+Point{outward.x*radius.x,outward.y*radius.y,outward.z*radius.z}*
            (.90f+.22f*random(h+3));
        const Point axis=unit(outward+Point{0,.48f-.55f*random(h+4),0});
        const Point side=unit(cross(axis,Point{0,1,0}));
        const Point n=unit(cross(side,axis));
        const float l=.13f+.16f*random(h+5),w=l*(.27f+.17f*random(h+6));
        const Point root=p-axis*l*.38f,tip=p+axis*l,mid=p+n*l*.18f;
        const Point left=p-side*w,right=p+side*w;
        const Rgb col=tint(base,.94f+.34f*random(h+7));
        out.push_back({{root,left,mid},col,Surface::Foliage,false,true,{n,n,n},{{{0,0},{0,.5f},{.5f,.5f}}}});
        out.push_back({{left,tip,mid},col,Surface::Foliage,false,true,{n,n,n},{{{0,.5f},{.5f,1},{.5f,.5f}}}});
        out.push_back({{root,mid,right},col,Surface::Foliage,false,true,{n,n,n},{{{0,0},{.5f,.5f},{1,.5f}}}});
        out.push_back({{mid,tip,right},col,Surface::Foliage,false,true,{n,n,n},{{{.5f,.5f},{.5f,1},{1,.5f}}}});
    }
}
// A tileable original leaf-litter pattern for the crown shells, with
// elliptical tapered overlapping blades, fine central veins, and dark gaps.
// It colors the surface, not its opacity: the fringe supplies real geometry.
inline std::array<float,3> canopyPigment(float u,float v,bool veined=false){
    constexpr int cells=9;
    const float px=u*cells,py=v*cells;
    const int ix=int(std::floor(px)),iy=int(std::floor(py));
    std::array<float,3> value=veined?std::array<float,3>{.12f,.13f,.16f}:std::array<float,3>{.20f,.20f,.20f};
    float layer=-1.f;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        const int x=ix+dx,y=iy+dy;
        for(unsigned j=0;j<2;j++){
            const unsigned salt=j*691u;
            const float ox=.12f+.76f*lattice(x,y,cells,cells,346+salt);
            const float oy=.12f+.76f*lattice(x,y,cells,cells,735+salt);
            const float a=2*pi*lattice(x,y,cells,cells,278+salt);
            const float rx=.55f+.27f*lattice(x,y,cells,cells,839+salt);
            const float ry=.24f+.17f*lattice(x,y,cells,cells,991+salt);
            const float qx=px-x-ox,qy=py-y-oy;
            const float s=(qx*std::cos(a)+qy*std::sin(a))/rx;
            const float t=(-qx*std::sin(a)+qy*std::cos(a))/ry;
            if(std::abs(s)>=1.f)continue;
            float width=1.f-s*s;
            if(veined){
                // A little serration at the margin, not a high-frequency
                // screen-space effect. This is baked at texture creation.
                const float tooth=.5f+.5f*std::cos((s+1.f)*pi*9.f);
                width*=1.f-.075f*tooth;
            }
            if(std::abs(t)>=width)continue;
            const float z=lattice(x,y,cells,cells,917+salt);
            if(z<layer)continue;
            layer=z;
            const float border=std::clamp((width-std::abs(t))*5.f,0.f,1.f);
            const float vein=std::max(0.f,1.f-std::abs(t)*22.f)*width;
            const float color=.51f+.34f*lattice(x,y,cells,cells,63+salt);
            const float plain=std::clamp(color*(.72f+.28f*border)+.15f*vein,0.f,1.f);
            if(!veined){value={plain,plain,plain};continue;}
            // The blade is not a flat painted ellipse: darkened rim,
            // central fold and branching, tapered secondary veins.
            // The staggered slant travels toward the leaf tip.
            const float side=std::abs(t),phase=(s-.48f*side)*3.5f+.25f;
            const float distance=std::abs(phase-std::floor(phase+.5f));
            const float rib=std::max(0.f,1.f-11.f*distance)*
                std::clamp((width-side)*4.f,0.f,1.f)*std::clamp(side*4.f,0.f,1.f);
            const float fold=.045f*t/std::max(width,.001f);
            const float lamina=color*(.62f+.39f*border)+.18f*vein+.075f*rib+fold;
            const float hue=lattice(x,y,cells,cells,1993+salt)-.5f;
            // Independent channels modulate the existing warm/cool
            // palette without any new lookup or shader arithmetic.
            value={std::clamp(lamina+.11f*hue+.025f*vein,0.f,1.f),
                   std::clamp(lamina-.025f*hue+.035f*rib,0.f,1.f),
                   std::clamp(lamina-.10f*hue-.035f*border,0.f,1.f)};
        }
    }
    if(veined){
        // Crown-scale variation survives coarse mip levels. Separate
        // clusters of shaded mature foliage and warmer new growth,
        // rather than reducing every distant shell to one flat color.
        const float broad=periodicNoise(u,v,2,2,18073)-.5f;
        const float patch=periodicNoise(u,v,3,3,19639)-.5f;
        const float tone=.62f*broad+.19f*patch+.072f;
        value[0]=std::clamp(value[0]+tone*1.10f,0.f,1.f);
        value[1]=std::clamp(value[1]+tone*.90f,0.f,1.f);
        value[2]=std::clamp(value[2]+tone*.60f,0.f,1.f);
    }
    return value;
}
inline float canopyValue(float u,float v){return canopyPigment(u,v)[0];}
inline constexpr int canopyTextureSize=256;
inline std::vector<std::uint8_t> makeCanopyTexture(bool veined=false){
    std::vector<std::uint8_t> texels(std::size_t(canopyTextureSize)*canopyTextureSize*4);
    for(int y=0;y<canopyTextureSize;y++)for(int x=0;x<canopyTextureSize;x++){
        const auto value=canopyPigment((x+.5f)/canopyTextureSize,(y+.5f)/canopyTextureSize,veined);
        const auto p=(std::size_t(y)*canopyTextureSize+x)*4;
        for(unsigned c=0;c<3;c++)texels[p+c]=std::uint8_t(std::lround(value[c]*255.f));
        texels[p+3]=255;
    }
    return texels;
}
enum class Detail {Distant, Low, High};
inline std::vector<Face> broadleaf(std::uint32_t seed,Detail detail){
    const bool detailed=detail==Detail::High,distant=detail==Detail::Distant;
    std::vector<Face> out;out.reserve(detailed?620:distant?100:126);
    const Rgb bark{94,70,45};
    const Rgb leaf=tint({68,104,46},.94f+.20f*random(seed+4));
    const float turn=2*pi*random(seed),lean=.24f+.24f*random(seed+1);
    const Point bend{std::cos(turn)*lean,1.85f,std::sin(turn)*lean};
    const Point high{bend.x*1.4f,3.72f,bend.z*1.4f};
    tube(out,{0,0,0},bend,.32f,.21f,detailed?9:distant?4:5,bark,seed);
    tube(out,bend,high,.21f,.075f,detailed?8:distant?4:5,bark,seed+23);
    if(detailed){
        for(int i=0;i<4;i++){
            const float a=turn+i*pi*.5f;
            tube(out,{.55f*std::cos(a),.015f,.55f*std::sin(a)},{0,.68f,0},.115f,.19f,5,bark,seed+unsigned(i)*17u);
        }
    }
    // The same asymmetric central crown and three lateral branch locations
    // at all tiers, with a bounded higher-detail peripheral fringe.
    const Point central=high+Point{0,.30f,0};
    const Point centralRadius{1.32f,1.25f,1.24f};
    cluster(out,central,centralRadius,leaf,seed+31,detailed?8:5,detailed?4:3);
    if(detailed)fringe(out,central,centralRadius,leaf,seed+318,15);
    for(int i=0;i<3;i++){
        if(distant&&i==2)continue;
        const float a=turn+2*pi*i/3+.19f*(random(seed+unsigned(i)+48)-.5f);
        const float distance=1.04f+.24f*random(seed+unsigned(i)+72);
        const Point end{bend.x+distance*std::cos(a),3.08f+.40f*random(seed+unsigned(i)+91),bend.z+distance*std::sin(a)};
        const Point root=bend+Point{0,.23f+.25f*i,0};
        tube(out,root,end,.14f,.048f,detailed?6:distant?3:4,bark,seed+unsigned(i)*51u);
        const Point center=end+Point{.22f*std::cos(a),.35f,.22f*std::sin(a)};
        const Point radius{1.04f+.16f*random(seed+unsigned(i)+11),.88f+.18f*random(seed+unsigned(i)+51),.98f};
        const auto c=tint(leaf,.88f+.26f*random(seed+unsigned(i)+98));
        cluster(out,center,radius,c,seed+unsigned(i)*73u+65,detailed?7:5,detailed?4:3);
        if(detailed)fringe(out,center,radius,c,seed+unsigned(i)*199u+1007,13);
    }
    return out;
}
} // namespace aincrad_render::flora
