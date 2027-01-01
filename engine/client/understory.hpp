#pragma once
#include "backdrop_woodland.hpp"
#include "scenery.hpp"

namespace aincrad_render::understory {
// Original, scenic-only heath and young shrubs. The exact triangulated
// slope seats every basal rim, even where a patch straddles a cell edge.
using flora::Point;using flora::Face;using flora::Rgb;
struct Patch{float x,z,scale;unsigned seed;};
inline constexpr unsigned patchCount=24,lobes=3,sides=6,facesPerPatch=lobes*sides*5;
inline std::vector<Patch> patches(){
    std::vector<Patch> out;out.reserve(patchCount);
    const auto rocks=scenery::placements();
    for(unsigned i=0;i<600&&out.size()<patchCount;++i){
        const unsigned seed=71039u+i*981u;
        constexpr std::array<std::array<float,2>,8> glade{{
            {{-7.7f,28.1f}},{{8.2f,27.8f}},{{-15.2f,26.9f}},{{16.7f,28.1f}},
            {{-27.5f,17.2f}},{{27.8f,13.5f}},{{-28.3f,-7.0f}},{{28.1f,-6.8f}}
        }};
        const float x=i<glade.size()?glade[i][0]:84.f*(flora::random(seed+1)-.5f);
        const float z=i<glade.size()?glade[i][1]:84.f*(flora::random(seed+2)-.5f);
        const float scale=.78f+.43f*flora::random(seed+3),radius=1.4f*scale;
        const float edge=std::max(std::abs(x),std::abs(z));
        if(edge<25.9f+radius||edge>41.9f-radius||(std::abs(x)<5.8f+radius&&std::abs(z)>24.f))continue;
        bool clear=true;
        for(const auto& p:rocks)if(p.kind==scenery::Kind::Boulder&&std::hypot(x-p.x,z-p.z)<radius+p.scale*2.0f)clear=false;
        for(unsigned k=0;k<backdrop_woodland::count;++k){
            const auto tree=backdrop_woodland::plot(k,true);
            if(std::hypot(x-tree.x,z-tree.z)<radius+tree.scale*.95f)clear=false;
        }
        for(const auto& p:out)if(std::hypot(x-p.x,z-p.z)<radius+1.4f*p.scale+1.4f)clear=false;
        if(clear)out.push_back({x,z,scale,seed});
    }
    return out;
}
inline std::vector<Face> mesh(const Patch& p){
    std::vector<Face> out;out.reserve(facesPerPatch);
    const float twist=2.f*flora::pi*flora::random(p.seed+17);
    for(unsigned l=0;l<lobes;++l){
        const unsigned h=p.seed+l*1711u;
        const float a=twist+2.f*flora::pi*l/lobes;
        const float spread=(l==0?.10f:.55f)*p.scale;
        const float x=p.x+std::cos(a)*spread,z=p.z+std::sin(a)*spread;
        const float y=landscape::ground(x,z);
        const float radius=(.43f+.12f*flora::random(h+5))*p.scale;
        const float height=(.61f+.43f*flora::random(h+9))*p.scale;
        const Rgb pigment=flora::tint(l==0?Rgb{42,72,32}:Rgb{53,83,35},.89f+.23f*flora::random(h+13));
        std::array<Point,sides> base{},crown{};
        std::array<Point,sides> basalNormals{},crownNormals{};
        for(unsigned k=0;k<sides;++k){
            const float angle=a+2.f*flora::pi*k/sides+.19f*(flora::random(h+k*97+23)-.5f);
            const float dx=std::cos(angle),dz=std::sin(angle);
            const float r=radius*(.82f+.36f*flora::random(h+k*103+47));
            const float bx=x+dx*r*.65f,bz=z+dz*r*.65f;
            base[k]={bx,landscape::ground(bx,bz)-.045f,bz};
            const float cx=x+dx*r,cz=z+dz*r;
            crown[k]={cx,std::max(landscape::ground(cx,cz)+.15f,y+height*(.45f+.25f*flora::random(h+k*127+53))),cz};
            basalNormals[k]=flora::unit({dx,.16f,dz});
            crownNormals[k]=flora::unit({dx,.8f,dz});
        }
        const Point top{x+std::cos(a)*radius*.21f,y+height,z+std::sin(a)*radius*.21f};
        const auto emit=[&](Point q,Point r,Point s,Point nq,Point nr,Point ns,float t){
            if(flora::dot(flora::cross(s-q,r-q),nq+nr+ns)<0.f){std::swap(r,s);std::swap(nr,ns);}
            const auto uv=[&](Point point){return std::array<float,2>{point.x-x,point.z-z+point.y-y};};
            out.push_back({{q,r,s},flora::tint(pigment,t),Surface::Foliage,false,true,{nq,nr,ns},{uv(q),uv(r),uv(s)}});
        };
        for(unsigned k=0;k<sides;++k){
            const unsigned j=(k+1)%sides;
            const float v=.91f+.18f*flora::random(h+k*157+79);
            emit(base[k],crown[k],crown[j],basalNormals[k],crownNormals[k],crownNormals[j],v*.84f);
            emit(base[k],crown[j],base[j],basalNormals[k],crownNormals[j],basalNormals[j],v*.84f);
            emit(crown[k],top,crown[j],crownNormals[k],Point{0,1,0},crownNormals[j],v*1.12f);
            // Each rosette has six splayed, pointed canopy sprays. They
            // extend beyond the opaque interior in irregular directions,
            // breaking the mineral-like silhouette with folded leaves.
            const Point radial=flora::unit(Point{crown[k].x-x,0,crown[k].z-z});
            const Point side{-radial.z,0,radial.x};
            const Point root=(top+crown[k])*.5f;
            const float reach=radius*(1.23f+.25f*flora::random(h+k*227+97));
            const Point tip{x+radial.x*reach,
                std::max(y+height*(.38f+.4f*flora::random(h+k*233+53)),landscape::ground(x+radial.x*reach,z+radial.z*reach)+.12f),
                z+radial.z*reach};
            const Point middle=root*.34f+tip*.66f;
            const float width=radius*(.26f+.13f*flora::random(h+k*239+61));
            const Point left=middle+side*width+Point{0,.045f*p.scale,0};
            const Point right=middle-side*width-Point{0,.045f*p.scale,0};
            const Point n=flora::unit(Point{radial.x*.36f,1,radial.z*.36f});
            emit(root,left,tip,n,n,n,v*1.10f);
            emit(root,tip,right,n,n,n,v*.95f);
        }
    }
    return out;
}
} // namespace aincrad_render::understory
