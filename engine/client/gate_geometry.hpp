#pragma once
#include "material.hpp"
#include <algorithm>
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
// High visual shaft has actual cut corner quoins rather than a
// mathematically sharp, rectangular tower. The same seven photo
// panels remain vertical and the recessed opening is unchanged.
inline constexpr float shaftChamfer=.185f;
inline constexpr std::size_t chamferedShaftFaces=22;
inline std::vector<Face> shaft(float x,bool chamfered=false){
    std::vector<Face> out;out.reserve(chamfered?chamferedShaftFaces:14);
    const float z=gateZ-shaftHalf;
    const float cut=chamfered?shaftChamfer:0.f;
    const auto front=rectangle(x-shaftHalf+cut,x+shaftHalf-cut,shaftBottom,shaftTop,z);
    const auto back=rectangle(x-shaftHalf+cut,x+shaftHalf-cut,shaftBottom,shaftTop,gateZ+shaftHalf);
    const auto frontSide=chamfered?rectangle(x-shaftHalf,x+shaftHalf,shaftBottom,shaftTop,z+cut):front;
    const auto backSide=chamfered?rectangle(x-shaftHalf,x+shaftHalf,shaftBottom,shaftTop,gateZ+shaftHalf-cut):back;
    const auto opening=rectangle(x-slitHalf,x+slitHalf,slitBottom,slitTop,z);
    const auto recess=rectangle(x-.13f,x+.13f,slitBottom+.12f,slitTop-.10f,z+slitDepth);
    // Continuous trapezoids keep the front plane watertight around the
    // true opening; no underlying slab or black surface decoration.
    for(unsigned i=0;i<4;i++){
        const unsigned j=(i+1)%4;
        face(out,{front[i],front[j],opening[j],opening[i]},{0,0,-1},.91f,Surface::Masonry,true);
    }
    face(out,{frontSide[1],backSide[1],backSide[2],frontSide[2]},{1,0,0},.88f,Surface::Masonry,true);
    face(out,back,{0,0,1},.94f,Surface::Masonry,true);
    face(out,{frontSide[0],backSide[0],backSide[3],frontSide[3]},{-1,0,0},.80f,Surface::Masonry,true);
    if(chamfered){
        // Four continuous, diagonal cut-stone faces. The main texture
        // chart does not wrap through a false hard corner or duplicate
        // a face under the quoin. Corner pigment follows the original
        // restrained shaft palette.
        face(out,{front[1],frontSide[1],frontSide[2],front[2]},{1,0,-1},.91f);
        face(out,{backSide[1],back[1],back[2],backSide[2]},{1,0,1},.93f);
        face(out,{back[0],backSide[0],backSide[3],back[3]},{-1,0,1},.87f);
        face(out,{frontSide[0],front[0],front[3],frontSide[3]},{-1,0,-1},.86f);
        const auto cap=[&](bool top){
            const unsigned l=top?3:0,r=top?2:1;
            const std::array<Point,8> p{{front[l],front[r],frontSide[r],backSide[r],
                                         back[r],back[l],backSide[l],frontSide[l]}};
            for(unsigned j=1;j+2<p.size();j+=2)
                face(out,{p[0],p[j],p[j+1],p[j+2]},{0,top?1.f:-1.f,0},top?1.f:.75f,Surface::Masonry);
        };
        cap(true);cap(false);
    }else{
        face(out,{front[3],front[2],back[2],back[3]},{0,1,0},1.f,Surface::Masonry);
        face(out,{front[0],front[1],back[1],back[0]},{0,-1,0},.75f,Surface::Masonry);
    }
    constexpr std::array<Point,4> inward{{{0,1,0},{-1,0,0},{0,-1,0},{1,0,0}}};
    constexpr std::array<float,4> shade{.80f,.68f,.53f,.72f};
    for(unsigned i=0;i<4;i++){
        const unsigned j=(i+1)%4;
        face(out,{opening[i],opening[j],recess[j],recess[i]},inward[i],shade[i]);
    }
    face(out,recess,{0,0,-1},.23f,Surface::Flat);
    return out;
}
// The closing caps at the exact plinth/shaft and shaft/cornice
// joins are completely buried. Keep them in the closed authoring
// shell for validation, omit only these two planes on the chamfered
// renderer/caster path. The slit liner is never on either plane.
inline bool shaftVisibleFace(const Face& f) noexcept{
    if(f.material!=Surface::Masonry||f.photo)return true;
    const auto on=[&](float y){return std::all_of(f.p.begin(),f.p.end(),[&](Point p){return p.y==y;});};
    return !on(shaftBottom)&&!on(shaftTop);
}
inline std::vector<Face> visibleShaft(float x,bool chamfered=false){
    auto faces=shaft(x,chamfered);
    if(chamfered)faces.erase(std::remove_if(faces.begin(),faces.end(),
        [](const Face& f){return !shaftVisibleFace(f);}),faces.end());
    return faces;
}
// Cutting the corners exposes four little triangular soffit areas
// under the unchanged square cornice footprint. Close these new
// exposed areas, rather than keeping a buried full shaft cap or
// introducing a gap beneath the cornice. The lower plinth already
// has an upward-facing top covering its newly exposed corners.
using Shoulder=std::array<Point,3>;
inline std::array<Shoulder,4> shaftShoulders(float x){
    std::array<Shoulder,4> result{};
    unsigned i=0;
    for(float sx:{-1.f,1.f})for(float sz:{-1.f,1.f}){
        const Point corner{x+sx*shaftHalf,shaftTop,gateZ+sz*shaftHalf};
        // Match the original rectangle expression order exactly.
        const float innerX=sx<0?x-shaftHalf+shaftChamfer:x+shaftHalf-shaftChamfer;
        const float innerZ=sz<0?gateZ-shaftHalf+shaftChamfer:gateZ+shaftHalf-shaftChamfer;
        const Point a{innerX,shaftTop,corner.z},b{corner.x,shaftTop,innerZ};
        auto& q=result[i++];q={corner,a,b};
        if(cross(q[2]-q[0],q[1]-q[0]).y>0.f)std::swap(q[1],q[2]);
    }
    return result;
}
// Original dressed stone mouldings. All footprints stay inside the
// existing architectural envelope. Ring slopes shape the actual stone
// surfaces, not decals or coplanar decorations. No new photo UV charts.
struct Profile{float y,hx,hz,corner;};
inline Ring horizontalRect(float x,float z,Profile p){
    return {{{x-p.hx,p.y,z-p.hz},{x+p.hx,p.y,z-p.hz},
        {x+p.hx,p.y,z+p.hz},{x-p.hx,p.y,z+p.hz}}};
}
using Octagon=std::array<Point,8>;
inline Octagon horizontalOctagon(float x,float z,Profile p){
    return {{{x-p.hx+p.corner,p.y,z-p.hz},{x+p.hx-p.corner,p.y,z-p.hz},
        {x+p.hx,p.y,z-p.hz+p.corner},{x+p.hx,p.y,z+p.hz-p.corner},
        {x+p.hx-p.corner,p.y,z+p.hz},{x-p.hx+p.corner,p.y,z+p.hz},
        {x-p.hx,p.y,z+p.hz-p.corner},{x-p.hx,p.y,z-p.hz+p.corner}}};
}
template<std::size_t N,class RingAt,std::size_t M>
void mouldedBlock(std::vector<Face>& out,float x,float z,const std::array<Profile,M>& profile,
                  const std::array<Point,N>& outward,RingAt ringAt,float tone){
    static_assert(N%2==0&&N>=4&&M>=2);
    for(std::size_t i=1;i<M;++i){
        const auto a=ringAt(x,z,profile[i-1]),b=ringAt(x,z,profile[i]);
        const bool slope=profile[i-1].hx!=profile[i].hx||profile[i-1].hz!=profile[i].hz;
        for(unsigned j=0;j<N;++j){
            const unsigned k=(j+1)%N;
            face(out,{a[j],a[k],b[k],b[j]},outward[j],tone*(slope?1.025f:1.f),Surface::CutStone);
        }
    }
    // Fan of convex quads covers each cap without T-junctions along the
    // straight or corner-chamfered ring boundary. All shells are closed.
    for(const bool upper:{false,true}){
        const auto ring=ringAt(x,z,upper?profile.back():profile.front());
        for(unsigned j=1;j+2<N;j+=2)
            face(out,{ring[0],ring[j],ring[j+1],ring[j+2]},{0,upper?1.f:-1.f,0},
                tone*(upper?1.01f:.86f),Surface::CutStone);
    }
}
inline constexpr std::array<Point,4> trimDirections{{{0,0,-1},{1,0,0},{0,0,1},{-1,0,0}}};
inline constexpr std::array<Point,8> merlonDirections{{{0,0,-1},{1,0,-1},{1,0,0},{1,0,1},
    {0,0,1},{-1,0,1},{-1,0,0},{-1,0,-1}}};
inline constexpr std::size_t trimBlockFaces=14,merlonFaces=30,parapetFaces=10;
// Each trim component sits on solid stone or ground; its lower closing
// cap is buried, exactly like the prior open-bottom render boxes.
// Retain closed authoring geometry for topology checks, but skip these
// proven interior-only quads in the static scene and caster meshes.
inline bool trimVisibleFace(const Face& f) noexcept{return f.outward.y>-.99f||f.outward.x!=0.f||f.outward.z!=0.f;}
// Five visible quads per component, identical to the old open-bottom
// boxes. The single slope uses the existing triangle budget to model
// dressed stone instead of spending it on flat vertical faces. Bottom
// caps remain in the authoring mesh (buried in solid stone or ground).
inline std::vector<Face> economyBlock(float x,float z,Profile bottom,Profile top,float tone){
    std::vector<Face> out;out.reserve(6);
    const auto a=horizontalRect(x,z,bottom),b=horizontalRect(x,z,top);
    constexpr std::array<float,4> tint{.87f,.94f,.98f,.89f};
    for(unsigned j=0;j<4;++j){
        const unsigned k=(j+1)%4;
        face(out,{a[j],a[k],b[k],b[j]},trimDirections[j],tone*tint[j],Surface::CutStone);
    }
    face(out,b,{0,1,0},tone,Surface::CutStone);
    face(out,a,{0,-1,0},tone*.86f,Surface::CutStone);
    return out;
}
inline std::vector<Face> economyPlinth(float x){
    return economyBlock(x,gateZ,{0,1.45f,1.55f,0},{.55f,1.2f,1.2f,0},.91f);
}
inline std::vector<Face> economyCornice(float x){
    return economyBlock(x,gateZ,{8.45f,1.2f,1.2f,0},{9.f,1.5f,1.5f,0},.94f);
}
inline std::vector<Face> economyBands(float x){
    std::vector<Face> out;out.reserve(18);
    for(float y:{1.15f,3.8f,6.55f}){
        const auto block=economyBlock(x,gateZ,{y,1.2f,1.2f,0},{y+.14f,1.325f,1.325f,0},.94f);
        out.insert(out.end(),block.begin(),block.end());
    }
    return out;
}
inline std::vector<Face> economyMerlons(float x){
    std::vector<Face> out;out.reserve(24);
    for(float dx:{-.96f,.96f})for(float dz:{-.96f,.96f}){
        const auto block=economyBlock(x+dx,gateZ+dz,{9.f,.325f,.325f,0},
            {9.75f,.265f,.265f,0},.99f);
        out.insert(out.end(),block.begin(),block.end());
    }
    return out;
}
inline std::vector<Face> plinth(float x){
    std::vector<Face> out;out.reserve(trimBlockFaces);
    constexpr std::array<Profile,4> p{{{0,1.45f,1.55f,0},{.19f,1.45f,1.55f,0},
        {.38f,1.31f,1.38f,0},{.55f,1.20f,1.20f,0}}};
    mouldedBlock(out,x,gateZ,p,trimDirections,horizontalRect,.87f);
    return out;
}
inline std::vector<Face> cornice(float x){
    std::vector<Face> out;out.reserve(trimBlockFaces);
    constexpr std::array<Profile,4> p{{{8.45f,1.20f,1.20f,0},{8.66f,1.37f,1.37f,0},
        {8.74f,1.50f,1.50f,0},{9.f,1.50f,1.50f,0}}};
    mouldedBlock(out,x,gateZ,p,trimDirections,horizontalRect,.91f);
    return out;
}
inline std::vector<Face> shaftBands(float x){
    std::vector<Face> out;out.reserve(3*trimBlockFaces);
    for(float y:{1.15f,3.8f,6.55f}){
        const std::array<Profile,4> p{{{y,1.20f,1.20f,0},{y+.042f,1.325f,1.325f,0},
            {y+.098f,1.325f,1.325f,0},{y+.14f,1.20f,1.20f,0}}};
        mouldedBlock(out,x,gateZ,p,trimDirections,horizontalRect,.89f);
    }
    return out;
}
inline std::vector<Face> battlements(float x){
    std::vector<Face> out;out.reserve(4*(merlonFaces+parapetFaces));
    for(float dx:{-.96f,.96f})for(float dz:{-.96f,.96f}){
        constexpr std::array<Profile,4> p{{{9.f,.325f,.325f,.038f},{9.12f,.285f,.285f,.035f},
            {9.60f,.325f,.325f,.041f},{9.75f,.294f,.294f,.044f}}};
        mouldedBlock(out,x+dx,gateZ+dz,p,merlonDirections,horizontalOctagon,.97f);
    }
    // Low continuous parapet between corner merlons. This original
    // silhouette stays under the previous 9.75m height and 3m coping.
    for(float sign:{-1.f,1.f}){
        constexpr std::array<Profile,3> across{{{9.f,.665f,.155f,0},{9.21f,.665f,.155f,0},{9.29f,.645f,.13f,0}}};
        constexpr std::array<Profile,3> depth{{{9.f,.155f,.665f,0},{9.21f,.155f,.665f,0},{9.29f,.13f,.645f,0}}};
        mouldedBlock(out,x,gateZ+sign*.96f,across,trimDirections,horizontalRect,.94f);
        mouldedBlock(out,x+sign*.96f,gateZ,depth,trimDirections,horizontalRect,.94f);
    }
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
inline std::vector<Face> arch(bool sculpted=false){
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
        // Original cut stone: central locking stone projects above the
        // arch and forward from its neighbors. Every other block keeps
        // its exact web, aperture, joints and outer bounds, while a
        // seeded bevel width breaks the machine-identical face profiles.
        // The continuous mortar bed is completely unchanged.
        const bool key=sculpted&&i==segments/2;
        const float authored=float(hash(unsigned(i)*911u+139u)&255u)/255.f;
        const float radius=key?outer+.30f:outer;
        const float lip=key?halfDepth+.14f:halfDepth;
        const float bevel=sculpted?(key?.075f:.042f+.038f*authored):.045f;
        const float angular=sculpted?(key?.0065f:.006f+.005f*authored):.0075f;
        const auto f=ring(inner+bevel,radius-bevel,a+angular,b-angular,-lip);
        const auto s=ring(inner,radius,a,b,-halfDepth+.055f);
        const auto q=ring(inner,radius,a,b,halfDepth-.055f);
        const auto back=ring(inner+bevel,radius-bevel,a+angular,b-angular,lip);
        const float previous=.9f+.17f*float(hash(unsigned(i)*137u+817u)&255u)/255.f;
        const float tone=key?1.075f:previous;
        face(out,f,{0,0,-1},tone);face(out,back,{0,0,1},tone*.94f);
        for(unsigned j=0;j<4;j++){
            // Give the carved upper rim a slightly lighter freshly
            // exposed face, with a darker recessed inner rim. Do not
            // alter the caster mesh count or add decorative coplanar faces.
            const float rim=sculpted?(j==1?1.02f:j==3?.87f:.94f):.96f;
            const float web=sculpted?(j==1?.96f:j==3?.81f:.88f):.88f;
            edge(out,f,s,j,d[j]+Point{0,0,-1},tone*rim);
            edge(out,s,q,j,d[j],tone*web);
            edge(out,q,back,j,d[j]+Point{0,0,1},tone*rim);
        }
    }
    return out;
}
} // namespace aincrad_render::gate_geometry
