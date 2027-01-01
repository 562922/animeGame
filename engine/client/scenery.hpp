#pragma once
#include "flora.hpp"
#include <stdexcept>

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
// Preserve the three existing anchors in each authored verge cluster.
// No regenerated positions or palette family changes across LODs.
inline std::vector<std::array<Placement,3>> flowerClusters(){
    std::vector<std::array<Placement,3>> groups;
    std::array<Placement,3> group{};
    unsigned n=0;
    for(const auto& p:placements())if(p.kind==Kind::Flower){
        group[n++]=p;
        if(n==group.size()){groups.push_back(group);n=0;}
    }
    if(n)throw std::logic_error("Incomplete flower cluster");
    return groups;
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
inline void legacyFlower(std::vector<Face>& out,Point root,float size,std::uint32_t seed,bool high){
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
// Refined original wildflowers: curved tapered stem, folded lanceolate
// leaves, raised rounded cupped petals and a small pollen dome. Static
// decorative geometry only; no shadow casters, extra texture, or collision.
inline void botanicalFace(std::vector<Face>& out,Point a,Point b,Point c,
                          Rgb col,Point preferred,Surface surface){
    Point n=cross(c-a,b-a);
    if(dot(n,preferred)<0.f){std::swap(b,c);n=n*-1.f;}
    n=unit(n);
    out.push_back({{a,b,c},col,surface,false,true,{n,n,n},{{{0,0},{1,0},{.5f,1}}}});
}
// Twenty-face original flowers replace the old pointed, disconnected
// discs with one attached pollen crown, coherent tilted petals, and
// tapered stems. Exactly the old material split and face budget.
inline constexpr std::size_t economyFlowerFaces=20;
inline void botanicalQuad(std::vector<Face>& out,Point a,Point b,Point c,Point d,Rgb col,Point preferred,Surface material){
    auto n=cross(c-a,b-a);
    if(dot(n,preferred)<0.f){std::swap(b,d);n=cross(c-a,b-a);}
    n=unit(n);
    // One normal and one atlas chart per planar quad. The two diagonal
    // corners are bit-identical in the existing indexed static stream.
    out.push_back({{a,b,c},col,material,false,true,{n,n,n},{{{0,0},{1,0},{1,1}}}});
    out.push_back({{a,c,d},col,material,false,true,{n,n,n},{{{0,0},{1,1},{0,1}}}});
}
inline void economyFlower(std::vector<Face>& out,Point root,float size,std::uint32_t seed){
    const float height=(.33f+.18f*random(seed+1))*size;
    const float az=2*flora::pi*random(seed+2);
    const Point lean{std::cos(az),0,std::sin(az)};
    const Point lateral{-lean.z,0,lean.x};
    const Point top=root+Point{0,height,0}+lean*((.034f+.034f*random(seed+4))*size);
    const Rgb green=tint({70,110,43},.94f+.14f*random(seed+6));
    const float baseWidth=.010f*size,tipWidth=.005f*size;
    for(const Point crossbar:{lean,lateral}){
        botanicalQuad(out,root-crossbar*baseWidth,root+crossbar*baseWidth,
            top+crossbar*tipWidth,top-crossbar*tipWidth,green,
            Point{-crossbar.z,0,crossbar.x},Surface::Foliage);
    }
    const Point joint=root+(top-root)*.32f;
    const Point leafDir=unit(lean*-1.f+lateral*.45f);
    const auto leafTip=joint+leafDir*(.17f*size)+Point{0,.07f*size,0};
    botanicalFace(out,joint,leafTip,joint+(top-root)*.27f,tint(green,1.09f),{0,1,0},Surface::Foliage);
    const Point n=unit(Point{lean.x*.36f,1.f,lean.z*.36f});
    const Point u=unit(cross(n,{0,0,1})),v=cross(u,n);
    const float family=random(seed%91u+971u);
    const Rgb petal=family<.46f?Rgb{235,225,194}:family<.72f?Rgb{223,181,73}:Rgb{153,129,198};
    const Rgb pollen=family<.72f?Rgb{194,132,44}:Rgb{224,178,67};
    const float radius=(.065f+.043f*random(seed+11))*size;
    const float twist=2*flora::pi*random(seed+12),step=2*flora::pi/5.f;
    const auto radial=[&](float a){return u*std::cos(a)+v*std::sin(a);};
    const auto rim=[&](unsigned i){return top+radial(twist+step*float(i%5))*(.23f*radius)+n*(.035f*radius);};
    // Every petal joins an identical edge of the raised pollen pentagon.
    // Flat outer chords suggest softly flared, not pointed ribbons.
    for(unsigned i=0;i<5;++i){
        const float a=twist+step*(float(i)+.5f),r=radius*(.94f+.12f*random(seed+i*119u+17u));
        const float width=family<.72f?.38f:.32f;
        const auto outerL=top+radial(a-width)*r+n*(.18f*r);
        const auto outerR=top+radial(a+width)*r+n*(.18f*r);
        botanicalQuad(out,rim(i),outerL,outerR,rim(i+1),tint(petal,.94f+.10f*random(seed+i*37u+63u)),n,Surface::Flat);
    }
    const Point center=top+n*(.16f*radius);
    for(unsigned i=0;i<5;++i)
        botanicalFace(out,center,rim(i),rim(i+1),tint(pollen,.92f+.12f*random(seed+i*23u+417u)),n,Surface::Flat);
}
inline void refinedFlower(std::vector<Face>& out,Point root,float size,std::uint32_t seed){
    const float height=(.34f+.20f*random(seed+1))*size;
    const float az=2*flora::pi*random(seed+2);
    const Point lean{std::cos(az),0,std::sin(az)};
    const float bend=(.038f+.052f*random(seed+4))*size;
    const auto spine=[&](float t){return root+Point{0,height*t,0}+lean*(bend*t*t);};
    const Rgb green=tint({72,112,47},.92f+.16f*random(seed+6));
    constexpr unsigned sides=3;
    const auto stemPoint=[&](unsigned ring,unsigned i){
        const float t=.5f*ring,a=az+2*flora::pi*float(i%sides)/sides;
        const float rad=(.011f-.006f*t)*size;
        return spine(t)+Point{rad*std::cos(a),0,rad*std::sin(a)};
    };
    for(unsigned ring=0;ring<2;++ring)for(unsigned i=0;i<sides;++i){
        const auto a=stemPoint(ring,i),b=stemPoint(ring,i+1),c=stemPoint(ring+1,i+1),d=stemPoint(ring+1,i);
        const float angle=az+2*flora::pi*(float(i)+.5f)/sides;
        const Point outward{std::cos(angle),0,std::sin(angle)};
        botanicalFace(out,a,b,c,green,outward,Surface::Foliage);
        botanicalFace(out,a,c,d,green,outward,Surface::Foliage);
    }
    for(unsigned i=0;i<3;++i){
        const auto h=seed+i*197u;
        const float t=.19f+.17f*i,a=az+2*flora::pi*float(i)/3.f;
        const Point dir{std::cos(a),0,std::sin(a)},side{-dir.z,0,dir.x};
        const float len=(.125f+.085f*random(h+8))*size*(1.f-.12f*i);
        const float width=len*(.20f+.06f*random(h+11));
        const Point base=spine(t),mid=base+dir*(len*.55f)+Point{0,len*.32f,0};
        const Point left=mid+side*width-Point{0,len*.10f,0},right=mid-side*width-Point{0,len*.10f,0};
        const Point tip=base+dir*len+Point{0,len*.26f,0};
        const Rgb leaf=tint(green,.95f+.12f*random(h+13));
        botanicalFace(out,base,left,mid,leaf,{0,1,0},Surface::GrassBlade);
        botanicalFace(out,base,mid,right,tint(leaf,.91f),{0,1,0},Surface::GrassBlade);
        botanicalFace(out,mid,left,tip,leaf,{0,1,0},Surface::GrassBlade);
        botanicalFace(out,mid,tip,right,tint(leaf,.91f),{0,1,0},Surface::GrassBlade);
    }
    const Point top=spine(1.f);
    // Coherent flower-head tilt, with five gently rounded petals.
    const Point n=unit(Point{lean.x*.23f,1.f,lean.z*.23f});
    const Point u=unit(cross(n,{0,0,1})),v=cross(u,n);
    // The three placements in an existing cluster have seeds separated
    // by 91, so they share a flower family without synchronized geometry.
    const float family=random(seed%91u+971u);
    const Rgb petal=family<.46f?Rgb{235,225,194}:family<.72f?Rgb{223,181,73}:Rgb{153,129,198};
    const float radius=(.060f+.042f*random(seed+11))*size;
    const float twist=2*flora::pi*random(seed+12);
    const float spread=family<.72f?1.f:.82f;
    for(unsigned i=0;i<5;++i){
        const float a=twist+2*flora::pi*float(i)/5.f;
        const auto radial=u*std::cos(a)+v*std::sin(a),side=u*(-std::sin(a))+v*std::cos(a);
        const float r=radius*(.91f+.18f*random(seed+i*119u+17u));
        const auto point=[&](float along,float lateral,float rise){return top+(radial*along+side*(lateral*spread)+n*rise)*r;};
        const Point base=point(.16f,0,.015f),mid=point(.62f,0,.10f);
        const Point ml=point(.53f,.23f,.07f),mr=point(.53f,-.23f,.07f);
        const Point l=point(.86f,.21f,.23f),r0=point(.86f,-.21f,.23f),tip=point(1.04f,0,.24f);
        botanicalFace(out,base,ml,mid,tint(petal,.90f),n,Surface::Flat);
        botanicalFace(out,base,mid,mr,tint(petal,.88f),n,Surface::Flat);
        botanicalFace(out,mid,ml,l,petal,n,Surface::Flat);
        botanicalFace(out,mid,l,tip,tint(petal,1.025f),n,Surface::Flat);
        botanicalFace(out,mid,tip,r0,petal,n,Surface::Flat);
        botanicalFace(out,mid,r0,mr,tint(petal,.96f),n,Surface::Flat);
    }
    const Point center=top+n*(radius*.19f);
    const auto rim=[&](unsigned i){
        const float a=twist+2*flora::pi*float(i%6)/6.f;
        return top+(u*std::cos(a)+v*std::sin(a))*(radius*.23f)+n*(radius*.048f);
    };
    const Rgb pollen=family<.72f?Rgb{194,132,44}:Rgb{224,178,67};
    for(unsigned i=0;i<6;++i)
        botanicalFace(out,center,rim(i),rim(i+1),tint(pollen,.88f+.15f*random(seed+i*23u+417u)),n,Surface::Flat);
}
inline constexpr std::size_t refinedFlowerFaces=60;
inline std::vector<Face> mesh(const Placement& p,float ground,bool high,bool refined=true,bool economy=false){
    std::vector<Face> out;out.reserve(128);
    const Point center{p.x,ground,p.z};
    switch(p.kind){
    case Kind::Boulder:rock(out,center,p.scale,p.seed,high,true);break;
    case Kind::Pebble:rock(out,center,p.scale,p.seed,high,false);break;
    case Kind::Fern:fern(out,center,p.scale,p.seed,high);break;
    case Kind::Flower:if(high&&refined)refinedFlower(out,center,p.scale,p.seed);else if(high&&economy)economyFlower(out,center,p.scale,p.seed);else legacyFlower(out,center,p.scale,p.seed,high);break;
    }
    return out;
}
} // namespace aincrad_render::scenery
