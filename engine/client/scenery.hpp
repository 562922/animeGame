#pragma once
#include "flora.hpp"

namespace aincrad_render::scenery {
using flora::Point;using flora::Face;using flora::Rgb;
using flora::random;using flora::unit;using flora::dot;using flora::cross;using flora::tint;
enum class Kind { Boulder, Pebble, Fern, Flower };
struct Placement{Kind kind;float x,z,scale;std::uint32_t seed;};
inline constexpr std::size_t maxHighFaces=12000,maxLowFaces=5000;
// Original dressing only. Boulder clusters remain outside the playable
// 48 m square; small pebbles/low plants are decorative, not obstacles.
inline std::vector<Placement> placements(){
    std::vector<Placement> out;out.reserve(170);
    for(int sign:{-1,1})for(int i=0;i<6;i++){
        const auto seed=std::uint32_t(419+unsigned(i)*371+(sign>0?4017:0));
        const float x=sign*(29.4f+2.7f*random(seed+1)),z=-19.f+i*8.3f+2.f*(random(seed+2)-.5f);
        for(unsigned j=0;j<3;j++){
            const auto h=seed+j*113;
            out.push_back({Kind::Boulder,x+sign*(j*.8f),z+(float(j)-1.f)*1.6f,
                (j==0?1.75f:j==1?1.10f:.85f)*(.87f+.28f*random(h+9)),h});
        }
    }
    // Broken rocky silhouettes beyond the gate, not new map locations.
    for(int sign:{-1,1})for(int i=0;i<3;i++){
        const auto seed=std::uint32_t(98013+i*241+(sign>0?667:0));
        out.push_back({Kind::Boulder,sign*(11.f+i*2.3f),30.7f+3.f*random(seed+2),1.1f+.9f*random(seed+3),seed});
    }
    for(int sign:{-1,1})for(unsigned i=0;i<13;i++){
        const auto seed=std::uint32_t(733+i*831+(sign>0?3901:0));
        const float z=-21.f+3.3f*i+1.5f*(random(seed+3)-.5f);
        const float x=sign*(5.1f+13.7f*random(seed+5));
        out.push_back({Kind::Pebble,x,z,.19f+.26f*random(seed+7),seed});
        if(i%3==0)out.push_back({Kind::Pebble,x+sign*.52f,z+.43f,.16f+.14f*random(seed+11),seed+31});
        // Fern clusters concentrate near the road or at the base of trees.
        const float fx=sign*(5.1f+8.3f*random(seed+67));
        out.push_back({Kind::Fern,fx,z+.9f,.68f+.45f*random(seed+37),seed+99});
    }
    for(int sign:{-1,1})for(unsigned i=0;i<12;i++){
        const auto h=std::uint32_t(87301+i*811+(sign>0?777:0));
        const float x=sign*(4.48f+3.2f*random(h)),z=-21.f+3.6f*i;
        for(unsigned j=0;j<3;j++){
            const auto seed=h+j*91;
            out.push_back({Kind::Flower,x+sign*.32f*random(seed+4),z+.6f*random(seed+13),
                .76f+.33f*random(seed+21),seed});
        }
    }
    return out;
}
// Irregular, flattened mineral profile with outward normals, partially
// buried base and chipped facets. No stone-brick pattern or texture fetch.
inline void rock(std::vector<Face>& out,Point center,float size,std::uint32_t seed,bool high,bool caster){
    const int sides=high?9:6,rows=high?4:3;
    const float twist=2*flora::pi*random(seed+11);
    const float sx=.82f+.35f*random(seed+1),sz=.72f+.38f*random(seed+2),sy=.68f+.40f*random(seed+3);
    const float leanX=(random(seed+5)-.5f)*.82f,leanZ=(random(seed+6)-.5f)*.82f;
    const Rgb gray=tint({112,110,102},.84f+.29f*random(seed+7));
    const auto point=[&](int row,int i){
        const unsigned j=unsigned(i%sides);
        const float a=twist+2*flora::pi*j/sides+.13f*(random(seed+j*103)-.5f);
        const float t=float(row)/(rows-1);
        const float rad=row==0?.88f:row==rows-1?.28f+.25f*random(seed+31):row==1?1.f:.78f;
        const float irregular=.67f+.51f*random(seed+j*229+13)+.19f*(random(seed+unsigned(row)*169+j*19)-.5f);
        const float y=-.32f+1.30f*t+.30f*(random(seed+unsigned(row)*71+j*47)-.5f)*(row!=0)+.13f*t*std::cos(a+twist);
        return center+Point{std::cos(a)*sx*rad*irregular+leanX*t,y*sy,
            std::sin(a)*sz*rad*irregular+leanZ*t}*size;
    };
    const auto face=[&](Point a,Point b,Point c,Point outward,unsigned h){
        if(dot(cross(c-a,b-a),outward)<0)std::swap(b,c);
        const Point normal=unit(cross(c-a,b-a));
        const float moss=normal.y>.42f?.04f+.14f*random(seed+h+17):0.f;
        Rgb col=tint(gray,.84f+.30f*random(seed+h));
        col={std::uint8_t(col[0]*(1-.20f*moss)),std::uint8_t(col[1]*(1+.10f*moss)),std::uint8_t(col[2]*(1-.47f*moss))};
        const auto uv=[&](Point p){
            // World-local metres, dominant geometric face projection.
            if(std::abs(normal.y)>=std::max(std::abs(normal.x),std::abs(normal.z)))return std::array<float,2>{p.x,p.z};
            if(std::abs(normal.x)>=std::abs(normal.z))return std::array<float,2>{p.z,p.y};
            return std::array<float,2>{p.x,p.y};
        };
        const auto n=[&](Point p){
            const Point d=p-center-Point{0,size*.26f,0};
            return unit(normal*.83f+unit(d)*.17f);
        };
        out.push_back({{a,b,c},col,Surface::Rock,caster,true,{n(a),n(b),n(c)},{uv(a),uv(b),uv(c)}});
    };
    for(int row=0;row<rows-1;row++)for(int i=0;i<sides;i++){
        const auto a=point(row,i),b=point(row,i+1),c=point(row+1,i+1),d=point(row+1,i);
        const auto dir=(a+b+c+d)*.25f-center;
        face(a,b,c,{dir.x,0,dir.z},unsigned(row*71+i*19));face(a,c,d,{dir.x,0,dir.z},unsigned(row*71+i*19+1));
    }
    const Point crown=center+Point{leanX*.8f,1.06f*sy,leanZ*.8f}*size;
    for(int i=0;i<sides;i++)face(point(rows-1,i),point(rows-1,i+1),crown,{0,1,0},unsigned(311+i*37));
}
inline void leafyTriangle(std::vector<Face>& out,Point a,Point b,Point c,Rgb col,Point n,Surface surface=Surface::Foliage){
    out.push_back({{a,b,c},col,surface,false,true,{n,n,n},{{{0,0},{1,0},{.5f,1}}}});
}
inline void fern(std::vector<Face>& out,Point root,float size,std::uint32_t seed,bool high){
    const unsigned fronds=high?6:4;
    for(unsigned i=0;i<fronds;i++){
        const auto h=seed+i*229;
        const float a=2*flora::pi*(float(i)+.32f*random(h+1))/fronds;
        const Point dir{std::cos(a),0,std::sin(a)},side{-dir.z,0,dir.x};
        const float length=(.48f+.22f*random(h+3))*size,height=(.38f+.18f*random(h+7))*size;
        const auto spine=[&](float t){return root+dir*(length*t)+Point{0,height*(.12f*t+.88f*std::sin(t*flora::pi*.83f)),0};};
        const Point n=unit(Point{dir.x*.24f,1,dir.z*.24f});
        const Rgb green=tint({57,99,37},.88f+.25f*random(h+13));
        const unsigned pairs=high?5:3;
        for(unsigned j=0;j<pairs;j++){
            const float t=.16f+.69f*float(j)/pairs;
            const auto p=spine(t);
            const float width=(.18f-.10f*t)*size;
            for(float sign:{-1.f,1.f}){
                const Point tip=p+side*(sign*width)+dir*(.10f*size)+Point{0,.036f*size,0};
                const auto c=tint(green,.87f+.31f*t);
                leafyTriangle(out,p-dir*(.035f*size),tip,p+dir*(.075f*size),c,n);
            }
            // A slender spine between the feathered leaflet pairs.
            const auto q=spine(t+.69f/pairs);
            leafyTriangle(out,p-side*(.011f*size),p+side*(.011f*size),q,tint(green,.83f),n);
        }
        leafyTriangle(out,spine(.80f)-side*.04f*size,spine(.80f)+side*.04f*size,spine(1),tint(green,1.13f),n);
    }
}
inline void flower(std::vector<Face>& out,Point root,float size,std::uint32_t seed,bool high){
    const float height=(.25f+.21f*random(seed+1))*size;
    const Rgb green{70,110,43};
    const Point top=root+Point{.032f*size,height,.024f*size};
    const float w=.009f*size;
    for(const Point side:{Point{w,0,0},Point{0,0,w}}){
        leafyTriangle(out,root-side,root+side,top+side,green,{0,1,0});
        leafyTriangle(out,root-side,top+side,top-side,green,{0,1,0});
    }
    leafyTriangle(out,root+Point{0,height*.3f,0},root+Point{.15f*size,height*.5f,.03f*size},root+Point{.038f*size,height*.62f,0},green,{0,1,0});
    const float f=random(seed+9);
    const Rgb petals=f<.40f?Rgb{232,224,186}:f<.69f?Rgb{213,171,64}:Rgb{166,133,197};
    const float radius=(.045f+.035f*random(seed+11))*size;
    const unsigned count=high?5:4;
    for(unsigned i=0;i<count;i++){
        const float a=2*flora::pi*i/count+random(seed+12),b=a+.57f;
        const Point d{std::cos(a),0,std::sin(a)},s{-d.z,0,d.x};
        const Point p=top+d*(.22f*radius),q=top+d*radius+Point{0,.022f*size,0},m=top+d*(.64f*radius);
        leafyTriangle(out,p,m+s*(.32f*radius),q,petals,{0,1,0},Surface::Flat);
        if(high)leafyTriangle(out,p,q,m-s*(.32f*radius),tint(petals,.90f),{0,1,0},Surface::Flat);
        const Point edge=top+Point{std::cos(b)*radius*.20f,.003f*size,std::sin(b)*radius*.20f};
        leafyTriangle(out,top+Point{0,.009f*size,0},p,edge,{197,139,49},{0,1,0},Surface::Flat);
    }
}
inline std::vector<Face> mesh(const Placement& p,float ground,bool high){
    std::vector<Face> out;out.reserve(128);
    const Point center{p.x,ground,p.z};
    switch(p.kind){
    case Kind::Boulder:rock(out,center,p.scale,p.seed,high,true);break;
    case Kind::Pebble:rock(out,center,p.scale,p.seed,high,false);break;
    case Kind::Fern:fern(out,center,p.scale,p.seed,high);break;
    case Kind::Flower:flower(out,center,p.scale,p.seed,high);break;
    }
    return out;
}
} // namespace aincrad_render::scenery
