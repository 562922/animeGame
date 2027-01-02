#include <SDL.h>
#include "gpu.hpp"
#include "gate_geometry.hpp"
#include "curb_geometry.hpp"
#include "backdrop_woodland.hpp"
#include "woodland_floor.hpp"
#include "scenic_mosaic.hpp"
#include "rock_apron.hpp"
#include "understory.hpp"
#include "armor_palette.hpp"
#include "flora.hpp"
#include "organic_flora.hpp"
#include "tree_variation.hpp"
#include "scenery.hpp"
#include "landscape.hpp"
#include "meadow_palette.hpp"
#include "vegetation_lod.hpp"
#include "ground_cover.hpp"
#include "pose.hpp"
#include "human_gait.hpp"
#include "boar_gait.hpp"
#include "human_arms.hpp"
#include "human_torso.hpp"
#include "presentation.hpp"
#include "benchmark.hpp"
#include "visibility.hpp"
#include "profile_circle.hpp"
#include "actor_lod.hpp"
#include "human_head_asset.hpp"
#include "human_hair.hpp"
#include <cstring>
#include <map>
#include <type_traits>
#include <memory>
#include <initializer_list>
#include "cardinal/vertical_slice.hpp"
#include "cardinal/input.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <iomanip>
#include <optional>
#include <limits>
#include <map>
#include <tuple>
#include <string>
#include <vector>
using namespace cardinal;
namespace {
struct Vec3 {float x,y,z;};
Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 operator*(Vec3 a,float k){return {a.x*k,a.y*k,a.z*k};}
Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 norm(Vec3 v){float l=std::sqrt(dot(v,v));return {v.x/l,v.y/l,v.z/l};}
using Color=SDL_Color;
bool authoredArmorPigment=true; // selected once during startup, before local asset caches

using aincrad_render::Surface;
struct Triangle{Vec3 a,b,c;Color color;Surface surface{Surface::Flat};bool castsShadow{true};bool sharedPlane{}; // occupies existing alignment padding
    std::array<Vec3,3> smoothNormals{};std::array<std::array<float,2>,3> localUv{};bool smooth{},fern{},stoneFacing{};std::array<Color,3> cornerColors{};bool blended{};};
// Shared plane is stored in the alignment gap before the normal array.
static_assert(offsetof(Triangle,smoothNormals)==((offsetof(Triangle,castsShadow)+sizeof(bool)+alignof(Vec3)-1)/alignof(Vec3))*alignof(Vec3));
struct Projected{std::array<SDL_Vertex,3> v;float depth;};
enum class CameraView { Wide, Close };
struct Camera {
    Vec3 eye,forward,right,up;float w,h;
    Camera(Vec2 p,float yaw,int width,int height,CameraView view=CameraView::Wide):w(float(width)),h(float(height)){
        const bool close=view==CameraView::Close;
        const float distance=close?5.5f:8.f;
        eye={p.x-std::sin(yaw)*distance,close?3.2f:5.f,p.z-std::cos(yaw)*distance};
        forward=norm(Vec3{p.x,close?1.60f:2.25f,p.z}-eye);right=norm(cross(Vec3{0,1,0},forward));up=cross(forward,right);
    }
    Vec3 local(Vec3 v)const{auto d=v-eye;return{dot(d,right),dot(d,up),dot(d,forward)};}
    SDL_Vertex project(Vec3 v,Color c)const{
        float scale=h*.86f/v.z;
        return {{w*.5f+v.x*scale,h*.52f-v.y*scale},c,{0,0}};
    }
};
Color shade(Color c,float f){return{Uint8(c.r*f),Uint8(c.g*f),Uint8(c.b*f),255};}
void quad(std::vector<Triangle>& t,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color color,Surface surface=Surface::Flat,bool castsShadow=true){
    t.push_back({a,b,c,color,surface,castsShadow});t.push_back({a,c,d,color,surface,castsShadow});
}
void box(std::vector<Triangle>& t,float x,float y,float z,float w,float h,float d,Color c,Surface surface=Surface::Flat){
    float l=x-w/2,r=x+w/2,k=z-d/2,j=z+d/2,b=y,top=y+h;
    Vec3 a{l,b,k},e{r,b,k},f{r,b,j},g{l,b,j},aa{l,top,k},ee{r,top,k},ff{r,top,j},gg{l,top,j};
    quad(t,a,e,ee,aa,shade(c,.72f),surface);quad(t,e,f,ff,ee,shade(c,.88f),surface);
    quad(t,f,g,gg,ff,shade(c,.94f),surface);quad(t,g,a,aa,gg,shade(c,.80f),surface);quad(t,aa,ee,ff,gg,c,surface);
}
double meshMs=0.0;
// Clip each triangle against the camera near plane; draw sorted opaque faces.
// Initial debug rasterization uses SDL geometry, not a commercial engine.
// Visual-only original landscape outside the existing playable square.
// Flat inside the simulation boundary: rendering never implies new traversable terrain.
float hill(float x,float z){
    const float edge=std::max(0.f,std::max(std::abs(x),std::abs(z))-24.f);
    const float envelope=std::min(1.f,edge/27.f);
    return envelope*(1.8f+7.f*(.5f+.5f*std::sin(x*.09f+z*.04f))*
        (.5f+.5f*std::cos(z*.09f-x*.03f)));
}
// Match the actual two triangles of the surrounding terrain grid, not the
// continuous hill function (which would sometimes leave tree roots floating).
float visualGroundHeight(float x,float z,bool modern=true){
    if(modern)return aincrad_render::landscape::ground(x,z);
    const float gx=8.f*std::floor(x/8.f),gz=8.f*std::floor(z/8.f);
    const float u=(x-gx)/8.f,v=(z-gz)/8.f;
    const float a=hill(gx,gz),b=hill(gx+8,gz),c=hill(gx+8,gz+8),d=hill(gx,gz+8);
    return u>=v?a+(b-a)*u+(c-b)*v:a+(d-a)*v+(c-d)*u;
}
Color variation(Color c,int x,int y,unsigned seed){
    const float f=.88f+.22f*float(aincrad_render::hash(std::uint32_t(x)*73856093u^
        std::uint32_t(y)*19349663u^seed)&255u)/255.f;
    return {Uint8(std::min(255.f,c.r*f)),Uint8(std::min(255.f,c.g*f)),Uint8(std::min(255.f,c.b*f)),255};
}
void tree(std::vector<Triangle>& t,float x,float y,float z,float size,unsigned seed,aincrad_render::flora::Detail detail,bool organic,std::vector<aincrad_render::Vertex>* cards=nullptr,bool airy=false,bool naturalRoots=true,bool connectedBranches=true,bool variedCrowns=false){
    std::vector<aincrad_render::flora::Face> sprays;
    auto mesh=organic?aincrad_render::flora::organicBroadleaf(seed,detail,cards?&sprays:nullptr,airy,naturalRoots,connectedBranches):aincrad_render::flora::broadleaf(seed,detail);
    if(organic&&variedCrowns){
        const auto form=aincrad_render::flora::treeForm(seed);
        aincrad_render::flora::shapeTreeFaces(mesh,form);
        aincrad_render::flora::shapeTreeFaces(sprays,form);
    }
    const Vec3 origin{x,y,z};
    const auto point=[&](const auto& p){return origin+Vec3{p.x,p.y,p.z}*size;};
    if(cards)for(const auto& f:sprays)for(unsigned i=0;i<3;i++){
        const auto p=point(f.points[i]);const auto n=f.normals[i];
        cards->push_back({p.x,p.y,p.z,n.x,n.y,n.z,f.color[0]/255.f,f.color[1]/255.f,f.color[2]/255.f,1,f.uv[i][0],f.uv[i][1]});
    }
    for(const auto& f:mesh){
        Triangle tri{point(f.points[0]),point(f.points[1]),point(f.points[2]),
            {f.color[0],f.color[1],f.color[2],255},f.surface,f.castsShadow};
        if(f.smooth){
            tri.smooth=true;tri.localUv=f.uv;
            for(unsigned i=0;i<3;i++)tri.smoothNormals[i]={f.normals[i].x,f.normals[i].y,f.normals[i].z};
            if(organic&&f.surface==Surface::Bark)tri.color.a=aincrad_render::flora::barkChart(f);
        }
        t.push_back(tri);
    }
}
void arch(std::vector<Triangle>& world,Color stone){
    // Segmental stone arch; decorative geometry only, not a canon floor gate.
    constexpr float pi=3.14159265359f,base=3.8f,inner=4.4f,outer=5.24f,z=23.f,half=.8f;
    constexpr int segments=13;
    for(int i=0;i<segments;i++){
        const float a=pi*i/segments+.009f,b=pi*(i+1)/segments-.009f;
        const auto p=[&](float r,float angle,float side){return Vec3{r*std::cos(angle),base+r*std::sin(angle),z+side};};
        const Vec3 ia=p(inner,a,-half),ib=p(inner,b,-half),oa=p(outer,a,-half),ob=p(outer,b,-half);
        const Vec3 ja=p(inner,a,half),jb=p(inner,b,half),pa=p(outer,a,half),pb=p(outer,b,half);
        const auto c=variation(stone,i,13,817);
        quad(world,ia,oa,ob,ib,c,Surface::Masonry);quad(world,ja,jb,pb,pa,c,Surface::Masonry);
        quad(world,ia,ib,jb,ja,shade(c,.86f),Surface::Masonry);
        quad(world,oa,pa,pb,ob,shade(c,.93f),Surface::Masonry);
        quad(world,ia,ja,pa,oa,shade(c,.8f),Surface::Masonry);
        quad(world,ib,ob,pb,jb,shade(c,.8f),Surface::Masonry);
    }
}
void gateFaces(std::vector<Triangle>& world,const std::vector<aincrad_render::gate_geometry::Face>& faces,Color stone,bool buriedTrim=false,bool sharedPlane=false){
    for(const auto& f:faces){
        if(buriedTrim&&!aincrad_render::gate_geometry::trimVisibleFace(f))continue;
        const auto point=[](auto p){return Vec3{p.x,p.y,p.z};};
        quad(world,point(f.p[0]),point(f.p[1]),point(f.p[2]),point(f.p[3]),shade(stone,f.tint),f.material);
        if(sharedPlane){
            auto& a=world[world.size()-2];auto& b=world.back();
            // A single face normal and dominant-axis chart for both
            // triangles: bit-identical diagonal attributes, hard edges
            // at the perimeter, no effect on SDL flat-color shading.
            const auto n=norm(cross(a.c-a.a,a.b-a.a));
            a.sharedPlane=b.sharedPlane=true;
            a.smoothNormals=b.smoothNormals={n,n,n};
        }
        if(f.photo){world[world.size()-2].stoneFacing=true;world.back().stoneFacing=true;}
    }
}
void gateShaft(std::vector<Triangle>& world,float x,Color stone,bool chamfered){
    using namespace aincrad_render::gate_geometry;
    gateFaces(world,visibleShaft(x,chamfered),stone);
    if(chamfered)for(const auto& f:shaftShoulders(x)){
        const auto point=[](Point p){return Vec3{p.x,p.y,p.z};};
        world.push_back({point(f[0]),point(f[1]),point(f[2]),shade(stone,.75f),Surface::CutStone,true});
    }
}
std::vector<Triangle> makeStaticWorld(bool detailed,bool scenic=true,bool modern=true,bool refinedGate=true,bool naturalMeadow=true,bool refinedFlowers=false,bool adaptiveFlowers=false,bool refinedTrim=false,bool erodedHills=false,bool terrainSky=false,bool woodlandSky=false,bool wornRoad=false,bool beveledCurbs=false,bool rootContact=true,bool coherentHills=false,bool economyTrim=false,bool sharedTrimPlane=true,bool economyFlowers=false,bool groveFloor=false,bool variedGroves=false,bool scrub=false,bool sculptedArch=false,bool scenicMosaic=false,bool rockApron=false,bool chamferedShaft=false){
    const Color grass{94,126,65,255},road{160,142,105,255},stone{153,153,142,255};
    std::vector<Triangle> world;world.reserve(detailed?10000:3000);
    // Flat ground at the simulation boundary. Center the road and avoid the
    // old checkerboard; texture repeats seamlessly across adjacent triangles.
    if(detailed&&naturalMeadow){
        using namespace aincrad_render::meadow_palette;
        if(wornRoad){
            // Re-tessellate only the existing flat lane. Shared vertex
            // samples carry the authored gravel color and compaction;
            // nothing here changes simulation or shadow casters.
            const auto roadColor=[](Vec3 p){const auto sample=aincrad_render::meadow_palette::road(p.x,p.z);
                return Color{sample.rgb[0],sample.rgb[1],sample.rgb[2],sample.compact};};
            for(unsigned i=0;i+1<roadColumns.size();i++)for(int z=-24;z<24;z+=4){
                const Vec3 a{roadColumns[i],0,float(z)},b{roadColumns[i+1],0,float(z)},
                    c{roadColumns[i+1],0,float(z+4)},d{roadColumns[i],0,float(z+4)};
                quad(world,a,b,c,d,road,Surface::Earth,false);
                auto& first=world[world.size()-2];auto& second=world.back();
                first.cornerColors={roadColor(a),roadColor(b),roadColor(c)};
                second.cornerColors={roadColor(a),roadColor(c),roadColor(d)};
                first.blended=second.blended=true;
                first.smooth=second.smooth=true;
                first.smoothNormals=second.smoothNormals={Vec3{0,1,0},Vec3{0,1,0},Vec3{0,1,0}};
                first.localUv={{{a.x,a.z},{b.x,b.z},{c.x,c.z}}};
                second.localUv={{{a.x,a.z},{c.x,c.z},{d.x,d.z}}};
            }
        }else for(int z=-24;z<24;z+=8)
            quad(world,{-3.6f,0,float(z)},{3.6f,0,float(z)},{3.6f,0,float(z+8)},{-3.6f,0,float(z+8)},road,Surface::Earth,false);
        const auto col=[woodlandSky](Vec3 p){const auto c=ground(p.x,p.z);return Color{c[0],c[1],c[2],woodlandSky?sky(p.x,p.z):Uint8(255)};};
        for(float sign:{-1.f,1.f})for(unsigned i=0;i+1<columns.size();i++)for(int z=-24;z<24;z+=4){
            const float x0=std::min(sign*columns[i],sign*columns[i+1]),x1=std::max(sign*columns[i],sign*columns[i+1]);
            const Vec3 a{x0,0,float(z)},b{x1,0,float(z)},c{x1,0,float(z+4)},d{x0,0,float(z+4)};
            if(woodlandSky&&rootContact)if(const auto* root=contactCell(x0,float(z))){
                for(const auto& f:contactFaces){
                    const auto& a0=root->samples[f[0]];const auto& b0=root->samples[f[1]];const auto& c0=root->samples[f[2]];
                    const auto p=[](const auto& sample){return Vec3{sample.p.x,0,sample.p.z};};
                    const auto color=[](const auto& sample){return Color{sample.rgb[0],sample.rgb[1],sample.rgb[2],sample.sky};};
                    Triangle t{p(a0),p(b0),p(c0),grass,Surface::Grass,false};
                    t.cornerColors={color(a0),color(b0),color(c0)};t.blended=true;world.push_back(t);
                }
                continue;
            }
            quad(world,a,b,c,d,grass,Surface::Grass,false);
            auto& first=world[world.size()-2];auto& second=world.back();
            first.cornerColors={col(a),col(b),col(c)};second.cornerColors={col(a),col(c),col(d)};
            first.blended=second.blended=true;
        }
    }else{
    for(int z=-24;z<24;z+=8){
        for(int i=0;i<3;i++){
            constexpr float x[4]={-24,-3.6f,3.6f,24};
            const auto c=i==1?road:grass;
            quad(world,{x[i],0,float(z)},{x[i+1],0,float(z)},{x[i+1],0,float(z+8)},{x[i],0,float(z+8)},c,i==1?Surface::Earth:Surface::Grass,false);
        }
    }
    }
    // Mountain silhouettes extend the view without changing floor geometry,
    // collision, encounter coordinates or the source-provenance registry.
    if(modern){
        aincrad_render::landscape::SampleCache samples(detailed&&erodedHills,detailed&&terrainSky);
        const auto mesh=aincrad_render::landscape::topology();
        const auto normals=detailed&&coherentHills?aincrad_render::landscape::SurfaceNormals(mesh,samples):aincrad_render::landscape::SurfaceNormals{};
        // Cache the authored RGB field at exact shared grid coordinates.
        // This runs only while building the immutable scene.
        std::map<std::pair<int,int>,aincrad_render::flora::Rgb> mosaicColors;
        const auto sampleAt=[&](aincrad_render::landscape::GridPoint key){
            auto value=samples.get(key);value.n=normals.get(key,value.n);
            if(detailed&&scenic&&scenicMosaic){
                auto [it,inserted]=mosaicColors.try_emplace(std::make_pair(key.x,key.z),value.rgb);
                if(inserted)it->second=aincrad_render::scenic_mosaic::pigment(value).rgb;
                value.rgb=it->second;
            }
            if(detailed&&scenic&&groveFloor)value=aincrad_render::woodland_floor::pigment(value,variedGroves,terrainSky);
            return value;
        };
        const bool dressRocks=detailed&&scenic&&rockApron;
        const auto rockAnchors=dressRocks?aincrad_render::rock_apron::anchors():std::vector<aincrad_render::rock_apron::Anchor>{};
        const auto append=[&](const aincrad_render::rock_apron::Face& face){
            const auto& a=face[0];const auto& b=face[1];const auto& c=face[2];
            const auto p=[](auto q){return Vec3{q.x,q.y,q.z};};
            const auto col=[](const auto& sample){return Color{sample.rgb[0],sample.rgb[1],sample.rgb[2],sample.sky};};
            Triangle t{p(a.p),p(b.p),p(c.p),{Uint8((unsigned(a.rgb[0])+b.rgb[0]+c.rgb[0])/3),
                Uint8((unsigned(a.rgb[1])+b.rgb[1]+c.rgb[1])/3),Uint8((unsigned(a.rgb[2])+b.rgb[2]+c.rgb[2])/3),255},Surface::Grass,false};
            t.smooth=true;t.blended=true;t.smoothNormals={p(a.n),p(b.n),p(c.n)};
            t.localUv={{{a.p.x,a.p.z},{b.p.x,b.p.z},{c.p.x,c.p.z}}};
            t.cornerColors={col(a),col(b),col(c)};world.push_back(t);
        };
        for(const auto& face:mesh){
            const aincrad_render::rock_apron::Face base{sampleAt(face[0]),sampleAt(face[1]),sampleAt(face[2])};
            if(dressRocks){
                const auto faces=aincrad_render::rock_apron::refine(base,rockAnchors,terrainSky);
                for(unsigned i=0;i<faces.count;++i)append(faces.faces[i]);
            }else append(base);
        }
    }else for(int x=-72;x<72;x+=8)for(int z=-72;z<72;z+=8){
        if(x>=-24&&x<24&&z>=-24&&z<24)continue;
        auto c=variation({91,113,67,255},x,z,91);
        quad(world,{float(x),hill(x,z),float(z)},{float(x+8),hill(x+8,z),float(z)},
            {float(x+8),hill(x+8,z+8),float(z+8)},{float(x),hill(x,z+8),float(z+8)},c,Surface::Grass,false);
    }
    const bool dressedTrim=detailed&&refinedGate&&refinedTrim;
    const bool slopedTrim=detailed&&refinedGate&&!refinedTrim&&economyTrim;
    for(float x:{-6.f,6.f}){
        if(dressedTrim)gateFaces(world,aincrad_render::gate_geometry::plinth(x),stone,true);
        else if(slopedTrim)gateFaces(world,aincrad_render::gate_geometry::economyPlinth(x),stone,true,sharedTrimPlane);
        else box(world,x,0,23,2.9f,.55f,3.1f,shade(stone,.88f),Surface::Masonry);
        if(detailed&&refinedGate)gateShaft(world,x,stone,chamferedShaft);
        else{
            const auto shaftStart=world.size();
            box(world,x,.55f,23,2.4f,7.9f,2.4f,stone,Surface::Masonry);
            for(std::size_t i=shaftStart;i<shaftStart+8;i++)world[i].stoneFacing=true;
        }
        if(dressedTrim){
            gateFaces(world,aincrad_render::gate_geometry::cornice(x),stone,true);
            gateFaces(world,aincrad_render::gate_geometry::battlements(x),stone,true);
        }else if(slopedTrim){
            gateFaces(world,aincrad_render::gate_geometry::economyCornice(x),stone,true,sharedTrimPlane);
            gateFaces(world,aincrad_render::gate_geometry::economyMerlons(x),stone,true,sharedTrimPlane);
        }else{
            box(world,x,8.45f,23,3.f,.55f,3.f,shade(stone,.86f),Surface::Masonry);
            if(detailed)for(float dx:{-.96f,.96f})for(float dz:{-.96f,.96f})
                box(world,x+dx,9.f,23+dz,.65f,.75f,.65f,stone,Surface::Masonry);
        }
        if(detailed){
            if(dressedTrim)gateFaces(world,aincrad_render::gate_geometry::shaftBands(x),stone,true);
            else if(slopedTrim)gateFaces(world,aincrad_render::gate_geometry::economyBands(x),stone,true,sharedTrimPlane);
            else for(float y:{1.15f,3.8f,6.55f})box(world,x,y,23,2.65f,.14f,2.65f,shade(stone,.79f),Surface::Masonry);
            if(!refinedGate)box(world,x,5.5f,21.74f,.32f,1.3f,.09f,{55,58,51,255},Surface::Masonry);
        }
    }
    if(detailed&&refinedGate)gateFaces(world,aincrad_render::gate_geometry::arch(sculptedArch),stone);
    else arch(world,stone);
    if(detailed){
        for(int i=0;i<16;i++){
            float z=-22.f+3.f*i;
            for(float x:{-3.72f,3.72f}){
                if(beveledCurbs){
                    const auto seed=unsigned(i)*173u+(x<0.f?1733u:917u);
                    for(const auto& f:aincrad_render::curb_geometry::stone(x,z,seed))if(!f.buried){
                        const auto point=[](auto p){return Vec3{p.x,p.y,p.z};};
                        world.push_back({point(f.points[0]),point(f.points[1]),point(f.points[2]),{f.color[0],f.color[1],f.color[2],255},Surface::CutStone,true});
                    }
                }else box(world,x,.025f,z,.32f,.10f,1.58f,variation({111,117,93,255},i,int(x),277),Surface::Masonry);
            }
        }
        for(unsigned i=0;i<150;i++){
            const auto h=aincrad_render::hash(981+i*152u);
            const float x=(i%2?-1.f:1.f)*(4.15f+float(h&255u)/255.f*17.f);
            const float z=-23.5f+47.f*float((h>>8)&255u)/255.f;
            const float len=.13f+.19f*float((h>>16)&255u)/255.f;
            const auto c=variation({93,136,57,255},int(i),7,123);
            for(int n=0;n<3;n++){
                float a=float(n)*2.094395f+float(h&15u)*.41f;
                float dx=std::cos(a)*.065f,dz=std::sin(a)*.065f;
                world.push_back({{x-dx,.004f,z-dz},{x+dx,.004f,z+dz},{x+dz*1.6f,len,z-dx*1.6f},c,Surface::Foliage,false});
            }
        }
    }
    if(scenic){
        const auto placements=aincrad_render::scenery::placements();
        for(const auto& p:placements){
            // High-detail flowers/ferns and small pebbles are cheap visual
            // accents; low keeps only major, non-traversable rocks.
            if((!detailed&&p.kind!=aincrad_render::scenery::Kind::Boulder)||(adaptiveFlowers&&p.kind==aincrad_render::scenery::Kind::Flower))continue;
            const float ground=visualGroundHeight(p.x,p.z,modern);
            for(const auto& face:aincrad_render::scenery::mesh(p,ground,detailed,refinedFlowers,economyFlowers)){
                const auto point=[](const auto& q){return Vec3{q.x,q.y,q.z};};
                Triangle tri{point(face.points[0]),point(face.points[1]),point(face.points[2]),
                    {face.color[0],face.color[1],face.color[2],255},face.surface,face.castsShadow};
                tri.smooth=face.smooth;tri.localUv=face.uv;tri.fern=p.kind==aincrad_render::scenery::Kind::Fern;
                for(unsigned i=0;i<3;i++)tri.smoothNormals[i]=point(face.normals[i]);
                world.push_back(tri);
            }
        }
    }
    if(detailed&&scenic&&modern&&scrub){
        for(const auto& patch:aincrad_render::understory::patches())for(const auto& face:aincrad_render::understory::mesh(patch)){
            const auto point=[](auto q){return Vec3{q.x,q.y,q.z};};
            Triangle tri{point(face.points[0]),point(face.points[1]),point(face.points[2]),
                {face.color[0],face.color[1],face.color[2],255},face.surface,false};
            tri.smooth=true;tri.localUv=face.uv;
            for(unsigned k=0;k<3;++k)tri.smoothNormals[k]=point(face.normals[k]);
            world.push_back(tri);
        }
    }
    return world;
}
struct SpatialWorld{
    std::vector<Triangle> triangles;
    std::vector<aincrad_render::SpatialRange> ranges;
};
SpatialWorld spatialWorld(std::vector<Triangle> source){
    // Assign by centroid; expand bounds to the full triangle, including
    // triangles crossing cell boundaries. Stable order within each cell.
    constexpr float cell=16.f;
    std::map<std::pair<int,int>,std::vector<Triangle>> cells;
    for(const auto& t:source){
        const auto center=(t.a+t.b+t.c)*(1.f/3.f);
        cells[{int(std::floor(center.x/cell)),int(std::floor(center.z/cell))}].push_back(t);
    }
    SpatialWorld result;result.triangles.reserve(source.size());result.ranges.reserve(cells.size());
    for(const auto& pair:cells){
        const auto& triangles=pair.second;
        aincrad_render::SpatialRange range{result.triangles.size(),triangles.size(),{}};
        for(const auto& t:triangles)for(const auto& p:{t.a,t.b,t.c})range.bounds.include(aincrad_render::cullPoint(p));
        result.triangles.insert(result.triangles.end(),triangles.begin(),triangles.end());result.ranges.push_back(range);
    }
    return result;
}
struct VegetationWorld{
    std::vector<Triangle> triangles;
    std::vector<aincrad_render::VegetationObject> objects;
    std::vector<aincrad_render::Vertex> cards;
    std::vector<aincrad_render::leaf_cards::Object> cardRanges;
};
VegetationWorld makeVegetation(bool organic,bool airy=false,bool treesOnly=false,bool modern=true,bool naturalRoots=true,bool connectedBranches=true,bool adaptiveFlowers=false,bool variedCrowns=false,bool clusteredWoodland=false){
    VegetationWorld result;
    const auto treeBudget=organic?
        11*(aincrad_render::flora::organicHighBudget+aincrad_render::flora::organicLowBudget+aincrad_render::flora::organicFarBudget)+
        18*(aincrad_render::flora::organicLowBudget+aincrad_render::flora::organicFarBudget):11*712+18*212;
    result.triangles.reserve(treeBudget+(treesOnly?0:144*(aincrad_render::ground_cover::maxHighFaces+aincrad_render::ground_cover::maxLowFaces))+(adaptiveFlowers?72*(20+aincrad_render::scenery::refinedFlowerFaces):0));result.objects.reserve((treesOnly?29:173)+(adaptiveFlowers?24:0));
    const auto add=[&](float x,float y,float z,float scale,unsigned seed,bool backdrop){
        aincrad_render::VegetationObject obj;obj.backdrop=backdrop;
        aincrad_render::leaf_cards::Object card;
        const std::array<aincrad_render::flora::Detail,3> tiers{
            aincrad_render::flora::Detail::Distant,aincrad_render::flora::Detail::Low,aincrad_render::flora::Detail::High};
        for(unsigned i=0;i<tiers.size();i++){
            const auto first=result.triangles.size();
            const auto cf=result.cards.size();
            if(!backdrop||i!=2)tree(result.triangles,x,y,z,scale,seed,tiers[i],organic,organic?&result.cards:nullptr,airy,naturalRoots,connectedBranches,variedCrowns);
            card.levels[i]={cf,result.cards.size()-cf};
            for(std::size_t k=cf;k<result.cards.size();k++){
                const auto& p=result.cards[k];card.bounds.include({p.x,p.y,p.z});
            }
            obj.levels[i]={first,result.triangles.size()-first};
            for(std::size_t q=first;q<result.triangles.size();q++){
                const auto& t=result.triangles[q];
                for(auto p:{t.a,t.b,t.c})obj.bounds.include(aincrad_render::cullPoint(p));
            }
        }
        if(airy&&card.bounds.valid()){obj.bounds.include(card.bounds.lo);obj.bounds.include(card.bounds.hi);}
        result.objects.push_back(obj);result.cardRanges.push_back(card);
    };
    for(int i=0;i<11;i++){
        const auto a=aincrad_render::meadow_palette::tree(unsigned(i));
        add(a.x,0,a.z,a.scale,100u+unsigned(i)*63u,false);
    }
    for(unsigned i=0;i<aincrad_render::backdrop_woodland::count;++i){
        const bool clustered=clusteredWoodland&&modern&&organic;
        const auto p=aincrad_render::backdrop_woodland::plot(i,clustered);
        const float y=clustered?aincrad_render::backdrop_woodland::foundation(p):visualGroundHeight(p.x,p.z,modern);
        add(p.x,y,p.z,p.scale,p.seed,true);
    }
    // Append clusters after tree/card objects so the shared card-tier
    // indices remain aligned in both the solid and airy vegetation paths.
    if(adaptiveFlowers)for(const auto& group:aincrad_render::scenery::flowerClusters()){
        using namespace aincrad_render;
        VegetationObject obj;obj.flower=true;obj.levels[0]={result.triangles.size(),0};
        leaf_cards::Object card;
        for(auto& s:card.levels)s={result.cards.size(),0};
        for(unsigned tier=1;tier<3;++tier){
            const auto first=result.triangles.size();
            for(const auto& p:group){
                Bounds individual;
                for(const auto& f:scenery::mesh(p,0.f,true,tier==2)){
                    const auto point=[](auto q){return Vec3{q.x,q.y,q.z};};
                    Triangle tri{point(f.points[0]),point(f.points[1]),point(f.points[2]),{f.color[0],f.color[1],f.color[2],255},f.surface,false};
                    tri.smooth=f.smooth;tri.localUv=f.uv;
                    for(unsigned k=0;k<3;++k){
                        tri.smoothNormals[k]=point(f.normals[k]);
                        const auto q=cullPoint(f.points[k]);obj.bounds.include(q);individual.include(q);
                    }
                    result.triangles.push_back(tri);
                }
                const float extent=std::max({individual.hi.x-individual.lo.x,individual.hi.y-individual.lo.y,individual.hi.z-individual.lo.z});
                obj.detailExtent=std::max(obj.detailExtent,extent);
            }
            obj.levels[tier]={first,result.triangles.size()-first};
        }
        result.objects.push_back(obj);result.cardRanges.push_back(card);
    }
    if(treesOnly)return result;
    // 144 bounded meadow patches. Exclude the central road, curbs and
    // simulation boundary; the earlier sparse clumps remain distant detail.
    for(int sign:{-1,1})for(int ix=0;ix<6;ix++)for(int iz=0;iz<12;iz++){
        const float lo=4.05f+float(ix)*3.2f,hi=lo+3.2f;
        const float x0=sign>0?lo:-hi,x1=sign>0?hi:-lo;
        const float z0=-23.6f+float(iz)*3.92f,z1=z0+3.92f;
        const auto seed=aincrad_render::hash(197u+unsigned(ix*127+iz*23+(sign>0?10031:0)));
        aincrad_render::VegetationObject obj;obj.groundCover=true;
        obj.levels[0]={result.triangles.size(),0};
        for(unsigned k=1;k<3;k++){
            const auto first=result.triangles.size();
            for(const auto& f:aincrad_render::ground_cover::patch(x0,x1,z0,z1,seed,k==2)){
                const auto point=[](const auto& p){return Vec3{p.x,p.y,p.z};};
                Triangle tri{point(f.points[0]),point(f.points[1]),point(f.points[2]),
                    {f.color[0],f.color[1],f.color[2],255},f.surface,false};
                tri.smooth=true;tri.localUv=f.uv;
                for(unsigned j=0;j<3;j++){tri.smoothNormals[j]=point(f.normals[j]);obj.bounds.include(aincrad_render::cullPoint(point(f.points[j])));}
                result.triangles.push_back(tri);
            }
            obj.levels[k]={first,result.triangles.size()-first};
        }
        result.objects.push_back(obj);
    }
    return result;
}
struct RenderScratch {
    const SpatialWorld lowTerrain,highTerrain;
    const VegetationWorld vegetation;
    aincrad_render::VegetationSelection vegetationSelection;
    std::vector<aincrad_render::DrawSpan> visible;
    std::vector<aincrad_render::SpatialRange> actorRanges;
    std::vector<Triangle> dynamic;
    std::vector<Projected> projected;
    std::vector<SDL_Vertex> vertices;
    aincrad_render::IndexedMesh gpuDynamic,gpuActorCasters;
    aincrad_render::ActorLod actorLod;
    std::vector<aincrad_render::SpatialRange> actorCasterRanges;
    explicit RenderScratch(bool organic=true,bool scenic=true,bool modern=true,bool refinedGate=true,bool naturalMeadow=true,bool naturalRoots=true,bool connectedBranches=true,bool refinedFlowers=false,bool adaptiveFlowers=false,bool refinedTrim=false,bool erodedHills=false,bool terrainSky=false,bool woodlandSky=false,bool wornRoad=false,bool beveledCurbs=false,bool rootContact=true,bool coherentHills=false,bool economyTrim=false,bool sharedTrimPlane=true,bool economyFlowers=false,bool variedCrowns=false,bool clusteredWoodland=false,bool groveFloor=false,bool scrub=false,bool sculptedArch=false,bool scenicMosaic=false,bool rockApron=false,bool chamferedShaft=false):lowTerrain(spatialWorld(makeStaticWorld(false,scenic,modern))),highTerrain(spatialWorld(makeStaticWorld(true,scenic,modern,refinedGate,naturalMeadow,refinedFlowers,adaptiveFlowers,refinedTrim,erodedHills,terrainSky,woodlandSky,wornRoad,beveledCurbs,rootContact,coherentHills,economyTrim,sharedTrimPlane,economyFlowers,groveFloor&&clusteredWoodland&&organic,variedCrowns,scrub&&clusteredWoodland&&organic,sculptedArch,scenicMosaic,rockApron,chamferedShaft))),vegetation(makeVegetation(organic,false,false,modern,naturalRoots,connectedBranches,adaptiveFlowers&&scenic,variedCrowns,clusteredWoodland)){
        dynamic.reserve(8500);gpuDynamic.vertices.reserve(8500);gpuDynamic.indices.reserve(25500);
        gpuActorCasters.vertices.reserve(8500);gpuActorCasters.indices.reserve(25500);
        std::size_t maxVegetation=0;
        for(const auto& o:vegetation.objects)if(!o.groundCover)maxVegetation+=o.levels[o.backdrop?1:2].count;
        projected.reserve((highTerrain.triangles.size()+maxVegetation+8500+8000)*2);
        vertices.reserve((highTerrain.triangles.size()+maxVegetation+8500+8000)*6);
    }
};
// A small original model library. Unit sphere samples are cached, and
// ellipsoids are instanced as transformed vertices with inverse-scale normals.
// This provides rounded silhouettes and stable object-space material UVs.
struct UnitSample{Vec3 p;std::array<float,2> uv;};
struct UnitSphere {
    std::vector<UnitSample> samples;
    std::vector<std::array<unsigned,3>> faces;
};
UnitSphere unitSphere(int sectors,int rings){
    UnitSphere result;
    result.samples.reserve((rings+1)*(sectors+1));result.faces.reserve(2*sectors*(rings-1));
    constexpr float pi=3.14159265359f;
    for(int i=0;i<=rings;i++)for(int j=0;j<=sectors;j++){
        const float u=float(j)/sectors,v=float(i)/rings;
        if(i==0)result.samples.push_back({{0,-1,0},{u,v}});
        else if(i==rings)result.samples.push_back({{0,1,0},{u,v}});
        else{
            const float a=2*pi*u,latitude=pi*(v-.5f),c=std::cos(latitude);
            result.samples.push_back({{std::cos(a)*c,std::sin(latitude),std::sin(a)*c},{u,v}});
        }
    }
    for(int i=0;i<rings;i++)for(int j=0;j<sectors;j++){
        const unsigned a=unsigned(i*(sectors+1)+j),b=a+1,d=a+unsigned(sectors+1),c=d+1;
        if(i==0)result.faces.push_back({a,c,d});
        else if(i==rings-1)result.faces.push_back({a,b,c});
        else{result.faces.push_back({a,b,c});result.faces.push_back({a,c,d});}
    }
    return result;
}
struct Basis{Vec3 x{1,0,0},y{0,1,0},z{0,0,1};};
Vec3 transform(Basis b,Vec3 p){return b.x*p.x+b.y*p.y+b.z*p.z;}
Basis limbBasis(Vec3 from,Vec3 to){
    Vec3 y=norm(to-from);
    Vec3 helper=std::abs(y.z)<.93f?Vec3{0,0,1}:Vec3{1,0,0};
    Vec3 x=norm(cross(y,helper)),z=cross(x,y);return {x,y,z};
}
Basis yawPitchBasis(float yaw,float pitch){
    const float c=std::cos(yaw),s=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
    return {{c,0,-s},{s*sp,cp,c*sp},{s*cp,-sp,c*cp}};
}
Basis composeBasis(Basis a,Basis b){
    return {transform(a,b.x),transform(a,b.y),transform(a,b.z)};
}
template<bool SharedStaticPlanes=false>
void appendGpuTriangle(const Triangle& t,std::vector<aincrad_render::Vertex>& vertices){
    // Authored faces wind inward; flip to outward-facing normals.
    auto n=cross(t.c-t.a,t.b-t.a);
    const float length=std::sqrt(dot(n,n));
    if(length<1e-8f)return;
    n={n.x/length,n.y/length,n.z/length};
    if constexpr(SharedStaticPlanes)if(t.sharedPlane)n=t.smoothNormals[0];
    const auto material=aincrad_render::mapping(t.surface);
    const std::array<Vec3,3> positions{t.a,t.b,t.c};
    for(unsigned i=0;i<3;i++){
        const auto p=positions[i];const auto normal=t.smooth?t.smoothNormals[i]:n;
        float u,v;
        if(std::abs(n.y)>=std::max(std::abs(n.x),std::abs(n.z))){u=p.x;v=p.z;}
        else if(std::abs(n.x)>=std::abs(n.z)){u=p.z;v=p.y;}
        else{u=p.x;v=p.y;}
        if(t.smooth){u=t.localUv[i][0];v=t.localUv[i][1];}
        const auto color=t.blended?t.cornerColors[i]:t.color;
        vertices.push_back({p.x,p.y,p.z,normal.x,normal.y,normal.z,color.r/255.f,color.g/255.f,color.b/255.f,color.a/255.f,
            u*material.repeats,v*material.repeats,float(t.surface),material.roughness});
    }
}
// Visual-only High sword sculpt; selected before constructing the actor cache.
inline bool sculptedSword=true;
class ModelBuilder {
    std::vector<Triangle>* mesh{};
    aincrad_render::IndexedMesh* indexed{};
    Vec3 origin;
    float size,c,s;
    bool detailed,cacheProfiles,localRig=false;
    Basis rigWorld{};
    Vec3 rigOrigin{};
    Vec3 rootRotate(Vec3 p)const{return {c*p.x+s*p.z,p.y,-s*p.x+c*p.z};}
    Vec3 rotate(Vec3 p)const{return localRig?transform(rigWorld,p):rootRotate(p);}
    Vec3 point(Vec3 p)const{return localRig?rigOrigin+transform(rigWorld,p)*size:origin+rootRotate(p)*size;}
public:
    ModelBuilder(std::vector<Triangle>& target,Vec2 base,float heading,float scale,bool high,bool cache=true):
        mesh(&target),origin{base.x,0,base.z},size(scale),c(std::cos(heading)),s(std::sin(heading)),detailed(high),cacheProfiles(cache){}
    ModelBuilder(aincrad_render::IndexedMesh& target,Vec2 base,float heading,float scale,bool high,bool cache=true):
        indexed(&target),origin{base.x,0,base.z},size(scale),c(std::cos(heading)),s(std::sin(heading)),detailed(high),cacheProfiles(cache){}
    // Precompose a local rigid transform with the actor root once.
    // The identity path retains the exact pre-rig arithmetic.
    void setLocalRig(Basis local,Vec3 pivot,Vec3 anchor){
        rigWorld={rootRotate(local.x),rootRotate(local.y),rootRotate(local.z)};
        rigOrigin=origin+rootRotate(anchor-transform(local,pivot))*size;
        localRig=true;
    }
    void oval(Vec3 center,Vec3 radii,Color color,Surface material,Basis basis={},bool feature=false){
        static const auto low=unitSphere(6,3),medium=unitSphere(8,4),high=unitSphere(12,6);
        const auto& sphere=detailed?(feature?high:medium):low;
        // At most 91 samples at the current tiers; shared positions and
        // normals are transformed once per instance, not once per face.
        std::array<Vec3,128> positions{},normals{};
        for(std::size_t i=0;i<sphere.samples.size();i++){
            const auto v=sphere.samples[i].p;
            positions[i]=point(center+transform(basis,{v.x*radii.x,v.y*radii.y,v.z*radii.z}));
            normals[i]=rotate(norm(transform(basis,{v.x/radii.x,v.y/radii.y,v.z/radii.z})));
        }
        if(indexed){
            const auto base=indexed->baseFor(sphere.samples.size());
            const auto desc=aincrad_render::mapping(material);
            for(std::size_t i=0;i<sphere.samples.size();i++){
                const auto p=positions[i],n=normals[i];const auto uv=sphere.samples[i].uv;
                indexed->vertices.push_back({p.x,p.y,p.z,n.x,n.y,n.z,color.r/255.f,color.g/255.f,color.b/255.f,color.a/255.f,
                    uv[0]*desc.repeats,uv[1]*desc.repeats,float(material),desc.roughness});
            }
            indexed->appendFaces(base,sphere.faces);
        }else for(const auto& f:sphere.faces){
            mesh->push_back({positions[f[0]],positions[f[1]],positions[f[2]],color,material,true,false,
                {normals[f[0]],normals[f[1]],normals[f[2]]},
                {sphere.samples[f[0]].uv,sphere.samples[f[1]].uv,sphere.samples[f[2]].uv},true});
        }
    }
    // Profile rings form tapered, connected anatomical volumes rather than
    // overlapping spheres. y is distance along the local axis; z is the
    // center offset in the perpendicular sagittal plane. Endpoint poles
    // are collapsed with one triangle per sector, seam UVs stay continuous.
    struct Ring{float y,rx,rz,z;};
    template<bool cached>
    void profileImpl(Vec3 center,Basis basis,Color color,Surface material,std::initializer_list<Ring> rings,bool dorsal,float ridge){
        const unsigned sectors=detailed?(ridge>0.f?12u:10u):6u,stride=sectors+1;
        const unsigned count=static_cast<unsigned>(rings.size());
        if(count<3||count*stride>256)return;
        const auto* rs=rings.begin();
        std::array<Vec3,256> positions{},normals{};
        std::array<std::array<float,2>,256> uvs{};
        std::array<Color,256> colors{};
        constexpr float pi=3.14159265359f;
        const aincrad_render::ProfileCircle* circle=nullptr;
        if constexpr(cached)circle=&aincrad_render::profileCircle(sectors);
        for(unsigned i=0;i<count;i++){
            const auto& r=rs[i];const auto& lo=rs[i?i-1:i];const auto& hi=rs[std::min(i+1,count-1)];
            const float dy=hi.y-lo.y;
            for(unsigned j=0;j<=sectors;j++){
                float co,si;
                if constexpr(cached){co=(*circle)[j].cosine;si=(*circle)[j].sine;}
                else{const float a=2*pi*float(j%sectors)/sectors;co=std::cos(a);si=std::sin(a);}
                const unsigned k=i*stride+j;
                float front5=0.f,ridgeShape=0.f,ridgeAmount=0.f,ridgeOffset=0.f;
                if(ridge>0.f){
                    if constexpr(cached){front5=(*circle)[j].front5;ridgeShape=(*circle)[j].ridgeShape;}
                    else{
                        const float front=std::max(0.f,si),front2=front*front;
                        front5=front2*front2*front;ridgeShape=front5*front;
                    }
                    ridgeAmount=ridge*r.rx/.24f;ridgeOffset=ridgeAmount*ridgeShape;
                }
                positions[k]=point(center+transform(basis,{r.rx*co,r.y,r.z+r.rz*si+ridgeOffset}));
                Vec3 n;
                if(r.rx==0&&r.rz==0)n={0,i==0?-1.f:1.f,0};
                else{
                    const float dx=(hi.rx-lo.rx)*co/dy,dz=((hi.rz-lo.rz)*si+hi.z-lo.z)/dy;
                    if(ridge>0.f){
                        const float dzAngle=r.rz*co+6.f*ridgeAmount*front5*co;
                        const float dzY=dz+ridge*ridgeShape*(hi.rx-lo.rx)/(.24f*dy);
                        n=norm(Vec3{dzAngle,-dzAngle*dx-r.rx*si*dzY,r.rx*si});
                    }else n=norm(Vec3{r.rz*co,-r.rz*co*dx-r.rx*si*dz,r.rx*si});
                }
                normals[k]=rotate(transform(basis,n));
                if constexpr(cached)uvs[k]={(*circle)[j].u,(r.y-rs[0].y)/(rs[count-1].y-rs[0].y)};
                else uvs[k]={float(j)/sectors,(r.y-rs[0].y)/(rs[count-1].y-rs[0].y)};
                if(dorsal){
                    // The longitudinal basis has local +z pointing down.
                    // Darker saddle and softer underside are intrinsic coat
                    // pigmentation, not baked illumination. Match the seam.
                    float factor;
                    if constexpr(cached)factor=r.rx==0?.85f:(*circle)[j].coatFactor;
                    else{
                        const float top=std::max(0.f,-si),bottom=std::max(0.f,si);
                        factor=(r.rx==0)? .85f : 1.f-.30f*top*top-.12f*bottom*bottom;
                    }
                    colors[k]=shade(color,factor);
                }
            }
        }
        std::size_t base=0;
        if(indexed){
            base=indexed->baseFor(count*stride);
            const auto desc=aincrad_render::mapping(material);
            for(unsigned k=0;k<count*stride;k++){
                const auto p=positions[k],n=normals[k];const auto uv=uvs[k];const auto paint=dorsal?colors[k]:color;
                indexed->vertices.push_back({p.x,p.y,p.z,n.x,n.y,n.z,paint.r/255.f,paint.g/255.f,paint.b/255.f,paint.a/255.f,
                    uv[0]*desc.repeats,uv[1]*desc.repeats,float(material),desc.roughness});
            }
            std::array<bool,256/7> active{}; // minimum stride is 7
            for(unsigned i=0;i<count;i++)active[i]=rs[i].rx>0;
            indexed->appendProfileFaces(base,count,sectors,active);
            return;
        }
        const auto face=[&](unsigned a,unsigned b,unsigned c){
            Triangle t{positions[a],positions[b],positions[c],color,material,true,false,
                {normals[a],normals[b],normals[c]},{uvs[a],uvs[b],uvs[c]},true};
            if(dorsal){t.cornerColors={colors[a],colors[b],colors[c]};t.blended=true;}
            mesh->push_back(t);
        };
        for(unsigned i=0;i+1<count;i++)for(unsigned j=0;j<sectors;j++){
            const unsigned a=i*stride+j,b=a+1,d=a+stride,c=d+1;
            if(rs[i].rx>0)face(a,b,c);
            if(rs[i+1].rx>0)face(a,c,d);
        }
    }
    void profile(Vec3 center,Basis basis,Color color,Surface material,std::initializer_list<Ring> rings,bool dorsal=false,float ridge=0.f){
        if(cacheProfiles)profileImpl<true>(center,basis,color,material,rings,dorsal,ridge);
        else profileImpl<false>(center,basis,color,material,rings,dorsal,ridge);
    }
    // Small original sculpt, shared by the CPU and indexed actor paths.
    // All geometry is local to the head; only the pose transform changes.
    struct SculptVertex{Vec3 p,n;Color color;std::array<float,2> uv;};
    struct Sculpt{std::vector<SculptVertex> v;std::vector<std::array<unsigned,3>> f;};
    template<bool oriented=false>
    void sculptImpl(const Sculpt& shape,Vec3 offset,Surface material,Basis basis={},float longitudinal=1.f){
        const auto position=[&](const SculptVertex& v){
            if constexpr(oriented)return point(offset+transform(basis,{v.p.x,v.p.y*longitudinal,v.p.z}));
            else return point(v.p+offset);
        };
        const auto normal=[&](const SculptVertex& v){
            if constexpr(oriented)return rotate(norm(transform(basis,{v.n.x,v.n.y/longitudinal,v.n.z})));
            else return rotate(v.n);
        };
        const auto desc=aincrad_render::mapping(material);
        if(indexed){
            const auto base=indexed->baseFor(shape.v.size());
            for(const auto& v:shape.v){
                const auto p=position(v),n=normal(v);const auto c=v.color;
                indexed->vertices.push_back({p.x,p.y,p.z,n.x,n.y,n.z,c.r/255.f,c.g/255.f,c.b/255.f,c.a/255.f,
                    v.uv[0]*desc.repeats,v.uv[1]*desc.repeats,float(material),desc.roughness});
            }
            indexed->appendFaces(base,shape.f);
        }else for(const auto& f:shape.f){
            const auto& a=shape.v[f[0]];const auto& b=shape.v[f[1]];const auto& c=shape.v[f[2]];
            Triangle t{position(a),position(b),position(c),a.color,material,true,false,
                {normal(a),normal(b),normal(c)},{a.uv,b.uv,c.uv},true};
            t.cornerColors={a.color,b.color,c.color};t.blended=true;mesh->push_back(t);
        }
    }
    void sculpt(const Sculpt& shape,Vec3 offset,Surface material){
        sculptImpl<false>(shape,offset,material);
    }
    void sculptInFrame(const Sculpt& shape,Vec3 anchor,Basis axes,float longitudinal,Surface material){
        if(std::isfinite(longitudinal)&&longitudinal>.001f)
            sculptImpl<true>(shape,anchor,material,axes,longitudinal);
    }
    // A cloven hoof has solid toe walls, a flat sole, a tapered
    // coronet and a visible central cleft. Fit both mirrored toes
    // to the existing foot anchor rather than attaching two balls.
    static Sculpt makeBoarToe(bool full,bool right){
        constexpr unsigned sectors=6;
        constexpr std::array<std::array<float,2>,sectors> outline{{
            {.005f,-.034f},{.038f,-.045f},{.061f,-.003f},
            {.057f,.074f},{.030f,.106f},{.005f,.085f}
        }};
        struct HoofRing{float y,width,depth,taper,tilt;Color paint;};
        constexpr std::array<HoofRing,3> rings{{
            {-.09f,.90f,.92f,.020f,0.f,{43,35,28,255}},
            {-.072f,1.f,1.f,.020f,0.f,{49,39,31,255}},
            {.045f,.70f,.61f,-.016f,.016f,{67,52,41,255}}
        }};
        Sculpt out;
        const unsigned rows=full?3u:2u;
        const auto position=[&](unsigned row,unsigned j){
            const auto& r=rings[row==0?0:row+3-rows];
            const auto p=outline[j];
            const float x=.030f+(p[0]-.030f)*r.width;
            const float z=r.taper+(p[1]-.020f)*r.depth;
            return Vec3{right?x:-x,r.y-r.tilt*(p[1]-.020f)/.086f,z};
        };
        const auto add=[&](Vec3 p,Color color){
            out.v.push_back({p,{0,0,0},color,{std::clamp((std::abs(p.x)-.004f)/.058f,0.f,1.f),
                std::clamp((p.z+.046f)/.152f,0.f,1.f)}});
        };
        for(unsigned row=0;row<rows;++row)for(unsigned j=0;j<sectors;++j)
            add(position(row,j),rings[row==0?0:row+3-rows].paint);
        // Duplicate the cap boundary for a crisp flat sole and coronet
        // normal while keeping the geometric boundary welded exactly.
        for(unsigned end:{0u,rows-1})for(unsigned j=0;j<sectors;++j)
            add(position(end,j),end==0?Color{35,29,24,255}:rings.back().paint);
        const auto face=[&](unsigned a,unsigned b,unsigned c){
            if(!right)std::swap(b,c);
            out.f.push_back({a,b,c});
            const auto n=cross(out.v[c].p-out.v[a].p,out.v[b].p-out.v[a].p);
            for(unsigned i:{a,b,c})out.v[i].n=out.v[i].n+n;
        };
        for(unsigned row=0;row+1<rows;++row)for(unsigned j=0;j<sectors;++j){
            const unsigned a=row*sectors+j,b=row*sectors+(j+1)%sectors;
            face(a,b,a+sectors);face(b,b+sectors,a+sectors);
        }
        const unsigned bottom=rows*sectors,top=bottom+sectors;
        for(unsigned j=1;j+1<sectors;++j){
            face(bottom,bottom+j+1,bottom+j);
            face(top,top+j,top+j+1);
        }
        for(auto& v:out.v)v.n=norm(v.n);
        return out;
    }
    void boarHoof(Vec3 foot){
        static const std::array<Sculpt,4> toes{{makeBoarToe(false,false),makeBoarToe(false,true),
            makeBoarToe(true,false),makeBoarToe(true,true)}};
        const unsigned first=detailed?2u:0u;
        sculpt(toes[first],foot,Surface::Leather);
        sculpt(toes[first+1],foot,Surface::Leather);
    }
    void boarBodyProfile(Vec3 center,Color fur,Surface coat,bool natural){
        const Basis forward{{1,0,0},{0,0,1},{0,-1,0}};
        profile(center,forward,fur,coat,{{-.83f,0,0,.05f},{-.74f,.24f,.26f,.04f},
            {-.49f,.33f,.34f,.02f},{-.10f,.36f,.36f,-.01f},{.29f,.39f,.43f,-.065f},
            {.52f,.32f,.39f,-.025f},{.64f,.24f,.28f,.055f},{.75f,0,0,.09f}},natural);
    }
    // One canonical body contour, with precomputed normals and an authored
    // intrinsic coat. Ochre guard hair on the flanks, dark dorsal saddle
    // and cooler underfur follow the torso rather than the sun or view.
    // Bake only local mesh attributes; the pose and existing light map
    // are unchanged. Keep the original collapsed poles and UV seam.
    static Sculpt makeBoarBody(bool full,bool large){
        const Color fur=large?Color{111,72,59,255}:Color{85,72,57,255};
        aincrad_render::IndexedMesh local;
        ModelBuilder builder(local,{0,0},0.f,1.f,full);
        builder.boarBodyProfile({0,0,0},fur,Surface::Fur,true);
        const unsigned sectors=full?10u:6u,stride=sectors+1;
        const auto& circle=aincrad_render::profileCircle(sectors);
        constexpr std::array<float,8> flankWeight{{0.f,.22f,.70f,1.f,.80f,.36f,.08f,0.f}};
        Sculpt shape;shape.v.reserve(local.vertices.size());shape.f.reserve(local.indices.size()/3);
        const auto channel=[](float x){return Uint8(std::lround(std::clamp(x,0.f,255.f)));};
        for(unsigned i=0;i<local.vertices.size();++i){
            const auto& v=local.vertices[i];
            const unsigned row=i/stride,j=i%stride;
            const auto& c=circle[j];
            const bool pole=row==0||row==7;
            const float top=pole?0.f:std::max(0.f,-c.sine);
            const float under=pole?0.f:std::max(0.f,c.sine);
            const float flank=pole?0.f:c.cosine*c.cosine*flankWeight[row];
            const float saddle=.075f*top*top*flankWeight[row];
            const float belly=.07f*under*under*flankWeight[row];
            const float base=pole?.85f:c.coatFactor;
            const Color paint{channel(fur.r*(base+.23f*flank-saddle+belly*.42f)),
                channel(fur.g*(base+.16f*flank-saddle+belly*.78f)),
                channel(fur.b*(base+.085f*flank-saddle*.55f+belly)),255};
            shape.v.push_back({{v.x,v.y,v.z},{v.nx,v.ny,v.nz},paint,{v.u*.5f,v.v*.5f}});
        }
        for(std::size_t i=0;i<local.indices.size();i+=3)
            shape.f.push_back({local.indices[i],local.indices[i+1],local.indices[i+2]});
        return shape;
    }
    void boarBody(float bob,Color fur,Surface coat,bool natural,bool large,bool authored){
        if(!natural||!authored){boarBodyProfile({0,.60f+bob,0},fur,coat,natural);return;}
        static const std::array<Sculpt,4> bodies{{makeBoarBody(false,false),makeBoarBody(false,true),
            makeBoarBody(true,false),makeBoarBody(true,true)}};
        sculpt(bodies[(detailed?2u:0u)+(large?1u:0u)],{0,.60f+bob,0},coat);
    }
    // Keep one source of the exact head profile used by both the actor
    // and the once-generated conforming eye patches.
    void boarHead(float bob,Color fur,Surface coat,bool natural){
        const Basis forward{{1,0,0},{0,0,1},{0,-1,0}};
        profile({0,.62f+bob,0},forward,shade(fur,.91f),coat,{{.33f,0,0,-.09f},{.48f,.27f,.30f,-.02f},
            {.65f,.265f,.282f,.01f},{.82f,.185f,.212f,.08f},{1.02f,.128f,.133f,.14f},
            {1.15f,.134f,.107f,.16f},{1.18f,0,0,.16f}},natural);
    }
    // One closed longitudinal contour replaces the overlapping torso
    // and head caps. Keep the authored rump/shoulder rings and the exact
    // muzzle/cheek cross sections. The old head's center was .62 m,
    // translated here to the shared .60 m torso frame.
    static Sculpt makeBoarContour(bool full,bool large){
        const Color fur=large?Color{111,72,59,255}:Color{85,72,57,255};
        aincrad_render::IndexedMesh local;
        ModelBuilder builder(local,{0,0},0.f,1.f,full);
        const Basis forward{{1,0,0},{0,0,1},{0,-1,0}};
        builder.profile({0,0,0},forward,fur,Surface::Fur,
            {{-.83f,0,0,.05f},{-.74f,.24f,.26f,.04f},{-.49f,.33f,.34f,.02f},
             {-.10f,.36f,.36f,-.01f},{.29f,.39f,.43f,-.065f},
             {.48f,.27f,.30f,-.04f},{.65f,.265f,.282f,-.01f},
             {.82f,.185f,.212f,.06f},{1.02f,.128f,.133f,.12f},
             {1.15f,.134f,.107f,.14f},{1.18f,0,0,.14f}},true);
        const unsigned sectors=full?10u:6u,stride=sectors+1;
        const auto& circle=aincrad_render::profileCircle(sectors);
        constexpr std::array<float,11> flankWeight{{0.f,.22f,.70f,1.f,.80f,.12f,0.f,0.f,0.f,0.f,0.f}};
        Sculpt shape;shape.v.reserve(local.vertices.size());shape.f.reserve(local.indices.size()/3);
        const auto channel=[](float x){return Uint8(std::lround(std::clamp(x,0.f,255.f)));};
        for(unsigned i=0;i<local.vertices.size();++i){
            const auto& v=local.vertices[i];
            const unsigned row=i/stride,j=i%stride;
            const auto& c=circle[j];const bool pole=row==0||row==10;
            const float top=pole?0.f:std::max(0.f,-c.sine),under=pole?0.f:std::max(0.f,c.sine);
            const float flank=pole?0.f:c.cosine*c.cosine*flankWeight[row];
            const float saddle=.075f*top*top*flankWeight[row],belly=.07f*under*under*flankWeight[row];
            const float base=pole?.85f:c.coatFactor;
            const float headTint=row<5?1.f:row==5?.955f:.91f;
            const Color paint{channel(fur.r*headTint*(base+.23f*flank-saddle+belly*.42f)),
                channel(fur.g*headTint*(base+.16f*flank-saddle+belly*.78f)),
                channel(fur.b*headTint*(base+.085f*flank-saddle*.55f+belly)),255};
            shape.v.push_back({{v.x,v.y,v.z},{v.nx,v.ny,v.nz},paint,{v.u*.5f,v.v*.5f}});
        }
        for(std::size_t i=0;i<local.indices.size();i+=3)
            shape.f.push_back({local.indices[i],local.indices[i+1],local.indices[i+2]});
        return shape;
    }
    void boarContour(float bob,bool large){
        static const std::array<Sculpt,4> variants{{makeBoarContour(false,false),makeBoarContour(false,true),
            makeBoarContour(true,false),makeBoarContour(true,true)}};
        sculpt(variants[(detailed?2u:0u)+(large?1u:0u)],{0,.60f+bob,0},Surface::Fur);
    }
    static aincrad_render::IndexedMesh boarHeadMesh(bool full){
        // Actual connected contour used for cheek/eyelid intersections.
        aincrad_render::IndexedMesh contour;
        ModelBuilder builder(contour,{0,0},0.f,1.f,full);
        builder.boarContour(0.f,false);
        return contour;
    }
    // Outer intersection of a side-facing ray with the actual head
    // triangles, not the continuous ellipse approximated by that mesh.
    static std::optional<float> boarSideX(const aincrad_render::IndexedMesh& head,float y,float z,float side){
        float outer=-std::numeric_limits<float>::infinity();
        for(std::size_t i=0;i<head.indices.size();i+=3){
            const auto& a=head.vertices[head.indices[i]];
            const auto& b=head.vertices[head.indices[i+1]];
            const auto& c=head.vertices[head.indices[i+2]];
            const float by=b.y-a.y,bz=b.z-a.z,cy=c.y-a.y,cz=c.z-a.z;
            const float det=by*cz-bz*cy;
            if(std::abs(det)<1e-9f)continue;
            const float u=((y-a.y)*cz-(z-a.z)*cy)/det;
            const float v=(by*(z-a.z)-bz*(y-a.y))/det;
            if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
            outer=std::max(outer,side*(a.x+(b.x-a.x)*u+(c.x-a.x)*v));
        }
        if(!std::isfinite(outer)||outer<=0.f)return std::nullopt;
        return outer;
    }
    // Almond-shaped lids, dark rim, warm iris and small pupil form a
    // single patch. Its outer edge is embedded in the actual cheek;
    // the pupil is only slightly convex. No detached eyeball or brow.
    static Sculpt makeBoarEye(bool full,bool right){
        const auto head=boarHeadMesh(full);
        const float side=right?1.f:-1.f;
        const unsigned sectors=full?8u:6u;
        constexpr float cy=.730f,cz=.725f;
        struct EyeRing{float y,z,offset;Color color;};
        constexpr std::array<EyeRing,4> rings{{
            {.028f,.042f,-.003f,{72,53,40,255}},
            {.017f,.030f,.007f,{50,34,25,255}},
            {.011f,.017f,.012f,{126,83,36,255}},
            {.006f,.008f,.014f,{25,17,12,255}}
        }};
        Sculpt out;
        const auto add=[&](float y,float z,float offset,Color color){
            const auto hit=boarSideX(head,y,z,side);
            if(!hit)return false;
            const auto uv=std::array<float,2>{std::clamp(.5f+(z-cz)/.084f,0.f,1.f),
                std::clamp(.5f+(y-cy)/.056f,0.f,1.f)};
            out.v.push_back({{side*(*hit+offset),y,z},{0,0,0},color,uv});
            return true;
        };
        for(const auto& ring:rings)for(unsigned j=0;j<sectors;++j){
            const float t=aincrad_render::poseTau*float(j)/float(sectors);
            const float co=std::cos(t),si=std::sin(t);
            const float z=cz+ring.z*co,y=cy+ring.y*si-.10f*(z-cz);
            if(!add(y,z,ring.offset,ring.color))return {};
        }
        if(!add(cy,cz,.015f,{19,13,9,255}))return {};
        const auto face=[&](unsigned a,unsigned b,unsigned c){
            if(!right)std::swap(b,c);
            out.f.push_back({a,b,c});
            const auto n=cross(out.v[c].p-out.v[a].p,out.v[b].p-out.v[a].p);
            for(unsigned i:{a,b,c})out.v[i].n=out.v[i].n+n;
        };
        for(unsigned row=0;row+1<rings.size();++row)for(unsigned j=0;j<sectors;++j){
            const unsigned a=row*sectors+j,b=row*sectors+(j+1)%sectors;
            face(a,b,a+sectors);face(b,b+sectors,a+sectors);
        }
        for(unsigned j=0;j<sectors;++j)face(3*sectors+j,3*sectors+(j+1)%sectors,4*sectors);
        for(auto& v:out.v)v.n=norm(v.n);
        return out;
    }
    void boarEye(float bob,bool right){
        static const std::array<Sculpt,4> eyes{{makeBoarEye(false,false),makeBoarEye(false,true),
            makeBoarEye(true,false),makeBoarEye(true,true)}};
        sculpt(eyes[(detailed?2u:0u)+(right?1u:0u)],{0,bob,0},Surface::Leather);
    }
    // Closed, cupped wild-boar pinna. An irregular pointed perimeter,
    // recessed inner bowl and convex rear replace the tapered capsule
    // and disconnected triangle. The front is pigmented at the recess,
    // not darkened by a baked directional light. Both sides are sculpted
    // once in the head's existing local coordinate frame.
    static Sculpt makeBoarEar(bool right){
        constexpr unsigned sectors=8;
        constexpr std::array<Vec3,sectors> outline{{
            {.182f,.840f,.512f},{.238f,.842f,.545f},
            {.306f,.903f,.497f},{.353f,1.020f,.416f},
            {.343f,1.094f,.374f},{.280f,1.062f,.408f},
            {.244f,.997f,.458f},{.195f,.913f,.518f}
        }};
        const Vec3 center{.265f,.961f,.473f};
        Sculpt out;
        const auto add=[&](Vec3 p,Color paint){
            const std::array<float,2> uv{(p.x-.18f)/.18f,(p.y-.84f)/.255f};
            if(!right)p.x=-p.x;
            out.v.push_back({p,{0,0,0},paint,uv});
        };
        for(unsigned j=0;j<sectors;++j)
            add(outline[j],shade({60,45,36,255},j<2?.84f:1.f));
        for(unsigned j=0;j<sectors;++j){
            auto p=center+(outline[j]-center)*.53f;
            p.z-=.010f;
            add(p,shade({105,76,61,255},j<2?.80f:1.f));
        }
        add(center+Vec3{0,0,-.022f},{69,49,40,255});
        // A welded silhouette with independent normals on its front
        // and rear lips prevents the thin rim cancelling either normal.
        for(unsigned j=0;j<sectors;++j)add(outline[j],out.v[j].color);
        add(center+Vec3{0,0,-.064f},{45,37,30,255});
        const auto face=[&](unsigned a,unsigned b,unsigned c){
            if(!right)std::swap(b,c);
            out.f.push_back({a,b,c});
            const auto normal=cross(out.v[c].p-out.v[a].p,out.v[b].p-out.v[a].p);
            for(unsigned i:{a,b,c})out.v[i].n=out.v[i].n+normal;
        };
        for(unsigned j=0;j<sectors;++j){
            const unsigned k=(j+1)%sectors;
            face(j,sectors+j,k);
            face(k,sectors+j,sectors+k);
            face(sectors+j,2*sectors,sectors+k);
            face(2*sectors+1+k,3*sectors+1,2*sectors+1+j);
        }
        for(auto& v:out.v)v.n=norm(v.n);
        return out;
    }
    void boarEar(float bob,bool right,Surface coat){
        static const auto left=makeBoarEar(false),r=makeBoarEar(true);
        sculpt(right?r:left,{0,bob,0},coat);
    }
    // Sculpt the mobile snout pad as one welded surface, rather than
    // an ellipsoid with dark raised nostril ellipsoids. The two recessed
    // six-sided bowls share an elevated central septum. Closed side and
    // back faces blend into the existing muzzle, and the darker inner
    // pigment follows the actual recess instead of floating above it.
    static Sculpt makeBoarSnout(){
        constexpr std::array<Vec3,6> outline{{
            {0,.556f,1.161f},{.105f,.527f,1.176f},
            {.145f,.457f,1.164f},{.104f,.392f,1.174f},
            {0,.366f,1.162f},{0,.463f,1.197f}
        }};
        constexpr std::array<float,6> rimDepth{{1.194f,1.194f,1.189f,1.186f,1.188f,1.194f}};
        const Vec3 center{.063f,.485f,1.193f};
        Sculpt out;
        const auto add=[&](Vec3 p,Color paint){
            // The septum and rear poles are welded across both halves.
            for(unsigned i=0;i<out.v.size();++i){
                const auto q=out.v[i].p;
                if(p.x==q.x&&p.y==q.y&&p.z==q.z)return i;
            }
            const auto i=unsigned(out.v.size());
            out.v.push_back({p,{0,0,0},paint,{std::clamp((p.x+.145f)/.29f,0.f,1.f),std::clamp((p.y-.366f)/.190f,0.f,1.f)}});
            return i;
        };
        for(float side:{1.f,-1.f}){
            std::array<unsigned,6> faceRim{},socket{};
            std::array<unsigned,5> back{};
            for(unsigned j=0;j<outline.size();++j){
                const auto p=outline[j];
                faceRim[j]=add({side*p.x,p.y,p.z},{113,89,77,255});
                const Vec3 v{side*(center.x+(p.x-center.x)*.32f),
                    center.y+(p.y-center.y)*.23f,rimDepth[j]};
                socket[j]=add(v,{87,64,54,255});
            }
            const unsigned floor=add({side*center.x,center.y,center.z-.023f},{36,26,22,255});
            for(unsigned j=0;j<back.size();++j){
                const auto p=outline[j];
                back[j]=add({side*p.x*.82f,.46f+(p.y-.46f)*.82f,1.116f},{88,67,55,255});
            }
            const unsigned cap=add({0,.46f,1.104f},{86,65,54,255});
            const auto face=[&](unsigned a,unsigned b,unsigned c){
                if(side<0)std::swap(b,c);
                out.f.push_back({a,b,c});
                const auto normal=cross(out.v[c].p-out.v[a].p,out.v[b].p-out.v[a].p);
                for(unsigned i:{a,b,c})out.v[i].n=out.v[i].n+normal;
            };
            for(unsigned j=0;j<outline.size();++j){
                const unsigned k=(j+1)%outline.size();
                face(faceRim[j],faceRim[k],socket[j]);
                face(faceRim[k],socket[k],socket[j]);
                face(socket[j],socket[k],floor);
            }
            // Only the outer four edges of either half border the side;
            // the remaining two are the shared frontal septum.
            for(unsigned j=0;j+1<back.size();++j){
                const unsigned k=j+1;
                face(faceRim[k],faceRim[j],back[j]);
                face(back[j],back[k],faceRim[k]);
                face(back[k],back[j],cap);
            }
        }
        for(auto& v:out.v)v.n=norm(v.n);
        return out;
    }
    void boarSnout(float bob){
        static const auto shape=makeBoarSnout();
        sculpt(shape,{0,bob,0},Surface::Leather);
    }
    // Original folded padded under-jacket. Its raised neckline has an
    // inward-facing rolled hem rather than a solid disc intersecting the
    // head. Lower rings tuck inside the existing armor and belt.
    static Sculpt makePaddedJacket(Color cloth){
        constexpr unsigned sectors=10,rows=6;
        struct ClothRing{float y,x,z,offset,fold,dip;float tint;};
        constexpr std::array<ClothRing,rows> rings{{
            {.985f,.171f,.119f,0.f,0.f,0.f,.90f},
            {1.19f,.193f,.134f,.005f,.004f,.87f,.94f},
            {1.400f,.234f,.130f,0.f,.003f,1.f,1.f},
            {1.482f,.112f,.104f,-.021f,.005f,.16f,.93f},
            {1.549f,.099f,.098f,-.023f,.003f,.98f,1.14f},
            {1.544f,.075f,.080f,-.024f,.002f,.98f,.82f}
        }};
        const auto position=[&](unsigned row,unsigned j){
            const auto& r=rings[row];
            const float a=aincrad_render::poseTau*float(j%sectors)/sectors;
            const float co=std::cos(a),si=std::sin(a);
            const float fold=r.fold*std::cos(5.f*a+.4f*float(row));
            return Vec3{(r.x+fold)*co,r.y-r.dip*.021f*si,
                r.offset+(r.z+fold)*si};
        };
        Sculpt out;
        for(unsigned row=0;row<rows;row++)for(unsigned j=0;j<=sectors;j++){
            const auto p=position(row,j);
            const auto tangent=position(row,j+1)-position(row,j+sectors-1);
            const auto lo=row?norm(p-position(row-1,j)):norm(position(row+1,j)-p);
            const auto hi=row+1<rows?norm(position(row+1,j)-p):lo;
            const auto n=norm(cross(lo+hi,tangent));
            const float a=aincrad_render::poseTau*float(j%sectors)/sectors;
            const float tint=rings[row].tint*(1.f+.055f*std::cos(5.f*a+.4f*float(row)));
            out.v.push_back({p,n,shade(cloth,tint),{float(j)/sectors,(rings[row].y-rings.front().y)/(rings[4].y-rings.front().y)}});
        }
        for(unsigned row=0;row+1<rows;row++)for(unsigned j=0;j<sectors;j++){
            const unsigned a=row*(sectors+1)+j,b=a+1,d=a+sectors+1,c=d+1;
            out.f.push_back({a,b,c});out.f.push_back({a,c,d});
        }
        return out;
    }
    void paddedJacket(float bob,bool alive,Surface woven){
        static const auto living=makePaddedJacket({54,73,83,255});
        static const auto fallen=makePaddedJacket({101,101,103,255});
        sculpt(alive?living:fallen,{0,bob,0},woven);
    }
    // Original shoes. The perimeter describes an actual rounded toe,
    // narrow heel and broad ball, rather than an elongated ellipse.
    // A flat sole, bevel, vamp and ankle opening fit the gait's existing
    // boot-clearance envelope; only the pose frame changes in motion.
    static Sculpt makeBoot(bool pigment=true){
        Sculpt mesh;
        constexpr unsigned sectors=12,rows=4;
        constexpr std::array<std::array<float,2>,sectors> outline{{
            {.074f,.025f},{.084f,.105f},{.056f,.182f},{0,.202f},
            {-.056f,.182f},{-.084f,.105f},{-.074f,.025f},{-.064f,-.045f},
            {-.039f,-.078f},{0,-.088f},{.039f,-.078f},{.064f,-.045f}
        }};
        const auto position=[&](unsigned row,unsigned j){
            const auto k=j%sectors;const auto a=outline[k];
            if(row==3){
                const float t=aincrad_render::poseTau*float(k)/sectors;
                return Vec3{.058f*std::cos(t),.105f,.063f*std::sin(t)};
            }
            const float ratio=row==0?.96f:row==1?1.f:.96f;
            const float toe=std::max(0.f,a[1]/.202f);
            const float y=row==0?-.099f:row==1?-.076f:-.021f-.014f*toe;
            return Vec3{a[0]*ratio,y,a[1]*ratio};
        };
        for(unsigned row=0;row<rows;row++)for(unsigned j=0;j<=sectors;j++){
            const auto p=position(row,j);
            const auto tangent=position(row,j+1)-position(row,j+sectors-1);
            const auto lo=row?norm(p-position(row-1,j)):norm(position(row+1,j)-p);
            const auto hi=row+1<rows?norm(position(row+1,j)-p):lo;
            const Vec3 n=norm(cross(lo+hi,tangent));
            Color c=row==0?Color{43,33,25,255}:row==1?Color{68,47,31,255}:
                row==2?shade(Color{112,75,47,255},1.f-.14f*std::clamp(p.z/.202f,0.f,1.f)):Color{89,57,36,255};
            if(pigment){const auto rgb=aincrad_render::armor_palette::boot({c.r,c.g,c.b},row,p.x,p.z);c={rgb[0],rgb[1],rgb[2],c.a};}
            mesh.v.push_back({p,n,c,{float(j)/sectors,(p.y+.099f)/.204f}});
        }
        for(unsigned row=0;row+1<rows;row++)for(unsigned j=0;j<sectors;j++){
            const unsigned a=row*(sectors+1)+j,b=a+1,d=a+sectors+1,c=d+1;
            mesh.f.push_back({a,b,c});mesh.f.push_back({a,c,d});
        }
        // Separate downward normals make the sole a true flat surface.
        const auto base=static_cast<unsigned>(mesh.v.size());
        for(unsigned j=0;j<sectors;j++){
            const auto p=position(0,j);
            mesh.v.push_back({p,{0,-1,0},{40,30,23,255},{.5f+p.x/.18f,(p.z+.10f)/.31f}});
        }
        mesh.v.push_back({{0,-.099f,.05f},{0,-1,0},{40,30,23,255},{.5f,.15f/.31f}});
        for(unsigned j=0;j<sectors;j++)mesh.f.push_back({base+sectors,base+(j+1)%sectors,base+j});
        return mesh;
    }
    struct GreaveSculpt{Sculpt hide,plate;};
    static GreaveSculpt makeGreave(bool pigment=true){
        constexpr unsigned sectors=12,rows=4;
        struct ShinRing{float y,x,z,offset,keel;};
        constexpr std::array<ShinRing,rows> rings{{
            {.018f,.060f,.065f,0,.004f},{.108f,.066f,.071f,-.005f,.018f},
            {.303f,.080f,.087f,-.010f,.026f},{.443f,.074f,.076f,-.003f,.008f}
        }};
        std::array<SculptVertex,rows*(sectors+1)> samples{};
        const auto position=[&](unsigned row,unsigned j){
            const auto& r=rings[row];const unsigned k=j%sectors;
            const float base=aincrad_render::poseTau*float(k)/sectors;
            // Narrow the plate at the ankle, flare it over the calf,
            // and roll a small raised seam into the shared shell edge.
            constexpr std::array<float,rows> taper{.18f,.12f,.04f,.03f};
            constexpr std::array<float,rows> dip{.009f,.004f,0.f,-.014f};
            const float a=base+taper[row]*std::cos(base)*std::max(0.f,std::sin(base));
            const float co=std::cos(a),si=std::sin(a),front=std::max(0.f,si),f2=front*front;
            const float lip=k==1||k==5?.005f:0.f;
            return Vec3{(r.x+lip)*co,r.y+dip[row]*f2*f2,r.offset+(r.z+lip)*si+r.keel*f2*f2*f2};
        };
        for(unsigned row=0;row<rows;row++)for(unsigned j=0;j<=sectors;j++){
            const auto p=position(row,j);
            const auto tangent=position(row,j+1)-position(row,j+sectors-1);
            const auto vertical=position(std::min(row+1,rows-1),j)-position(row?row-1:0,j);
            samples[row*(sectors+1)+j]={p,norm(cross(vertical,tangent)),{88,56,36,255},
                {float(j)/sectors,(p.y-rings.front().y)/(rings.back().y-rings.front().y)}};
        }
        GreaveSculpt result;
        // Single shell split into leather backing and a keelled steel
        // front. Both share the exact perimeter vertices/normals at the
        // material seams, so there is no coincident overlapping layer.
        for(unsigned part=0;part<2;part++){
            auto& out=part?result.plate:result.hide;
            std::array<int,rows*(sectors+1)> ids{};ids.fill(-1);
            const auto index=[&](unsigned k){
                if(ids[k]<0){
                    auto v=samples[k];
                    if(part){
                        const auto col=k%(sectors+1),row=k/(sectors+1);
                        v.color=col==1||col==5||row==0||row==rows-1?Color{146,156,156,255}:col==3?Color{132,143,146,255}:Color{106,118,122,255};
                    }else if(k/(sectors+1)==0||k/(sectors+1)==rows-1)v.color={61,40,27,255};
                    if(pigment){const auto rgb=aincrad_render::armor_palette::greave({v.color.r,v.color.g,v.color.b},k/(sectors+1),k%(sectors+1),part!=0);
                        v.color={rgb[0],rgb[1],rgb[2],v.color.a};}
                    ids[k]=int(out.v.size());out.v.push_back(v);
                }
                return unsigned(ids[k]);
            };
            for(unsigned row=0;row+1<rows;row++)for(unsigned j=0;j<sectors;j++){
                if(bool(part)!=(j>=1&&j<5))continue;
                const auto a=index(row*(sectors+1)+j),b=index(row*(sectors+1)+j+1),
                    c=index((row+1)*(sectors+1)+j+1),d=index((row+1)*(sectors+1)+j);
                out.f.push_back({a,b,c});out.f.push_back({a,c,d});
            }
        }
        return result;
    }
    static Sculpt makeKneeGuard(){
        Sculpt mesh;
        constexpr std::array<std::array<float,2>,8> shape{{
            {0,.083f},{.059f,.061f},{.079f,.012f},{.064f,-.052f},
            {0,-.090f},{-.064f,-.052f},{-.079f,.012f},{-.059f,.061f}
        }};
        for(unsigned ring=0;ring<2;ring++)for(const auto q:shape){
            const float r=ring?.70f:1.f,z=ring?.097f:.051f;
            const Vec3 n=norm(Vec3{q[0]*6.f,q[1]*6.f,ring?1.6f:.62f});
            mesh.v.push_back({{q[0]*r,q[1]*r,z},n,
                ring?Color{112,124,130,255}:Color{158,166,163,255},
                {.5f+q[0]*r/.18f,.5f+q[1]*r/.19f}});
        }
        mesh.v.push_back({{0,0,.122f},{0,0,1},{123,137,141,255},{.5f,.5f}});
        const auto face=[&](unsigned a,unsigned b,unsigned c){
            const auto& v=mesh.v;
            if(dot(cross(v[c].p-v[a].p,v[b].p-v[a].p),v[a].n+v[b].n+v[c].n)<0.f)std::swap(b,c);
            mesh.f.push_back({a,b,c});
        };
        for(unsigned k=0;k<8;k++){
            const unsigned next=(k+1)%8;
            face(k,next,8+next);face(k,8+next,8+k);face(8+k,8+next,16);
        }
        return mesh;
    }
    void fittedBootAndGreave(Vec3 knee,Vec3 foot,Basis bootBasis,Surface hide,Surface metal){
        static const auto boot=makeBoot(authoredArmorPigment),guard=makeKneeGuard();
        static const auto greave=makeGreave(authoredArmorPigment);
        const float length=std::sqrt(dot(knee-foot,knee-foot));
        if(length<.001f)return;
        const auto shinBasis=limbBasis(foot,knee);
        const float longitudinal=length/aincrad_render::shinLength;
        sculptInFrame(greave.hide,foot,shinBasis,longitudinal,hide);
        sculptInFrame(greave.plate,foot,shinBasis,longitudinal,metal);
        sculptInFrame(guard,knee,shinBasis,1.f,metal);
        sculptInFrame(boot,foot,bootBasis,1.f,hide);
    }
    // Original open-sided shoulder cap and two overlapping lames.
    // Unlike the old closed profile balls, each layer covers the
    // outside/front/back of the sleeve without enclosing the armpit.
    // The arm's own basis is the only per-pose transform.
    static Sculpt makePauldron(bool right){
        Sculpt mesh;
        constexpr unsigned count=9;
        const float side=right?-1.f:1.f; // limbBasis points x inward on the right
        struct PlateRing{float y,x,z,drop;Color color;};
        constexpr std::array<PlateRing,5> cap{{
            {-.072f,.040f,.046f,0.f,{112,122,125,255}},
            {-.046f,.083f,.096f,.005f,{124,136,139,255}},
            {-.005f,.116f,.133f,.009f,{128,139,142,255}},
            {.058f,.121f,.137f,.015f,{111,123,127,255}},
            {.071f,.114f,.130f,.015f,{151,161,160,255}}
        }};
        constexpr std::array<PlateRing,3> lame1{{
            {.059f,.107f,.119f,.013f,{88,100,104,255}},
            {.108f,.116f,.128f,.016f,{113,125,129,255}},
            {.119f,.109f,.121f,.016f,{146,156,156,255}}
        }};
        constexpr std::array<PlateRing,3> lame2{{
            {.108f,.102f,.116f,.014f,{85,98,103,255}},
            {.152f,.111f,.123f,.017f,{109,120,124,255}},
            {.163f,.105f,.117f,.017f,{143,151,153,255}}
        }};
        const auto face=[&](unsigned a,unsigned b,unsigned c){
            const auto& va=mesh.v[a];const auto& vb=mesh.v[b];const auto& vc=mesh.v[c];
            if(dot(cross(vc.p-va.p,vb.p-va.p),va.n+vb.n+vc.n)<0.f)std::swap(b,c);
            mesh.f.push_back({a,b,c});
        };
        const auto shell=[&](const auto& rows,float cut){
            const auto base=static_cast<unsigned>(mesh.v.size());
            const auto n=static_cast<unsigned>(rows.size());
            const auto angle=[&](unsigned j){return (2.f*float(j)/(count-1)-1.f)*cut;};
            const auto position=[&](unsigned row,unsigned j){
                const auto a=angle(j);const auto& r=rows[row];const float si=std::sin(a),co=std::cos(a);
                return Vec3{side*r.x*co,r.y+r.drop*si*si,r.z*si};
            };
            for(unsigned row=0;row<n;row++)for(unsigned j=0;j<count;j++){
                const auto p=position(row,j);
                const auto tangent=position(row,std::min(j+1,count-1))-position(row,j?j-1:0);
                const auto vertical=position(std::min(row+1,n-1),j)-position(row?row-1:0,j);
                auto normal=norm(cross(vertical,tangent));
                if(dot(normal,Vec3{p.x,0,p.z})<0.f)normal=normal*-1.f;
                auto color=rows[row].color;
                // Rolled rim and side trim use restrained metal tint;
                // all material lighting comes from the existing shader.
                if(j==0||j==count-1)color=shade(color,1.11f);
                mesh.v.push_back({p,normal,color,{float(j)/(count-1),float(row)/(n-1)}});
            }
            for(unsigned row=0;row+1<n;row++)for(unsigned j=0;j+1<count;j++){
                const unsigned a=base+row*count+j,b=a+1,d=a+count,c=d+1;
                face(a,b,c);face(a,c,d);
            }
        };
        shell(cap,1.93f);
        // Close the narrow dome crown; the interior armpit edge
        // purposely remains open, covered by the fabric sleeve.
        const auto crown=static_cast<unsigned>(mesh.v.size());
        mesh.v.push_back({{0,-.086f,0},{0,-1,0},{122,134,137,255},{.5f,0}});
        for(unsigned j=0;j+1<count;j++)face(crown,j,j+1);
        shell(lame1,1.84f);shell(lame2,1.76f);
        return mesh;
    }
    static float pauldronScale(float length){
        if(!std::isfinite(length)||length<.001f)return 0.f;
        // The articulated upper arm is exactly the authored length.
        // Scale just the longitudinal axis for shorter legacy strike
        // poses so the lower lame cannot extend across the elbow.
        constexpr float reference=aincrad_render::upperArmLength;
        return std::abs(length-reference)<.0001f?1.f:length/reference;
    }
    void fittedPauldron(Vec3 shoulder,Vec3 elbow,bool right,Surface metal){
        static const auto left=makePauldron(false),rightPlate=makePauldron(true);
        const float scale=pauldronScale(std::sqrt(dot(elbow-shoulder,elbow-shoulder)));
        if(scale>0.f)sculptInFrame(right?rightPlate:left,shoulder,limbBasis(shoulder,elbow),scale,metal);
    }
    // Original articulated forearm bracer: leather under-sleeve and
    // a shallow keeled outer steel shell share one surface. Raised
    // rims and a tapered wrist replace two intersecting profile balls.
    struct VambraceSculpt{Sculpt hide,plate;};
    static VambraceSculpt makeVambrace(bool right){
        constexpr unsigned sectors=8,rows=7;
        constexpr float length=aincrad_render::forearmLength;
        struct BracerRing{float t,x,z,keel;};
        constexpr std::array<BracerRing,rows> rings{{
            {.035f,.050f,.052f,0.f},{.15f,.071f,.073f,.004f},
            {.22f,.076f,.076f,.006f},{.48f,.065f,.070f,.014f},
            {.76f,.055f,.058f,.008f},{.84f,.052f,.054f,.004f},
            {.96f,.041f,.043f,0.f}
        }};
        const float side=right?-1.f:1.f;
        const auto mirror=[&](Vec3 p){p.x*=side;return p;};
        const auto position=[&](unsigned row,unsigned j){
            const auto& r=rings[row];
            const float a=aincrad_render::poseTau*float(j%sectors)/sectors;
            const float c=std::cos(a),sn=std::sin(a),outer=std::max(0.f,c);
            // Broad flanks and a subtle raised center spine. The lower
            // wrist cuff is narrow and clears the existing glove grip.
            const float lip=(row==2||row==5)?.003f:0.f;
            return Vec3{r.x*c+(r.keel+lip)*outer*outer*outer,
                length*(r.t+(row==1?.025f:row==5?-.018f:0.f)*sn*sn),
                (r.z+lip*outer)*sn};
        };
        constexpr unsigned bottom=rows*(sectors+1),top=bottom+1;
        std::array<SculptVertex,top+1> samples{};
        for(unsigned row=0;row<rows;row++)for(unsigned j=0;j<=sectors;j++){
            const auto p=position(row,j);
            const auto tangent=position(row,j+1)-position(row,j+sectors-1);
            const auto lo=row?position(row-1,j):Vec3{0,-.09f*length,0};
            const auto hi=row+1<rows?position(row+1,j):Vec3{0,1.04f*length,0};
            const auto n=norm(cross(hi-lo,tangent));
            const Color color=row==0||row==rows-1?Color{66,44,30,255}:Color{104,72,46,255};
            samples[row*(sectors+1)+j]={mirror(p),mirror(n),color,{float(j)/sectors,(p.y/length+.09f)/1.13f}};
        }
        samples[bottom]={mirror({0,-.09f*length,0}),{0,-1,0},{62,42,29,255},{.5f,0}};
        samples[top]={mirror({0,1.04f*length,0}),{0,1,0},{65,44,30,255},{.5f,1}};
        VambraceSculpt result;
        for(unsigned part=0;part<2;++part){
            auto& out=part?result.plate:result.hide;
            std::array<int,samples.size()> ids{};ids.fill(-1);
            const auto index=[&](unsigned k){
                if(ids[k]<0){
                    auto v=samples[k];
                    if(part){
                        const auto j=k%(sectors+1),row=k/(sectors+1);
                        const bool rim=row==1||row==2||row==5||j==3||j==5;
                        v.color=rim?Color{150,159,158,255}:j==0||j==sectors?
                            Color{124,137,141,255}:Color{107,119,124,255};
                    }
                    ids[k]=int(out.v.size());out.v.push_back(v);
                }
                return unsigned(ids[k]);
            };
            const auto face=[&](unsigned a,unsigned b,unsigned c){
                unsigned i=index(a),j=index(b),k=index(c);
                const auto& x=out.v[i];const auto& y=out.v[j];const auto& z=out.v[k];
                if(dot(cross(z.p-x.p,y.p-x.p),x.n+y.n+z.n)<0.f)std::swap(j,k);
                out.f.push_back({i,j,k});
            };
            for(unsigned row=0;row+1<rows;row++)for(unsigned j=0;j<sectors;j++){
                const bool armor=row>=1&&row<5&&(j<3||j>=5);
                if(bool(part)!=armor)continue;
                const unsigned a=row*(sectors+1)+j,b=a+1,d=a+sectors+1,c=d+1;
                face(a,b,c);face(a,c,d);
            }
            if(!part)for(unsigned j=0;j<sectors;j++){
                face(bottom,j+1,j);
                const unsigned a=(rows-1)*(sectors+1)+j;face(top,a,a+1);
            }
        }
        return result;
    }
    void fittedVambrace(Vec3 elbow,Vec3 wrist,bool right,Surface hide,Surface metal){
        static const auto left=makeVambrace(false),rightBrace=makeVambrace(true);
        const float length=std::sqrt(dot(wrist-elbow,wrist-elbow));
        if(!std::isfinite(length)||length<.001f)return;
        constexpr float reference=aincrad_render::forearmLength;
        const float scale=std::abs(length-reference)<.0001f?1.f:length/reference;
        const auto basis=limbBasis(elbow,wrist);
        const auto& shape=right?rightBrace:left;
        sculptInFrame(shape.hide,elbow,basis,scale,hide);
        sculptInFrame(shape.plate,elbow,basis,scale,metal);
    }
    // Original closed leather glove with an asymmetric thumb swell,
    // squared knuckle ridge and plated dorsal shell. Seven perimeter
    // stations and four rings fit around the existing sword grip.
    // Material seams share positions and normals, with no overlay.
    struct GloveSculpt{Sculpt hide,plate;};
    static GloveSculpt makeGlove(bool right){
        constexpr unsigned sectors=7,rows=4;
        struct GloveRing{float y,x,z,thumb,offset;};
        constexpr std::array<GloveRing,rows> rings{{
            {-.058f,.034f,.037f,.002f,-.002f},
            {-.034f,.047f,.048f,.004f,.002f},
            {.013f,.049f,.048f,.012f,.004f},
            {.049f,.038f,.039f,.019f,.001f}
        }};
        constexpr std::array<std::array<float,2>,sectors> perimeter{{
            {1.f,0.f},{.76f,.79f},{0.f,1.f},{-.76f,.79f},
            {-1.f,0.f},{-.61f,-.84f},{.61f,-.84f}
        }};
        const auto mirror=[&](Vec3 p){if(!right)p.x=-p.x;return p;};
        const auto position=[&](unsigned row,unsigned j){
            const auto& r=rings[row];const auto q=perimeter[j%sectors];
            const float thumb=std::max(0.f,q[0]);
            const float knuckle=(j%sectors==1||j%sectors==3)&&row==2?.004f:0.f;
            return Vec3{q[0]*r.x+r.thumb*thumb*thumb,r.y,r.offset+q[1]*(r.z+knuckle)};
        };
        std::array<SculptVertex,rows*(sectors+1)+2> samples{};
        for(unsigned row=0;row<rows;row++)for(unsigned j=0;j<=sectors;j++){
            const auto p=position(row,j);
            const auto tangent=position(row,j+1)-position(row,j+sectors-1);
            const auto lo=row?position(row-1,j):Vec3{0,-.073f,0};
            const auto hi=row+1<rows?position(row+1,j):Vec3{.009f,.075f,0};
            const auto n=norm(cross(hi-lo,tangent));
            const auto c=row==0?Color{60,41,29,255}:row==1?Color{102,69,46,255}:
                row==2?Color{115,78,49,255}:Color{82,54,34,255};
            samples[row*(sectors+1)+j]={mirror(p),mirror(n),c,{float(j)/sectors,(p.y+.073f)/.148f}};
        }
        constexpr unsigned bottom=rows*(sectors+1),top=bottom+1;
        samples[bottom]={mirror({0,-.073f,0}),{0,-1,0},{59,40,28,255},{.5f,0}};
        samples[top]={mirror({.009f,.075f,0}),{0,1,0},{85,56,35,255},{.5f,1}};
        GloveSculpt result;
        for(unsigned part=0;part<2;part++){
            auto& out=part?result.plate:result.hide;
            std::array<int,samples.size()> ids{};ids.fill(-1);
            const auto index=[&](unsigned k){
                if(ids[k]<0){
                    auto v=samples[k];
                    if(part){
                        const auto j=k%(sectors+1),row=k/(sectors+1);
                        v.color=row==1||row==3||j==1||j==3?Color{143,151,151,255}:Color{114,127,130,255};
                    }
                    ids[k]=int(out.v.size());out.v.push_back(v);
                }
                return unsigned(ids[k]);
            };
            const auto face=[&](unsigned a,unsigned b,unsigned c){
                const auto i=index(a),j=index(b),k=index(c);
                out.f.push_back(right?std::array<unsigned,3>{i,j,k}:std::array<unsigned,3>{i,k,j});
            };
            for(unsigned row=0;row+1<rows;row++)for(unsigned j=0;j<sectors;j++){
                const bool dorsal=row>=1&&j>=1&&j<3;
                if(bool(part)!=dorsal)continue;
                const auto a=row*(sectors+1)+j,b=a+1,d=a+sectors+1,c=d+1;
                face(a,b,c);face(a,c,d);
            }
            if(!part)for(unsigned j=0;j<sectors;j++){
                face(bottom,j+1,j);const auto a=(rows-1)*(sectors+1)+j;
                face(a,a+1,top);
            }
        }
        return result;
    }
    void fittedGlove(Vec3 hand,Basis grip,bool right,Surface hide,Surface metal){
        static const auto left=makeGlove(false),rightHand=makeGlove(true);
        const auto& glove=right?rightHand:left;
        sculptInFrame(glove.hide,hand,grip,1.f,hide);
        sculptInFrame(glove.plate,hand,grip,1.f,metal);
    }
    // Original fitted cuirass: one reusable sculpt with a shaped
    // breast/back shell, overlapping lower lames, narrow rolled lips
    // and four domed brass fasteners. Openings overlap the tunic and belt.
    static Sculpt makeCuirass(bool pigment=true){
        Sculpt mesh;
        struct PlateRing {float y,x,z,keel,armCut;Color color;};
        constexpr unsigned sectors=16;
        constexpr std::array<PlateRing,10> rings{{
            {1.028f,.195f,.145f,.004f,0,{93,103,106,255}},
            {1.047f,.208f,.158f,.008f,0,{146,155,153,255}},
            {1.064f,.209f,.158f,.010f,0,{119,130,132,255}},
            {1.117f,.205f,.153f,.012f,0,{102,113,117,255}},
            {1.132f,.222f,.166f,.015f,0,{151,158,153,255}},
            {1.150f,.218f,.162f,.017f,0,{125,136,137,255}},
            {1.216f,.218f,.162f,.020f,0,{105,117,122,255}},
            {1.236f,.239f,.176f,.028f,.002f,{146,156,157,255}},
            {1.391f,.250f,.171f,.026f,.012f,{134,145,149,255}},
            {1.490f,.152f,.106f,.004f,.040f,{151,160,159,255}}
        }};
        const auto position=[&](unsigned row,unsigned j){
            const auto& r=rings[row];
            const float angle=aincrad_render::poseTau*float(j%sectors)/sectors;
            const float co=std::cos(angle),si=std::sin(angle),x2=co*co;
            // Slightly raised sternum and fuller upper back, with a
            // scooped arm opening. Keep the body aperture narrow enough
            // to be hidden by the underlying clothes.
            const float front=std::max(0.f,si),back=std::max(0.f,-si);
            const float f2=front*front,f4=f2*f2;
            // Slightly pointed lames and breastplate hem echo the
            // central keel instead of forming horizontal cylindrical rings.
            constexpr std::array<float,10> frontDip{.003f,.005f,.005f,.010f,.012f,.012f,.018f,.024f,.009f,.014f};
            const float ridge=r.keel*f4*f4*(.65f+.35f*f2);
            return Vec3{r.x*co,r.y-r.armCut*x2*x2-frontDip[row]*f4,
                r.z*si+ridge-.009f*back*back*std::min(1.f,r.keel/.02f)};
        };
        for(unsigned row=0;row<rings.size();row++)for(unsigned j=0;j<=sectors;j++){
            const auto p=position(row,j);
            const auto tangent=position(row,j+1)-position(row,j+sectors-1);
            // Use the two normalized side derivatives to retain the
            // narrow rolled lip's actual plane rather than weighting it
            // down with the taller neighboring panel.
            const auto lo=row?norm(p-position(row-1,j)):norm(position(row+1,j)-p);
            const auto hi=row+1<rings.size()?norm(position(row+1,j)-p):lo;
            const auto n=norm(cross(lo+hi,tangent));
            const float v=(rings[row].y-rings.front().y)/(rings.back().y-rings.front().y);
            auto color=rings[row].color;
            if(pigment){const auto rgb=aincrad_render::armor_palette::cuirass({color.r,color.g,color.b},row,j);color={rgb[0],rgb[1],rgb[2],color.a};}
            mesh.v.push_back({p,n,color,{float(j)/sectors,v}});
        }
        for(unsigned row=0;row+1<rings.size();row++)for(unsigned j=0;j<sectors;j++){
            const unsigned a=row*(sectors+1)+j,b=a+1,d=a+sectors+1,c=d+1;
            mesh.f.push_back({a,b,c});mesh.f.push_back({a,c,d});
        }
        // Rivets lie on actual sculpt samples (not approximate spheres
        // buried in the breastplate). Each has a rounded two-ring crown.
        for(unsigned row:{5u,8u})for(unsigned j:{3u,5u}){
            const auto anchor=mesh.v[row*(sectors+1)+j];
            const auto n=anchor.n;
            const Vec3 right=norm(cross(Vec3{0,1,0},n)),up=cross(n,right);
            const auto base=static_cast<unsigned>(mesh.v.size());
            for(unsigned band=0;band<2;band++)for(unsigned k=0;k<8;k++){
                const float a=aincrad_render::poseTau*float(k)/8.f;
                const float co=std::cos(a),si=std::sin(a);
                const auto radial=right*co+up*si;
                const float radius=band?.006f:.012f;
                const auto p=anchor.p+radial*radius+n*(band?.007f:.0015f);
                mesh.v.push_back({p,norm(n*(band?.9f:.45f)+radial*(band?.42f:.89f)),
                    band?Color{177,139,77,255}:Color{112,78,40,255},
                    {.5f+co*radius/.024f,.5f+si*radius/.024f}});
            }
            mesh.v.push_back({anchor.p+n*.009f,n,{195,156,95,255},{.5f,.5f}});
            const auto face=[&](unsigned a,unsigned b,unsigned c){
                const auto& v=mesh.v;
                if(dot(cross(v[c].p-v[a].p,v[b].p-v[a].p),v[a].n+v[b].n+v[c].n)<0.f)std::swap(b,c);
                mesh.f.push_back({a,b,c});
            };
            for(unsigned k=0;k<8;k++){
                const unsigned next=(k+1)%8;
                face(base+k,base+next,base+8+next);
                face(base+k,base+8+next,base+8+k);
                face(base+8+k,base+8+next,base+16);
            }
        }
        return mesh;
    }
    void cuirass(float bob,Surface material){
        static const auto shape=makeCuirass(authoredArmorPigment);
        sculpt(shape,{0,bob,0},material);
    }
    struct HeadSculpt{Sculpt face,hair,features;};
    struct ImportedHead{Sculpt skin,hair,eyes;};
    static std::optional<ImportedHead> loadImportedHead(const std::string& path,bool layered=true){
        const auto asset=aincrad_render::human_head::load(path);
        if(!asset)return std::nullopt;
        ImportedHead head;std::array<Sculpt*,3> parts{&head.skin,&head.hair,&head.eyes};
        for(unsigned i=0;i<3;i++){
            const auto refined=i==1&&layered?aincrad_render::human_head::layeredHair(asset->parts[i]):std::nullopt;
            const auto& part=refined?*refined:asset->parts[i];auto& target=*parts[i];
            target.v.reserve(part.vertices.size());target.f.reserve(part.indices.size()/3);
            for(const auto& v:part.vertices)
                target.v.push_back({{v.p[0],v.p[1],v.p[2]},{v.n[0],v.n[1],v.n[2]},
                    {v.rgba[0],v.rgba[1],v.rgba[2],v.rgba[3]},v.uv});
            for(std::size_t j=0;j<part.indices.size();j+=3)
                target.f.push_back({part.indices[j],part.indices[j+1],part.indices[j+2]});
        }
        return head;
    }
    void importedHumanHead(const ImportedHead& head,float bob,Surface skinSurface,bool eyeLight){
        const Vec3 offset{0,bob,0};
        sculpt(head.skin,offset,skinSurface);
        sculpt(head.hair,offset,Surface::Fur);
        sculpt(head.eyes,offset,eyeLight?Surface::HumanEye:Surface::Skin);
    }

    static HeadSculpt makeHead(bool sweptHair=true){
        // Front-facing angle zero. Deliberately asymmetric sagittal
        // profile: chin, mouth, nose bridge, eye sockets and temples.
        constexpr unsigned slices=24,stride=slices+1;
        constexpr float pi=3.14159265359f,tau=2*pi;
        struct R{float y,w,depth,shift,nose,socket;};
        constexpr std::array<R,13> rings{{
            {1.550f,0,0,.023f,0,0},{1.570f,.057f,.066f,.025f,0,0},
            {1.594f,.077f,.083f,.016f,0,0},{1.617f,.087f,.091f,.010f,.007f,0},
            {1.641f,.099f,.100f,.004f,.006f,0},{1.662f,.106f,.102f,.002f,.028f,0},
            {1.680f,.112f,.105f,0,.039f,0},{1.699f,.113f,.104f,0,.022f,.006f},
            {1.721f,.112f,.104f,-.001f,.010f,.014f},{1.744f,.111f,.109f,-.003f,.004f,0},
            {1.790f,.111f,.108f,-.004f,0,0},{1.852f,.084f,.080f,-.006f,0,0},
            {1.894f,0,0,-.006f,0,0}
        }};
        HeadSculpt out;
        const auto pos=[&](unsigned i,float a){
            const auto& r=rings[i];const float c=std::cos(a),sn=std::sin(a),front=std::max(0.f,c);
            const float front2=front*front,front4=front2*front2,front8=front4*front4;
            const float nose=front8*front8*r.nose;
            const float orbit=std::exp(-std::pow((std::abs(a)-.46f)/.29f,2.f))*r.socket;
            return Vec3{r.w*sn,r.y,r.shift+r.depth*c+nose-orbit};
        };
        const auto angle=[&](unsigned j){return -pi+tau*float(j%slices)/slices;};
        const Color skin{184,138,104,255};
        for(unsigned i=0;i<rings.size();i++)for(unsigned j=0;j<=slices;j++){
            const float a=angle(j);const auto p=pos(i,a);Vec3 n;
            if(!i||i+1==rings.size())n={0,i?1.f:-1.f,0};
            else n=norm(cross(pos(i,a+.001f)-pos(i,a-.001f),
                pos(i+1,a)-pos(i-1,a)));
            const float cheek=std::exp(-std::pow((std::abs(a)-.68f)/.45f,2.f)-std::pow((p.y-1.674f)/.047f,2.f));
            const float beard=std::max(0.f,std::cos(a))*std::exp(-std::pow((p.y-1.595f)/.044f,2.f));
            const Color col{static_cast<Uint8>(skin.r+5*cheek-13*beard),
                static_cast<Uint8>(skin.g-3*cheek-10*beard),static_cast<Uint8>(skin.b-5*beard),255};
            out.face.v.push_back({p,n,col,{float(j)/slices,float(i)/(rings.size()-1)}});
        }
        for(unsigned i=0;i+1<rings.size();i++)for(unsigned j=0;j<slices;j++){
            const unsigned a=i*stride+j,b=a+1,d=a+stride,c=d+1;
            if(i)out.face.f.push_back({a,c,b});
            if(i+2<rings.size())out.face.f.push_back({a,d,c});
        }
        // Barycentric projection onto the actual triangulated face rather
        // than a theoretical ellipsoid: makeup/eyelids cannot float above
        // the cheek or disappear inside a coarse polygon.
        const auto onFace=[&](float a,float y){
            const float column=(std::clamp(a,-pi,pi)+pi)*slices/tau;
            const unsigned j=std::min(slices-1,static_cast<unsigned>(column));
            const float u=column-j;
            unsigned i=0;while(i+2<rings.size()&&rings[i+1].y<y)++i;
            const float v=std::clamp((y-rings[i].y)/(rings[i+1].y-rings[i].y),0.f,1.f);
            const auto& q=out.face.v[i*stride+j];const auto& b=out.face.v[i*stride+j+1];
            const auto& d=out.face.v[(i+1)*stride+j];const auto& c=out.face.v[(i+1)*stride+j+1];
            const auto interp=[&](Vec3 SculptVertex::*m){
                return u>=v?(q.*m)*(1-u)+(b.*m)*(u-v)+(c.*m)*v:
                    (q.*m)*(1-v)+(d.*m)*(v-u)+(c.*m)*u;
            };
            return SculptVertex{interp(&SculptVertex::p),norm(interp(&SculptVertex::n)),skin,{u,v}};
        };
        // One continuous short cropped hairstyle. The hairline is raised
        // over the temples, lowered at the back, with subtle crown waves.
        constexpr unsigned hairBands=5;
        for(unsigned i=0;i<=hairBands;i++)for(unsigned j=0;j<=slices;j++){
            const float a=angle(j),front=std::max(0.f,std::cos(a));
            // Original short swept crop: a softly uneven asymmetrical
            // hairline and a few broad locks, not disconnected cards or
            // a duplicated character likeness. Leave the eyebrows clear.
            const float line=sweptHair?
                1.680f+.102f*std::pow(front,.58f)+front*(.009f*std::sin(a+.5f)+.006f*std::sin(3*a-.2f)):
                1.680f+.115f*std::pow(front,.55f)+.007f*std::sin(3*a)*front;
            const float v=float(i)/hairBands;
            auto pt=onFace(a,line+(rings.back().y-line)*v);
            if(sweptHair){
                const float swept=a+1.05f*v+.18f*std::sin(a+v*.7f);
                const float wave=.5f+.5f*std::cos(5*swept);
                const float envelope=std::sin(pi*v);
                // Rounded raised locks taper at both the scalp boundary
                // and crown; one coherent opaque silhouette, unchanged
                // vertex/triangle budget. More fullness near the part.
                const float lift=.0035f+.010f*v+
                    envelope*(.005f+.009f*wave*wave+.005f*(.5f+.5f*std::cos(swept-.65f)));
                pt.p=pt.p+pt.n*lift;
                if(i==hairBands)pt.p={0,1.917f,-.006f};
                const float shade=.5f+.5f*std::sin(5*swept+.65f);
                const float tip=envelope*shade;
                pt.color={static_cast<Uint8>(37+11*tip+4*wave),static_cast<Uint8>(28+9*tip+3*wave),
                    static_cast<Uint8>(21+7*tip+2*wave),255};
                if(i==hairBands)pt.color={44,34,26,255};
            }else{
                const float bump=.009f+.002f*std::cos(5*a+v*4.f)*(1-v);
                pt.p=pt.p+pt.n*bump;
                if(i==0)pt.p=pt.p-pt.n*.007f;
                if(i==hairBands){pt.p={0,1.910f,-.006f};pt.n={0,1,0};}
                const float strand=.5f+.5f*std::sin(5*a+4*v);
                pt.color={static_cast<Uint8>(41+5*strand),static_cast<Uint8>(32+4*strand),static_cast<Uint8>(25+3*strand),255};
            }
            pt.uv={float(j)/slices,v};
            out.hair.v.push_back(pt);
        }
        for(unsigned i=0;i<hairBands;i++)for(unsigned j=0;j<slices;j++){
            const unsigned a=i*stride+j,b=a+1,d=a+stride,c=d+1;
            out.hair.f.push_back({a,c,b});if(i+1<hairBands)out.hair.f.push_back({a,d,c});
        }
        if(sweptHair){
            // Compute area-weighted normals from the actual offset hair
            // surface rather than reusing the smoother underlying face.
            // Merge the duplicated UV seam before normalization and use
            // a single shared normal for the collapsed crown.
            std::vector<Vec3> accumulated(out.hair.v.size(),Vec3{0,0,0});
            for(const auto& f:out.hair.f){
                const auto& a=out.hair.v[f[0]].p;const auto& b=out.hair.v[f[1]].p;const auto& c=out.hair.v[f[2]].p;
                const auto n=cross(c-a,b-a);
                for(unsigned k:f)accumulated[k]=accumulated[k]+n;
            }
            for(unsigned i=0;i<hairBands;i++){
                const unsigned start=i*stride,end=start+slices;
                accumulated[start]=accumulated[start]+accumulated[end];
                accumulated[end]=accumulated[start];
                for(unsigned j=0;j<=slices;j++){
                    const auto n=accumulated[start+j];
                    if(dot(n,n)>1e-14f)out.hair.v[start+j].n=norm(n);
                }
            }
            for(unsigned j=0;j<=slices;j++)out.hair.v[hairBands*stride+j].n={0,1,0};
        }
        const auto patch=[&](float a,float y,float width,float height,Color color,float lift){
            // Almond-like eight-point outline, fan projected onto the skin.
            const unsigned base=static_cast<unsigned>(out.features.v.size());
            auto add=[&](float x,float h){
                auto p=onFace(a+x*width,y+h*height);p.p=p.p+p.n*lift;p.color=color;
                p.uv={.5f+.5f*x,.5f+.5f*h};out.features.v.push_back(p);
            };
            add(0,0);
            constexpr std::array<std::array<float,2>,8> outline{{{-1,0},{-.53f,.78f},{0,1},{.56f,.72f},
                {1,0},{.56f,-.66f},{0,-.83f},{-.53f,-.65f}}};
            for(auto p:outline)add(p[0],p[1]);
            for(unsigned j=0;j<outline.size();j++)out.features.f.push_back({base,base+1+j,base+1+(j+1)%8});
        };
        for(float side:{-1.f,1.f}){
            patch(side*.46f,1.721f,.205f,.011f,{93,65,51,255},.0025f);
            patch(side*.46f,1.721f,.164f,.0068f,{175,160,139,255},.0036f);
            patch(side*.43f,1.721f,.056f,.0066f,{55,54,39,255},.0047f);
            patch(side*.46f,1.749f,.214f,.0054f,{71,48,34,255},.0026f);
            patch(side*.15f,1.655f,.063f,.0038f,{119,78,58,255},.0021f);
        }
        patch(0,1.618f,.27f,.005f,{135,83,65,255},.0022f);
        patch(0,1.616f,.20f,.0018f,{100,59,46,255},.0032f);
        return out;
    }
    void humanHead(float bob,Color skin,bool sweptHair,Surface skinSurface){
        static const auto refined=makeHead(true),legacy=makeHead(false);
        const auto& head=sweptHair?refined:legacy;
        const Vec3 offset{0,bob,0};
        sculpt(head.face,offset,skinSurface);
        sculpt(head.hair,offset,Surface::Fur);
        sculpt(head.features,offset,Surface::Skin);
        for(float side:{-1.f,1.f})
            oval({side*.110f,1.682f+bob,-.017f},{.014f,.033f,.021f},skin,skinSurface);
    }
    // Original proximal fore/hind-leg volumes in a normalized bone
    // frame. The shoulder and thigh taper differently, tuck into the
    // continuous body, and darken toward the existing lower leg.
    // Keep the same five profile rings and unchanged bone/hoof anchors.
    static Sculpt makeBoarUpperLeg(bool full,bool front,bool large,bool right){
        const Color fur=large?Color{111,72,59,255}:Color{85,72,57,255};
        const float width=front?.087f:.100f,depth=front?.123f:.132f;
        aincrad_render::IndexedMesh local;
        ModelBuilder builder(local,{0,0},0.f,1.f,full);
        builder.profile({0,0,0},{},fur,Surface::Fur,{{-.20f,0,0,0},
            {.08f,width,depth,0},{.48f,width*.85f,depth*.89f,0},
            {.94f,.061f,.074f,0},{1.10f,0,0,0}});
        const unsigned stride=(full?10u:6u)+1u;
        const std::array<float,5> paint{.82f,front?.86f:.91f,front?.79f:.83f,.70f,.70f};
        constexpr std::array<float,5> y{{-.20f,.08f,.48f,.94f,1.10f}},inset{{.090f,.040f,.015f,0.f,0.f}};
        const float mirror=right?1.f:-1.f; // limb basis +x points toward the actor's left.
        Sculpt shape;shape.v.reserve(local.vertices.size());shape.f.reserve(local.indices.size()/3);
        for(unsigned i=0;i<local.vertices.size();++i){
            const auto& v=local.vertices[i];const unsigned row=i/stride,lo=row?row-1:0,hi=std::min(row+1,4u);
            // Inset the proximal surface inside the torso rather than
            // shifting the skeleton. Inverse-transpose of its longitudinal
            // shear keeps the baked normal coherent at the moving shoulder.
            const float dx=mirror*(inset[hi]-inset[lo])/(y[hi]-y[lo]);
            const Vec3 n=norm(Vec3{v.nx,v.ny-v.nx*dx,v.nz});
            shape.v.push_back({{v.x+mirror*inset[row],v.y,v.z},n,shade(fur,paint[row]),{v.u*.5f,v.v*.5f}});
        }
        for(std::size_t i=0;i<local.indices.size();i+=3)
            shape.f.push_back({local.indices[i],local.indices[i+1],local.indices[i+2]});
        return shape;
    }
    static Basis boarUpperLegBasis(Vec3 from,Vec3 to){
        // Preserve the actor's lateral sign throughout a swinging limb.
        // Generic limbBasis can change its helper when the bone is near
        // horizontal, flipping the direction of an inward cap.
        const Vec3 y=norm(to-from),lateral=Vec3{-1,0,0}+y*y.x;
        if(dot(lateral,lateral)<1e-6f)return limbBasis(from,to);
        const Vec3 x=norm(lateral);
        return {x,y,cross(x,y)};
    }
    void boarUpperLeg(Vec3 from,Vec3 to,bool front,bool large){
        const float len=std::sqrt(dot(to-from,to-from));if(len<.001f)return;
        static const std::array<Sculpt,16> shapes=[](){
            std::array<Sculpt,16> out{};
            for(unsigned i=0;i<out.size();++i)out[i]=makeBoarUpperLeg(i&8u,i&4u,i&2u,i&1u);
            return out;
        }();
        sculptInFrame(shapes[(detailed?8u:0u)+(front?4u:0u)+(large?2u:0u)+(from.x>0.f?1u:0u)],from,boarUpperLegBasis(from,to),len,Surface::Fur);
    }
    void fittedLimb(Vec3 from,Vec3 to,float width,float depth,Color color,Surface material,float taper=.65f){
        const float length=std::sqrt(dot(to-from,to-from));if(length<.001f)return;
        profile(from,limbBasis(from,to),color,material,{{-.14f*length,0,0,0},
            {.14f*length,width,depth,0},
            {.58f*length,width*.90f,depth*.90f,0},{.94f*length,width*taper,depth*taper,0},
            {1.10f*length,0,0,0}});
    }
    void limb(Vec3 from,Vec3 to,float width,float depth,Color color,Surface material){
        const Vec3 d=to-from;
        const float length=std::sqrt(dot(d,d));
        if(length<.001f)return;
        oval((from+to)*.5f,{width,length*.58f,depth},color,material,limbBasis(from,to));
    }
    void flat(Vec3 a,Vec3 b,Vec3 c,Color color,Surface material){
        const Triangle t{point(a),point(b),point(c),color,material};
        if(indexed){
            const auto base=indexed->baseFor(3);
            appendGpuTriangle(t,indexed->vertices);
            if(indexed->vertices.size()==base+3)indexed->face(base,{0,1,2});
        }else mesh->push_back(t);
    }
    void localFace(Vec3 a,Vec3 b,Vec3 c,Color color,Surface material,
                   std::array<std::array<float,2>,3> uv){
        const auto area=cross(c-a,b-a);
        if(dot(area,area)<1e-12f)return;
        const auto n=rotate(norm(area));
        Triangle t{point(a),point(b),point(c),color,material,true,false,{n,n,n},uv,true};
        if(indexed){
            const auto base=indexed->baseFor(3);appendGpuTriangle(t,indexed->vertices);
            if(indexed->vertices.size()==base+3)indexed->face(base,{0,1,2});
        }else mesh->push_back(t);
    }
    void tasset(float side,float bob,Color plate,Color edgeColor,Surface material){
        // Two short curved lames rather than the old solid hip pouch.
        // The lower plate tucks underneath the upper one; both follow
        // the waist and fan outward to clear the articulated legs.
        constexpr std::array<float,5> angles{.34f,.78f,1.25f,1.73f,2.18f};
        const auto p=[&](unsigned i,float y,float rx,float rz){
            return Vec3{side*rx*std::sin(angles[i]),y+bob,rz*std::cos(angles[i])};
        };
        const auto q=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color color,unsigned col,bool lip=false){
            const float u0=float(col)/(angles.size()-1),u1=float(col+1)/(angles.size()-1);
            const float top=lip?.90f:0.f;
            std::array<float,2> ua{u0,top},ub{u1,top},uc{u1,1.f},ud{u0,1.f};
            if(side<0){std::swap(b,d);std::swap(ub,ud);}
            localFace(a,b,c,color,material,{ua,ub,uc});
            localFace(a,c,d,color,material,{ua,uc,ud});
        };
        for(unsigned layer=0;layer<2;layer++){
            const float top=layer?.90f:1.005f,bottom=layer?.758f:.865f;
            const float rx=layer?.224f:.214f,rz=layer?.156f:.157f;
            for(unsigned col=0;col+1<angles.size();col++){
                const auto a=p(col,top,rx,rz),b=p(col+1,top,rx,rz);
                const auto c=p(col+1,bottom,rx+.026f,rz+.025f),d=p(col,bottom,rx+.026f,rz+.025f);
                q(a,b,c,d,layer?shade(plate,.89f):plate,col);
                q(d,c,p(col+1,bottom+.009f,rx+.018f,rz+.017f),
                    p(col,bottom+.009f,rx+.018f,rz+.017f),edgeColor,col,true);
            }
        }
    }
    // Two original rigid lames around the actual upper leg. Their
    // open curved sections keep the cloth inside the conservative
    // thigh cylinder even between angular stations. The upper plate
    // has four stations and the lower five; both have a rolled edge.
    static Sculpt makeThighTasset(bool right){
        Sculpt mesh;
        constexpr std::array<float,4> upperAngles{-.42f,.30f,1.03f,1.89f};
        constexpr std::array<float,5> lowerAngles{-.42f,.12f,.70f,1.28f,1.89f};
        struct ShellRing{float y,x,z;Color color;};
        constexpr std::array<std::array<ShellRing,3>,2> rings{{
            {{{-.070f,.132f,.151f,{102,113,116,255}},
              {-.173f,.143f,.164f,{118,130,133,255}},
              {-.186f,.137f,.158f,{150,159,158,255}}}},
            {{{-.174f,.134f,.154f,{86,97,101,255}},
              {-.286f,.141f,.161f,{103,115,119,255}},
              {-.299f,.135f,.155f,{143,153,154,255}}}}
        }};
        const float side=right?1.f:-1.f;
        for(unsigned layer=0;layer<2;layer++){
            const auto base=static_cast<unsigned>(mesh.v.size());
            const unsigned count=layer?unsigned(lowerAngles.size()):unsigned(upperAngles.size());
            const auto angle=[&](unsigned j){return layer?lowerAngles[j]:upperAngles[j];};
            const auto position=[&](unsigned row,unsigned j){
                const auto r=rings[layer][row];const float a=angle(j);
                return Vec3{side*r.x*std::sin(a),r.y,r.z*std::cos(a)};
            };
            for(unsigned row=0;row<3;row++)for(unsigned j=0;j<count;j++){
                const auto r=rings[layer][row];const auto p=position(row,j);
                const float a=angle(j);
                // Smooth roundness across the curved face; beveled lips
                // turn slightly toward the lower edge. The mesh itself,
                // rather than a material stripe, provides the rolled rim.
                Vec3 n=norm(Vec3{side*std::sin(a)/r.x,row==2?-3.5f:row==1?.35f:.8f,std::cos(a)/r.z});
                mesh.v.push_back({p,n,r.color,{float(j)/(count-1),row==2?1.f:row==1?.88f:0.f}});
            }
            const auto face=[&](unsigned a,unsigned b,unsigned c){
                const auto& va=mesh.v[a];const auto& vb=mesh.v[b];const auto& vc=mesh.v[c];
                if(dot(cross(vc.p-va.p,vb.p-va.p),va.n+vb.n+vc.n)<0.f)std::swap(b,c);
                mesh.f.push_back({a,b,c});
            };
            for(unsigned row=0;row<2;row++)for(unsigned j=0;j+1<count;j++){
                const unsigned a=base+row*count+j,b=a+1,d=a+count,c=d+1;
                face(a,b,c);face(a,c,d);
            }
        }
        return mesh;
    }
    void fittedTasset(Vec3 hip,Vec3 knee,float bob,bool right,Surface metal,Surface hide){
        static const auto left=makeThighTasset(false),rightPlate=makeThighTasset(true);
        const auto& sculpt=right?rightPlate:left;
        const auto axis=limbBasis(knee,hip);
        sculptInFrame(sculpt,hip,axis,1.f,metal);
        // Two short leather hangers connect the moving upper plate to
        // the unchanged waist belt; one strip per attachment.
        const float side=right?1.f:-1.f;
        const auto hanger=[&](float beltAngle,unsigned station){
            const auto center=Vec3{side*.198f*std::sin(beltAngle),1.012f+bob,.147f*std::cos(beltAngle)};
            const auto top=Vec3{side*std::cos(beltAngle),0,-std::sin(beltAngle)}*.014f;
            const auto local=sculpt.v[station].p;
            const auto end=hip+transform(axis,local);
            const auto lower=transform(axis,norm(Vec3{side*local.z,0,-side*local.x}))*.014f;
            const auto a=center-top,b=center+top,c=end+lower,d=end-lower;
            const Vec3 outward{side*std::sin(beltAngle),0,std::cos(beltAngle)};
            const auto face=[&](Vec3 x,Vec3 y,Vec3 z,std::array<float,2> u,std::array<float,2> v,std::array<float,2> w){
                if(dot(cross(z-x,y-x),outward)<0.f){std::swap(y,z);std::swap(v,w);}
                localFace(x,y,z,{80,52,33,255},hide,{u,v,w});
            };
            face(a,b,c,{0,0},{1,0},{1,1});face(a,c,d,{0,0},{1,1},{0,1});
        };
        hanger(.69f,1);hanger(1.19f,2);
    }
    // Original decorative sword model; visual mesh only. The blade
    // anchors and pose direction are unchanged. Each authored face
    // uses the engine's inward winding convention and a shared planar
    // normal; no extra material, shader, texture or skeletal joint.
    template<std::size_t N>
    static void swordPatch(Sculpt& mesh,std::array<Vec3,N> p,Vec3 outward,Color color,bool blade){
        static_assert(N==3||N==4);
        auto n=norm(cross(p[2]-p[0],p[1]-p[0]));
        if(dot(n,outward)<0.f){std::reverse(p.begin()+1,p.end());n=norm(cross(p[2]-p[0],p[1]-p[0]));}
        const unsigned base=unsigned(mesh.v.size());
        for(auto q:p){
            const float u=std::clamp(blade?q.x/.104f+.5f:q.x/.34f+.5f,0.f,1.f);
            const float v=std::clamp(blade?q.y/.94f:(q.y+.13f)/.20f,0.f,1.f);
            mesh.v.push_back({q,n,color,{u,v}});
        }
        mesh.f.push_back({base,base+1,base+2});
        if constexpr(N==4)mesh.f.push_back({base,base+2,base+3});
    }
    static Sculpt makeSwordBlade(){
        Sculpt shape;
        // A broad, softly recessed central channel with burnished
        // shoulder and edge facets. The entire original .94 m visual
        // blade envelope and its base/tip anchors are preserved.
        constexpr unsigned sectors=10;
        constexpr std::array<std::array<float,2>,sectors> section{{
            {{-1.f,0.f}},{{-.55f,1.f}},{{-.30f,.56f}},{{.30f,.56f}},{{.55f,1.f}},
            {{1.f,0.f}},{{.55f,-1.f}},{{.30f,-.56f}},{{-.30f,-.56f}},{{-.55f,-1.f}}
        }};
        constexpr std::array<float,3> rows{{0.f,.60f,.78f}},width{{.052f,.046f,.043f}},depth{{.018f,.0158f,.014f}};
        std::array<std::array<Vec3,sectors>,3> rings{};
        for(unsigned row=0;row<rings.size();++row)for(unsigned j=0;j<sectors;++j)
            rings[row][j]={section[j][0]*width[row],rows[row],section[j][1]*depth[row]};
        const auto paint=[](unsigned j){
            const unsigned l=j%5;
            return l==0||l==4?Color{169,184,190,255}:l==2?Color{104,119,129,255}:Color{146,161,169,255};
        };
        for(unsigned j=0;j<sectors;++j){
            const unsigned k=(j+1)%sectors;
            const Vec3 outside{0,0,j<5?1.f:-1.f};
            for(unsigned row=0;row+1<rings.size();++row)
                swordPatch(shape,std::array<Vec3,4>{{rings[row][j],rings[row][k],rings[row+1][k],rings[row+1][j]}},
                    outside,paint(j),true);
            swordPatch(shape,std::array<Vec3,3>{{rings.back()[j],rings.back()[k],{0,.94f,0}}},
                outside,paint(j),true);
            swordPatch(shape,std::array<Vec3,3>{{rings.front()[j],rings.front()[k],{0,0,0}}},
                {0,-1,0},{104,115,121,255},true);
        }
        return shape;
    }
    static Sculpt makeSwordGuard(){
        Sculpt shape;
        constexpr unsigned sectors=6;
        constexpr std::array<std::array<float,2>,sectors> section{{
            {{-1,0}},{{-.48f,1}},{{.48f,1}},{{1,0}},{{.48f,-1}},{{-.48f,-1}}
        }};
        // Turned-up decorative tips and a broader, dark bronze
        // center give the hilt a recognizable silhouette.
        constexpr std::array<float,5> x{{-.168f,-.126f,0,.126f,.168f}},
            center{{.023f,.004f,0,.004f,.023f}},height{{.017f,.020f,.027f,.020f,.017f}},
            depth{{.018f,.024f,.032f,.024f,.018f}};
        std::array<std::array<Vec3,sectors>,5> rings{};
        for(unsigned row=0;row<rings.size();++row)for(unsigned j=0;j<sectors;++j)
            rings[row][j]={x[row],center[row]+section[j][0]*height[row],section[j][1]*depth[row]};
        for(unsigned j=0;j<sectors;++j){
            const unsigned k=(j+1)%sectors;
            const Vec3 outside{0,section[j][0]+section[k][0],section[j][1]+section[k][1]};
            for(unsigned row=0;row+1<rings.size();++row){
                const bool tip=row==0||row==3;
                const Color c=tip?Color{169,129,69,255}:Color{137,99,48,255};
                swordPatch(shape,std::array<Vec3,4>{{rings[row][j],rings[row][k],rings[row+1][k],rings[row+1][j]}},outside,c,false);
            }
            swordPatch(shape,std::array<Vec3,3>{{rings.front()[j],rings.front()[k],{x.front(),center.front(),0}}},
                {-1,0,0},{184,145,77,255},false);
            swordPatch(shape,std::array<Vec3,3>{{rings.back()[j],rings.back()[k],{x.back(),center.back(),0}}},
                {1,0,0},{184,145,77,255},false);
        }
        return shape;
    }
    static Sculpt makeSwordPommel(){
        Sculpt shape;
        constexpr unsigned sectors=6;
        constexpr std::array<std::array<float,2>,sectors> circle{{{{1,0}},{{.5f,.8660254f}},{{-.5f,.8660254f}},
            {{-1,0}},{{-.5f,-.8660254f}},{{.5f,-.8660254f}}}};
        constexpr std::array<float,3> y{{-.119f,-.102f,-.071f}},radius{{.021f,.037f,.024f}};
        std::array<std::array<Vec3,sectors>,3> rings{};
        for(unsigned row=0;row<rings.size();++row)for(unsigned j=0;j<sectors;++j)
            rings[row][j]={circle[j][0]*radius[row],y[row],circle[j][1]*radius[row]};
        for(unsigned j=0;j<sectors;++j){
            const unsigned k=(j+1)%sectors;
            const Vec3 outside{circle[j][0]+circle[k][0],0,circle[j][1]+circle[k][1]};
            for(unsigned row=0;row+1<rings.size();++row)
                swordPatch(shape,std::array<Vec3,4>{{rings[row][j],rings[row][k],rings[row+1][k],rings[row+1][j]}},
                    outside,row?Color{137,99,48,255}:Color{169,129,69,255},false);
            swordPatch(shape,std::array<Vec3,3>{{rings.front()[j],rings.front()[k],{0,y.front(),0}}},
                {0,-1,0},{184,145,77,255},false);
            swordPatch(shape,std::array<Vec3,3>{{rings.back()[j],rings.back()[k],{0,y.back(),0}}},
                {0,1,0},{137,99,48,255},false);
        }
        return shape;
    }
    void sword(Vec3 hand,Vec3 direction,bool crafted=false,bool detail=true){
        const auto metal=crafted?Surface::ForgedSteel:Surface::Steel,grip=crafted?Surface::TannedLeather:Surface::Leather;
        const Vec3 d=norm(direction),side=norm(cross(d,std::abs(d.y)<.85f?Vec3{0,1,0}:Vec3{0,0,1}));
        const Vec3 edge=norm(cross(side,d));
        const Vec3 base=hand+d*.16f,tip=base+d*.94f;
        if(detailed&&crafted&&detail){
            static const Sculpt blade=makeSwordBlade(),guard=makeSwordGuard(),pommel=makeSwordPommel();
            const Basis frame{side,d,edge};
            sculptInFrame(blade,base,frame,1.f,metal);
            limb(hand-d*.10f,base,.037f,.037f,{65,54,44,255},grip);
            sculptInFrame(guard,base,frame,1.f,metal);
            sculptInFrame(pommel,hand,frame,1.f,metal);
            return;
        }
        const auto a=base+side*.052f,b=base+edge*.018f,c=base-side*.052f,e=base-edge*.018f;
        const Vec3 mid=base+d*.78f;
        const auto ma=mid+side*.043f,mb=mid+edge*.014f,mc=mid-side*.043f,me=mid-edge*.014f;
        const Color bright{197,215,224,255},dark{119,143,159,255};
        flat(a,b,mb,bright,metal);flat(a,mb,ma,bright,metal);
        flat(b,c,mc,dark,metal);flat(b,mc,mb,dark,metal);
        flat(c,e,me,bright,metal);flat(c,me,mc,bright,metal);
        flat(e,a,ma,dark,metal);flat(e,ma,me,dark,metal);
        flat(ma,mb,tip,bright,metal);flat(mb,mc,tip,dark,metal);
        flat(mc,me,tip,bright,metal);flat(me,ma,tip,dark,metal);
        limb(hand-d*.10f,base,.037f,.037f,{65,54,44,255},grip);
        limb(base-side*.16f,base+side*.16f,.035f,.035f,{191,147,62,255},metal);
    }
};
template<class Mesh>
void playerModel(Mesh& mesh,const aincrad_render::DrawSnapshot& snapshot,bool detailed,bool crafted=true,bool sculpted=true,bool cache=true,bool sweptHair=true,bool humanSkin=true,const ModelBuilder::ImportedHead* imported=nullptr,bool fittedCuirass=true,bool naturalGait=true,bool articulatedArms=true,bool coherentTorso=true,bool fittedBoots=true,bool fittedGloves=true,bool fittedTassets=true,bool fittedPauldrons=true,bool eyeLight=true,bool fittedVambraces=true){
    const auto& pose=snapshot.player;
    ModelBuilder m(mesh,snapshot.position,pose.heading,1.f,detailed,cache);
    const auto woven=crafted?Surface::WovenCloth:Surface::Cloth;
    const auto metal=crafted?Surface::ForgedSteel:Surface::Steel;
    const auto hide=crafted?Surface::TannedLeather:Surface::Leather;
    const Color cloth=snapshot.life==Life::Alive?(crafted?Color{54,73,83,255}:Color{57,78,88,255}):Color{101,101,103,255};
    const Color leather=crafted?Color{74,53,37,255}:Color{65,49,36,255};
    const Color steel=crafted?Color{129,139,141,255}:Color{134,153,157,255};
    const Color trim{158,119,67,255},skin{184,138,104,255};
    const Color trousers{61,64,65,255},darkSteel=crafted?Color{88,98,101,255}:Color{82,101,106,255};
    const float l=pose.step(),r=pose.step(3.14159265f),swing=pose.swing();
    const bool contactGait=naturalGait&&crafted;
    const auto gait=contactGait?aincrad_render::humanGait(pose):aincrad_render::HumanGait{};
    const float bob=contactGait?gait.bob:.025f*std::abs(l);
    // One joint source for the leg mesh and every attached plate.
    const auto legJoints=[&](unsigned i){
        const float side=i?1.f:-1.f,step=i?r:l;
        const auto joint=[](aincrad_render::GaitJoint j){return Vec3{j.x,j.y,j.z};};
        const Vec3 hip=contactGait?joint(gait.legs[i].hip):Vec3{side*.11f,.92f+bob,0};
        const Vec3 knee=contactGait?joint(gait.legs[i].knee):Vec3{side*.115f,.51f+std::max(0.f,step)*.06f,step*.155f+.025f};
        const Vec3 foot=contactGait?joint(gait.legs[i].ankle):Vec3{side*.115f,.115f+std::max(0.f,step)*.08f,step*.27f};
        return std::array<Vec3,3>{hip,knee,foot};
    };
    // Hips/legs and belt remain root-aligned. Upper shell, shoulders,
    // and both arms share one rigid rig; the head counter-rotates
    // about an attached neck pivot instead of independently floating.
    ModelBuilder upper=m,head=m;
    if(crafted&&coherentTorso){
        const auto motion=aincrad_render::humanTorso(pose);
        if(motion.yaw!=0.f||motion.pitch!=0.f){
            const auto torsoBasis=yawPitchBasis(motion.yaw,motion.pitch);
            const Vec3 waist{0,1.02f+bob,0},neck{0,1.50f+bob,0};
            const auto anchor=waist+transform(torsoBasis,neck-waist);
            upper.setLocalRig(torsoBasis,waist,waist);
            head.setLocalRig(composeBasis(torsoBasis,yawPitchBasis(motion.headYaw,motion.headPitch)),neck,anchor);
        }
    }
    m.profile({0,bob,0},{},trousers,woven,{{.81f,0,0,0},{.88f,.185f,.13f,0},{.99f,.197f,.137f,0},{1.08f,.16f,.125f,0},{1.12f,0,0,0}});
    if(detailed&&crafted)upper.paddedJacket(bob,snapshot.life==Life::Alive,woven);
    else upper.profile({0,bob,0},{},cloth,woven,{{.96f,0,0,0},{1.01f,.174f,.12f,0},{1.13f,.177f,.127f,0},
        {1.29f,.224f,.148f,.008f},{1.40f,.239f,.132f,0},{1.48f,.135f,.088f,0},{1.52f,0,0,0}});
    // Fitted chest/back and overlapping lower armor bands, with a belt.
    const bool sculptArmor=detailed&&crafted&&fittedCuirass;
    if(sculptArmor)upper.cuirass(bob,metal);
    else upper.profile({0,bob,0},{},darkSteel,metal,{{1.05f,0,0,0},{1.075f,.181f,.139f,0},
        {1.18f,.198f,.143f,.004f},{1.32f,.242f,.165f,.012f},{1.41f,.225f,.147f,0},{1.47f,.14f,.100f,0},{1.49f,0,0,0}},false,crafted&&detailed?.026f:0.f);
    if(detailed){
        if(!sculptArmor)for(float y:{1.09f,1.17f})upper.profile({0,bob,0},{},steel,metal,{{y-.03f,0,0,0},
            {y-.018f,.191f+(y-1.09f)*.22f,.146f,0},{y+.008f,.199f+(y-1.09f)*.22f,.153f,0},{y+.022f,0,0,0}},false,crafted?.022f:0.f);
        // Two articulated, curved hip tassets; not a rigid skirt.
        for(float side:{-1.f,1.f}){
            const Vec3 top{side*.155f,1.00f+bob,.008f},bottom{side*.173f,.77f+bob,-.018f};
            if(crafted&&fittedTassets){
                const auto joints=legJoints(side>0?1u:0u);
                m.fittedTasset(joints[0],joints[1],bob,side>0,metal,hide);
            }else if(crafted)m.tasset(side,bob,darkSteel,steel,metal);
            else m.fittedLimb(top,bottom,.10f,.155f,cloth,woven,.80f);
        }
    }
    m.profile({0,bob,0},{},leather,hide,{{.981f,0,0,0},{.989f,.197f,.143f,0},{1.032f,.198f,.144f,0},{1.04f,0,0,0}});
    if(crafted&&detailed){
        // Rectangular bronze buckle with a real opening and a tongue.
        // It replaces the old round solid ornament at the same anchor.
        const float y=1.012f+bob,z=.160f;
        const auto strip=[&](float l,float r,float b,float t,Color color){
            const Vec3 a{l,y+b,z},b0{l,y+t,z},c{r,y+t,z},d{r,y+b,z};
            m.flat(a,b0,c,color,metal);m.flat(a,c,d,color,metal);
        };
        strip(-.047f,.047f,.021f,.032f,trim);strip(-.047f,.047f,-.032f,-.021f,trim);
        strip(-.047f,-.035f,-.021f,.021f,trim);strip(.035f,.047f,-.021f,.021f,trim);
        strip(-.034f,.041f,-.005f,.005f,trim);
        // Small contrasting fasteners against the lower breastplate.
        if(!sculptArmor)for(float side:{-1.f,1.f}){
            upper.oval({side*.126f,1.205f+bob,.128f},{.014f,.014f,.010f},trim,metal);
            upper.oval({side*.149f,1.385f+bob,.131f},{.014f,.014f,.010f},trim,metal);
        }
    }else m.oval({0,1.011f+bob,.148f},{.047f,.032f,.019f},trim,metal);
    // Adult head proportions with a jaw, cheek plane, narrower neck and
    // a close-fitting hair silhouette. Original character design.
    const auto skinSurface=detailed&&crafted&&sculpted&&humanSkin?Surface::HumanSkin:Surface::Skin;
    if(detailed&&crafted&&sculpted&&imported){
        // This conforming head includes its own ears and cropped neck;
        // retain the authored armor/collar and existing body/pose.
        head.importedHumanHead(*imported,bob,skinSurface,eyeLight);
    }else{
    head.fittedLimb({0,1.43f+bob,0},{0,1.61f+bob,0},.068f,.070f,skin,skinSurface,.94f);
    if(detailed&&crafted&&sculpted)head.humanHead(bob,skin,sweptHair,skinSurface);
    else {
    head.profile({0,bob,0},{},skin,Surface::Skin,{{1.552f,0,0,.025f},{1.58f,.074f,.077f,.024f},
        {1.64f,.10f,.098f,.009f},{1.72f,.115f,.112f,0},{1.80f,.112f,.108f,-.004f},{1.865f,.080f,.077f,-.005f},{1.898f,0,0,0}});
    head.profile({0,bob,0},{},{44,35,27,255},crafted?Surface::Fur:hide,{{1.70f,0,0,-.067f},{1.73f,.108f,.068f,-.048f},
        {1.80f,.123f,.114f,-.006f},{1.866f,.104f,.095f,-.008f},{1.909f,0,0,-.009f}});
    if(detailed){
        head.oval({0,1.68f+bob,.112f},{.022f,.037f,.027f},skin,Surface::Skin);
        for(float x:{-.052f,.052f}){
            head.oval({x,1.724f+bob,.100f},{.023f,.010f,.012f},{63,50,42,255},Surface::Flat);
            head.oval({x*2.14f,1.672f+bob,-.015f},{.016f,.037f,.024f},skin,Surface::Skin);
        }
        head.oval({0,1.617f+bob,.105f},{.030f,.008f,.010f},{128,78,65,255},Surface::Skin);
    }
    }
    }
    for(int i=0;i<2;i++){
        const float side=i==0?-1.f:1.f,step=i==0?l:r;
        const auto joints=legJoints(unsigned(i));
        const auto hip=joints[0],knee=joints[1],foot=joints[2];
        const float armStep=contactGait?foot.z/(aincrad_render::humanCycleDistance*.25f):step;
        Basis bootBasis{};
        if(contactGait&&gait.legs[i].pitch!=0.f){
            const float c=std::cos(gait.legs[i].pitch),s=std::sin(gait.legs[i].pitch);
            bootBasis={{1,0,0},{0,c,s},{0,-s,c}};
        }
        m.fittedLimb(hip,knee,.100f,.113f,trousers,woven,.73f);
        if(detailed&&crafted&&fittedBoots)m.fittedBootAndGreave(knee,foot,bootBasis,hide,metal);
        else{
            m.fittedLimb(knee,foot,.078f,.085f,leather,hide,.70f);
            if(detailed)m.oval(knee+Vec3{0,0,.055f},{.082f,.071f,.064f},darkSteel,metal);
            m.profile(foot,bootBasis,leather,hide,{{-.10f,0,0,.065f},{-.085f,.078f,.146f,.056f},
                {-.02f,.087f,.149f,.056f},{.075f,.065f,.086f,.005f},{.12f,0,0,0}});
        }
        Vec3 shoulder{side*.23f,1.40f+bob,0};
        Vec3 elbow{side*.292f,1.12f+bob,-armStep*.13f},hand{side*.30f,.865f+bob,-armStep*.23f};
        Vec3 weaponDir{.12f,-.52f,.62f};
        const bool fixedArms=crafted&&articulatedArms;
        if(fixedArms){
            const auto arm=aincrad_render::humanArm(unsigned(i),armStep,bob,pose.attackAge);
            const auto convert=[](aincrad_render::ArmJoint p){return Vec3{p.x,p.y,p.z};};
            shoulder=convert(arm.shoulder);elbow=convert(arm.elbow);
            hand=convert(arm.wrist);weaponDir=convert(arm.weapon);
        }else if(i==1&&pose.attackAge<.36f){
            const float a=1.7f-3.0f*(pose.attackAge/.36f);
            elbow={.33f,1.30f+bob,.15f+swing*.12f};
            hand={.37f+.20f*std::sin(a),1.16f+bob+.16f*swing,.25f+.36f*swing};
            weaponDir={std::sin(a),.15f,std::cos(a)};
        }
        upper.fittedLimb(shoulder,elbow,.085f,.087f,cloth,woven,.66f);
        const bool bracer=crafted&&detailed&&fittedVambraces;
        if(bracer)upper.fittedVambrace(elbow,hand,i==1,hide,metal);
        else upper.fittedLimb(elbow,hand,.069f,.071f,leather,hide,.64f);
        if(crafted&&detailed&&fittedPauldrons)upper.fittedPauldron(shoulder,elbow,i==1,metal);
        else if(crafted&&detailed){
            // Legacy layered pauldron follows upper-arm orientation in
            // the run and attack poses, not an independent shoulder ball.
            const Basis axis=limbBasis(shoulder,elbow);
            const auto cap=shoulder+Vec3{side*.026f,.014f,0};
            upper.profile(cap,axis,steel,metal,{{-.075f,0,0,0},{-.042f,.083f,.108f,0},
                {.018f,.114f,.136f,0},{.067f,.113f,.128f,0},{.092f,.096f,.109f,0},{.111f,0,0,0}});
            upper.profile(cap,axis,darkSteel,metal,{{.054f,0,0,0},{.067f,.115f,.130f,0},
                {.088f,.105f,.119f,0},{.113f,.089f,.106f,0},{.128f,0,0,0}});
        }else upper.oval(shoulder+Vec3{side*.035f,.016f,0},{.111f,.092f,.137f},steel,metal);
        if(detailed){
            upper.fittedLimb(shoulder+(elbow-shoulder)*(crafted?.36f:.2f),shoulder+(elbow-shoulder)*(crafted?.69f:.53f),.092f,.097f,darkSteel,metal,.91f);
            if(!bracer)upper.fittedLimb(elbow+(hand-elbow)*.16f,elbow+(hand-elbow)*.79f,.072f,.076f,steel,metal,.78f);
        }
        Basis gripBasis=limbBasis(elbow,hand);
        if((fixedArms||(crafted&&detailed&&fittedGloves))&&i==1){
            // Match the sword shaft/edge frame for both arm paths.
            // The articulated direction stays away from the vertical
            // helper-axis switch; the legacy pose uses the sword's
            // own fallback convention rather than a separate frame.
            const auto d=norm(weaponDir),side=norm(cross(d,std::abs(d.y)<.85f?Vec3{0,1,0}:Vec3{0,0,1}));
            gripBasis={side,d,cross(side,d)};
        }
        if(crafted&&detailed&&fittedGloves)upper.fittedGlove(hand,gripBasis,i==1,hide,metal);
        else upper.oval(hand,{.048f,.074f,.053f},leather,hide,gripBasis);
        if(i==1)upper.sword(hand,weaponDir,crafted,sculptedSword);
    }
}
template<class Mesh>
void boarModel(Mesh& mesh,const aincrad_render::DrawEnemy& enemy,bool detailed,bool natural=true,bool cache=true,bool fullGeometry=true,bool cuppedEars=true,bool recessedSnout=true,bool attachedEyes=true,bool clovenHooves=true,bool contactGait=true,bool authoredCoat=true,bool continuousContour=true,bool sculptedUpperLegs=true){
    const auto& pose=enemy.pose;
    const float scale=enemy.maxHp>40?1.32f:1.f;
    const Color fur=enemy.maxHp>40?Color{111,72,59,255}:Color{85,72,57,255};
    const Color dark{45,39,33,255},snout{113,89,77,255},ivory{218,202,161,255};
    const auto coat=natural?Surface::Fur:Surface::Leather;
    ModelBuilder m(mesh,enemy.position,pose.heading,scale,detailed&&fullGeometry,cache);
    const bool articulated=detailed&&natural&&contactGait;
    const auto gait=articulated?aincrad_render::boarGait(pose,scale):aincrad_render::BoarGait{};
    const float bob=articulated?gait.bob:.022f*std::abs(pose.step());
    // A continuous longitudinal body: narrow rump, high shoulder ridge,
    // wedge-shaped head, pronounced jowls, and broad flat snout.
    const Basis forward{{1,0,0},{0,0,1},{0,-1,0}};
    const bool joined=natural&&authoredCoat&&continuousContour;
    if(joined)m.boarContour(bob,enemy.maxHp>40);
    else {
        m.boarBody(bob,fur,coat,natural,enemy.maxHp>40,authoredCoat);
        m.boarHead(bob,fur,coat,natural);
    }
    const bool sculptSnout=detailed&&natural&&recessedSnout;
    if(sculptSnout)m.boarSnout(bob);
    else m.oval({0,.46f+bob,1.15f},{.145f,.103f,.045f},snout,Surface::Leather);
    for(float side:{-1.f,1.f}){
        if(detailed){
            if(natural){
                // Smaller eyes with a surrounding pigmented brow and
                // cupped ears. Only the prior snout uses separate nostrils.
                if(!sculptSnout)m.oval({side*.063f,.485f+bob,1.188f},{.022f,.014f,.007f},dark,Surface::Flat);
                if(attachedEyes)m.boarEye(bob,side>0);
                else {
                    m.oval({side*.234f,.758f+bob,.715f},{.035f,.028f,.032f},dark,coat);
                    m.oval({side*.260f,.759f+bob,.722f},{.013f,.014f,.017f},{22,17,12,255},Surface::Flat);
                }
                if(cuppedEars)m.boarEar(bob,side>0,coat);
                else {
                    const Vec3 earRoot{side*.205f,.84f+bob,.50f},earTip{side*.34f,1.09f+bob,.37f};
                    m.fittedLimb(earRoot,earTip,.074f,.032f,dark,coat,.22f);
                    m.flat({side*.20f,.88f+bob,.52f},{side*.265f,.89f+bob,.49f},{side*.32f,1.045f+bob,.414f},{94,67,57,255},Surface::Leather);
                }
                // A single tapered curved profile. The sagittal offsets
                // bend the ivory tip upward without two intersecting joints.
                m.profile({side*.196f,.43f+bob,.88f},forward,ivory,Surface::Skin,
                    {{0,0,0,0},{.04f,.041f,.038f,.015f},{.11f,.037f,.032f,.049f},
                     {.17f,.027f,.024f,.051f},{.22f,.015f,.014f,-.009f},{.25f,0,0,-.104f}});
            }else{
                m.oval({side*.063f,.485f+bob,1.186f},{.029f,.020f,.009f},dark,Surface::Flat);
                m.oval({side*.238f,.757f+bob,.715f},{.026f,.022f,.029f},{31,24,18,255},Surface::Flat);
                // Flattened pointed ears and two-segment curved tusks.
                m.fittedLimb({side*.21f,.85f+bob,.49f},{side*.345f,1.08f+bob,.38f},.084f,.035f,dark,Surface::Leather,.36f);
                const Vec3 root{side*.155f,.43f+bob,.91f},bend{side*.218f,.37f+bob,1.025f},tip{side*.234f,.53f+bob,1.12f};
                m.fittedLimb(root,bend,.043f,.040f,ivory,Surface::Flat,.83f);
                m.fittedLimb(bend,tip,.032f,.030f,ivory,Surface::Flat,.12f);
            }
        }
    }
    if(detailed&&natural&&fullGeometry){
        // Stagger short tapered bristle clumps across the actual shoulder
        // ridge. Layering and varied lengths avoid the old even comb.
        for(int i=0;i<11;i++){
            float t=float(i)/10.f,z=-.43f+.89f*t;
            // Interpolate the existing longitudinal dorsal silhouette.
            // Profile sectors have their uppermost vertices at sin(72°).
            const auto top=[joined](float x){
                const std::array<float,4> pos{-.49f,-.10f,.29f,joined?.48f:.52f};
                const std::array<float,4> y{.9034f,.9524f,1.074f,joined?.925317f:.996f};
                for(unsigned k=1;k<pos.size();k++)if(x<=pos[k])
                    return y[k-1]+(y[k]-y[k-1])*(x-pos[k-1])/(pos[k]-pos[k-1]);
                return y.back();
            };
            const float ridge=top(z);
            for(int strand=0;strand<3;strand++){
                const float offset=(strand-1)*.042f;
                const float baseY=ridge-.012f-std::abs(offset)*.16f+bob;
                const float height=.038f+.055f*float((i*37+strand*17)%11)/10.f;
                const float skew=.012f*float((i+strand)%3-1);
                const Color bristle=shade(dark,.85f+.12f*strand);
                m.flat({offset-.011f,baseY,z+.012f},{offset+.011f,baseY,z-.009f},
                    {offset+skew,baseY+height,z-.056f-.02f*strand},bristle,Surface::Flat);
            }
        }
    }else if(detailed&&fullGeometry)for(int i=0;i<10;i++){
        const float z=-.43f+.087f*i,y=.94f+bob+.16f*float(i)/10.f;
        const float height=.045f+.035f*float((i*37)%7)/6.f;
        const Vec3 a{-.033f,y,z},b{.033f,y,z},tip{.009f*float(i%3-1),y+height,z-.09f};
        m.flat(a,b,tip,dark,Surface::Flat);
    }
    for(int i=0;i<4;i++){
        const float side=i%2==0?-1.f:1.f,front=i<2?1.f:-1.f;
        const float step=pose.step(i==0||i==3?0.f:3.14159265f);
        Vec3 shoulder{side*.255f,.51f+bob,front*.39f},knee{side*.27f,.30f+bob,front*.38f+step*.09f-front*.055f};
        Vec3 foot{side*.27f,.09f+std::max(0.f,step)*.055f,front*.39f+step*.21f};
        if(articulated){
            const auto& l=gait.legs[unsigned(i)];
            const auto convert=[](aincrad_render::BoarJoint p){return Vec3{p.x,p.y,p.z};};
            shoulder=convert(l.hip);knee=convert(l.knee);foot=convert(l.hoof);
        }
        if(natural&&sculptedUpperLegs)m.boarUpperLeg(shoulder,knee,front>0,enemy.maxHp>40);
        else m.fittedLimb(shoulder,knee,.109f,.133f,fur,coat,.55f);
        m.fittedLimb(knee,foot,.061f,.071f,shade(fur,.70f),coat,.72f);
        if(detailed&&natural&&clovenHooves)m.boarHoof(foot);
        else for(float toe:{-.028f,.028f})m.oval(foot+Vec3{toe,-.020f,.016f},{.034f,.068f,.090f},dark,Surface::Leather);
    }
    m.fittedLimb({0,.67f+bob,-.75f},{0,.53f+bob,-.95f},.043f,.040f,dark,coat,.34f);
}
// Actor keys use exact finite values, including signed zero, not a
// tolerance that could freeze slow movement.
bool meshFloatEqual(float x,float y){
    return std::isfinite(x)&&std::isfinite(y)&&std::memcmp(&x,&y,sizeof x)==0;
}
bool meshPositionEqual(cardinal::Vec2 x,cardinal::Vec2 y){
    return meshFloatEqual(x.x,y.x)&&meshFloatEqual(x.z,y.z);
}
bool actorPoseEqual(const aincrad_render::ActorPose& x,const aincrad_render::ActorPose& y){
    return meshFloatEqual(x.heading,y.heading)&&meshFloatEqual(x.phase,y.phase)&&
        meshFloatEqual(x.stride,y.stride)&&meshFloatEqual(x.attackAge,y.attackAge);
}
// Every current player rig's strike has exactly completed at 0.36s:
// the legacy swing returns literal zero, the articulated sweep/ease
// clamps at its endpoint. Ages beyond this boundary produce identical
// geometry, unlike an approximate pose tolerance.
bool playerMeshPoseEqual(const aincrad_render::ActorPose& x,const aincrad_render::ActorPose& y){
    const bool completed=std::isfinite(x.attackAge)&&std::isfinite(y.attackAge)&&
        x.attackAge>=aincrad_render::armSwingDuration&&y.attackAge>=aincrad_render::armSwingDuration;
    return meshFloatEqual(x.heading,y.heading)&&meshFloatEqual(x.phase,y.phase)&&
        meshFloatEqual(x.stride,y.stride)&&(completed||meshFloatEqual(x.attackAge,y.attackAge));
}
bool boarPoseEqual(const aincrad_render::DrawEnemy& x,const aincrad_render::DrawEnemy& y){
    return x.visible==y.visible&&x.maxHp==y.maxHp&&meshPositionEqual(x.position,y.position)&&actorPoseEqual(x.pose,y.pose);
}
// A small per-slot/per-tier cache complements the whole-world fast path.
// A moving actor does not copy its just-generated mesh into storage: only
// a second identical key promotes it. Cached indices are local to its
// chunk and are rebased every time other actors appear/disappear.
struct BoarMeshCache {
    using Mesh=aincrad_render::IndexedMesh;
    struct Entry {
        aincrad_render::DrawEnemy key{};
        bool detailed{},natural{},profiles{},seen{},ready{};
        Mesh mesh;
        aincrad_render::Bounds bounds;
    };
    std::array<std::array<Entry,2>,3> entries{};
    std::uint64_t builds{},reuses{},promotions{};
    void reset(){
        for(auto& slot:entries)for(auto& e:slot){e.seen=false;e.ready=false;}
    }
    void append(unsigned slot,Mesh& target,std::vector<aincrad_render::SpatialRange>& ranges,
                const aincrad_render::DrawEnemy& enemy,bool detailed,bool natural,bool profiles,bool full){
        using namespace aincrad_render;
        auto& e=entries[slot][full?1:0];
        const bool same=e.seen&&e.detailed==detailed&&e.natural==natural&&e.profiles==profiles&&boarPoseEqual(e.key,enemy);
        const auto first=target.indices.size(),base=target.vertices.size();
        if(same&&e.ready){
            target.baseFor(e.mesh.vertices.size());
            target.vertices.insert(target.vertices.end(),e.mesh.vertices.begin(),e.mesh.vertices.end());
            for(auto index:e.mesh.indices)target.indices.push_back(static_cast<Index>(base+index));
            ranges.push_back({first,e.mesh.indices.size(),e.bounds});
            ++reuses;return;
        }
        boarModel(target,enemy,detailed,natural,profiles,full);
        SpatialRange range{first,target.indices.size()-first,{}};
        for(std::size_t i=base;i<target.vertices.size();++i)range.bounds.include(cullPoint(target.vertices[i]));
        ranges.push_back(range);++builds;
        e.ready=false;
        if(same){
            e.mesh.vertices.assign(target.vertices.begin()+base,target.vertices.end());
            e.mesh.indices.clear();
            for(std::size_t i=first;i<target.indices.size();++i)e.mesh.indices.push_back(static_cast<Index>(target.indices[i]-base));
            e.bounds=range.bounds;e.ready=true;++promotions;
        }
        e.key=enemy;e.detailed=detailed;e.natural=natural;e.profiles=profiles;e.seen=true;
    }
};
// Two fixed slots retain the player chunk for its selected camera and
// independent light-pass geometry. Match the actual model settings,
// rather than assuming the light tier or imported asset is immutable
// across quality/feature changes. Only an exact second key promotes.
struct PlayerGeometryOptions {
    bool detailed{},crafted{},sculpted{},profiles{},hair{},skin{};
    const ModelBuilder::ImportedHead* head{};
    bool cuirass{},gait{},arms{},torso{},boots{},gloves{},tassets{},pauldrons{},eyes{},vambraces{true};
    auto fields()const{
        return std::tie(detailed,crafted,sculpted,profiles,hair,skin,head,
            cuirass,gait,arms,torso,boots,gloves,tassets,pauldrons,eyes,vambraces);
    }
};
struct PlayerMeshCache {
    using Mesh=aincrad_render::IndexedMesh;
    struct Entry {
        cardinal::Vec2 position{};
        aincrad_render::ActorPose pose{};
        cardinal::Life life{};
        PlayerGeometryOptions options{};
        bool seen{},ready{};
        Mesh mesh;
        aincrad_render::Bounds bounds;
    };
    std::array<Entry,2> entries{};
    unsigned recent{};
    std::uint64_t builds{},reuses{},promotions{};
    void reset(){for(auto& e:entries){e.seen=false;e.ready=false;}recent=0;}
    void append(Mesh& target,std::vector<aincrad_render::SpatialRange>& ranges,
                const aincrad_render::DrawSnapshot& snapshot,const PlayerGeometryOptions& o){
        using namespace aincrad_render;
        // Keep the alternate shadow/head tier even when the camera tier
        // changes, and evict at most the less recently used slot.
        unsigned slot=1-recent;
        for(unsigned i=0;i<entries.size();++i){
            if(entries[i].seen&&entries[i].options.fields()==o.fields()){slot=i;break;}
            if(!entries[i].seen)slot=i;
        }
        recent=slot;
        auto& e=entries[slot];
        const bool same=e.seen&&e.options.fields()==o.fields()&&e.life==snapshot.life&&
            meshPositionEqual(e.position,snapshot.position)&&playerMeshPoseEqual(e.pose,snapshot.player);
        const auto first=target.indices.size(),base=target.vertices.size();
        if(same&&e.ready){
            target.baseFor(e.mesh.vertices.size());
            target.vertices.insert(target.vertices.end(),e.mesh.vertices.begin(),e.mesh.vertices.end());
            for(auto index:e.mesh.indices)target.indices.push_back(static_cast<Index>(base+index));
            ranges.push_back({first,e.mesh.indices.size(),e.bounds});++reuses;return;
        }
        playerModel(target,snapshot,o.detailed,o.crafted,o.sculpted,o.profiles,o.hair,o.skin,o.head,
            o.cuirass,o.gait,o.arms,o.torso,o.boots,o.gloves,o.tassets,o.pauldrons,o.eyes,o.vambraces);
        SpatialRange range{first,target.indices.size()-first,{}};
        for(std::size_t i=base;i<target.vertices.size();++i)range.bounds.include(cullPoint(target.vertices[i]));
        ranges.push_back(range);++builds;
        e.ready=false;
        if(same){
            e.mesh.vertices.assign(target.vertices.begin()+base,target.vertices.end());
            e.mesh.indices.clear();
            for(std::size_t i=first;i<target.indices.size();++i)e.mesh.indices.push_back(static_cast<Index>(target.indices[i]-base));
            e.bounds=range.bounds;e.ready=true;++promotions;
        }
        e.position=snapshot.position;e.pose=snapshot.player;e.life=snapshot.life;
        e.options=o;e.seen=true;
    }
    std::size_t retainedBytes()const{
        std::size_t bytes=0;
        for(const auto& e:entries)bytes+=e.mesh.vertices.capacity()*sizeof(aincrad_render::Vertex)+e.mesh.indices.capacity()*sizeof(aincrad_render::Index);
        return bytes;
    }
};
template<class Mesh>
void makeDynamicWorld(const aincrad_render::DrawSnapshot& snapshot,Mesh& world,bool detailed,
                      std::vector<aincrad_render::SpatialRange>& ranges,bool natural=true,bool crafted=true,bool sculpted=true,bool cache=true,
                      const aincrad_render::ActorDetail& full=aincrad_render::fullActors,bool sweptHair=true,bool humanSkin=true,const ModelBuilder::ImportedHead* imported=nullptr,bool fittedCuirass=true,bool naturalGait=true,bool articulatedArms=true,bool coherentTorso=true,bool fittedBoots=true,bool fittedGloves=true,bool fittedTassets=true,bool fittedPauldrons=true,bool eyeLight=true,BoarMeshCache* boars=nullptr,PlayerMeshCache* player=nullptr,bool fittedVambraces=true){
    world.clear();ranges.clear();
    const auto actor=[&](auto build){
        if constexpr(std::is_same_v<Mesh,aincrad_render::IndexedMesh>){
            const std::size_t first=world.indices.size(),vertexStart=world.vertices.size();
            build();
            aincrad_render::SpatialRange range{first,world.indices.size()-first,{}};
            for(std::size_t i=vertexStart;i<world.vertices.size();i++)range.bounds.include(aincrad_render::cullPoint(world.vertices[i]));
            if(range.count)ranges.push_back(range);
        }else{
            const std::size_t first=world.size();build();
            aincrad_render::SpatialRange range{first,world.size()-first,{}};
            for(std::size_t i=first;i<world.size();i++)for(const auto& p:{world[i].a,world[i].b,world[i].c})
                range.bounds.include(aincrad_render::cullPoint(p));
            if(range.count)ranges.push_back(range);
        }
    };
    for(std::size_t i=0;i<snapshot.enemies.size();++i){
        const auto& enemy=snapshot.enemies[i];
        if(!enemy.visible)continue;
        if constexpr(std::is_same_v<Mesh,aincrad_render::IndexedMesh>){
            if(boars){boars->append(unsigned(i),world,ranges,enemy,detailed,natural,cache,full[i]);continue;}
        }
        actor([&](){boarModel(world,enemy,detailed,natural,cache,full[i]);});
    }
    if constexpr(std::is_same_v<Mesh,aincrad_render::IndexedMesh>){
        if(player){
            player->append(world,ranges,snapshot,{detailed,crafted,sculpted,cache,sweptHair,humanSkin,imported,
                fittedCuirass,naturalGait,articulatedArms,coherentTorso,fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,fittedVambraces});
            return;
        }
    }
    actor([&](){playerModel(world,snapshot,detailed,crafted,sculpted,cache,sweptHair,humanSkin,imported,fittedCuirass,naturalGait,articulatedArms,coherentTorso,fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,fittedVambraces);});
}
// Build the fixed compact light-pass mesh and selected camera mesh in
// lockstep. Shared actors (especially the expensive player head) are
// generated once, then copied with local index rebasing. Only actors whose
// camera and fixed caster tier differ require a second tessellation. Both meshes have their own complete bounds.
void makeAdaptiveGpuWorld(const aincrad_render::DrawSnapshot& snapshot,
                          aincrad_render::IndexedMesh& scene,aincrad_render::IndexedMesh& light,
                          std::vector<aincrad_render::SpatialRange>& sr,std::vector<aincrad_render::SpatialRange>& lr,
                          const aincrad_render::ActorDetail& full,bool crafted,bool sculpted,bool cache,bool sweptHair=true,bool humanSkin=true,const ModelBuilder::ImportedHead* imported=nullptr,const ModelBuilder::ImportedHead* fixedHead=nullptr,bool compactBoarCaster=true,bool natural=true,bool fittedCuirass=true,bool naturalGait=true,bool articulatedArms=true,bool coherentTorso=true,bool fittedBoots=true,bool fittedGloves=true,bool fittedTassets=true,bool fittedPauldrons=true,bool eyeLight=true,BoarMeshCache* boars=nullptr,PlayerMeshCache* player=nullptr,bool fittedVambraces=true){
    using namespace aincrad_render;
    scene.clear();light.clear();sr.clear();lr.clear();
    const auto build=[](IndexedMesh& target,std::vector<SpatialRange>& ranges,auto generate){
        const auto first=target.indices.size(),base=target.vertices.size();
        generate();
        SpatialRange range{first,target.indices.size()-first,{}};
        for(std::size_t i=base;i<target.vertices.size();++i)range.bounds.include(cullPoint(target.vertices[i]));
        ranges.push_back(range);
        return base;
    };
    const auto copy=[](IndexedMesh& target,std::vector<SpatialRange>& ranges,
                        const IndexedMesh& source,const SpatialRange& range,std::size_t base){
        const auto newBase=target.baseFor(source.vertices.size()-base);
        const auto first=target.indices.size();
        target.vertices.insert(target.vertices.end(),source.vertices.begin()+base,source.vertices.end());
        for(std::size_t i=range.first;i<range.first+range.count;++i)
            target.indices.push_back(static_cast<Index>(newBase+(source.indices[i]-base)));
        ranges.push_back({first,range.count,range.bounds});
    };
    for(std::size_t i=0;i<snapshot.enemies.size();++i){
        const auto& enemy=snapshot.enemies[i];
        if(!enemy.visible)continue;
        const bool lightFull=!compactBoarCaster&&full[i];
        const auto base=light.vertices.size();
        if(boars)boars->append(unsigned(i),light,lr,enemy,true,natural,cache,lightFull);
        else build(light,lr,[&](){boarModel(light,enemy,true,natural,cache,lightFull);});
        if(full[i]!=lightFull){
            if(boars)boars->append(unsigned(i),scene,sr,enemy,true,natural,cache,full[i]);
            else build(scene,sr,[&](){boarModel(scene,enemy,true,natural,cache,full[i]);});
        }else copy(scene,sr,light,lr.back(),base);
    }
    const auto appendPlayer=[&](IndexedMesh& target,std::vector<SpatialRange>& ranges,const ModelBuilder::ImportedHead* head){
        if(player)player->append(target,ranges,snapshot,{true,crafted,sculpted,cache,sweptHair,humanSkin,head,
            fittedCuirass,naturalGait,articulatedArms,coherentTorso,fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,fittedVambraces});
        else build(target,ranges,[&](){playerModel(target,snapshot,true,crafted,sculpted,cache,sweptHair,humanSkin,head,
            fittedCuirass,naturalGait,articulatedArms,coherentTorso,fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,fittedVambraces);});
    };
    const auto base=scene.vertices.size();
    appendPlayer(scene,sr,imported);
    if(fixedHead&&fixedHead!=imported)appendPlayer(light,lr,fixedHead);
    else copy(light,lr,scene,sr.back(),base);
}
// Exact, one-frame memoization of the complete actor payload. Camera and
// meadow wind advance independently of actors; only the selected geometry
// tiers (not the camera transform) enter the key. No quantized poses.
struct ActorMeshOptions {
    bool rich{},mixed{},adaptive{},natural{},crafted{},sculpted{},profiles{},hair{},skin{};
    bool cuirass{},gait{},arms{},torso{},boots{},gloves{},tassets{},pauldrons{},eyes{};
    aincrad_render::ActorDetail full{};
    const ModelBuilder::ImportedHead *head{},*caster{};
    bool vambraces{true};
    auto fields()const{
        return std::tie(rich,mixed,adaptive,natural,crafted,sculpted,profiles,hair,skin,
            cuirass,gait,arms,torso,boots,gloves,tassets,pauldrons,eyes,full,head,caster,vambraces);
    }
};
bool sameMeshPose(const aincrad_render::DrawSnapshot& a,const aincrad_render::DrawSnapshot& b){
    if(a.life!=b.life||!meshPositionEqual(a.position,b.position)||!actorPoseEqual(a.player,b.player))return false;
    for(std::size_t i=0;i<a.enemies.size();++i){
        const auto& x=a.enemies[i];const auto& y=b.enemies[i];
        if(x.visible!=y.visible||(x.visible&&!boarPoseEqual(x,y)))return false;
    }
    return true;
}
struct ActorWorldCache {
    aincrad_render::DrawSnapshot previous{};
    ActorMeshOptions options{};
    bool valid{};
    BoarMeshCache boars;
    PlayerMeshCache player;
    std::uint64_t builds{},reuses{};
    void reset(){valid=false;boars.reset();player.reset();}
    bool update(const aincrad_render::DrawSnapshot& s,const ActorMeshOptions& o,RenderScratch& scratch,bool enabled,bool playerChunks=true){
        if(!enabled||!playerChunks)player.reset();
        if(enabled&&valid&&o.fields()==options.fields()&&sameMeshPose(previous,s)){
            ++reuses;return o.mixed;
        }
        valid=false;
        if(!enabled)boars.reset();
        auto* parts=enabled?&boars:nullptr;
        auto* playerParts=enabled&&playerChunks?&player:nullptr;
        if(o.mixed){
            makeAdaptiveGpuWorld(s,scratch.gpuDynamic,scratch.gpuActorCasters,scratch.actorRanges,scratch.actorCasterRanges,
                o.full,o.crafted,o.sculpted,o.profiles,o.hair,o.skin,o.head,o.caster,o.adaptive,o.natural,
                o.cuirass,o.gait,o.arms,o.torso,o.boots,o.gloves,o.tassets,o.pauldrons,o.eyes,parts,playerParts,o.vambraces);
        }else{
            scratch.gpuActorCasters.clear();scratch.actorCasterRanges.clear();
            makeDynamicWorld(s,scratch.gpuDynamic,o.rich,scratch.actorRanges,o.natural,o.crafted,o.sculpted,
                o.profiles,o.full,o.hair,o.skin,o.head,o.cuirass,o.gait,o.arms,o.torso,o.boots,o.gloves,o.tassets,o.pauldrons,o.eyes,parts,playerParts,o.vambraces);
        }
        ++builds;
        if(enabled){previous=s;options=o;valid=true;}
        return o.mixed;
    }
};
constexpr std::size_t importedActorTriangleBudget=11650;
bool validModelMesh(const std::vector<Triangle>& mesh,std::size_t limit=8500){
    if(mesh.empty()||mesh.size()>limit)return false;
    unsigned smoothFaces=0;
    for(const auto& t:mesh){
        for(const auto& p:{t.a,t.b,t.c})if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return false;
        if(t.smooth){
            const Vec3 area=cross(t.b-t.a,t.c-t.a);
            if(!std::isfinite(dot(area,area))||dot(area,area)<1e-14f)return false;
            ++smoothFaces;
            for(auto n:t.smoothNormals)if(!std::isfinite(dot(n,n))||std::abs(dot(n,n)-1.f)>.002f)return false;
            for(auto uv:t.localUv)if(uv[0]<0||uv[0]>1||uv[1]<0||uv[1]>1)return false;
        }
    }
    return smoothFaces>100;
}
bool validModelMesh(const aincrad_render::IndexedMesh& mesh,std::size_t limit=8500){
    if(!mesh.valid()||mesh.indices.size()>limit*3||mesh.vertices.size()>=mesh.indices.size())return false;
    for(const auto& v:mesh.vertices){
        const float n=v.nx*v.nx+v.ny*v.ny+v.nz*v.nz;
        if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||
           !std::isfinite(n)||std::abs(n-1.f)>.002f||!std::isfinite(v.u)||!std::isfinite(v.v))return false;
    }
    for(std::size_t i=0;i<mesh.indices.size();i+=3){
        const auto& a=mesh.vertices[mesh.indices[i]],&b=mesh.vertices[mesh.indices[i+1]],&c=mesh.vertices[mesh.indices[i+2]];
        const Vec3 area=cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
        if(!std::isfinite(dot(area,area))||dot(area,area)<1e-14f)return false;
    }
    return true;
}
// Compare actual render inputs rather than object padding. The circle
// cache must preserve the complete indexed and SDL mesh payload.
bool sameActorVertices(const aincrad_render::IndexedMesh& a,const aincrad_render::IndexedMesh& b){
    using V=aincrad_render::Vertex;
    static_assert(sizeof(V)==14*sizeof(float)&&std::is_trivially_copyable_v<V>);
    return a.indices==b.indices&&a.vertices.size()==b.vertices.size()&&
        std::memcmp(a.vertices.data(),b.vertices.data(),a.vertices.size()*sizeof(V))==0;
}
bool sameActorTriangles(const std::vector<Triangle>& a,const std::vector<Triangle>& b){
    if(a.size()!=b.size())return false;
    const auto point=[](Vec3 x,Vec3 y){return x.x==y.x&&x.y==y.y&&x.z==y.z;};
    const auto color=[](Color x,Color y){return x.r==y.r&&x.g==y.g&&x.b==y.b&&x.a==y.a;};
    for(std::size_t i=0;i<a.size();i++){
        const auto& x=a[i];const auto& y=b[i];
        if(!point(x.a,y.a)||!point(x.b,y.b)||!point(x.c,y.c)||!color(x.color,y.color)||
            x.surface!=y.surface||x.castsShadow!=y.castsShadow||x.smooth!=y.smooth||
            x.sharedPlane!=y.sharedPlane||x.fern!=y.fern||x.stoneFacing!=y.stoneFacing||x.blended!=y.blended||x.localUv!=y.localUv)return false;
        for(unsigned j=0;j<3;j++)if(!point(x.smoothNormals[j],y.smoothNormals[j])||!color(x.cornerColors[j],y.cornerColors[j]))return false;
    }
    return true;
}
bool clusteredWoodlandSmoke(){
    using namespace aincrad_render;
    const auto point=[](Vec3 a,Vec3 b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    const auto translated=[](Vec3 a,Vec3 b,Vec3 d){const auto e=b-a-d;return dot(e,e)<1e-8f;};
    const auto boundsEqual=[](const Bounds& a,const Bounds& b){
        return a.lo.x==b.lo.x&&a.lo.y==b.lo.y&&a.lo.z==b.lo.z&&a.hi.x==b.hi.x&&a.hi.y==b.hi.y&&a.hi.z==b.hi.z;
    };
    unsigned moves=0,exact=0,triangles=0,cardVertices=0;
    for(bool airy:{false,true}){
        const auto old=makeVegetation(true,airy,airy,true,true,true,true,true,false);
        const auto grove=makeVegetation(true,airy,airy,true,true,true,true,true,true);
        if(old.triangles.size()!=grove.triangles.size()||old.cards.size()!=grove.cards.size()||
           old.objects.size()!=grove.objects.size()||old.cardRanges.size()!=grove.cardRanges.size()||
           !completeVegetation(grove.objects,grove.triangles.size()))return false;
        for(unsigned i=0;i<old.objects.size();++i){
            const auto& a=old.objects[i];const auto& b=grove.objects[i];
            if(a.backdrop!=b.backdrop||a.groundCover!=b.groundCover||a.flower!=b.flower||a.detailExtent!=b.detailExtent)return false;
            const bool moved=i>=11&&i<29;
            Vec3 d{};
            if(moved){
                const auto p=backdrop_woodland::plot(i-11,false),q=backdrop_woodland::plot(i-11,true);
                d={q.x-p.x,backdrop_woodland::foundation(q)-visualGroundHeight(p.x,p.z,true),q.z-p.z};
                if(dot(d,d)<.01f||!a.backdrop)return false;
                ++moves;
            }else if(!boundsEqual(a.bounds,b.bounds))return false;else ++exact;
            const bool hasCards=i<old.cardRanges.size();
            if(hasCards&&!moved&&!boundsEqual(old.cardRanges[i].bounds,grove.cardRanges[i].bounds))return false;
            for(unsigned tier=0;tier<3;++tier){
                const auto x=a.levels[tier],y=b.levels[tier];
                if(x.first!=y.first||x.count!=y.count)return false;
                for(std::size_t j=x.first;j<x.first+x.count;++j){
                    const auto& p=old.triangles[j];const auto& q=grove.triangles[j];
                    if((moved?(!translated(p.a,q.a,d)||!translated(p.b,q.b,d)||!translated(p.c,q.c,d)):
                        (!point(p.a,q.a)||!point(p.b,q.b)||!point(p.c,q.c)))||
                        p.color.r!=q.color.r||p.color.g!=q.color.g||p.color.b!=q.color.b||p.color.a!=q.color.a||
                        p.surface!=q.surface||p.castsShadow!=q.castsShadow||p.smooth!=q.smooth||p.localUv!=q.localUv)return false;
                    for(unsigned k=0;k<3;++k)if(!point(p.smoothNormals[k],q.smoothNormals[k]))return false;
                    for(const auto v:{q.a,q.b,q.c})if(v.x<b.bounds.lo.x||v.y<b.bounds.lo.y||v.z<b.bounds.lo.z||
                        v.x>b.bounds.hi.x||v.y>b.bounds.hi.y||v.z>b.bounds.hi.z)return false;
                    triangles+=moved;
                }
                if(hasCards){
                    const auto c=old.cardRanges[i].levels[tier],e=grove.cardRanges[i].levels[tier];
                    if(c.first!=e.first||c.count!=e.count)return false;
                    for(std::size_t j=c.first;j<c.first+c.count;++j){
                        const auto& p=old.cards[j];const auto& q=grove.cards[j];
                        auto expected=p;expected.x=q.x;expected.y=q.y;expected.z=q.z;
                        if(std::memcmp(&expected,&q,sizeof(Vertex))!=0||
                            (moved?!translated({p.x,p.y,p.z},{q.x,q.y,q.z},d):!point({p.x,p.y,p.z},{q.x,q.y,q.z})))return false;
                        const auto& box=grove.cardRanges[i].bounds;
                        if(q.x<box.lo.x||q.y<box.lo.y||q.z<box.lo.z||q.x>box.hi.x||q.y>box.hi.y||q.z>box.hi.z)return false;
                        cardVertices+=moved;
                    }
                }
            }
        }
    }
    for(const auto flags:{std::array<bool,2>{false,true},std::array<bool,2>{true,false}}){
        const auto a=makeVegetation(flags[0],false,false,flags[1],true,true,false,true,false);
        const auto b=makeVegetation(flags[0],false,false,flags[1],true,true,false,true,true);
        if(!sameActorTriangles(a.triangles,b.triangles)||a.cards.size()!=b.cards.size()||
           (!a.cards.empty()&&std::memcmp(a.cards.data(),b.cards.data(),a.cards.size()*sizeof(Vertex))!=0))return false;
    }
    std::cout<<"Clustered backdrop: "<<moves<<" solid/airy moved trees, "<<exact<<" exact other objects, "
        <<triangles<<" translated faces, "<<cardVertices<<" translated card vertices; bounds, tiers, materials and legacy paths exact PASS\n";
    return moves==36&&exact>40&&triangles>1000&&cardVertices>1000;
}
bool variedTreeWorldSmoke(){
    using namespace aincrad_render;
    const auto fail=[](int line){std::cerr<<"Varied tree world check failed at "<<line<<"\n";return false;};
    const auto sameBounds=[](const Bounds& a,const Bounds& b){
        return a.lo.x==b.lo.x&&a.lo.y==b.lo.y&&a.lo.z==b.lo.z&&
            a.hi.x==b.hi.x&&a.hi.y==b.hi.y&&a.hi.z==b.hi.z;
    };
    const auto contains=[](const Bounds& bounds,Vec3 p){return p.x>=bounds.lo.x&&p.x<=bounds.hi.x&&
        p.y>=bounds.lo.y&&p.y<=bounds.hi.y&&p.z>=bounds.lo.z&&p.z<=bounds.hi.z;};
    unsigned transformed=0,rootCorners=0,cardVertices=0,trees=0;
    for(bool airy:{false,true}){
        const auto old=makeVegetation(true,airy,airy,true,true,true,true,false),
            varied=makeVegetation(true,airy,airy,true,true,true,true,true);
        if(old.triangles.size()!=varied.triangles.size()||old.cards.size()!=varied.cards.size()||
            old.objects.size()!=varied.objects.size()||old.cardRanges.size()!=varied.cardRanges.size()||
            !completeVegetation(varied.objects,varied.triangles.size()))return fail(__LINE__);
        for(unsigned i=0;i<old.objects.size();++i){
            const auto& o=old.objects[i];const auto& v=varied.objects[i];
            if(o.backdrop!=v.backdrop||o.groundCover!=v.groundCover||o.flower!=v.flower||o.detailExtent!=v.detailExtent)return fail(__LINE__);
            const bool isTree=i<29,hasCardRange=i<old.cardRanges.size();
            if(isTree&&!hasCardRange)return fail(__LINE__);
            if(!isTree&&!sameBounds(o.bounds,v.bounds))return fail(__LINE__);
            for(unsigned tier=0;tier<3;++tier){
                const auto x=o.levels[tier],y=v.levels[tier];
                const auto c=hasCardRange?old.cardRanges[i].levels[tier]:DrawSpan{};
                const auto d=hasCardRange?varied.cardRanges[i].levels[tier]:DrawSpan{};
                if(x.first!=y.first||x.count!=y.count||c.first!=d.first||c.count!=d.count)return fail(__LINE__);
                if(!isTree){
                    if(!sameActorTriangles(std::vector<Triangle>(old.triangles.begin()+x.first,old.triangles.begin()+x.first+x.count),
                        std::vector<Triangle>(varied.triangles.begin()+y.first,varied.triangles.begin()+y.first+y.count))||c.count)return fail(__LINE__);
                    continue;
                }
                float px,pz,scale,height;unsigned seed;
                if(i<11){const auto p=meadow_palette::tree(i);px=p.x;pz=p.z;scale=p.scale;height=0.f;seed=100u+i*63u;}
                else{const auto k=i-11;const float angle=float(k)*6.2831853f/18.f;
                    px=36.f*std::cos(angle);pz=36.f*std::sin(angle);height=visualGroundHeight(px,pz,true);
                    scale=1.15f+float(k%5)*.17f;seed=600u+k*37u;}
                const auto form=flora::treeForm(seed);
                const auto checkPoint=[&](Vec3 p,Vec3 q){
                    const flora::Point local{(p.x-px)/scale,(p.y-height)/scale,(p.z-pz)/scale};
                    const auto expect=flora::shapeTreePoint(local,form);
                    const auto diff=q-Vec3{px+expect.x*scale,height+expect.y*scale,pz+expect.z*scale};
                    if(dot(diff,diff)>1e-7f)return fail(__LINE__);
                    if(local.y<flora::formCollar-.0001f){
                        if(p.x!=q.x||p.y!=q.y||p.z!=q.z)return fail(__LINE__);
                        ++rootCorners;
                    }else if(p.x!=q.x||p.y!=q.y||p.z!=q.z)++transformed;
                    return true;
                };
                for(std::size_t j=x.first;j<x.first+x.count;++j){
                    const auto& p=old.triangles[j];const auto& q=varied.triangles[j];
                    if(p.color.r!=q.color.r||p.color.g!=q.color.g||p.color.b!=q.color.b||p.color.a!=q.color.a||
                        p.surface!=q.surface||p.castsShadow!=q.castsShadow||p.smooth!=q.smooth||
                        (p.surface!=Surface::Bark&&p.localUv!=q.localUv))return fail(__LINE__);
                    const std::array<Vec3,3> points{p.a,p.b,p.c},shaped{q.a,q.b,q.c};
                    for(unsigned k=0;k<3;++k)if(!contains(v.bounds,shaped[k])||!checkPoint(points[k],shaped[k]))return fail(__LINE__);
                }
                for(std::size_t j=c.first;j<c.first+c.count;++j){
                    const auto& p=old.cards[j];const auto& q=varied.cards[j];
                    if(p.r!=q.r||p.g!=q.g||p.b!=q.b||p.a!=q.a||p.u!=q.u||p.v!=q.v||
                       p.surface!=q.surface||p.roughness!=q.roughness||
                       !contains(varied.cardRanges[i].bounds,{q.x,q.y,q.z})||!checkPoint({p.x,p.y,p.z},{q.x,q.y,q.z}))return fail(__LINE__);
                    ++cardVertices;
                }
            }
            trees+=isTree;
        }
    }
    const auto legacy=makeVegetation(false,false,false,true,true,true,false,false),
        fallback=makeVegetation(false,false,false,true,true,true,false,true);
    if(!sameActorTriangles(legacy.triangles,fallback.triangles)||!legacy.cards.empty()||!fallback.cards.empty()||
        transformed<100000||rootCorners<1000||cardVertices==0||trees!=58)return fail(__LINE__);
    std::cout<<"Actual varied tree forms: "<<trees<<" solid/airy tree instances, "<<transformed<<" shaped corners, "
        <<rootCorners<<" exact root corners, "<<cardVertices<<" card vertices; same topology, UV charts, caster policy and other vegetation PASS\n";
    return true;
}
bool chamferedShaftMeshSmoke(){
    using namespace aincrad_render;
    const auto build=[](bool high,bool refined,bool chamfered){
        return makeStaticWorld(high,true,true,refined,true,false,false,false,true,true,true,true,true,false,
            true,false,true,true,false,true,false,false,true,true,chamfered);
    };
    if(!sameActorTriangles(build(false,true,false),build(false,true,true))||
       !sameActorTriangles(build(true,false,false),build(true,false,true)))return false;
    const auto original=build(true,true,false),changed=build(true,true,true);
    if(changed.size()!=original.size()+16)return false;
    std::size_t a=0,b=0;unsigned exact=0,photo=0,shafts=0;
    const Color stone{153,153,142,255};
    for(float x:{-6.f,6.f}){
        std::vector<Triangle> prior,next;
        gateShaft(prior,x,stone,false);
        gateShaft(next,x,stone,true);
        while(a<original.size()&&b<changed.size()&&!sameActorTriangles({original[a]},{prior.front()})){
            if(!sameActorTriangles({original[a]},{changed[b]}))return false;
            ++a;++b;++exact;
        }
        if(a+prior.size()>original.size()||b+next.size()>changed.size()||
           !sameActorTriangles(prior,{original.begin()+a,original.begin()+a+prior.size()})||
           !sameActorTriangles(next,{changed.begin()+b,changed.begin()+b+next.size()}))return false;
        if(prior.size()!=28||next.size()!=36)return false;
        for(const auto& t:next){
            if(!t.castsShadow)return false;
            if(t.stoneFacing)photo+=3;
        }
        a+=prior.size();b+=next.size();++shafts;
    }
    while(a<original.size()&&b<changed.size()){
        if(!sameActorTriangles({original[a]},{changed[b]}))return false;
        ++a;++b;++exact;
    }
    std::cout<<"Actual chamfered tower shafts: "<<shafts<<" shafts; 16 extra visible triangles including cornice shoulder closures, "
        <<photo<<" unchanged photo-face references; "<<exact<<" exact other triangles and lower/legacy controls PASS\n";
    return a==original.size()&&b==changed.size()&&photo==gate_geometry::shaftPhotoVertices&&shafts==2;
}
bool sculptedArchMeshSmoke(){
    using namespace aincrad_render;
    const auto build=[](bool high,bool refined,bool shaped){
        return makeStaticWorld(high,true,true,refined,true,false,false,false,true,true,true,true,true,true,
            true,false,true,true,false,true,false,shaped);
    };
    if(!sameActorTriangles(build(false,true,false),build(false,true,true))||
       !sameActorTriangles(build(true,false,false),build(true,false,true)))return false;
    const auto original=build(true,true,false);auto changed=build(true,true,true);
    if(original.size()!=changed.size())return false;
    std::vector<Triangle> a,b;const Color stone{153,153,142,255};
    gateFaces(a,gate_geometry::arch(false),stone);gateFaces(b,gate_geometry::arch(true),stone);
    if(a.size()!=b.size()||a.size()!=2*(gate_geometry::coreFaces+gate_geometry::segments*gate_geometry::wedgeFaces))return false;
    std::size_t start=original.size();
    for(std::size_t i=0;i<original.size();++i)if(sameActorTriangles({original[i]},{a[0]})){start=i;break;}
    if(start==original.size()||start+a.size()>original.size())return false;
    if(!sameActorTriangles(a,{original.begin()+start,original.begin()+start+a.size()})||
       !sameActorTriangles(b,{changed.begin()+start,changed.begin()+start+b.size()}))return false;
    unsigned changedFaces=0;
    for(std::size_t i=0;i<b.size();++i){
        if(a[i].castsShadow!=b[i].castsShadow||a[i].stoneFacing||b[i].stoneFacing||
           a[i].surface!=Surface::CutStone||b[i].surface!=Surface::CutStone)return false;
        changedFaces+=!sameActorTriangles({a[i]},{b[i]});
        changed[start+i]=a[i];
    }
    if(changedFaces<250||!sameActorTriangles(original,changed))return false;
    std::cout<<"Actual sculpted arch: "<<changedFaces<<" shaped/tinted triangles, original "
        <<a.size()<<" triangle and caster budget, exact other geometry/low/legacy PASS\n";
    return true;
}
bool understoryMeshSmoke(){
    using namespace aincrad_render;
    const auto build=[](bool high,bool scenic,bool modern,bool scrub){
        return makeStaticWorld(high,scenic,modern,true,true,false,false,false,true,true,true,true,true,true,
            true,false,true,true,false,true,scrub);
    };
    for(const auto mode:{std::array<bool,3>{false,true,true},std::array<bool,3>{true,false,true},std::array<bool,3>{true,true,false}})
        if(!sameActorTriangles(build(mode[0],mode[1],mode[2],false),build(mode[0],mode[1],mode[2],true)))return false;
    const auto old=build(true,true,true,false);
    auto added=build(true,true,true,true);
    if(added.size()!=old.size()+understory::patchCount*understory::facesPerPatch)return false;
    std::size_t cursor=old.size();
    for(const auto& patch:understory::patches())for(const auto& f:understory::mesh(patch)){
        const auto& t=added[cursor++];
        if(t.surface!=Surface::Foliage||t.castsShadow||!t.smooth||t.localUv!=f.uv||
            t.color.r!=f.color[0]||t.color.g!=f.color[1]||t.color.b!=f.color[2])return false;
        for(unsigned k=0;k<3;++k){
            const auto p=std::array<Vec3,3>{t.a,t.b,t.c}[k],n=t.smoothNormals[k];
            const auto q=f.points[k],m=f.normals[k];
            if(p.x!=q.x||p.y!=q.y||p.z!=q.z||n.x!=m.x||n.y!=m.y||n.z!=m.z)return false;
        }
    }
    const auto grouped=spatialWorld(added);
    std::size_t groupFaces=0;
    for(const auto& range:grouped.ranges)groupFaces+=range.count;
    if(groupFaces!=added.size())return false;
    added.resize(old.size());
    if(!sameActorTriangles(old,added))return false;
    std::cout<<"Actual understory: "<<understory::patchCount<<" scenic shrubs, "<<cursor-old.size()
        <<" appended indexed-static faces, complete original geometry/casters and low/legacy controls PASS\n";
    return true;
}
bool groveFloorMeshSmoke(){
    using namespace aincrad_render;
    const auto build=[](bool high,bool scenic,bool modern,bool sky,bool grove){
        return makeStaticWorld(high,scenic,modern,true,true,false,false,false,true,sky,true,true,true,true,
            true,false,true,true,grove,true);
    };
    const auto color=[](Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;};
    for(const auto modes:{std::array<bool,3>{false,true,true},std::array<bool,3>{true,false,true},std::array<bool,3>{true,true,false}})
        if(!sameActorTriangles(build(modes[0],modes[1],modes[2],true,false),build(modes[0],modes[1],modes[2],true,true)))return false;
    unsigned changed=0,changedSky=0,exact=0,shared=0;
    for(bool sky:{false,true}){
        const auto old=build(true,true,true,sky,false);
        auto grove=build(true,true,true,sky,true);
        if(old.size()!=grove.size())return false;
        std::map<std::pair<float,float>,Color> colors;
        for(std::size_t i=0;i<old.size();++i){
            const auto& a=old[i];auto& b=grove[i];
            bool moved=false;
            for(unsigned k=0;k<3;++k){
                const auto p=std::array<Vec3,3>{a.a,a.b,a.c}[k];
                const auto c=a.cornerColors[k];const auto d=b.cornerColors[k];
                if(color(c,d)){++exact;continue;}
                if(a.surface!=Surface::Grass||!a.blended||!a.smooth||a.castsShadow||
                    std::max(std::abs(p.x),std::abs(p.z))<=24.f||
                    std::max(std::abs(p.x),std::abs(p.z))>=52.f||d.a>c.a||(!sky&&c.a!=d.a))return false;
                const auto q=woodland_floor::pigment({{p.x,p.y,p.z},{a.smoothNormals[k].x,a.smoothNormals[k].y,a.smoothNormals[k].z},
                    {c.r,c.g,c.b},c.a},true,sky);
                if(q.rgb!=flora::Rgb{d.r,d.g,d.b}||q.sky!=d.a)return false;
                const auto it=colors.emplace(std::make_pair(p.x,p.z),d);
                if(!it.second){if(!color(it.first->second,d))return false;++shared;}
                ++changed;changedSky+=c.a!=d.a;moved=true;
            }
            if(moved){
                const auto& c=b.cornerColors;
                if(!color(b.color,{Uint8((unsigned(c[0].r)+c[1].r+c[2].r)/3),
                    Uint8((unsigned(c[0].g)+c[1].g+c[2].g)/3),Uint8((unsigned(c[0].b)+c[1].b+c[2].b)/3),255}))return false;
            }else if(!color(b.color,a.color))return false;
            b.color=a.color;b.cornerColors=a.cornerColors;
        }
        if(!sameActorTriangles(old,grove))return false;
    }
    if(changed<200||changedSky<100||shared<100||exact<10000)return false;
    std::cout<<"Actual grove floor: "<<changed<<" relit scenic corners, "<<changedSky<<" diffuse-sky changes, "
        <<shared<<" exact shared repeats, "<<exact<<" unchanged corners; geometry, clean seam, sky-off and lower/legacy controls PASS\n";
    return true;
}
bool rockApronMeshSmoke(){
    using namespace aincrad_render;
    const auto make=[](bool high,bool scenic,bool modern,bool sky,bool apron){
        return makeStaticWorld(high,scenic,modern,true,true,false,false,false,true,sky,true,true,true,true,
            true,false,true,true,false,true,false,false,true,apron);
    };
    const auto eq=[](const Triangle& a,const Triangle& b){
        return sameActorTriangles(std::vector<Triangle>{a},std::vector<Triangle>{b});
    };
    const auto color=[](Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;};
    for(const auto flags:{std::array<bool,3>{false,true,true},std::array<bool,3>{true,false,true},std::array<bool,3>{true,true,false}})
        if(!sameActorTriangles(make(flags[0],flags[1],flags[2],true,false),make(flags[0],flags[1],flags[2],true,true)))return false;
    const auto rocks=rock_apron::anchors();
    unsigned split=0,terrainFaces=0,exact=0,changed=0;
    float groundError=0.f;
    for(bool sky:{false,true}){
        const auto old=make(true,true,true,sky,false),current=make(true,true,true,sky,true);
        std::size_t k=0;
        for(const auto& t:old){
            if(k>=current.size())return false;
            const auto points=std::array<Vec3,3>{t.a,t.b,t.c};
            const bool scenic=t.surface==Surface::Grass&&t.smooth&&t.blended&&!t.castsShadow&&
                std::all_of(points.begin(),points.end(),[](Vec3 p){return std::max(std::abs(p.x),std::abs(p.z))>=24.f;})&&
                std::any_of(points.begin(),points.end(),[](Vec3 p){return std::max(std::abs(p.x),std::abs(p.z))>24.f;});
            if(!scenic){if(!eq(t,current[k++]))return false;++exact;continue;}
            std::array<landscape::Sample,3> raw;
            for(unsigned j=0;j<3;++j){
                const auto p=points[j],n=t.smoothNormals[j];const auto c=t.cornerColors[j];
                raw[j]={{p.x,p.y,p.z},{n.x,n.y,n.z},{c.r,c.g,c.b},c.a};
            }
            const auto expected=rock_apron::refine(raw,rocks,sky);
            if(expected.count==3)++split;
            ++terrainFaces;
            for(unsigned q=0;q<expected.count;++q){
                if(k>=current.size())return false;
                const auto& f=expected.faces[q];const auto& a=current[k++];
                if(a.surface!=t.surface||a.castsShadow!=t.castsShadow||!a.smooth||!a.blended||a.sharedPlane!=t.sharedPlane)return false;
                const std::array<Vec3,3> pos{a.a,a.b,a.c};
                for(unsigned j=0;j<3;++j){
                    const auto p=pos[j],n=a.smoothNormals[j];const auto s=f[j];
                    if(p.x!=s.p.x||p.y!=s.p.y||p.z!=s.p.z||n.x!=s.n.x||n.y!=s.n.y||n.z!=s.n.z||
                       a.localUv[j]!=std::array<float,2>{p.x,p.z}||!color(a.cornerColors[j],{s.rgb[0],s.rgb[1],s.rgb[2],s.sky}))return false;
                    groundError=std::max(groundError,std::abs(p.y-landscape::ground(p.x,p.z)));
                }
                const auto& c=a.cornerColors;
                if(!color(a.color,{Uint8((unsigned(c[0].r)+c[1].r+c[2].r)/3),Uint8((unsigned(c[0].g)+c[1].g+c[2].g)/3),
                    Uint8((unsigned(c[0].b)+c[1].b+c[2].b)/3),255}))return false;
                if(expected.count==1&&eq(t,a))++exact;else ++changed;
            }
        }
        if(k!=current.size())return false;
    }
    if(split<80||split>220||terrainFaces!=4176||groundError>.0001f||changed<250||exact<10000)return false;
    std::cout<<"Actual rock apron: "<<split<<" planar split faces across sky/no-sky controls, "<<changed
        <<" changed, "<<exact<<" exact untouched faces; max ground offset "<<groundError
        <<"; unchanged caster flags, shared edges and UVs PASS\n";
    return true;
}
bool scenicMosaicMeshSmoke(){
    using namespace aincrad_render;
    const auto build=[](bool high,bool scenic,bool modern,bool sky,bool mosaic){
        return makeStaticWorld(high,scenic,modern,true,true,false,false,false,true,sky,true,true,true,true,
            true,false,true,true,false,true,false,false,mosaic);
    };
    const auto color=[](Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;};
    for(const auto flags:{std::array<bool,3>{false,true,true},std::array<bool,3>{true,false,true},std::array<bool,3>{true,true,false}})
        if(!sameActorTriangles(build(flags[0],flags[1],flags[2],true,false),build(flags[0],flags[1],flags[2],true,true)))return false;
    unsigned changed=0,exact=0,shared=0,largest=0;
    for(bool sky:{false,true}){
        const auto original=build(true,true,true,sky,false);
        auto modified=build(true,true,true,sky,true);
        if(original.size()!=modified.size())return false;
        std::map<std::pair<float,float>,Color> seen;
        for(std::size_t i=0;i<original.size();++i){
            const auto& a=original[i];auto& b=modified[i];
            bool updated=false;
            for(unsigned k=0;k<3;++k){
                const auto p=std::array<Vec3,3>{a.a,a.b,a.c}[k],n=a.smoothNormals[k];
                const auto c=a.cornerColors[k],d=b.cornerColors[k];
                if(color(c,d)){++exact;continue;}
                if(a.surface!=Surface::Grass||!a.blended||!a.smooth||a.castsShadow||
                   std::max(std::abs(p.x),std::abs(p.z))<=24.f||
                   std::max(std::abs(p.x),std::abs(p.z))>=98.f||d.a!=c.a)return false;
                const auto sample=scenic_mosaic::pigment({{p.x,p.y,p.z},{n.x,n.y,n.z},{c.r,c.g,c.b},c.a});
                if(sample.rgb!=flora::Rgb{d.r,d.g,d.b}||sample.sky!=d.a)return false;
                const auto at=seen.emplace(std::make_pair(p.x,p.z),d);
                if(!at.second){if(!color(at.first->second,d))return false;++shared;}
                largest=std::max({largest,unsigned(std::abs(int(c.r)-d.r)),unsigned(std::abs(int(c.g)-d.g)),unsigned(std::abs(int(c.b)-d.b))});
                ++changed;updated=true;
            }
            if(updated){
                const auto& c=b.cornerColors;
                if(!color(b.color,{Uint8((unsigned(c[0].r)+c[1].r+c[2].r)/3),
                    Uint8((unsigned(c[0].g)+c[1].g+c[2].g)/3),Uint8((unsigned(c[0].b)+c[1].b+c[2].b)/3),255}))return false;
            }else if(!color(a.color,b.color))return false;
            b.cornerColors=a.cornerColors;b.color=a.color;
        }
        if(!sameActorTriangles(original,modified))return false;
    }
    if(changed<1000||shared<500||exact<10000||largest<15||largest>100)return false;
    std::cout<<"Actual scenic mosaic: "<<changed<<" recolored existing corners, "<<shared
        <<" exact shared repeats, "<<exact<<" unchanged corners; max channel "<<largest
        <<"; all geometry, normals, UV, sky, casters, low/legacy/off controls PASS\n";
    return true;
}
bool coherentHillMeshSmoke(){
    const auto build=[](bool high,bool modern,bool coherent){
        return makeStaticWorld(high,true,modern,true,true,false,false,false,true,true,true,true,true,false,coherent);
    };
    auto old=build(true,true,false),current=build(true,true,true);
    if(old.size()!=current.size()||!sameActorTriangles(build(false,true,false),build(false,true,true))||
        !sameActorTriangles(build(true,false,false),build(true,false,true)))return false;
    unsigned changed=0;
    for(std::size_t i=0;i<old.size();++i)for(unsigned j=0;j<3;++j){
        const auto a=old[i].smoothNormals[j],b=current[i].smoothNormals[j];
        if(a.x==b.x&&a.y==b.y&&a.z==b.z)continue;
        const std::array<Vec3,3> p{{current[i].a,current[i].b,current[i].c}};
        if(current[i].surface!=Surface::Grass||!current[i].smooth||current[i].castsShadow||
           std::max(std::abs(p[j].x),std::abs(p[j].z))<=24.f||b.y<=.15f||std::abs(dot(b,b)-1.f)>1e-5f)return false;
        ++changed;current[i].smoothNormals[j]=a;
    }
    const bool ok=changed>4000&&sameActorTriangles(old,current);
    if(ok)std::cout<<"Actual stitched hill mesh: "<<changed<<" normal-only corners; exact positions, colors, sky, UV, casters, other and lower meshes PASS\n";
    return ok;
}
bool wornRoadMeshSmoke(){
    const auto world=[](bool high,bool worn){
        return makeStaticWorld(high,true,true,true,true,false,false,false,true,true,true,worn);
    };
    auto old=world(true,false),modern=world(true,true);
    if(!sameActorTriangles(world(false,false),world(false,true)))return false;
    const auto extract=[](std::vector<Triangle>& tris){
        std::vector<Triangle> road;
        for(const auto& face:tris)if(face.surface==Surface::Earth)road.push_back(face);
        tris.erase(std::remove_if(tris.begin(),tris.end(),[](const auto& t){return t.surface==Surface::Earth;}),tris.end());
        return road;
    };
    const auto before=extract(old),after=extract(modern);
    if(!sameActorTriangles(old,modern)||before.size()!=12||after.size()!=192)return false;
    double area=0.;
    std::map<std::pair<float,float>,Color> vertices;
    for(const auto& t:after){
        if(!t.blended||!t.smooth||t.castsShadow||t.stoneFacing||t.fern)return false;
        const auto normal=cross(t.c-t.a,t.b-t.a);
        if(!(normal.y>0.f)||normal.x!=0.f||normal.z!=0.f)return false;
        area+=normal.y*.5;
        const std::array<Vec3,3> ps{t.a,t.b,t.c};
        for(unsigned k=0;k<3;k++){
            const auto p=ps[k],n=t.smoothNormals[k];const auto c=t.cornerColors[k];
            const auto sample=aincrad_render::meadow_palette::road(p.x,p.z);
            if(p.y!=0.f||std::abs(p.x)>3.6f||std::abs(p.z)>24.f||n.x!=0.f||n.y!=1.f||n.z!=0.f||
               t.localUv[k]!=std::array<float,2>{p.x,p.z}||c.r!=sample.rgb[0]||c.g!=sample.rgb[1]||c.b!=sample.rgb[2]||c.a!=sample.compact)return false;
            const auto key=std::make_pair(p.x,p.z);
            const auto it=vertices.emplace(key,c);
            if(!it.second){const auto v=it.first->second;if(v.r!=c.r||v.g!=c.g||v.b!=c.b||v.a!=c.a)return false;}
        }
    }
    const bool valid=std::abs(area-7.2*48.)<.001&&vertices.size()==117;
    if(valid)std::cout<<"Original road mesh: "<<before.size()<<" -> "<<after.size()<<" triangles, exact footprint/casters/other terrain and shared samples PASS\n";
    return valid;
}
bool woodlandContactMeshSmoke(){
    using namespace aincrad_render::meadow_palette;
    const auto world=[](bool high,bool sky,bool contact){
        return makeStaticWorld(high,true,true,true,true,false,false,false,true,true,sky,true,true,contact);
    };
    auto old=world(true,true,false),modern=world(true,true,true);
    if(!sameActorTriangles(world(false,true,false),world(false,true,true))||
       !sameActorTriangles(world(true,false,false),world(true,false,true)))return false;
    const auto cellOf=[](const Triangle& t){
        if(t.surface!=Surface::Grass)return -1;
        for(unsigned i=0;i<contactCells().size();i++){
            const auto& c=contactCells()[i];bool inside=true;
            for(const auto p:{t.a,t.b,t.c})inside=inside&&p.y==0.f&&p.x>=c.x0&&p.x<=c.x1&&p.z>=c.z0&&p.z<=c.z1;
            if(inside)return int(i);
        }
        return -1;
    };
    unsigned before=0,after=0;
    std::array<unsigned,11> counts{};
    std::array<double,11> areas{};
    const auto inspect=[&](const Triangle& t){
        const int index=cellOf(t);if(index<0)return true;
        const auto& c=contactCells()[unsigned(index)];
        ++counts[unsigned(index)];++after;
        const auto n=cross(t.c-t.a,t.b-t.a);
        if(n.x!=0.f||n.z!=0.f||n.y<=0.f||t.smooth||!t.blended||t.castsShadow)return false;
        areas[unsigned(index)]+=.5*n.y;
        const std::array<Vec3,3> points{t.a,t.b,t.c};
        for(unsigned k=0;k<3;k++){
            const auto p=points[k];const auto color=t.cornerColors[k];
            const auto it=std::find_if(c.samples.begin(),c.samples.end(),[&](const auto& sample){
                return sample.p.x==p.x&&sample.p.z==p.z;});
            if(it==c.samples.end()||it->rgb!=aincrad_render::flora::Rgb{color.r,color.g,color.b}||it->sky!=color.a)return false;
        }
        return true;
    };
    for(const auto& t:modern)if(!inspect(t))return false;
    for(unsigned i=0;i<counts.size();i++){
        const auto& c=contactCells()[i];
        if(counts[i]!=12||std::abs(areas[i]-(c.x1-c.x0)*(c.z1-c.z0))>1e-4)return false;
    }
    old.erase(std::remove_if(old.begin(),old.end(),[&](const auto& t){const bool root=cellOf(t)>=0;before+=root;return root;}),old.end());
    modern.erase(std::remove_if(modern.begin(),modern.end(),[&](const auto& t){return cellOf(t)>=0;}),modern.end());
    if(before!=22||after!=132||!sameActorTriangles(old,modern))return false;
    std::cout<<"Original root contact mesh: "<<before<<" -> "<<after<<" triangles; exact outside, legacy and lower paths PASS\n";
    return true;
}
bool economyTrimMeshSmoke(){
    const auto world=[](bool high,bool refined,bool dressed,bool economy){
        return makeStaticWorld(high,true,true,refined,true,false,false,dressed,true,true,true,true,true,true,true,economy);
    };
    const auto old=world(true,true,false,false),modern=world(true,true,false,true);
    if(old.size()!=modern.size()||!sameActorTriangles(world(false,true,false,false),world(false,true,false,true))||
        !sameActorTriangles(world(true,false,false,false),world(true,false,false,true))||
        !sameActorTriangles(world(true,true,true,false),world(true,true,true,true)))return false;
    unsigned changed=0,slopes=0;
    for(std::size_t i=0;i<old.size();++i){
        if(sameActorTriangles({old[i]},{modern[i]}))continue;
        const auto& a=old[i];const auto& b=modern[i];
        if(a.surface!=Surface::Masonry||b.surface!=Surface::CutStone||!a.castsShadow||!b.castsShadow||
           a.stoneFacing||b.stoneFacing||a.smooth||b.smooth||a.blended||b.blended)return false;
        for(const auto& t:{a,b})for(auto p:{t.a,t.b,t.c})
            if(std::abs(std::abs(p.x)-6.f)>1.55f+.0001f||std::abs(p.z-23.f)>1.55f+.0001f||p.y<0.f||p.y>9.75f)return false;
        const auto n=norm(cross(b.c-b.a,b.b-b.a));
        if(std::abs(n.y)>.001f&&std::abs(n.y)<.999f)++slopes;
        ++changed;
    }
    if(changed!=180||slopes!=144)return false;
    std::cout<<"Actual sloped tower trim: "<<changed<<" triangles replaced, "<<slopes
        <<" sloped; no extra triangles, low/legacy/dressed paths and remaining world exact PASS\n";
    return true;
}
bool sharedTrimPlaneSmoke(){
    const auto world=[](bool high,bool refined,bool dressed,bool economy,bool shared){
        return makeStaticWorld(high,true,true,refined,true,false,false,dressed,true,true,true,true,true,true,true,economy,shared);
    };
    auto old=world(true,true,false,true,false),modern=world(true,true,false,true,true);
    if(old.size()!=modern.size()||
       !sameActorTriangles(world(true,true,false,false,false),world(true,true,false,false,true))||
       !sameActorTriangles(world(true,true,true,false,false),world(true,true,true,false,true))||
       !sameActorTriangles(world(false,true,false,true,false),world(false,true,false,true,true))||
       !sameActorTriangles(world(true,false,false,true,false),world(true,false,false,true,true)))return false;
    unsigned quads=0,recovered=0;
    using V=aincrad_render::Vertex;
    const auto equal=[](const V& a,const V& b){return std::memcmp(&a,&b,sizeof(V))==0;};
    for(std::size_t i=0;i<modern.size();++i){
        if(!modern[i].sharedPlane)continue;
        if(i+1>=modern.size()||!modern[i+1].sharedPlane)return false;
        const auto& a=modern[i];const auto& b=modern[i+1];
        if(a.smooth||b.smooth||a.blended||b.blended||a.stoneFacing||b.stoneFacing||
            a.surface!=Surface::CutStone||b.surface!=Surface::CutStone)return false;
        // Both triangles keep their original plane and positions. Old
        // and new expansion differ only by roundoff in the unit normals.
        std::vector<V> prior,shared;
        for(unsigned j=0;j<2;++j){
            const auto& t=modern[i+j];const auto n=norm(cross(t.c-t.a,t.b-t.a));
            for(auto q:t.smoothNormals)if(dot(q,n)<.999999f)return false;
            appendGpuTriangle<true>(old[i+j],prior);appendGpuTriangle<true>(t,shared);
        }
        if(prior.size()!=6||shared.size()!=6||!equal(shared[0],shared[3])||!equal(shared[2],shared[4]))return false;
        recovered+=!equal(prior[0],prior[3]);recovered+=!equal(prior[2],prior[4]);
        for(unsigned j=0;j<6;++j){
            auto original=prior[j];const auto& v=shared[j];
            if(std::abs(original.nx-v.nx)>1e-5f||std::abs(original.ny-v.ny)>1e-5f||std::abs(original.nz-v.nz)>1e-5f)return false;
            original.nx=v.nx;original.ny=v.ny;original.nz=v.nz;
            if(!equal(original,v))return false;
        }
        for(unsigned j=0;j<2;++j){modern[i+j].sharedPlane=false;modern[i+j].smoothNormals={};}
        ++quads;++i;
    }
    // The old rounding-dependent split count can vary by architecture;
    // every new diagonal must be exact, regardless of that count.
    if(quads!=90||!sameActorTriangles(old,modern))return false;
    std::cout<<"Shared trim planes: "<<quads<<" exact diagonal quads, "<<recovered
        <<" previously split vertices recovered; triangle geometry, hard-edge material, UV and legacy/lower streams exact PASS\n";
    return true;
}
bool economyFlowerMeshSmoke(){
    const auto world=[](bool high,bool scenic,bool refined,bool adaptive,bool economy){
        return makeStaticWorld(high,scenic,true,true,true,refined,adaptive,false,true,true,true,true,true,true,true,false,true,economy);
    };
    const auto old=world(true,true,false,false,false),modern=world(true,true,false,false,true);
    if(old.size()!=modern.size()||!sameActorTriangles(world(false,true,false,false,false),world(false,true,false,false,true))||
       !sameActorTriangles(world(true,false,false,false,false),world(true,false,false,false,true))||
       !sameActorTriangles(world(true,true,true,false,false),world(true,true,true,false,true))||
       !sameActorTriangles(world(true,true,false,true,false),world(true,true,false,true,true)))return false;
    unsigned changed=0;
    for(std::size_t i=0;i<old.size();++i){
        if(sameActorTriangles({old[i]},{modern[i]}))continue;
        const auto& a=old[i];const auto& b=modern[i];
        if(a.surface!=b.surface||(b.surface!=Surface::Foliage&&b.surface!=Surface::Flat)||
            a.castsShadow||b.castsShadow||a.stoneFacing||b.stoneFacing||a.fern||b.fern||
            !a.smooth||!b.smooth||a.blended||b.blended)return false;
        const auto n=norm(cross(b.c-b.a,b.b-b.a));
        for(auto q:b.smoothNormals)if(dot(n,q)<.999f)return false;
        for(auto p:{b.a,b.b,b.c})if(std::abs(p.x)<3.9f||std::abs(p.x)>9.f||std::abs(p.z)>24.f||p.y<-.0001f||p.y>.73f)return false;
        ++changed;
    }
    if(changed!=72*aincrad_render::scenery::economyFlowerFaces)return false;
    std::cout<<"Actual economy wildflowers: "<<changed<<" replacement triangles at fixed anchors; all other/lower/adaptive/refined/scenery-off meshes exact PASS\n";
    return true;
}
bool curbMeshSmoke(){
    const auto world=[](bool high,bool beveled){
        return makeStaticWorld(high,true,true,true,true,false,false,false,true,true,true,true,beveled);
    };
    auto old=world(true,false),modern=world(true,true);
    if(!sameActorTriangles(world(false,false),world(false,true)))return false;
    const auto isCurb=[](const Triangle& t){
        if(t.surface!=Surface::Masonry&&t.surface!=Surface::CutStone)return false;
        for(auto p:{t.a,t.b,t.c})if(std::abs(p.x)<3.56f-.00001f||std::abs(p.x)>3.88f+.00001f||p.y<0.f||p.y>.125f+.00001f)return false;
        return true;
    };
    const auto extract=[&](std::vector<Triangle>& tris){
        std::vector<Triangle> result;
        for(const auto& t:tris)if(isCurb(t))result.push_back(t);
        tris.erase(std::remove_if(tris.begin(),tris.end(),isCurb),tris.end());return result;
    };
    const auto before=extract(old),after=extract(modern);
    if(!sameActorTriangles(old,modern)||before.size()!=32*aincrad_render::curb_geometry::oldTriangles||
       after.size()!=32*aincrad_render::curb_geometry::visibleTriangles)return false;
    unsigned groundContact=0;
    for(const auto& t:after){
        if(t.surface!=Surface::CutStone||!t.castsShadow||t.smooth||t.fern||t.stoneFacing||t.blended)return false;
        const auto n=cross(t.c-t.a,t.b-t.a);
        if(!(dot(n,n)>1e-12f))return false;
        groundContact+=t.a.y==0.f||t.b.y==0.f||t.c.y==0.f;
    }
    if(groundContact==0)return false;
    std::cout<<"Actual curb mesh: "<<before.size()<<" -> "<<after.size()<<" triangles; "<<groundContact
        <<" ground-contact faces, low/road/other terrain exact PASS\n";
    return true;
}
bool sameActorRanges(const std::vector<aincrad_render::SpatialRange>& a,const std::vector<aincrad_render::SpatialRange>& b){
    if(a.size()!=b.size())return false;
    const auto point=[](auto x,auto y){return x.x==y.x&&x.y==y.y&&x.z==y.z;};
    for(std::size_t i=0;i<a.size();i++)if(a[i].first!=b[i].first||a[i].count!=b[i].count||
        !point(a[i].bounds.lo,b[i].bounds.lo)||!point(a[i].bounds.hi,b[i].bounds.hi))return false;
    return true;
}
aincrad_render::DrawSnapshot actorPoseSample(unsigned phase,float attack){
    aincrad_render::DrawSnapshot s;
    s.position={2.f,-1.f};s.life=cardinal::Life::Alive;
    s.player={float(phase)*aincrad_render::poseTau/8.f,float(phase)*aincrad_render::poseTau/8.f,1.f,attack};
    for(unsigned i=0;i<s.enemies.size();i++)
        s.enemies[i]={{float(i)*2-3.f,6.f},
            {float(i)*1.27f,float(phase)*aincrad_render::poseTau/8.f,1.f,1.f},i==2?60u:40u,true};
    return s;
}
bool actorWorldCacheSmoke(RenderScratch& scratch,const ModelBuilder::ImportedHead* head,const ModelBuilder::ImportedHead* compact){
    using namespace aincrad_render;
    ActorWorldCache cache;
    IndexedMesh reference,light;
    std::vector<SpatialRange> rr,lr;
    const ActorMeshOptions base{true,head&&compact,false,true,true,true,true,true,true,
        true,true,true,true,true,true,true,true,true,fullActors,head,compact?compact:head};
    auto snapshot=actorPoseSample(0,1.f);
    unsigned checks=0;
    const auto check=[&](const DrawSnapshot& pose,const ActorMeshOptions& o,bool hit,bool enabled=true,bool playerChunks=true){
        const auto builds=cache.builds,reuses=cache.reuses;
        if(cache.update(pose,o,scratch,enabled,playerChunks)!=o.mixed||
           cache.builds-builds!=(hit?0u:1u)||cache.reuses-reuses!=(hit?1u:0u))return false;
        if(o.mixed){
            makeAdaptiveGpuWorld(pose,reference,light,rr,lr,o.full,o.crafted,o.sculpted,o.profiles,
                o.hair,o.skin,o.head,o.caster,o.adaptive,o.natural,o.cuirass,o.gait,o.arms,o.torso,
                o.boots,o.gloves,o.tassets,o.pauldrons,o.eyes,nullptr,nullptr,o.vambraces);
            if(!sameActorVertices(light,scratch.gpuActorCasters)||!sameActorRanges(lr,scratch.actorCasterRanges))return false;
        }else{
            makeDynamicWorld(pose,reference,o.rich,rr,o.natural,o.crafted,o.sculpted,o.profiles,o.full,
                o.hair,o.skin,o.head,o.cuirass,o.gait,o.arms,o.torso,o.boots,o.gloves,o.tassets,o.pauldrons,o.eyes,nullptr,nullptr,o.vambraces);
            if(!scratch.gpuActorCasters.indices.empty()||!scratch.actorCasterRanges.empty())return false;
        }
        ++checks;
        return sameActorVertices(reference,scratch.gpuDynamic)&&sameActorRanges(rr,scratch.actorRanges);
    };
    if(!check(snapshot,base,false)||!check(snapshot,base,true))return false;
    // Camera orbit and changing wind must not regenerate any actor vertices.
    for(unsigned i=0;i<8;++i){
        snapshot.yaw=i*.3f;snapshot.windPhase=i*.19f;
        if(!check(snapshot,base,true))return false;
    }
    const auto initial=snapshot;
    // Every mesh-relevant field must invalidate, including a signed-zero
    // change. Dead/hidden actor transforms no longer affect either stream.
    for(unsigned field=0;field<8;++field){
        auto p=initial;
        switch(field){
        case 0:p.position.x+=1;break;
        case 1:p.position.z+=1;break;
        case 2:p.player.heading+=.4f;break;
        case 3:p.player.phase+=.2f;break;
        case 4:p.player.stride=.4f;break;
        case 5:p.player.attackAge=.12f;break;
        case 6:p.life=cardinal::Life::Retired;break;
        case 7:p.player.heading=-0.f;break;
        }
        if(!check(p,base,false)||!check(p,base,true)||!check(initial,base,false))return false;
    }
    for(unsigned i=0;i<3;++i)for(unsigned field=0;field<8;++field){
        auto p=initial;auto& e=p.enemies[i];
        switch(field){
        case 0:e.position.x+=1;break;
        case 1:e.position.z+=1;break;
        case 2:e.pose.heading+=.4f;break;
        case 3:e.pose.phase+=.2f;break;
        case 4:e.pose.stride=.4f;break;
        case 5:e.pose.attackAge=.12f;break;
        case 6:e.maxHp=80;break;
        case 7:e.visible=false;break;
        }
        if(!check(p,base,false)||!check(p,base,true))return false;
        if(!e.visible){e.position.x+=10;if(!check(p,base,true))return false;}
        if(!check(initial,base,false))return false;
    }
    // Each generation option participates in the key. Test actual camera
    // and fixed shadow streams, including the single-stream fallback.
    using Flag=bool ActorMeshOptions::*;
    for(Flag field:{&ActorMeshOptions::adaptive,&ActorMeshOptions::natural,&ActorMeshOptions::crafted,
        &ActorMeshOptions::sculpted,&ActorMeshOptions::profiles,&ActorMeshOptions::hair,&ActorMeshOptions::skin,
        &ActorMeshOptions::cuirass,&ActorMeshOptions::gait,&ActorMeshOptions::arms,&ActorMeshOptions::torso,
        &ActorMeshOptions::boots,&ActorMeshOptions::gloves,&ActorMeshOptions::tassets,&ActorMeshOptions::pauldrons,&ActorMeshOptions::eyes,&ActorMeshOptions::vambraces}){
        auto o=base;o.*field=!(o.*field);
        if(!check(initial,o,false)||!check(initial,o,true)||!check(initial,base,false))return false;
    }
    auto o=base;o.full[1]=false;
    if(!check(initial,o,false)||!check(initial,o,true))return false;
    o.mixed=false;
    if(!check(initial,o,base.mixed==false)||!check(initial,o,true))return false;
    o.rich=false;
    if(!check(initial,o,false)||!check(initial,o,true))return false;
    o.head=nullptr;o.caster=nullptr;
    if(!check(initial,o,head==nullptr&&compact==nullptr)||!check(initial,base,false))return false;
    if(!check(initial,base,false,false)||!check(initial,base,false)||!check(initial,base,true))return false;
    cache.reset();if(!check(initial,base,false))return false;
    // Procedural fallback also needs an independent mixed caster path.
    auto mixed=base;mixed.mixed=true;mixed.adaptive=true;
    mixed.full={{true,false,true}};
    if(!check(initial,mixed,false)||!check(initial,mixed,true))return false;
    if(head&&compact){
        mixed.head=compact;
        if(!check(initial,mixed,false)||!check(initial,mixed,true))return false;
        mixed.caster=head;
        if(!check(initial,mixed,false)||!check(initial,mixed,true))return false;
    }
    // Prove the exact completed-strike plateau, including the boundary
    // and every combination of the three arm/torso/gait presentation
    // switches. Other pose fields continue using exact bitwise keys.
    unsigned plateauChecks=0;
    for(bool rich:{false,true})for(bool crafted:{false,true})for(unsigned mask=0;mask<8;++mask){
        auto o=base;o.rich=rich;o.crafted=crafted;o.mixed=false;
        o.arms=bool(mask&1);o.torso=bool(mask&2);o.gait=bool(mask&4);
        for(unsigned phase=0;phase<4;++phase){
            auto settled=actorPoseSample(phase,1.f);
            settled.player.stride=phase==0?0.f:phase==1?.4f:1.f;
            IndexedMesh baseline,other;
            playerModel(baseline,settled,o.rich,o.crafted,o.sculpted,o.profiles,o.hair,o.skin,o.head,
                o.cuirass,o.gait,o.arms,o.torso,o.boots,o.gloves,o.tassets,o.pauldrons,o.eyes,o.vambraces);
            for(float age:{armSwingDuration,std::nextafter(armSwingDuration,1.f),.43f,.72f,.99f,1.f}){
                auto p=settled;p.player.attackAge=age;
                other.clear();
                playerModel(other,p,o.rich,o.crafted,o.sculpted,o.profiles,o.hair,o.skin,o.head,
                    o.cuirass,o.gait,o.arms,o.torso,o.boots,o.gloves,o.tassets,o.pauldrons,o.eyes,o.vambraces);
                if(!playerMeshPoseEqual(settled.player,p.player)||!sameActorVertices(baseline,other))return false;
                ++plateauChecks;
            }
            auto early=settled.player;early.attackAge=std::nextafter(armSwingDuration,0.f);
            if(playerMeshPoseEqual(settled.player,early))return false;
            early.attackAge=std::numeric_limits<float>::quiet_NaN();
            if(playerMeshPoseEqual(settled.player,early))return false;
        }
    }
    std::cout<<"Completed-strike plateau: "<<plateauChecks<<" byte-exact actual player meshes; below-boundary/invalid age not reused PASS\n";
    // Force misses at world level while a stationary player remains
    // identical. The two head tiers must promote independently and
    // survive both changing enemy geometry and index rebasing.
    cache.reset();
    auto stationary=initial;
    const auto playerBuilds=cache.player.builds,playerHits=cache.player.reuses,
        playerPromotions=cache.player.promotions;
    const unsigned tiers=(mixed.head&&mixed.caster&&mixed.head!=mixed.caster)?2u:1u;
    for(unsigned i=0;i<5;++i){
        stationary.enemies[0].position.x=initial.enemies[0].position.x+float(i);
        stationary.enemies[1].visible=i%2==0;
        stationary.player.attackAge=armSwingDuration+.1f*float(i);
        if(!check(stationary,mixed,false))return false;
    }
    if(cache.player.builds-playerBuilds!=2u*tiers||
       cache.player.promotions-playerPromotions!=tiers||
       cache.player.reuses-playerHits!=3u*tiers)return false;
    // Disabling only the player chunks must retain world/boar behavior,
    // reproduce raw geometry, and invalidate the player's stored keys.
    const auto disabledHits=cache.player.reuses,disabledBuilds=cache.player.builds;
    stationary.enemies[0].position.x+=1;
    if(!check(stationary,mixed,false,true,false)||cache.player.reuses!=disabledHits||
       cache.player.builds!=disabledBuilds)return false;
    stationary.enemies[0].position.x+=1;
    if(!check(stationary,mixed,false)||cache.player.builds-disabledBuilds!=tiers)return false;
    // Real fixed simulation snapshots plus two interpolation phases per
    // tick. Compare the complete rendered payload, not just a checksum.
    cardinal::VerticalSlice game(false);ScenePose poses;poses.reset(game);
    Presentation present;present.reset(game,poses);
    cache.reset();
    for(unsigned tick=0;tick<benchmarkRouteLength;++tick){
        game.tick(benchmarkControl(tick),1.f/60);poses.tick(game,1.f/60);present.advance(game,poses);
        for(float alpha:{.25f,.75f}){
            const auto sample=present.sample(alpha);
            const auto& opts=(tick>=120&&tick<160)?mixed:base;
            const bool hit=cache.valid&&cache.options.fields()==opts.fields()&&sameMeshPose(cache.previous,sample);
            if(!check(sample,opts,hit))return false;
        }
    }
    std::cout<<"Actor world cache: "<<checks<<" byte-exact mesh/range comparisons, "<<cache.reuses
        <<" reuses, "<<cache.boars.reuses<<" boar chunk reuses, "<<cache.player.reuses<<" player chunk reuses, camera/wind, pose, visibility, option and session invalidation PASS\n";
    return cache.boars.reuses>0&&cache.boars.promotions>0&&cache.player.reuses>0&&cache.player.promotions>0;
}
bool sculptedSwordSmoke(){
    using namespace aincrad_render;
    using Key=std::array<int,3>;
    const auto key=[](Vec3 p){return Key{int(std::lround(p.x*1000000.f)),int(std::lround(p.y*1000000.f)),int(std::lround(p.z*1000000.f))};};
    const auto closed=[&](const ModelBuilder::Sculpt& part,unsigned expected){
        if(part.f.size()!=expected)return false;
        std::map<std::pair<Key,Key>,std::pair<unsigned,int>> edges;
        for(const auto& face:part.f){
            for(auto i:face)if(i>=part.v.size())return false;
            const auto& a=part.v[face[0]];const auto& b=part.v[face[1]];const auto& c=part.v[face[2]];
            const auto area=cross(c.p-a.p,b.p-a.p);
            if(dot(area,area)<1e-14f)return false;
            const auto outward=norm(area);
            for(auto index:face){
                const auto& v=part.v[index];
                if(!std::isfinite(dot(v.p,v.p))||dot(outward,v.n)<.96f||std::abs(dot(v.n,v.n)-1.f)>.0001f||
                   v.uv[0]<0||v.uv[0]>1||v.uv[1]<0||v.uv[1]>1)return false;
            }
            for(unsigned i=0;i<3;++i){
                const auto aKey=key(part.v[face[i]].p),bKey=key(part.v[face[(i+1)%3]].p);
                if(aKey==bKey)return false;
                auto& e=edges[std::minmax(aKey,bKey)];++e.first;e.second+=aKey<bKey?1:-1;
            }
        }
        return std::all_of(edges.begin(),edges.end(),[](const auto& e){return e.second.first==2&&e.second.second==0;});
    };
    const auto blade=ModelBuilder::makeSwordBlade(),guard=ModelBuilder::makeSwordGuard(),pommel=ModelBuilder::makeSwordPommel();
    if(!closed(blade,60)||!closed(guard,60)||!closed(pommel,36))return (std::cerr<<"Sword closed shell regression\n",false);
    float minY=1,maxY=-1,maxX=0,maxZ=0;unsigned tip=0,channel=0;
    for(const auto& v:blade.v){
        minY=std::min(minY,v.p.y);maxY=std::max(maxY,v.p.y);maxX=std::max(maxX,std::abs(v.p.x));maxZ=std::max(maxZ,std::abs(v.p.z));
        tip+=v.p.y==.94f&&v.p.x==0.f&&v.p.z==0.f;
        channel+=v.p.y<.78f&&std::abs(v.p.x)<.02f&&std::abs(v.p.z)<.012f;
    }
    if(minY!=0.f||maxY!=.94f||maxX!=.052f||maxZ!=.018f||tip!=10||channel<16)return false;
    IndexedMesh old,modern;std::vector<Triangle> cpu;
    unsigned cases=0,exact=0,faces=0,referenceFaces=0;
    for(bool high:{false,true})for(bool crafted:{false,true})for(unsigned yaw=0;yaw<8;++yaw)for(float pitch:{-2.1f,-.42f,.16f,2.1f}){
        old.clear();modern.clear();cpu.clear();
        const float angle=float(yaw)*poseTau/8.f;const Vec3 dir{std::sin(angle),pitch,std::cos(angle)};
        const Vec3 hand{.28f,.82f,.17f};
        ModelBuilder before(old,{2,-1},angle,1.f,high),after(modern,{2,-1},angle,1.f,high),software(cpu,{2,-1},angle,1.f,high);
        before.sword(hand,dir,crafted,false);after.sword(hand,dir,crafted,true);software.sword(hand,dir,crafted,true);
        if(!old.valid()||!modern.valid()||modern.indices.size()!=cpu.size()*3)return false;
        std::vector<Vertex> expanded;expanded.reserve(cpu.size()*3);
        for(const auto& t:cpu)appendGpuTriangle(t,expanded);
        if(expanded.size()!=modern.indices.size())return false;
        for(unsigned i=0;i<expanded.size();++i)
            if(std::memcmp(&expanded[i],&modern.vertices[modern.indices[i]],sizeof(Vertex))!=0)return (std::cerr<<"Sword CPU/indexed parity regression\n",false);
        if(!high||!crafted){if(!sameActorVertices(old,modern))return false;++exact;}
        else{
            if(!validModelMesh(modern)||modern.indices.size()/3!=old.indices.size()/3+96)return false;
            const auto d=norm(dir),tipLocal=hand+d*.16f+d*.94f;
            const Vec3 p{2.f+std::cos(angle)*tipLocal.x+std::sin(angle)*tipLocal.z,tipLocal.y,
                -1.f-std::sin(angle)*tipLocal.x+std::cos(angle)*tipLocal.z};
            unsigned hits=0;
            for(const auto& v:modern.vertices)hits+=dot(Vec3{v.x,v.y,v.z}-p,Vec3{v.x,v.y,v.z}-p)<1e-12f;
            if(hits!=10)return false;
            faces=unsigned(modern.indices.size()/3);referenceFaces=unsigned(old.indices.size()/3);
        }
        ++cases;
    }
    std::cout<<"Sculpted sword: 3 closed original shells, "<<cases<<" pose/tier/material cases; "<<exact
        <<" exact legacy controls, CPU/indexed pixels inputs and fixed tip; High faces "<<referenceFaces<<" -> "<<faces<<" PASS\n";
    return cases==128&&exact==96;
}
bool fittedVambracePoseSmoke(){
    using namespace aincrad_render;
    const auto fail=[](int line){std::cerr<<"Vambrace regression failed at source line "<<line<<"\n";return false;};
    const auto left=ModelBuilder::makeVambrace(false),right=ModelBuilder::makeVambrace(true);
    unsigned seams=0;
    const auto eq=[](Vec3 a,Vec3 b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    for(const auto* brace:{&left,&right}){
        std::vector<Vec3> vertices;
        std::map<std::pair<unsigned,unsigned>,unsigned> edges;
        unsigned faces=0,shared=0;
        for(const auto* shape:{&brace->hide,&brace->plate}){
            std::vector<unsigned> ids;
            for(const auto& v:shape->v){
                if(!std::isfinite(dot(v.p,v.p))||std::abs(dot(v.n,v.n)-1.f)>.002f||
                   v.p.y<-.026f||v.p.y>.289f||std::abs(v.p.x)>.090f||std::abs(v.p.z)>.080f||
                   v.uv[0]<0.f||v.uv[0]>1.f||v.uv[1]<0.f||v.uv[1]>1.f)return fail(__LINE__);
                const auto at=std::find_if(vertices.begin(),vertices.end(),[&](Vec3 p){return eq(p,v.p);});
                if(at==vertices.end()){ids.push_back(unsigned(vertices.size()));vertices.push_back(v.p);}
                else ids.push_back(unsigned(at-vertices.begin()));
            }
            for(const auto& f:shape->f){
                if(f[0]>=ids.size()||f[1]>=ids.size()||f[2]>=ids.size())return fail(__LINE__);
                const auto& a=shape->v[f[0]];const auto& b=shape->v[f[1]];const auto& c=shape->v[f[2]];
                const auto normal=cross(c.p-a.p,b.p-a.p);
                if(dot(normal,normal)<=1e-14f||dot(normal,a.n+b.n+c.n)<=0.f)return fail(__LINE__);
                for(unsigned i=0;i<3;++i){
                    const unsigned u=ids[f[i]],v=ids[f[(i+1)%3]];
                    if(u==v)return fail(__LINE__);
                    ++edges[std::minmax(u,v)];
                }
                ++faces;
            }
        }
        if(faces!=112||vertices.size()+faces!=edges.size()+2)return fail(__LINE__);
        for(const auto& edge:edges)if(edge.second!=2)return fail(__LINE__);
        for(const auto& a:brace->hide.v)for(const auto& b:brace->plate.v)
            if(eq(a.p,b.p)){
                if(!eq(a.n,b.n)||a.uv[1]!=b.uv[1]||(a.uv[0]!=b.uv[0]&&std::abs(a.uv[0]-b.uv[0])!=1.f))return fail(__LINE__);
                ++shared;
            }
        if(shared<10)return fail(__LINE__);
        seams+=shared;
    }
    for(unsigned part=0;part<2;++part){
        const auto& a=part?left.plate:left.hide;const auto& b=part?right.plate:right.hide;
        if(a.v.size()!=b.v.size()||a.f.size()!=b.f.size())return fail(__LINE__);
        for(unsigned i=0;i<a.v.size();++i){
            const auto& x=a.v[i];const auto& y=b.v[i];
            if(!eq(x.p,{-y.p.x,y.p.y,y.p.z})||!eq(x.n,{-y.n.x,y.n.y,y.n.z})||x.uv!=y.uv)return fail(__LINE__);
        }
    }
    IndexedMesh old,modern;
    std::vector<Triangle> cpuOld,cpuNew;
    std::vector<Index> topology;
    unsigned poses=0,oldVertices=0,newVertices=0;
    for(bool high:{false,true})for(bool crafted:{false,true})for(bool arms:{false,true})for(unsigned k=0;k<8;k++){
        auto p=actorPoseSample(k,float(k)*.05f);
        old.clear();modern.clear();cpuOld.clear();cpuNew.clear();
        playerModel(old,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,true,true,false);
        playerModel(modern,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,true,true,true);
        playerModel(cpuOld,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,true,true,false);
        playerModel(cpuNew,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,true,true,true);
        if(!validModelMesh(modern)||!validModelMesh(cpuNew)||old.indices.size()/3!=cpuOld.size()||modern.indices.size()/3!=cpuNew.size())return fail(__LINE__);
        if(!high||!crafted){if(!sameActorVertices(old,modern)||!sameActorTriangles(cpuOld,cpuNew))return fail(__LINE__);continue;}
        if(cpuNew.size()+16!=cpuOld.size()||modern.vertices.size()>=old.vertices.size())return fail(__LINE__);
        if(topology.empty())topology=modern.indices;
        else if(topology!=modern.indices)return fail(__LINE__);
        // Each arm replaces its first 60 leather triangles with the
        // 112-face shell, then drops its later 60 steel overlay faces.
        // Every other indexed vertex of every unchanged face is exact.
        const auto equal=[&](std::size_t i,std::size_t j){
            for(unsigned c=0;c<3;c++){
                const auto& x=old.vertices[old.indices[i*3+c]],&y=modern.vertices[modern.indices[j*3+c]];
                if(std::memcmp(&x,&y,sizeof(x))!=0)return false;
            }
            return true;
        };
        unsigned changes=0;std::size_t i=0,j=0;
        while(i<cpuOld.size()&&j<cpuNew.size()){
            if(equal(i,j)){++i;++j;continue;}
            if(changes>=4||i+60>cpuOld.size())return fail(__LINE__);
            i+=60;
            if(changes%2==0){if(j+112>cpuNew.size())return fail(__LINE__);j+=112;}
            ++changes;
        }
        if(changes!=4||i!=cpuOld.size()||j!=cpuNew.size())return fail(__LINE__);
        for(std::size_t n=0;n<modern.indices.size();n++){
            const auto& v=modern.vertices[modern.indices[n]];const auto& t=cpuNew[n/3];
            const auto q=n%3==0?t.a:n%3==1?t.b:t.c;
            if(v.x!=q.x||v.y!=q.y||v.z!=q.z)return fail(__LINE__);
        }
        oldVertices=unsigned(old.vertices.size());newVertices=unsigned(modern.vertices.size());++poses;
    }
    std::cout<<"Vambrace shell: closed manifold 112 triangles per arm; "<<seams<<" shared material seam vertices; "<<poses
        <<" high/legacy arm poses, exact other triangles and SDL/indexed positions, player vertices "<<oldVertices<<" -> "<<newVertices<<" PASS\n";
    return poses==16;
}
bool fittedPauldronPoseSmoke(){
    using namespace aincrad_render;
    const auto left=ModelBuilder::makePauldron(false),right=ModelBuilder::makePauldron(true);
    for(const auto* shape:{&left,&right}){
        if(shape->v.size()!=100||shape->f.size()!=136)return false;
        for(const auto& v:shape->v)if(!std::isfinite(dot(v.p,v.p))||
            std::abs(dot(v.n,v.n)-1.f)>.002f||v.p.y<-.087f||v.p.y>.182f||
            std::abs(v.p.x)>.123f||std::abs(v.p.z)>.138f||
            v.uv[0]<0||v.uv[0]>1||v.uv[1]<0||v.uv[1]>1)return false;
        for(const auto& f:shape->f){
            if(f[0]>=shape->v.size()||f[1]>=shape->v.size()||f[2]>=shape->v.size())return false;
            const auto& a=shape->v[f[0]];const auto& b=shape->v[f[1]];const auto& c=shape->v[f[2]];
            const auto n=cross(c.p-a.p,b.p-a.p);
            if(dot(n,n)<=1e-14f||dot(n,a.n+b.n+c.n)<=0.f)return false;
        }
    }
    // The upper sleeve is a 10-sided profile. The following conservative
    // continuous elliptical envelope encloses that actual mesh. Sample
    // the surface triangles, not just the edge vertices, over a broad
    // arm-length range including both articulated and older poses.
    unsigned samples=0,inside=0;
    constexpr std::array<float,5> knots{-.14f,.14f,.58f,.94f,1.10f},radii{0,1,.90f,.66f,0};
    for(float length:{.14f,.20f,.24f,.27f,.305f,.34f,.37f,.40f})
        for(const auto* shape:{&left,&right})for(const auto& f:shape->f)
            for(unsigned a=0;a<=6;a++)for(unsigned b=0;b+a<=6;b++){
                const auto p0=shape->v[f[0]].p,p1=shape->v[f[1]].p,p2=shape->v[f[2]].p;
                const auto v=p0+(p1-p0)*(float(a)/6.f)+(p2-p0)*(float(b)/6.f);
                const float scale=ModelBuilder::pauldronScale(length);
                const float t=v.y*scale/length;
                ++samples;
                if(t>.60f)return false; // plate stays above elbow
                if(t<=knots.front()||t>=knots.back())continue;
                float rate=0;
                for(unsigned k=0;k+1<knots.size();k++)if(t>=knots[k]&&t<=knots[k+1]){
                    rate=radii[k]+(radii[k+1]-radii[k])*(t-knots[k])/(knots[k+1]-knots[k]);break;
                }
                if(rate<.0001f)continue;
                const float x=v.x/(.085f*rate),z=v.z/(.087f*rate);
                inside+=x*x+z*z<.999f;
            }
    if(inside)return false;
    std::cout<<"Pauldron shell sleeve-clearance samples "<<samples<<", interior "<<inside<<"\n";
    IndexedMesh a,b;
    std::vector<Triangle> base,modern;
    std::vector<Index> topology;
    const auto equal=[&](std::size_t i,std::size_t j){
        for(unsigned c=0;c<3;c++){
            const auto& x=a.vertices[a.indices[i*3+c]],&y=b.vertices[b.indices[j*3+c]];
            if(std::memcmp(&x,&y,sizeof(x))!=0)return false;
        }
        return true;
    };
    unsigned poses=0;
    for(bool high:{false,true})for(bool crafted:{false,true})for(bool arms:{false,true})for(unsigned k=0;k<8;k++){
        const auto p=actorPoseSample(k,float(k)*.05f);
        a.clear();b.clear();base.clear();modern.clear();
        playerModel(a,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,false);
        playerModel(b,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,true);
        playerModel(base,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,false);
        playerModel(modern,p,high,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true,true,true);
        if(a.indices.size()/3!=base.size()||b.indices.size()/3!=modern.size()||
            !validModelMesh(b)||!validModelMesh(modern))return false;
        if(!high||!crafted){if(!sameActorVertices(a,b)||!sameActorTriangles(base,modern))return false;continue;}
        if(modern.size()+8!=base.size()||b.vertices.size()+42!=a.vertices.size())return false;
        if(topology.empty())topology=b.indices;
        else if(topology!=b.indices)return false;
        unsigned replaced=0;
        std::size_t i=0,j=0;
        while(i<base.size()&&j<modern.size()){
            if(equal(i,j)){++i;++j;continue;}
            if(++replaced>2||i+140>base.size()||j+136>modern.size())return false;
            i+=140;j+=136;
        }
        if(replaced!=2||i!=base.size()||j!=modern.size())return false;
        for(std::size_t n=0;n<b.indices.size();n++){
            const auto& v=b.vertices[b.indices[n]];const auto& t=modern[n/3];
            const auto q=n%3==0?t.a:n%3==1?t.b:t.c;
            if(v.x!=q.x||v.y!=q.y||v.z!=q.z)return false;
        }
        ++poses;
    }
    std::cout<<"Fitted pauldrons: "<<poses<<" High pose/preset pairs; exact unaffected streams and CPU/indexed positions; eight fewer triangles and 42 fewer vertices PASS\n";
    return true;
}
bool fittedTassetPoseSmoke(){
    using namespace aincrad_render;
    const auto left=ModelBuilder::makeThighTasset(false),right=ModelBuilder::makeThighTasset(true);
    for(const auto* shell:{&left,&right}){
        if(shell->v.size()!=27||shell->f.size()!=28)return false;
        for(const auto& v:shell->v)if(!std::isfinite(dot(v.p,v.p))||
            std::abs(dot(v.n,v.n)-1.f)>.002f||v.p.y<-.300f||v.p.y>-.069f||
            v.uv[0]<0||v.uv[0]>1||v.uv[1]<0||v.uv[1]>1)return false;
        for(const auto& f:shell->f){
            if(f[0]>=shell->v.size()||f[1]>=shell->v.size()||f[2]>=shell->v.size())return false;
            const auto& a=shell->v[f[0]];const auto& b=shell->v[f[1]];const auto& c=shell->v[f[2]];
            const auto n=cross(c.p-a.p,b.p-a.p);
            if(dot(n,n)<=1e-14f||dot(n,a.n+b.n+c.n)<=0.f)return false;
        }
    }
    // Sample the actual authored triangles against the exact piecewise
    // radial scale of the rendered thigh profile. The decagon test is
    // the inner cloth polygon, not just a coarse body bounding box.
    const auto insideThigh=[](Vec3 p,Vec3 hip,Vec3 knee){
        const auto axis=limbBasis(hip,knee);
        const float len=std::sqrt(dot(knee-hip,knee-hip)),y=dot(p-hip,axis.y)/len;
        constexpr std::array<float,5> knots{-.14f,.14f,.58f,.94f,1.1f};
        constexpr std::array<float,5> radii{0,1,.90f,.73f,0};
        if(y<=knots.front()||y>=knots.back())return false;
        float radius=0;
        for(unsigned i=0;i+1<knots.size();i++)if(y>=knots[i]&&y<=knots[i+1]){
            const float f=(y-knots[i])/(knots[i+1]-knots[i]);
            radius=radii[i]+f*(radii[i+1]-radii[i]);break;
        }
        if(radius<.0001f)return false;
        const float x=dot(p-hip,axis.x)/(.100f*radius),z=dot(p-hip,axis.z)/(.113f*radius);
        constexpr float limit=.9510565f; // cos(pi/10)
        for(unsigned j=0;j<10;j++){
            const float a=(float(j)+.5f)*poseTau/10.f;
            if(x*std::cos(a)+z*std::sin(a)>=limit-.001f)return false;
        }
        return true;
    };
    // The original pelvis is a separate root-aligned profile. Its
    // continuous elliptical envelope conservatively covers the polygons.
    const auto insidePelvis=[](Vec3 p,float bob){
        const float y=p.y-bob;
        constexpr std::array<float,5> knots{.81f,.88f,.99f,1.08f,1.12f};
        constexpr std::array<float,5> rx{0,.185f,.197f,.16f,0},rz{0,.13f,.137f,.125f,0};
        if(y<=knots.front()||y>=knots.back())return false;
        for(unsigned i=0;i+1<knots.size();i++)if(y>=knots[i]&&y<=knots[i+1]){
            const float f=(y-knots[i])/(knots[i+1]-knots[i]);
            const float x=rx[i]+f*(rx[i+1]-rx[i]),z=rz[i]+f*(rz[i+1]-rz[i]);
            if(x<=.0001f||z<=.0001f)return false;
            return p.x*p.x/(x*x)+p.z*p.z/(z*z)<.999f;
        }
        return false;
    };
    unsigned oldThigh=0,newThigh=0,oldPelvis=0,newPelvis=0,newOtherThigh=0,points=0;
    std::vector<Triangle> oldPlate,newPlate,base,modern;
    IndexedMesh a,b;
    std::vector<Index> topology;
    for(bool natural:{false,true})for(float stride:{0.f,.5f,1.f})for(unsigned k=0;k<32;k++){
        auto pose=actorPoseSample(k%8,float(k%8)*.05f);
        pose.player.phase=float(k)*poseTau/32.f;pose.player.stride=stride;
        const auto gait=humanGait(pose.player);
        const auto bob=natural?gait.bob:.025f*std::abs(pose.player.step());
        for(unsigned i=0;i<2;i++){
            const auto step=pose.player.step(i?3.14159265f:0.f),side=i?1.f:-1.f;
            const auto v=[](GaitJoint j){return Vec3{j.x,j.y,j.z};};
            const Vec3 hip=natural?v(gait.legs[i].hip):Vec3{side*.11f,.92f+bob,0};
            const Vec3 knee=natural?v(gait.legs[i].knee):Vec3{side*.115f,.51f+std::max(0.f,step)*.06f,step*.155f+.025f};
            oldPlate.clear();newPlate.clear();
            ModelBuilder old(oldPlate,{0,0},0,1,true),updated(newPlate,{0,0},0,1,true);
            old.tasset(side,bob,{88,98,101,255},{129,139,141,255},Surface::ForgedSteel);
            updated.fittedTasset(hip,knee,bob,i==1,Surface::ForgedSteel,Surface::TannedLeather);
            if(oldPlate.size()!=32||newPlate.size()!=32)return false;
            const unsigned other=i?0u:1u;
            const float otherSide=other?1.f:-1.f,otherStep=pose.player.step(other?3.14159265f:0.f);
            const Vec3 otherHip=natural?v(gait.legs[other].hip):Vec3{otherSide*.11f,.92f+bob,0};
            const Vec3 otherKnee=natural?v(gait.legs[other].knee):Vec3{otherSide*.115f,.51f+std::max(0.f,otherStep)*.06f,otherStep*.155f+.025f};
            const auto check=[&](const std::vector<Triangle>& mesh,unsigned& thigh,unsigned& pelvis,bool modern){
                for(const auto& t:mesh)if(t.surface==Surface::ForgedSteel)
                    for(unsigned p=0;p<=5;p++)for(unsigned q=0;q+p<=5;q++){
                        const auto at=t.a+(t.b-t.a)*(float(p)/5.f)+(t.c-t.a)*(float(q)/5.f);
                        thigh+=insideThigh(at,hip,knee);pelvis+=insidePelvis(at,bob);
                        if(modern)newOtherThigh+=insideThigh(at,otherHip,otherKnee);
                        ++points;
                    }
            };
            check(oldPlate,oldThigh,oldPelvis,false);check(newPlate,newThigh,newPelvis,true);
        }
    }
    std::cout<<"Tasset surface samples "<<points<<" inside thigh old/new "<<oldThigh<<"/"<<newThigh
        <<"; inside pelvis envelope old/new "<<oldPelvis<<"/"<<newPelvis<<"; new opposite thigh "<<newOtherThigh<<"\n";
    if(oldThigh==0||newThigh!=0||newOtherThigh!=0||newPelvis!=0)return false;
    unsigned poses=0;
    const auto equal=[&](std::size_t i,std::size_t j){
        for(unsigned k=0;k<3;k++){
            const auto& x=a.vertices[a.indices[i*3+k]],&y=b.vertices[b.indices[j*3+k]];
            if(std::memcmp(&x,&y,sizeof(x))!=0)return false;
        }
        return true;
    };
    for(bool high:{false,true})for(bool crafted:{false,true})for(bool natural:{false,true})for(unsigned k=0;k<8;k++){
        const auto pose=actorPoseSample(k,float(k)*.05f);
        a.clear();b.clear();base.clear();modern.clear();
        playerModel(a,pose,high,crafted,true,true,true,true,nullptr,true,natural,true,true,true,true,false);
        playerModel(b,pose,high,crafted,true,true,true,true,nullptr,true,natural,true,true,true,true,true);
        playerModel(base,pose,high,crafted,true,true,true,true,nullptr,true,natural,true,true,true,true,false);
        playerModel(modern,pose,high,crafted,true,true,true,true,nullptr,true,natural,true,true,true,true,true);
        if(a.indices.size()/3!=base.size()||b.indices.size()/3!=modern.size()||
            !validModelMesh(b)||!validModelMesh(modern))return false;
        if(!high||!crafted){if(!sameActorVertices(a,b)||!sameActorTriangles(base,modern))return false;continue;}
        if(modern.size()!=base.size()||b.vertices.size()+114!=a.vertices.size())return false;
        if(topology.empty())topology=b.indices;
        else if(topology!=b.indices)return false;
        unsigned replaced=0;
        std::size_t i=0;
        while(i<base.size()){
            if(equal(i,i)){++i;continue;}
            if(++replaced!=1||i+64>base.size())return false;
            i+=64;
        }
        if(replaced!=1)return false;
        for(std::size_t k=0;k<b.indices.size();k++){
            const auto& v=b.vertices[b.indices[k]];const auto& t=modern[k/3];
            const auto p=k%3==0?t.a:k%3==1?t.b:t.c;
            if(v.x!=p.x||v.y!=p.y||v.z!=p.z)return false;
        }
        ++poses;
    }
    std::cout<<"Fitted tassets: "<<poses<<" High pose/preset pairs; exact unaffected streams and CPU/indexed positions; same triangles, 114 fewer vertices PASS\n";
    return true;
}
bool fittedGlovePoseSmoke(){
    for(bool right:{false,true}){
        const auto glove=ModelBuilder::makeGlove(right);
        if(glove.hide.f.size()!=48||glove.plate.f.size()!=8)return false;
        for(const auto* shape:{&glove.hide,&glove.plate}){
            for(const auto& v:shape->v)if(!std::isfinite(dot(v.p,v.p))||
                std::abs(dot(v.n,v.n)-1.f)>.002f||std::abs(v.p.x)>.063f||
                std::abs(v.p.y)>.076f||std::abs(v.p.z)>.056f||
                v.uv[0]<0.f||v.uv[0]>1.f||v.uv[1]<0.f||v.uv[1]>1.f)return false;
            for(const auto& f:shape->f){
                if(f[0]>=shape->v.size()||f[1]>=shape->v.size()||f[2]>=shape->v.size())return false;
                const auto& a=shape->v[f[0]];const auto& b=shape->v[f[1]];const auto& c=shape->v[f[2]];
                const auto n=cross(c.p-a.p,b.p-a.p);
                if(dot(n,n)<=1e-14f||dot(n,a.n+b.n+c.n)<=0.f)return false;
            }
        }
        unsigned shared=0;
        for(const auto& a:glove.hide.v)for(const auto& b:glove.plate.v)
            if(dot(a.p-b.p,a.p-b.p)<1e-15f&&dot(a.n-b.n,a.n-b.n)<1e-15f)++shared;
        if(shared!=8)return false;
    }
    std::vector<Triangle> base,modern;
    aincrad_render::IndexedMesh a,b;
    std::vector<aincrad_render::Index> topology;
    unsigned poses=0;
    const auto equal=[&](std::size_t i,std::size_t j){
        for(unsigned k=0;k<3;k++){
            const auto& x=a.vertices[a.indices[i*3+k]],&y=b.vertices[b.indices[j*3+k]];
            if(std::memcmp(&x,&y,sizeof(x))!=0)return false;
        }
        return true;
    };
    for(bool detailed:{false,true})for(bool crafted:{false,true})for(bool arms:{false,true})for(unsigned k=0;k<8;k++){
        const auto pose=actorPoseSample(k,float(k)*.05f);
        a.clear();b.clear();base.clear();modern.clear();
        playerModel(a,pose,detailed,crafted,true,true,true,true,nullptr,true,true,arms,true,true,false);
        playerModel(b,pose,detailed,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true);
        playerModel(base,pose,detailed,crafted,true,true,true,true,nullptr,true,true,arms,true,true,false);
        playerModel(modern,pose,detailed,crafted,true,true,true,true,nullptr,true,true,arms,true,true,true);
        if(a.indices.size()/3!=base.size()||b.indices.size()/3!=modern.size()||
            !validModelMesh(b)||!validModelMesh(modern))return false;
        if(!detailed||!crafted){if(!sameActorVertices(a,b)||!sameActorTriangles(base,modern))return false;continue;}
        if(modern.size()!=base.size()+16)return false;
        if(topology.empty())topology=b.indices;
        else if(topology!=b.indices)return false;
        // Only the two original hand ovals are substituted. Everything
        // else, including the sword geometry and its animation, is exact.
        unsigned replaced=0;
        std::size_t i=0,j=0;
        while(i<base.size()&&j<modern.size()){
            if(equal(i,j)){++i;++j;continue;}
            if(++replaced>2||i+48>base.size()||j+56>modern.size())return false;
            i+=48;j+=56;
        }
        if(replaced!=2||i!=base.size()||j!=modern.size())return false;
        for(std::size_t n=0;n<b.indices.size();n++){
            const auto& v=b.vertices[b.indices[n]];const auto& t=modern[n/3];
            const auto q=n%3==0?t.a:n%3==1?t.b:t.c;
            if(v.x!=q.x||v.y!=q.y||v.z!=q.z)return false;
        }
        ++poses;
    }
    std::cout<<"Fitted gloves: "<<poses<<" High walk/strike pairs; mirrored winding, shared shell seam, CPU/indexed and identical sword/other streams; 16 additional triangles PASS\n";
    return true;
}
bool fittedBootPoseSmoke(){
    const auto boot=ModelBuilder::makeBoot(),knee=ModelBuilder::makeKneeGuard();
    const auto greave=ModelBuilder::makeGreave();
    if(boot.v.size()!=65||boot.f.size()!=84||knee.v.size()!=17||knee.f.size()!=24||
       greave.hide.v.size()!=40||greave.hide.f.size()!=48||greave.plate.v.size()!=20||greave.plate.f.size()!=24)return false;
    for(const auto* shape:{&boot,&knee,&greave.hide,&greave.plate}){
        for(const auto& v:shape->v){
            if(!std::isfinite(dot(v.p,v.p))||std::abs(dot(v.n,v.n)-1.f)>.002f||
                v.uv[0]<0.f||v.uv[0]>1.f||v.uv[1]<0.f||v.uv[1]>1.f)return false;
        }
        for(const auto& f:shape->f){
            if(f[0]>=shape->v.size()||f[1]>=shape->v.size()||f[2]>=shape->v.size())return false;
            const auto& a=shape->v[f[0]];const auto& b=shape->v[f[1]];const auto& c=shape->v[f[2]];
            const auto n=cross(c.p-a.p,b.p-a.p);
            if(dot(n,n)<=1e-14f||dot(n,a.n+b.n+c.n)<=0.f)return false;
        }
    }
    for(const auto& v:boot.v)if(std::abs(v.p.x)>.087f||v.p.y<-.10f||v.p.y>.12f||v.p.z<-.10f||v.p.z>.205f)return false;
    unsigned shared=0;
    for(const auto& a:greave.hide.v)for(const auto& b:greave.plate.v)
        if(dot(a.p-b.p,a.p-b.p)<1e-15f&&dot(a.n-b.n,a.n-b.n)<1e-15f)++shared;
    if(shared!=8)return false;
    std::vector<Triangle> original,modern;
    aincrad_render::IndexedMesh a,b;
    std::vector<aincrad_render::Index> topology;
    unsigned samples=0;
    for(bool detailed:{false,true})for(bool crafted:{false,true})for(bool gait:{false,true})for(unsigned k=0;k<8;k++){
        const auto pose=actorPoseSample(k,float(k)*.05f);
        a.clear();b.clear();original.clear();modern.clear();
        playerModel(a,pose,detailed,crafted,true,true,true,true,nullptr,true,gait,true,true,false);
        playerModel(b,pose,detailed,crafted,true,true,true,true,nullptr,true,gait,true,true,true);
        playerModel(original,pose,detailed,crafted,true,true,true,true,nullptr,true,gait,true,true,false);
        playerModel(modern,pose,detailed,crafted,true,true,true,true,nullptr,true,gait,true,true,true);
        if(a.indices.size()/3!=original.size()||b.indices.size()/3!=modern.size()||!validModelMesh(b)||!validModelMesh(modern))return false;
        if(!detailed||!crafted){if(!sameActorVertices(a,b)||!sameActorTriangles(original,modern))return false;continue;}
        if(modern.size()!=original.size()+24||b.vertices.size()+26!=a.vertices.size())return false;
        if(topology.empty())topology=b.indices;
        else if(topology!=b.indices)return false;
        for(std::size_t j=0;j<b.indices.size();j++){
            const auto& v=b.vertices[b.indices[j]];
            const auto& t=modern[j/3];
            const auto p=j%3==0?t.a:j%3==1?t.b:t.c;
            if(v.x!=p.x||v.y!=p.y||v.z!=p.z||v.y<-.001f)return false;
        }
        const auto lower=[](const Triangle& t){return std::min({t.a.y,t.b.y,t.c.y})<.72f;};
        original.erase(std::remove_if(original.begin(),original.end(),lower),original.end());
        modern.erase(std::remove_if(modern.begin(),modern.end(),lower),modern.end());
        if(!sameActorTriangles(original,modern))return false;
        ++samples;
    }
    std::cout<<"Fitted boots: "<<samples<<" High pose/gait pairs; local winding, seam and clearance; 24 extra triangles, 26 fewer vertices, upper/lower preset/legacy paths and CPU/indexed positions PASS\n";
    return true;
}
bool torsoRigPoseSmoke(){
    using namespace aincrad_render;
    IndexedMesh oldMesh,newMesh,reference;
    std::vector<SpatialRange> oldRanges,newRanges,cpuRanges;
    std::vector<Triangle> cpu;
    unsigned samples=0,changed=0,lower=0;
    for(bool high:{false,true})for(bool crafted:{false,true})for(unsigned k=0;k<16;k++){
        auto pose=actorPoseSample(k%8,float(k%8)*.05f);
        pose.player.phase=float(k)*poseTau/16.f;
        pose.player.stride=k%3==0?0.f:k%3==1?.5f:1.f;
        makeDynamicWorld(pose,oldMesh,high,oldRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true,true,false);
        makeDynamicWorld(pose,newMesh,high,newRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true,true,true);
        makeDynamicWorld(pose,cpu,high,cpuRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true,true,true);
        if(oldMesh.indices!=newMesh.indices||oldMesh.vertices.size()!=newMesh.vertices.size()||
           newMesh.indices.size()/3!=cpu.size()||!validModelMesh(newMesh)||!validModelMesh(cpu))return false;
        const auto motion=humanTorso(pose.player);
        const bool active=crafted&&(motion.yaw!=0.f||motion.pitch!=0.f);
        if(!active&&!sameActorVertices(oldMesh,newMesh))return false;
        if(active&&sameActorVertices(oldMesh,newMesh))return false;
        const auto playerFirst=oldRanges.back().first;
        for(std::size_t j=0;j<playerFirst;j++){
            const auto& a=oldMesh.vertices[oldMesh.indices[j]],&b=newMesh.vertices[newMesh.indices[j]];
            if(std::memcmp(&a,&b,sizeof(a))!=0)return false;
        }
        // Every rendered triangle retains its own adjacent squared
        // lengths. Local rigs are rigid; boot/leg/hit motion isn't
        // re-authored. Lower fabric/leather is exactly root-aligned.
        for(std::size_t j=playerFirst;j<newMesh.indices.size();j+=3){
            std::array<Vec3,3> a{},b{};
            for(unsigned k=0;k<3;k++){
                const auto& x=oldMesh.vertices[oldMesh.indices[j+k]],&y=newMesh.vertices[newMesh.indices[j+k]];
                a[k]={x.x,x.y,x.z};b[k]={y.x,y.y,y.z};
                const auto& t=cpu[j/3];const auto p=k==0?t.a:k==1?t.b:t.c;
                if(p.x!=y.x||p.y!=y.y||p.z!=y.z)return false;
                if(crafted&&y.y<-.001f)return false;
                if(active&&x.y<.70f&&(x.surface==float(Surface::WovenCloth)||x.surface==float(Surface::TannedLeather))){
                    if(std::memcmp(&x,&y,sizeof(x))!=0)return false;
                    ++lower;
                }
                changed+=std::memcmp(&x,&y,sizeof(x))!=0;
            }
            for(unsigned k=0;k<3;k++){
                const auto da=a[k]-a[(k+1)%3],db=b[k]-b[(k+1)%3];
                if(std::abs(dot(da,da)-dot(db,db))>2e-6f)return false;
            }
        }
        // Neutral attack endpoints share the same root-relative torso
        // and real rendered player, not a different windup keyframe.
        if(crafted&&k==0){
            pose.player.attackAge=0.f;reference.clear();newMesh.clear();
            playerModel(reference,pose,high);
            pose.player.attackAge=1.f;playerModel(newMesh,pose,high);
            if(!sameActorVertices(reference,newMesh))return false;
        }
        ++samples;
    }
    if(changed<1000||lower<1000)return false;
    std::cout<<"Coherent torso: "<<samples<<" actual pose/preset pairs, "<<lower
        <<" unchanged lower fabric/leather samples; rigid edges, same topology, exact enemy/legacy streams and CPU/indexed positions PASS\n";
    return true;
}
bool riggedHeadEnvelopeSmoke(const ModelBuilder::ImportedHead& head){
    using namespace aincrad_render;
    IndexedMesh mesh;
    unsigned samples=0,count=0;
    for(float stride:{0.f,.5f,1.f})for(unsigned k=0;k<16;k++)for(float age:{0.f,.055f,.14f,.24f,.30f,.36f,1.f}){
        auto pose=actorPoseSample(k%8,age);
        pose.player.phase=float(k)*poseTau/16.f;pose.player.heading=float(k)*poseTau/16.f;
        pose.player.stride=stride;
        mesh.clear();playerModel(mesh,pose,true,true,true,true,true,true,&head);
        const auto envelope=humanHeadEnvelope(pose);
        for(const auto& v:mesh.vertices)if(v.surface==float(Surface::HumanSkin)||v.surface==float(Surface::HumanEye)||v.surface==float(Surface::Skin)||v.surface==float(Surface::Fur)){
            if(v.x<envelope.lo.x||v.x>envelope.hi.x||v.y<envelope.lo.y||v.y>envelope.hi.y||v.z<envelope.lo.z||v.z>envelope.hi.z)return false;
            ++count;
        }
        ++samples;
    }
    std::cout<<"Rigged imported-head LOD envelope: "<<samples<<" poses, "<<count<<" actual vertices in conservative bounds PASS\n";
    return count>100000;
}
bool articulatedArmPoseSmoke(){
    using namespace aincrad_render;
    IndexedMesh previous,modern,resetPose,idlePose;
    std::vector<SpatialRange> priorRanges,activeRanges,cpuRanges;
    std::vector<Triangle> cpu;
    unsigned samples=0;
    for(bool high:{false,true})for(bool crafted:{false,true})for(float age:{0.f,.03f,.06f,.14f,.22f,.28f,.359f,.36f,1.f})
        for(unsigned phase:{0u,2u,4u,6u}){
        auto pose=actorPoseSample(phase,age);
        pose.player.stride=phase==0?0.f:phase==2?.5f:1.f;
        makeDynamicWorld(pose,previous,high,priorRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true,false);
        makeDynamicWorld(pose,modern,high,activeRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true,true);
        makeDynamicWorld(pose,cpu,high,cpuRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true,true);
        if(previous.indices!=modern.indices||previous.vertices.size()!=modern.vertices.size()||
           modern.indices.size()/3!=cpu.size()||!validModelMesh(modern)||!validModelMesh(cpu))return false;
        if(!crafted&&!sameActorVertices(previous,modern))return false;
        if(crafted&&sameActorVertices(previous,modern))return false;
        const auto playerFirst=priorRanges.back().first;
        for(std::size_t j=0;j<playerFirst;j++){
            const auto& a=previous.vertices[previous.indices[j]],&b=modern.vertices[modern.indices[j]];
            if(std::memcmp(&a,&b,sizeof(a))!=0)return false;
        }
        for(std::size_t j=playerFirst;j<modern.indices.size();j++){
            const auto& v=modern.vertices[modern.indices[j]];
            const auto& triangle=cpu[j/3];
            const auto p=j%3==0?triangle.a:j%3==1?triangle.b:triangle.c;
            if(v.x!=p.x||v.y!=p.y||v.z!=p.z)return false;
            if(crafted&&v.y<-.001f)return false;
        }
        // At the observed hit and after recovery, the entire actual
        // player mesh is exactly the corresponding walking/idle pose.
        if(crafted&&age==0.f){
            auto idle=pose;idle.player.attackAge=1.f;
            resetPose.clear();idlePose.clear();
            playerModel(resetPose,pose,high);
            playerModel(idlePose,idle,high);
            if(!sameActorVertices(resetPose,idlePose))return false;
            pose.player.attackAge=armSwingDuration;resetPose.clear();playerModel(resetPose,pose,high);
            if(!sameActorVertices(resetPose,idlePose))return false;
        }
        ++samples;
    }
    std::cout<<"Articulated arms: "<<samples<<" actual pose/preset pairs; fixed topology, enemy/legacy streams, CPU/index positions and exact reset/recovered mesh PASS\n";
    return true;
}
bool contactGaitPoseSmoke(){
    using namespace aincrad_render;
    IndexedMesh oldMesh,newMesh;
    std::vector<SpatialRange> oldRanges,newRanges;
    std::vector<Triangle> cpu;
    for(bool high:{false,true})for(bool crafted:{false,true})for(unsigned k=0;k<16;k++){
        auto pose=actorPoseSample(k%8,float(k%6)*.06f);
        pose.player.phase=float(k)*poseTau/16.f;
        pose.player.stride=k%3==0?0.f:k%3==1?.5f:1.f;
        makeDynamicWorld(pose,oldMesh,high,oldRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,false);
        makeDynamicWorld(pose,newMesh,high,newRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true);
        makeDynamicWorld(pose,cpu,high,newRanges,true,crafted,true,true,fullActors,true,true,nullptr,true,true);
        if(oldMesh.indices!=newMesh.indices||oldMesh.vertices.size()!=newMesh.vertices.size()||
           newMesh.indices.size()/3!=cpu.size()||!validModelMesh(newMesh)||!validModelMesh(cpu))return false;
        if(!crafted&&!sameActorVertices(oldMesh,newMesh))return false;
        if(crafted&&sameActorVertices(oldMesh,newMesh))return false;
        // The enemy streams are unchanged.
        const auto playerFirst=oldRanges.back().first;
        for(std::size_t j=0;j<playerFirst;j++){
            const auto& a=oldMesh.vertices[oldMesh.indices[j]],&b=newMesh.vertices[newMesh.indices[j]];
            if(std::memcmp(&a,&b,sizeof(a))!=0)return false;
        }
        // Check actual rendered player positions, not just the IK joints.
        for(std::size_t j=playerFirst;j<newMesh.indices.size();j++){
            const auto& v=newMesh.vertices[newMesh.indices[j]];
            const auto& triangle=cpu[j/3];
            const auto p=j%3==0?triangle.a:j%3==1?triangle.b:triangle.c;
            if(v.x!=p.x||v.y!=p.y||v.z!=p.z)return false;
            if(crafted&&v.y<-.001f)return false;
        }
    }
    std::cout<<"Contact gait: 64 actual pose/preset comparisons; unchanged topology/boars/legacy player; indexed and SDL positions exact, no ground penetration\n";
    return true;
}
bool armorPigmentSmoke(){
    const auto legacyCuirass=ModelBuilder::makeCuirass(false),authoredCuirass=ModelBuilder::makeCuirass(true);
    const auto legacyBoot=ModelBuilder::makeBoot(false),authoredBoot=ModelBuilder::makeBoot(true);
    const auto legacyGreave=ModelBuilder::makeGreave(false),authoredGreave=ModelBuilder::makeGreave(true);
    const auto sameColor=[](Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;};
    unsigned changed=0,stable=0,maximum=0,poses=0;
    const auto check=[&](const ModelBuilder::Sculpt& old,const ModelBuilder::Sculpt& modern,Surface material){
        if(old.v.size()!=modern.v.size()||old.f!=modern.f)return false;
        unsigned changedLocal=0;
        for(unsigned i=0;i<old.v.size();++i){
            const auto& a=old.v[i];const auto& b=modern.v[i];
            if(dot(a.p-b.p,a.p-b.p)!=0.f||dot(a.n-b.n,a.n-b.n)!=0.f||a.uv!=b.uv||a.color.a!=b.color.a)return false;
            if(sameColor(a.color,b.color))++stable;
            else{++changedLocal;++changed;maximum=std::max({maximum,unsigned(std::abs(int(a.color.r)-b.color.r)),
                unsigned(std::abs(int(a.color.g)-b.color.g)),unsigned(std::abs(int(a.color.b)-b.color.b))});}
        }
        if(!changedLocal)return false;
        for(unsigned k=0;k<8;++k){
            const auto pose=actorPoseSample(k,float(k)*.05f);
            aincrad_render::IndexedMesh a,b;
            ModelBuilder left(a,pose.position,pose.player.heading,1.f,true),right(b,pose.position,pose.player.heading,1.f,true);
            left.sculpt(old,{0,.01f*float(k),0},material);right.sculpt(modern,{0,.01f*float(k),0},material);
            if(a.indices!=b.indices||a.vertices.size()!=b.vertices.size()||!a.valid()||!b.valid())return false;
            for(unsigned i=0;i<a.vertices.size();++i){auto& x=a.vertices[i];const auto& y=b.vertices[i];
                x.r=y.r;x.g=y.g;x.b=y.b;
            }
            if(!sameActorVertices(a,b))return false;
            ++poses;
        }
        return true;
    };
    if(!check(legacyCuirass,authoredCuirass,Surface::ForgedSteel)||
        !check(legacyBoot,authoredBoot,Surface::TannedLeather)||
        !check(legacyGreave.plate,authoredGreave.plate,Surface::ForgedSteel)||
        !check(legacyGreave.hide,authoredGreave.hide,Surface::TannedLeather))return false;
    // Original brass fasteners and the full flat sole remain exact;
    // seam duplicates cannot acquire different pigment.
    for(unsigned i=170;i<legacyCuirass.v.size();++i)if(!sameColor(legacyCuirass.v[i].color,authoredCuirass.v[i].color))return false;
    for(unsigned i=0;i<legacyBoot.v.size();++i)if(i<26||i>=52)
        if(!sameColor(legacyBoot.v[i].color,authoredBoot.v[i].color))return false;
    for(unsigned row=0;row<10;++row)if(!sameColor(authoredCuirass.v[row*17].color,authoredCuirass.v[row*17+16].color))return false;
    for(unsigned row=0;row<4;++row)if(!sameColor(authoredBoot.v[row*13].color,authoredBoot.v[row*13+12].color))return false;
    if(changed<190||stable<90||maximum>48||poses!=32)return false;
    std::cout<<"Authored armor pigment: "<<changed<<" color-only vertices, "<<stable<<" exact, maximum channel delta "<<maximum
        <<"; "<<poses<<" indexed pose samples, exact geometry, seams, rivets/soles, UV and topology PASS\n";
    return true;
}
bool cuirassPoseSmoke(){
    const auto armor=ModelBuilder::makeCuirass();
    if(armor.v.size()!=238||armor.f.size()!=384)return false;
    for(const auto& v:armor.v){
        if(!std::isfinite(dot(v.p,v.p))||std::abs(dot(v.n,v.n)-1.f)>.002f||
           std::abs(v.p.x)>.265f||v.p.y<1.02f||v.p.y>1.51f||std::abs(v.p.z)>.218f||
           v.uv[0]<0.f||v.uv[0]>1.f||v.uv[1]<0.f||v.uv[1]>1.f)return false;
    }
    for(const auto& f:armor.f){
        if(f[0]>=armor.v.size()||f[1]>=armor.v.size()||f[2]>=armor.v.size())return false;
        const auto& a=armor.v[f[0]];const auto& b=armor.v[f[1]];const auto& c=armor.v[f[2]];
        const auto n=cross(c.p-a.p,b.p-a.p);
        if(dot(n,n)<=1e-14f||dot(n,a.n+b.n+c.n)<=0.f)return false;
    }
    for(unsigned row=0;row<10;row++){
        const auto& a=armor.v[row*17];const auto& b=armor.v[row*17+16];
        if(dot(a.p-b.p,a.p-b.p)>1e-12f||dot(a.n-b.n,a.n-b.n)>1e-12f||a.uv[0]!=0.f||b.uv[0]!=1.f)return false;
    }
    std::vector<Triangle> a,b;
    aincrad_render::IndexedMesh ai,bi;
    std::vector<aincrad_render::Index> topology;
    for(bool high:{false,true})for(bool crafted:{false,true})for(unsigned k=0;k<8;k++){
        const auto pose=actorPoseSample(k,float(k)*.05f);
        a.clear();b.clear();ai.clear();bi.clear();
        playerModel(a,pose,high,crafted,true,true,true,true,nullptr,true);
        playerModel(b,pose,high,crafted,true,true,true,true,nullptr,false);
        playerModel(ai,pose,high,crafted,true,true,true,true,nullptr,true);
        playerModel(bi,pose,high,crafted,true,true,true,true,nullptr,false);
        if(a.size()!=ai.indices.size()/3||b.size()!=bi.indices.size()/3||!validModelMesh(ai)||!validModelMesh(a))return false;
        if(!high||!crafted){if(!sameActorVertices(ai,bi)||!sameActorTriangles(a,b))return false;continue;}
        if(a.size()+24!=b.size()||ai.vertices.size()>=bi.vertices.size())return false;
        // The cuirass and its fasteners are forged steel; all other
        // material streams (clothing, limbs, skin/hair, leather) are exact.
        a.erase(std::remove_if(a.begin(),a.end(),[](const Triangle& t){return t.surface==Surface::ForgedSteel;}),a.end());
        b.erase(std::remove_if(b.begin(),b.end(),[](const Triangle& t){return t.surface==Surface::ForgedSteel;}),b.end());
        if(!sameActorTriangles(a,b))return false;
        if(topology.empty())topology=ai.indices;
        else if(topology!=ai.indices)return false;
    }
    std::cout<<"Fitted cuirass: 238 local vertices, 384 triangles, eight poses; 24 fewer triangles; seam/winding, CPU/index parity and other materials/legacy/lower tiers exact\n";
    return true;
}
bool paddedJacketSmoke(){
    const auto living=ModelBuilder::makePaddedJacket({54,73,83,255});
    const auto fallen=ModelBuilder::makePaddedJacket({101,101,103,255});
    constexpr unsigned stride=11;
    if(living.v.size()!=66||living.f.size()!=100||living.f!=fallen.f||living.v.size()!=fallen.v.size())return false;
    for(unsigned i=0;i<living.v.size();i++){
        const auto& a=living.v[i];const auto& b=fallen.v[i];
        if(dot(a.p-b.p,a.p-b.p)!=0.f||dot(a.n-b.n,a.n-b.n)!=0.f||a.uv!=b.uv||
            std::abs(dot(a.n,a.n)-1.f)>.002f||a.uv[0]<0.f||a.uv[0]>1.f||a.uv[1]<0.f||a.uv[1]>1.f||
            a.color.r==b.color.r||a.color.a!=255||b.color.a!=255)return false;
    }
    for(unsigned row=0;row<6;row++){
        const auto& a=living.v[row*stride];const auto& b=living.v[row*stride+10];
        if(dot(a.p-b.p,a.p-b.p)!=0.f||dot(a.n-b.n,a.n-b.n)!=0.f||
            a.uv[0]!=0.f||b.uv[0]!=1.f||a.uv[1]!=b.uv[1])return false;
    }
    for(const auto& f:living.f){
        const auto& a=living.v[f[0]];const auto& b=living.v[f[1]];const auto& c=living.v[f[2]];
        const auto n=cross(c.p-a.p,b.p-a.p);
        if(dot(n,n)<=1e-14f||dot(n,a.n+b.n+c.n)<=0.f)return false;
    }
    // The final ring is inside the rolled lip and remains a real
    // aperture in every angular station, including the UV seam.
    for(unsigned j=0;j<stride;j++){
        const auto& outer=living.v[4*stride+j].p;
        const auto& inner=living.v[5*stride+j].p;
        const Vec3 center{0,inner.y,-.024f};
        const Vec3 radial{inner.x,0,inner.z-center.z};
        const Vec3 outerRadial{outer.x,0,outer.z-center.z};
        if(inner.y<1.52f||inner.y>1.57f||dot(radial,radial)<.0045f||
           dot(radial,radial)>=dot(outerRadial,outerRadial)||inner.y>=outer.y)return false;
    }
    std::cout<<"Padded jacket: 66 vertices, 100 triangles, exact seam, open rolled hem, two life tints\n";
    return true;
}
bool craftedPoseSmoke(){
    const auto head=ModelBuilder::makeHead(true),legacyHead=ModelBuilder::makeHead(false);
    const auto samePoint=[](Vec3 a,Vec3 b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    const auto sameColor=[](Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;};
    const auto sameSculpt=[&](const ModelBuilder::Sculpt& a,const ModelBuilder::Sculpt& b){
        if(a.f!=b.f||a.v.size()!=b.v.size())return false;
        for(std::size_t i=0;i<a.v.size();i++)
            if(!samePoint(a.v[i].p,b.v[i].p)||!samePoint(a.v[i].n,b.v[i].n)||
                !sameColor(a.v[i].color,b.v[i].color)||a.v[i].uv!=b.v[i].uv)return false;
        return true;
    };
    if(!sameSculpt(head.face,legacyHead.face)||!sameSculpt(head.features,legacyHead.features)||
        head.hair.f!=legacyHead.hair.f||head.hair.v.size()!=legacyHead.hair.v.size())return false;
    unsigned shifted=0;
    for(std::size_t k=0;k<head.hair.v.size();k++){
        const auto& a=head.hair.v[k];const auto& b=legacyHead.hair.v[k];
        if(a.uv!=b.uv||dot(a.p-b.p,a.p-b.p)>.003f)return false;
        shifted+=dot(a.p-b.p,a.p-b.p)>1e-6f;
    }
    if(shifted<100)return false;
    for(const auto* version:{&head,&legacyHead}){
    if(version->face.f.size()!=528||version->hair.f.size()!=216||version->features.f.size()!=96)return false;
    for(const auto* sculpt:{&version->face,&version->hair,&version->features}){
        for(const auto& v:sculpt->v){
            if(std::abs(dot(v.n,v.n)-1.f)>.002f||v.p.y<1.54f||v.p.y>1.92f||
                std::abs(v.p.x)>.14f||std::abs(v.p.z)>.16f)return false;
        }
        for(auto f:sculpt->f){
            if(f[0]>=sculpt->v.size()||f[1]>=sculpt->v.size()||f[2]>=sculpt->v.size())return false;
            const auto& a=sculpt->v[f[0]];const auto& b=sculpt->v[f[1]];const auto& c=sculpt->v[f[2]];
            if(dot(cross(c.p-a.p,b.p-a.p),a.n+b.n+c.n)<=0.f)return false;
        }
    }
    // The duplicated UV seam must be an exact geometric seam.
    for(const auto* sculpt:{&version->face,&version->hair})for(std::size_t i=0;i<sculpt->v.size();i+=25){
        const auto& a=sculpt->v[i];const auto& b=sculpt->v[i+24];
        if(dot(a.p-b.p,a.p-b.p)>1e-12f||dot(a.n-b.n,a.n-b.n)>1e-12f||!sameColor(a.color,b.color))return false;
    }
    }
    // Actual animated player mesh A/B. Only High hair vertices may
    // change; topology, UV charts, unrelated actor vertices and lower
    // quality geometry remain exact under yaw, movement and attack poses.
    unsigned changed=0;
    for(bool rich:{false,true})for(unsigned phase=0;phase<8;phase++){
        aincrad_render::IndexedMesh a,b;
        const auto pose=actorPoseSample(phase,float(phase)*.05f);
        playerModel(a,pose,rich,true,true,true,true);
        playerModel(b,pose,rich,true,true,true,false);
        if(a.indices!=b.indices||a.vertices.size()!=b.vertices.size())return false;
        if(!rich&&!sameActorVertices(a,b))return false;
        for(std::size_t k=0;k<a.vertices.size();k++){
            const auto& x=a.vertices[k];const auto& y=b.vertices[k];
            if(x.surface!=y.surface||x.u!=y.u||x.v!=y.v||x.roughness!=y.roughness)return false;
            const bool different=x.x!=y.x||x.y!=y.y||x.z!=y.z||x.nx!=y.nx||x.ny!=y.ny||x.nz!=y.nz||
                x.r!=y.r||x.g!=y.g||x.b!=y.b||x.a!=y.a;
            if(different&&(!rich||x.surface!=float(Surface::Fur)))return false;
            changed+=different;
        }
    }
    if(changed<1000)return false;
    std::cout<<"Swept hair sculpt: "<<shifted<<" local vertices shifted; "<<changed
        <<" changed high actor vertices over eight poses; shared topology, seam and unrelated/lower geometry exact\n";
    unsigned skinTags=0;
    for(bool rich:{false,true})for(bool sculpted:{false,true})for(unsigned phase=0;phase<8;phase++){
        aincrad_render::IndexedMesh a,b;std::vector<aincrad_render::SpatialRange> ar,br;
        const auto pose=actorPoseSample(phase,float(phase)*.05f);
        makeDynamicWorld(pose,a,rich,ar,true,true,sculpted,true,aincrad_render::fullActors,true,true);
        makeDynamicWorld(pose,b,rich,br,true,true,sculpted,true,aincrad_render::fullActors,true,false);
        unsigned tagged=0;
        for(auto& v:a.vertices)if(v.surface==float(Surface::HumanSkin)){
            if(!rich||!sculpted||v.y<1.40f||v.y>1.95f||
                std::abs(v.x-pose.position.x)>.30f||std::abs(v.z-pose.position.z)>.30f)return false;
            v.surface=float(Surface::Skin);++tagged;
        }
        if((tagged>0)!=(rich&&sculpted)||!sameActorVertices(a,b)||!sameActorRanges(ar,br))return false;
        skinTags+=tagged;
    }
    if(skinTags<3000)return false;
    std::cout<<"Human skin tag: "<<skinTags<<" face/neck/ear vertices over eight high poses; all other geometry, ivory and lower tiers exact\n";
    // Real mesh builder, not a separate simplified test model. Every
    // sampled step/attack uses all three enemies and the original player.
    aincrad_render::IndexedMesh indexed,uncached;std::vector<Triangle> cpu,cpuUncached;
    std::vector<aincrad_render::SpatialRange> ir,cr,ui,uc;
    unsigned samples=0;
    for(bool rich:{false,true}){
        std::vector<aincrad_render::Index> reference;
        for(unsigned phase=0;phase<8;phase++)for(float attack:{0.f,.09f,.18f,.27f,.35f,1.f}){
            const auto s=actorPoseSample(phase,attack);
            makeDynamicWorld(s,indexed,rich,ir,true,true,true,true);makeDynamicWorld(s,cpu,rich,cr,true,true,true,true);
            makeDynamicWorld(s,uncached,rich,ui,true,true,true,false);makeDynamicWorld(s,cpuUncached,rich,uc,true,true,true,false);
            if(!sameActorVertices(indexed,uncached)||!sameActorTriangles(cpu,cpuUncached)||
                !sameActorRanges(ir,ui)||!sameActorRanges(cr,uc))return false;
            if(!validModelMesh(indexed)||!validModelMesh(cpu)||
                indexed.indices.size()/3!=cpu.size()||
                !aincrad_render::completeRanges(ir,indexed.indices.size())||
                !aincrad_render::completeRanges(cr,cpu.size()))return false;
            if(reference.empty())reference=indexed.indices;
            else if(reference!=indexed.indices)return false;
            ++samples;
        }
    }
    std::cout<<"Crafted actor mesh pose grid: "<<samples<<" high/low walking/attack samples; stable indices, finite normals, CPU/GPU triangle parity and exact profile cache PASS\n";
    return true;
}
bool humanEyeTagSmoke(const ModelBuilder::ImportedHead& head){
    using namespace aincrad_render;
    IndexedMesh a,b;
    std::vector<Triangle> cpu,old;
    std::vector<SpatialRange> ar,br,cr,orr;
    unsigned poses=0,tagged=0;
    for(bool high:{false,true})for(bool crafted:{false,true})for(unsigned k=0;k<8;k++){
        const auto pose=actorPoseSample(k,float(k)*.05f);
        makeDynamicWorld(pose,a,high,ar,true,crafted,true,true,fullActors,true,true,&head,
            true,true,true,true,true,true,true,true,true);
        makeDynamicWorld(pose,b,high,br,true,crafted,true,true,fullActors,true,true,&head,
            true,true,true,true,true,true,true,true,false);
        makeDynamicWorld(pose,cpu,high,cr,true,crafted,true,true,fullActors,true,true,&head,
            true,true,true,true,true,true,true,true,true);
        makeDynamicWorld(pose,old,high,orr,true,crafted,true,true,fullActors,true,true,&head,
            true,true,true,true,true,true,true,true,false);
        unsigned vCount=0,tCount=0;
        for(auto& v:a.vertices)if(v.surface==float(Surface::HumanEye)){
            if(v.y<1.40f||v.y>1.95f||std::abs(v.x-pose.position.x)>.30f||
                std::abs(v.z-pose.position.z)>.30f)return false;
            v.surface=float(Surface::Skin);++vCount;
        }
        for(auto& t:cpu)if(t.surface==Surface::HumanEye){t.surface=Surface::Skin;++tCount;}
        if(vCount!=(high&&crafted?head.eyes.v.size():0u)||tCount!=(high&&crafted?head.eyes.f.size():0u)||
            !sameActorVertices(a,b)||!sameActorTriangles(cpu,old)||!sameActorRanges(ar,br)||!sameActorRanges(cr,orr))return false;
        tagged+=vCount;++poses;
    }
    std::cout<<"Human eye tag: "<<poses<<" poses/presets, "<<tagged
        <<" authored eye-only vertices remapped; both streams and other materials exact PASS\n";
    return tagged>0;
}
bool layeredHeadPoseSmoke(const ModelBuilder::ImportedHead& original,const ModelBuilder::ImportedHead& refined){
    using namespace aincrad_render;
    unsigned poses=0,changed=0;
    for(bool high:{false,true})for(unsigned phase=0;phase<8;++phase){
        const auto pose=actorPoseSample(phase,float(phase)*.05f);
        IndexedMesh old,current;std::vector<SpatialRange> ar,br;
        makeDynamicWorld(pose,old,high,ar,true,true,true,true,fullActors,true,true,&original);
        makeDynamicWorld(pose,current,high,br,true,true,true,true,fullActors,true,true,&refined);
        if(old.indices!=current.indices||old.vertices.size()!=current.vertices.size()||ar.size()!=4||br.size()!=4)return false;
        if(!high&&!sameActorRanges(ar,br))return false;
        for(unsigned i=0;i<ar.size();++i)if(ar[i].first!=br[i].first||ar[i].count!=br[i].count)return false;
        const auto first=ar.back().first;
        for(std::size_t j=0;j<first;++j){
            const auto& a=old.vertices[old.indices[j]];const auto& b=current.vertices[current.indices[j]];
            if(std::memcmp(&a,&b,sizeof(a)))return false;
        }
        unsigned count=0;
        for(std::size_t j=0;j<old.vertices.size();++j){
            const auto& a=old.vertices[j];auto& b=current.vertices[j];
            if(!std::memcmp(&a,&b,sizeof(a)))continue;
            if(!high||a.surface!=float(Surface::Fur)||b.surface!=a.surface||a.u!=b.u||a.v!=b.v||
                a.roughness!=b.roughness||a.a!=b.a||b.y<1.48f||b.y>2.02f||
                std::abs(b.x-pose.position.x)>.3f||std::abs(b.z-pose.position.z)>.3f)return false;
            const Vec3 delta{a.x-b.x,a.y-b.y,a.z-b.z};
            if(dot(delta,delta)>.0181f*.0181f)return false;
            b=a;++count;
        }
        if((high&&count<40)||(!high&&count)||!sameActorVertices(old,current))return false;
        changed+=count;++poses;
    }
    std::cout<<"Layered imported scalp: "<<poses<<" actual pose/tier pairs, "<<changed
        <<" changed hair-only vertices; exact topology, other actors, materials, UV and lower path PASS\n";
    return true;
}
bool importedHeadPoseSmoke(const ModelBuilder::ImportedHead& head){
    using namespace aincrad_render;
    IndexedMesh asset,legacy,light,adaptive;
    std::vector<Triangle> cpu;std::vector<SpatialRange> ar,lr,cr,sr,br;
    std::vector<Index> topology;
    std::size_t peak=0;
    for(bool rich:{false,true})for(unsigned phase=0;phase<8;phase++){
        const auto pose=actorPoseSample(phase,float(phase)*.05f);
        makeDynamicWorld(pose,asset,rich,ar,true,true,true,true,fullActors,true,true,&head);
        makeDynamicWorld(pose,cpu,rich,cr,true,true,true,true,fullActors,true,true,&head);
        makeDynamicWorld(pose,legacy,rich,lr);
        if(!validModelMesh(asset,rich?importedActorTriangleBudget:8500)||
            !validModelMesh(cpu,rich?importedActorTriangleBudget:8500)||asset.indices.size()/3!=cpu.size()||
            !completeRanges(ar,asset.indices.size())||!completeRanges(cr,cpu.size()))return false;
        if(!rich&&!sameActorVertices(asset,legacy))return false;
        if(rich){
            if(topology.empty())topology=asset.indices;
            else if(topology!=asset.indices)return false;
            // Unrelated enemy geometry remains identical, including all
            // submitted vertices preceding the player.
            if(ar.size()!=lr.size()||ar.size()!=4)return false;
            for(unsigned i=0;i<3;i++)
                if(ar[i].first!=lr[i].first||ar[i].count!=lr[i].count)return false;
            const auto playerFirst=ar.back().first;
            for(std::size_t k=0;k<playerFirst;k++){
                if(asset.indices[k]!=legacy.indices[k])return false;
                const auto& a=asset.vertices[asset.indices[k]],&b=legacy.vertices[legacy.indices[k]];
                if(std::memcmp(&a,&b,sizeof(a))!=0)return false;
            }
            // Independent fixed-caster mode must share the exact same
            // imported player, not the preceding procedural head.
            makeAdaptiveGpuWorld(pose,adaptive,light,sr,br,fullActors,true,true,true,true,true,&head);
            if(!sameActorVertices(asset,adaptive)||!sameActorRanges(ar,sr)||
                !validModelMesh(light,importedActorTriangleBudget)||br.size()!=4)return false;
            peak=std::max(peak,asset.indices.size()/3);
        }
    }
    std::cout<<"Imported CC0 head: eight High/Low poses; CPU/index topology, lower/other actors and alternate caster path PASS; peak triangles="<<peak<<"\n";
    return peak>0&&peak<=importedActorTriangleBudget;
}
bool headLodPoseSmoke(const ModelBuilder::ImportedHead& full,const ModelBuilder::ImportedHead& compact){
    using namespace aincrad_render;
    IndexedMesh scene,light,reference,compactReference,lightReference;
    std::vector<SpatialRange> sr,lr,rr,cr,br;
    // Changing only the camera head tier must not alter the light-pass
    // stream or the boars, with or without their optional LOD.
    for(bool natural:{false,true})for(bool boarLod:{false,true})for(unsigned phase=0;phase<8;phase++){
        if(boarLod&&!natural)continue;
        const auto pose=actorPoseSample(phase,float(phase)*.05f);
        const ActorDetail cameraBoars=boarLod?ActorDetail{{true,false,true}}:fullActors;
        const auto lightBoars=boarLod?compactActors:cameraBoars;
        makeDynamicWorld(pose,reference,true,rr,natural,true,true,true,cameraBoars,true,true,&full);
        makeDynamicWorld(pose,compactReference,true,cr,natural,true,true,true,cameraBoars,true,true,&compact);
        makeDynamicWorld(pose,lightReference,true,br,natural,true,true,true,lightBoars,true,true,&compact);
        if(reference.indices.size()!=compactReference.indices.size()+1534u*3u)return false;
        for(const auto* selected:{&full,&compact}){
            makeAdaptiveGpuWorld(pose,scene,light,sr,lr,cameraBoars,true,true,true,true,true,selected,&compact,boarLod,natural);
            const auto& expected=selected==&full?reference:compactReference;
            const auto& ranges=selected==&full?rr:cr;
            if(!sameActorVertices(scene,expected)||!sameActorRanges(sr,ranges)||
               !sameActorVertices(light,lightReference)||!sameActorRanges(lr,br))return false;
        }
    }
    HeadLod selection;
    const auto pose=actorPoseSample(0,0.f);
    for(unsigned k=0;k<16;k++){
        const float yaw=float(k)*poseTau/16.f;
        selection.reset();selection.select(pose,Camera(pose.position,yaw,960,600),600,true);
        if(selection.full)return false;
        selection.select(pose,Camera(pose.position,yaw,1920,1080),1080,true);
        if(!selection.full)return false;
    }
    std::cout<<"Head LOD: exact fixed light stream across camera tiers, boar tiers, legacy boars and eight poses; 1534 triangles saved\n";
    return true;
}
bool cuppedBoarEarSmoke(){
    using namespace aincrad_render;
    const auto left=ModelBuilder::makeBoarEar(false),right=ModelBuilder::makeBoarEar(true);
    const auto eq=[](Vec3 a,Vec3 b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    for(const auto* ear:{&left,&right}){
        if(ear->v.size()!=26||ear->f.size()!=32)return false;
        for(unsigned i=0;i<ear->v.size();++i){
            const auto& v=ear->v[i];
            const auto& mirrored=(ear==&left?right:left).v[i];
            if(!std::isfinite(dot(v.p,v.p))||std::abs(dot(v.n,v.n)-1.f)>.002f||
                !eq(v.p,{-mirrored.p.x,mirrored.p.y,mirrored.p.z})||
                !eq(v.n,{-mirrored.n.x,mirrored.n.y,mirrored.n.z})||
                v.uv!=mirrored.uv||v.uv[0]<0.f||v.uv[0]>1.f||
                v.uv[1]<0.f||v.uv[1]>1.f)return false;
        }
        if(ear->v[16].p.z<=ear->v[25].p.z||ear->v[16].n.z<=0.f||ear->v[25].n.z>=0.f)return false;
        // The rim has separate lighting normals, but exactly closed
        // geometric positions. Each edge has two oppositely wound faces.
        std::map<std::pair<unsigned,unsigned>,std::pair<int,int>> edges;
        const auto weld=[](unsigned i){return i>=17&&i<25?i-17:i==25?17:i;};
        for(unsigned j=0;j<8;++j)if(!eq(ear->v[j].p,ear->v[17+j].p))return false;
        for(const auto& f:ear->f){
            for(unsigned a:f)if(a>=ear->v.size())return false;
            const auto& a=ear->v[f[0]];const auto& b=ear->v[f[1]];const auto& c=ear->v[f[2]];
            const auto n=cross(c.p-a.p,b.p-a.p);
            if(dot(n,a.n)<=0||dot(n,b.n)<=0||dot(n,c.n)<=0)return false;
            for(unsigned j=0;j<3;++j){
                const unsigned x=weld(f[j]),y=weld(f[(j+1)%3]);
                if(x==y)return false;
                auto& e=edges[std::minmax(x,y)];++e.first;e.second+=x<y?1:-1;
            }
        }
        if(edges.size()!=48)return false;
        for(const auto& e:edges)if(e.second.first!=2||e.second.second!=0)return false;
    }
    unsigned poses=0;
    IndexedMesh old,modern,cached;
    std::vector<Triangle> cpu,prior;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();modern.clear();cached.clear();cpu.clear();prior.clear();
            boarModel(old,e,detailed,natural,true,full,false);
            boarModel(prior,e,detailed,natural,true,full,false);
            boarModel(modern,e,detailed,natural,false,full,true);
            boarModel(cached,e,detailed,natural,true,full,true);
            boarModel(cpu,e,detailed,natural,true,full,true);
            if(!validModelMesh(modern)||!validModelMesh(cpu)||!sameActorVertices(modern,cached)||
                cpu.size()*3!=modern.indices.size()||prior.size()*3!=old.indices.size())return false;
            if(!detailed||!natural){
                if(!sameActorVertices(old,modern)||!sameActorTriangles(prior,cpu))return false;
                continue;
            }
            if(cpu.size()+(full?58:10)!=prior.size()||
                modern.vertices.size()+(full?64:24)!=old.vertices.size())return false;
            // The only two changed contiguous primitive runs must be
            // the two old ear capsules/insets replaced by the pinnae.
            // Compare every other expanded GPU attribute bit-for-bit.
            std::size_t before=0,after=0;unsigned changed=0;
            while(before<old.indices.size()&&after<modern.indices.size()){
                bool equal=true;
                for(unsigned j=0;j<3;++j){
                    const auto& a=old.vertices[old.indices[before+j]];
                    const auto& b=modern.vertices[modern.indices[after+j]];
                    if(std::memcmp(&a,&b,sizeof(a))!=0)equal=false;
                }
                if(equal){before+=3;after+=3;}
                else{
                    before+=3*(full?61u:37u);after+=3*32u;
                    if(++changed>2)return false;
                }
            }
            if(changed!=2||before!=old.indices.size()||after!=modern.indices.size())return false;
            for(std::size_t i=0;i<cpu.size();++i){
                const auto& t=cpu[i];
                const std::array<Vec3,3> ps{t.a,t.b,t.c};
                for(unsigned j=0;j<3;++j){
                    const auto& v=modern.vertices[modern.indices[3*i+j]];
                    if(!eq(ps[j],{v.x,v.y,v.z}))return false;
                }
            }
            ++poses;
        }
    std::cout<<"Cupped boar ears: "<<poses<<" natural camera/caster poses, closed mirrored pinnae, CPU/index geometry; full -58 triangles/-64 vertices per boar PASS\n";
    return poses==16;
}
bool recessedBoarSnoutSmoke(){
    using namespace aincrad_render;
    const auto s=ModelBuilder::makeBoarSnout();
    if(s.v.size()!=32||s.f.size()!=60)return false;
    const auto eq=[](Vec3 a,Vec3 b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    unsigned floorCount=0,septumCount=0;
    for(unsigned i=0;i<s.v.size();++i){
        const auto& a=s.v[i];
        if(!std::isfinite(dot(a.p,a.p))||std::abs(dot(a.n,a.n)-1.f)>.002f||
            std::abs(a.p.x)>.145f||a.p.y<.366f||a.p.y>.556f||a.p.z<1.104f||a.p.z>1.197f||
            a.uv[0]<0.f||a.uv[0]>1.f||a.uv[1]<0.f||a.uv[1]>1.f)return false;
        const auto mirror=std::find_if(s.v.begin(),s.v.end(),[&](const auto& b){
            return eq(a.p,{-b.p.x,b.p.y,b.p.z});});
        if(mirror==s.v.end()||std::abs(a.n.x+mirror->n.x)>1e-5f||
            std::abs(a.n.y-mirror->n.y)>1e-5f||std::abs(a.n.z-mirror->n.z)>1e-5f||
            std::abs(a.uv[0]+mirror->uv[0]-1.f)>1e-5f||a.uv[1]!=mirror->uv[1])return false;
        // Both socket floors are recessed behind all six ring corners;
        // the centerline stays a single, raised separator.
        if(a.color.r==36){
            unsigned incident=0;
            for(const auto& f:s.f)if(std::find(f.begin(),f.end(),i)!=f.end()){
                ++incident;
                for(unsigned j:f)if(j!=i&&(s.v[j].p.z-a.p.z<.015f||s.v[j].p.x*a.p.x<=0.f))return false;
            }
            if(incident!=6||a.n.z<=0.f)return false;
            ++floorCount;
        }
        if(a.p.x==0.f&&a.p.z==1.197f)++septumCount;
    }
    if(floorCount!=2||septumCount!=1)return false;
    std::map<std::pair<unsigned,unsigned>,std::pair<int,int>> edges;
    for(const auto& f:s.f){
        for(unsigned a:f)if(a>=s.v.size())return false;
        const auto& a=s.v[f[0]];const auto& b=s.v[f[1]];const auto& c=s.v[f[2]];
        const auto n=cross(c.p-a.p,b.p-a.p);
        if(dot(n,a.n)<=0||dot(n,b.n)<=0||dot(n,c.n)<=0)return false;
        for(unsigned j=0;j<3;++j){
            const unsigned x=f[j],y=f[(j+1)%3];
            if(x==y)return false;
            auto& e=edges[std::minmax(x,y)];++e.first;e.second+=x<y?1:-1;
        }
    }
    if(edges.size()!=90)return false;
    for(const auto& e:edges)if(e.second.first!=2||e.second.second!=0)return false;
    unsigned poses=0;
    IndexedMesh old,modern,cached;
    std::vector<Triangle> cpu,prior;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();modern.clear();cached.clear();cpu.clear();prior.clear();
            boarModel(old,e,detailed,natural,true,full,true,false);
            boarModel(prior,e,detailed,natural,true,full,true,false);
            boarModel(modern,e,detailed,natural,false,full,true,true);
            boarModel(cached,e,detailed,natural,true,full,true,true);
            boarModel(cpu,e,detailed,natural,true,full,true,true);
            if(!validModelMesh(modern)||!validModelMesh(cpu)||!sameActorVertices(modern,cached)||
                cpu.size()*3!=modern.indices.size()||prior.size()*3!=old.indices.size())return false;
            if(!detailed||!natural){
                if(!sameActorVertices(old,modern)||!sameActorTriangles(prior,cpu))return false;
                continue;
            }
            if(cpu.size()+(full?84:12)!=prior.size()||
                modern.vertices.size()+(full?103:52)!=old.vertices.size())return false;
            // The first changed span replaces the muzzle oval, the
            // next two delete the now redundant raised nostril ovals.
            std::size_t before=0,after=0;unsigned changed=0;
            while(before<old.indices.size()&&after<modern.indices.size()){
                bool equal=true;
                for(unsigned j=0;j<3;++j){
                    const auto& a=old.vertices[old.indices[before+j]];
                    const auto& b=modern.vertices[modern.indices[after+j]];
                    if(std::memcmp(&a,&b,sizeof(a))!=0)equal=false;
                }
                if(equal){before+=3;after+=3;}
                else{
                    before+=3*(full?48u:24u);
                    if(changed==0)after+=3*60u;
                    if(++changed>3)return false;
                }
            }
            if(changed!=3||before!=old.indices.size()||after!=modern.indices.size())return false;
            for(std::size_t i=0;i<cpu.size();++i){
                const auto& t=cpu[i];
                const std::array<Vec3,3> ps{t.a,t.b,t.c};
                for(unsigned j=0;j<3;++j){
                    const auto& v=modern.vertices[modern.indices[3*i+j]];
                    if(!eq(ps[j],{v.x,v.y,v.z}))return false;
                }
            }
            ++poses;
        }
    std::cout<<"Recessed boar snout: "<<poses<<" camera/caster poses, two geometric nostril bowls, manifold seam, CPU/index geometry; full -84 triangles/-103 vertices per boar PASS\n";
    return poses==16;
}
bool attachedBoarEyeSmoke(){
    using namespace aincrad_render;
    const auto eq=[](Vec3 a,Vec3 b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    unsigned samples=0;
    for(bool full:{false,true}){
        const auto head=ModelBuilder::boarHeadMesh(full);
        const unsigned sectors=full?8u:6u;
        if(!head.valid())return false;
        for(bool right:{false,true}){
            const auto eye=ModelBuilder::makeBoarEye(full,right);
            const float side=right?1.f:-1.f;
            if(eye.v.size()!=4*sectors+1||eye.f.size()!=7*sectors)return false;
            const auto clearance=[&](Vec3 p){
                const auto hit=ModelBuilder::boarSideX(head,p.y,p.z,side);
                return hit?side*p.x-*hit:std::numeric_limits<float>::infinity();
            };
            for(unsigned j=0;j<eye.v.size();++j){
                const auto& v=eye.v[j];
                if(!std::isfinite(dot(v.p,v.p))||std::abs(dot(v.n,v.n)-1.f)>.002f||
                    side*v.n.x<=0.f||v.uv[0]<0.f||v.uv[0]>1.f||v.uv[1]<0.f||v.uv[1]>1.f)return false;
                const float dx=clearance(v.p);
                if(j<sectors?!(dx<-.002f&&dx>-.004f):!(dx>.006f&&dx<.016f))return false;
            }
            // Test the complete outer polygon, not only its vertices:
            // it must remain beneath the original cheek across facets.
            for(unsigned j=0;j<sectors;++j)for(unsigned k=0;k<=16;++k){
                const float t=float(k)/16.f;
                const Vec3 p=eye.v[j].p*(1.f-t)+eye.v[(j+1)%sectors].p*t;
                const float dx=clearance(p);if(!(dx<-.001f&&dx>-.012f))return false;
                ++samples;
            }
            for(const auto& f:eye.f){
                for(unsigned j:f)if(j>=eye.v.size())return false;
                const auto& a=eye.v[f[0]];const auto& b=eye.v[f[1]];const auto& c=eye.v[f[2]];
                const auto n=cross(c.p-a.p,b.p-a.p);
                if(dot(n,a.n)<=0||dot(n,b.n)<=0||dot(n,c.n)<=0)return false;
                // The entire visible aperture stays outside the head;
                // the enveloping lid strip crosses it to anchor the patch.
                if(*std::min_element(f.begin(),f.end())<sectors)continue;
                for(unsigned i=0;i<=8;++i)for(unsigned j=0;j<=8-i;++j){
                    const Vec3 p=(a.p*float(i)+b.p*float(j)+c.p*float(8-i-j))*.125f;
                    const float dx=clearance(p);if(!(dx>.003f&&dx<.017f))return false;
                    ++samples;
                }
            }
        }
    }
    unsigned poses=0;
    IndexedMesh old,modern,cached;
    std::vector<Triangle> cpu,prior;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();modern.clear();cached.clear();cpu.clear();prior.clear();
            boarModel(old,e,detailed,natural,true,full,true,true,false);
            boarModel(prior,e,detailed,natural,true,full,true,true,false);
            boarModel(modern,e,detailed,natural,false,full,true,true,true);
            boarModel(cached,e,detailed,natural,true,full,true,true,true);
            boarModel(cpu,e,detailed,natural,true,full,true,true,true);
            if(!validModelMesh(modern)||!validModelMesh(cpu)||!sameActorVertices(modern,cached)||
                cpu.size()*3!=modern.indices.size()||prior.size()*3!=old.indices.size())return false;
            if(!detailed||!natural){
                if(!sameActorVertices(old,modern)||!sameActorTriangles(prior,cpu))return false;
                continue;
            }
            if(cpu.size()+(full?80:12)!=prior.size()||
                modern.vertices.size()+(full?114:62)!=old.vertices.size())return false;
            std::size_t before=0,after=0;unsigned changed=0;
            while(before<old.indices.size()&&after<modern.indices.size()){
                bool equal=true;
                for(unsigned j=0;j<3;++j){
                    const auto& a=old.vertices[old.indices[before+j]];
                    const auto& b=modern.vertices[modern.indices[after+j]];
                    if(std::memcmp(&a,&b,sizeof(a))!=0)equal=false;
                }
                if(equal){before+=3;after+=3;}
                else{
                    before+=3*(full?96u:48u);after+=3*(full?56u:42u);
                    if(++changed>2)return false;
                }
            }
            if(changed!=2||before!=old.indices.size()||after!=modern.indices.size())return false;
            for(std::size_t i=0;i<cpu.size();++i){
                const auto& t=cpu[i];
                const std::array<Vec3,3> ps{t.a,t.b,t.c};
                for(unsigned j=0;j<3;++j){
                    const auto& v=modern.vertices[modern.indices[3*i+j]];
                    if(!eq(ps[j],{v.x,v.y,v.z}))return false;
                }
            }
            ++poses;
        }
    std::cout<<"Attached boar eyes: "<<samples<<" sampled cheek/rim/aperture points, "<<poses
        <<" camera/caster poses, exact other expanded attrs; full -80 triangles/-114 vertices per boar PASS\n";
    return poses==16;
}
bool clovenBoarHoofSmoke(){
    using namespace aincrad_render;
    const auto eq=[](Vec3 a,Vec3 b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    unsigned contacts=0,stanceSamples=0;
    for(bool full:{false,true}){
        const auto left=ModelBuilder::makeBoarToe(full,false),right=ModelBuilder::makeBoarToe(full,true);
        const unsigned rows=full?3u:2u,base=rows*6u;
        for(const auto* toe:{&left,&right}){
            const float side=toe==&right?1.f:-1.f;
            if(toe->v.size()!=base+12||toe->f.size()!=(full?32u:20u))return false;
            for(unsigned i=0;i<toe->v.size();++i){
                const auto& a=toe->v[i];const auto& b=(toe==&left?right:left).v[i];
                if(!std::isfinite(dot(a.p,a.p))||std::abs(dot(a.n,a.n)-1.f)>.002f||
                    side*a.p.x<.004f||side*a.p.x>.062f||a.p.y<-.09f||a.p.y>.058f||
                    a.p.z<-.074f||a.p.z>.1061f||!eq(a.p,{-b.p.x,b.p.y,b.p.z})||
                    !eq(a.n,{-b.n.x,b.n.y,b.n.z})||a.uv!=b.uv)return false;
            }
            // Sole and coronet have distinct lighting normals but
            // share the original perimeter positions exactly.
            const auto weld=[&](unsigned i){return i<base?i:i<base+6?i-base:i-base-6+base-6;};
            for(unsigned j=0;j<6;++j){
                if(!eq(toe->v[j].p,toe->v[base+j].p)||
                   !eq(toe->v[base-6+j].p,toe->v[base+6+j].p)||
                   toe->v[j].p.y!=-.09f||toe->v[base+j].n.y>-.999f)return false;
            }
            std::map<std::pair<unsigned,unsigned>,std::pair<int,int>> edges;
            for(const auto& f:toe->f){
                for(unsigned a:f)if(a>=toe->v.size())return false;
                const auto& a=toe->v[f[0]];const auto& b=toe->v[f[1]];const auto& c=toe->v[f[2]];
                const auto n=cross(c.p-a.p,b.p-a.p);
                if(dot(n,a.n)<=0||dot(n,b.n)<=0||dot(n,c.n)<=0)return false;
                for(unsigned j=0;j<3;++j){
                    const unsigned x=weld(f[j]),y=weld(f[(j+1)%3]);
                    if(x==y)return false;
                    auto& e=edges[std::minmax(x,y)];++e.first;e.second+=x<y?1:-1;
                }
            }
            if(base+toe->f.size()!=edges.size()+2)return false;
            for(const auto& e:edges)if(e.second.first!=2||e.second.second!=0)return false;
            // Use actual lower-leg tessellation and the existing motion
            // envelope to check that the top cap stays attached.
            for(unsigned k=0;k<32;++k)for(float front:{-1.f,1.f})for(float stride:{0.f,.5f,1.f}){
                const float step=std::sin(k*poseTau/32.f)*stride,bob=.022f*std::abs(step);
                const Vec3 foot{0,.09f+std::max(0.f,step)*.055f,front*.39f+step*.21f};
                const Vec3 knee{0,.30f+bob,front*.38f+step*.09f-front*.055f};
                IndexedMesh shin;
                ModelBuilder builder(shin,{0,0},0.f,1.f,full);
                builder.fittedLimb(knee-foot,{0,0,0},.061f,.071f,{60,48,35,255},Surface::Fur,.72f);
                unsigned inside=0;
                for(const auto& f:toe->f){
                    if(*std::min_element(f.begin(),f.end())<base+6)continue;
                    const auto a=toe->v[f[0]].p,b=toe->v[f[1]].p,c=toe->v[f[2]].p;
                    for(unsigned i=0;i<=4;++i)for(unsigned j=0;j<=4-i;++j){
                        const auto p=(a*float(i)+b*float(j)+c*float(4-i-j))*.25f;
                        const auto hit=ModelBuilder::boarSideX(shin,p.y,p.z,side);
                        if(hit&&*hit>side*p.x+.001f)++inside;
                    }
                }
                if(!inside)return false;
                ++contacts;
                for(float scale:{1.f,1.32f}){
                    const float y=(foot.y+toe->v[0].p.y)*scale;
                    if(y<0.f||std::abs(y-(std::max(0.f,step)*.055f)*scale)>1e-6f)return false;
                    ++stanceSamples;
                }
            }
        }
    }
    unsigned poses=0;
    IndexedMesh old,modern,cached;
    std::vector<Triangle> cpu,prior;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();modern.clear();cached.clear();cpu.clear();prior.clear();
            boarModel(old,e,detailed,natural,true,full,true,true,true,false);
            boarModel(prior,e,detailed,natural,true,full,true,true,true,false);
            boarModel(modern,e,detailed,natural,false,full,true,true,true,true);
            boarModel(cached,e,detailed,natural,true,full,true,true,true,true);
            boarModel(cpu,e,detailed,natural,true,full,true,true,true,true);
            if(!validModelMesh(modern)||!validModelMesh(cpu)||!sameActorVertices(modern,cached)||
                cpu.size()*3!=modern.indices.size()||prior.size()*3!=old.indices.size())return false;
            if(!detailed||!natural){
                if(!sameActorVertices(old,modern)||!sameActorTriangles(prior,cpu))return false;
                continue;
            }
            if(cpu.size()+(full?128:32)!=prior.size()||
                modern.vertices.size()+(full?120:32)!=old.vertices.size())return false;
            std::size_t before=0,after=0;unsigned changed=0;
            while(before<old.indices.size()&&after<modern.indices.size()){
                bool equal=true;
                for(unsigned j=0;j<3;++j){
                    const auto& a=old.vertices[old.indices[before+j]];
                    const auto& b=modern.vertices[modern.indices[after+j]];
                    if(std::memcmp(&a,&b,sizeof(a))!=0)equal=false;
                }
                if(equal){before+=3;after+=3;}
                else{
                    before+=3*(full?96u:48u);after+=3*(full?64u:40u);
                    if(++changed>4)return false;
                }
            }
            if(changed!=4||before!=old.indices.size()||after!=modern.indices.size())return false;
            for(std::size_t i=0;i<cpu.size();++i){
                const auto& t=cpu[i];
                const std::array<Vec3,3> ps{t.a,t.b,t.c};
                for(unsigned j=0;j<3;++j){
                    const auto& v=modern.vertices[modern.indices[3*i+j]];
                    if(!eq(ps[j],{v.x,v.y,v.z}))return false;
                }
            }
            ++poses;
        }
    std::cout<<"Cloven boar hooves: "<<contacts<<" actual shin/top contact poses, "<<stanceSamples
        <<" sole checks, "<<poses<<" camera/caster poses; full -128 triangles/-120 vertices per boar PASS\n";
    return poses==16;
}
bool articulatedBoarGaitSmoke(){
    using namespace aincrad_render;
    unsigned contacts=0,poseChecks=0;
    const auto convert=[](BoarJoint p){return Vec3{p.x,p.y,p.z};};
    for(bool full:{false,true})for(float scale:{1.f,1.32f}){
        const unsigned base=full?18u:12u;
        const auto left=ModelBuilder::makeBoarToe(full,false),right=ModelBuilder::makeBoarToe(full,true);
        for(float stride:{0.f,.25f,.625f,1.f})for(unsigned k=0;k<32;++k){
            const auto gait=boarGait({0,float(k)*poseTau/32.f,stride,1},scale);
            for(const auto& leg:gait.legs){
                IndexedMesh shin;
                ModelBuilder builder(shin,{0,0},0.f,1.f,full);
                const auto foot=convert(leg.hoof);
                builder.fittedLimb(convert(leg.knee)-foot,{0,0,0},.061f,.071f,{60,48,35,255},Surface::Fur,.72f);
                for(const auto* toe:{&left,&right}){
                    const float side=toe==&right?1.f:-1.f;
                    unsigned inside=0;
                    for(const auto& f:toe->f){
                        if(*std::min_element(f.begin(),f.end())<base+6)continue;
                        const auto a=toe->v[f[0]].p,b=toe->v[f[1]].p,c=toe->v[f[2]].p;
                        for(unsigned i=0;i<=4;++i)for(unsigned j=0;j<=4-i;++j){
                            const auto p=(a*float(i)+b*float(j)+c*float(4-i-j))*.25f;
                            const auto hit=ModelBuilder::boarSideX(shin,p.y,p.z,side);
                            const auto far=ModelBuilder::boarSideX(shin,p.y,p.z,-side);
                            if(hit&&far&&*hit>side*p.x+.001f)++inside;
                        }
                    }
                    if(!inside)return false;
                    ++contacts;
                }
            }
        }
    }
    IndexedMesh old,modern,cached;
    std::vector<Triangle> cpu,prior;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();modern.clear();cached.clear();cpu.clear();prior.clear();
            boarModel(old,e,detailed,natural,true,full,true,true,true,true,false);
            boarModel(prior,e,detailed,natural,true,full,true,true,true,true,false);
            boarModel(modern,e,detailed,natural,false,full,true,true,true,true,true);
            boarModel(cached,e,detailed,natural,true,full,true,true,true,true,true);
            boarModel(cpu,e,detailed,natural,true,full,true,true,true,true,true);
            if(!validModelMesh(modern)||!validModelMesh(cpu)||!sameActorVertices(modern,cached)||
                cpu.size()*3!=modern.indices.size()||prior.size()*3!=old.indices.size())return false;
            if(old.indices!=modern.indices||old.vertices.size()!=modern.vertices.size())return false;
            if(!detailed||!natural){
                if(!sameActorVertices(old,modern)||!sameActorTriangles(prior,cpu))return false;
                continue;
            }
            for(std::size_t i=0;i<cpu.size();++i){
                const auto& t=cpu[i];
                const std::array<Vec3,3> ps{t.a,t.b,t.c};
                for(unsigned j=0;j<3;++j){
                    const auto& v=modern.vertices[modern.indices[3*i+j]];
                    if(ps[j].x!=v.x||ps[j].y!=v.y||ps[j].z!=v.z)return false;
                }
            }
            ++poseChecks;
        }
    std::cout<<"Articulated boar gait: "<<contacts<<" actual shin/hoof samples, "<<poseChecks
        <<" camera/caster pose pairs; exact tiers/topology, CPU/index geometry PASS\n";
    return poseChecks==16;
}
bool boarCoatSmoke(){
    using namespace aincrad_render;
    for(bool high:{false,true})for(bool large:{false,true}){
        const auto body=ModelBuilder::makeBoarBody(high,large);
        const unsigned sectors=high?10u:6u,stride=sectors+1;
        if(body.v.size()!=8u*stride||body.f.size()!=12u*sectors)return false;
        for(unsigned row=0;row<8;++row){
            const auto& a=body.v[row*stride];const auto& b=body.v[row*stride+sectors];
            if(a.p.x!=b.p.x||a.p.y!=b.p.y||a.p.z!=b.p.z||
                a.color.r!=b.color.r||a.color.g!=b.color.g||a.color.b!=b.color.b||
                a.uv[0]!=0.f||b.uv[0]!=1.f||a.uv[1]!=b.uv[1])return false;
            for(unsigned j=0;j<stride;++j){
                const auto& v=body.v[row*stride+j];
                if(!std::isfinite(dot(v.p,v.p))||std::abs(dot(v.n,v.n)-1.f)>.001f||
                    v.color.a!=255||v.uv[0]<0.f||v.uv[0]>1.f||v.uv[1]<0.f||v.uv[1]>1.f)return false;
                if((row==0||row==7)&&(a.color.r!=v.color.r||a.color.g!=v.color.g||a.color.b!=v.color.b))return false;
            }
        }
        if(body.v[3*stride].color.r<=body.v[2*stride].color.r||
            body.v[3*stride].color.r<=body.v[3*stride+3*sectors/4].color.r)return false;
    }
    unsigned checked=0,recolored=0;
    IndexedMesh old,modern;
    std::vector<Triangle> cpu;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();modern.clear();cpu.clear();
            boarModel(old,e,detailed,natural,true,full,true,true,true,true,true,false,false);
            boarModel(modern,e,detailed,natural,true,full,true,true,true,true,true,true,false);
            boarModel(cpu,e,detailed,natural,true,full,true,true,true,true,true,true,false);
            if(old.indices!=modern.indices||old.vertices.size()!=modern.vertices.size()||
                cpu.size()*3!=modern.indices.size()||!validModelMesh(modern)||!validModelMesh(cpu))return false;
            const unsigned bodyCount=8u*((detailed&&full?10u:6u)+1u);
            unsigned changed=0;
            for(unsigned i=0;i<old.vertices.size();++i){
                const auto& a=old.vertices[i];const auto& b=modern.vertices[i];
                if(a.x!=b.x||a.y!=b.y||a.z!=b.z||a.nx!=b.nx||a.ny!=b.ny||a.nz!=b.nz||
                    a.u!=b.u||a.v!=b.v||a.a!=b.a||a.surface!=b.surface||a.roughness!=b.roughness)return false;
                if(a.r!=b.r||a.g!=b.g||a.b!=b.b){
                    if(!natural||i>=bodyCount)return false;
                    ++changed;
                }
            }
            if(natural&&changed<bodyCount/2)return false;
            for(std::size_t i=0;i<cpu.size();++i){
                const auto& t=cpu[i];const std::array<Vec3,3> p{t.a,t.b,t.c};
                for(unsigned j=0;j<3;++j){
                    const auto& v=modern.vertices[modern.indices[i*3+j]];
                    if(p[j].x!=v.x||p[j].y!=v.y||p[j].z!=v.z)return false;
                    const auto c=t.blended?t.cornerColors[j]:t.color;
                    if(c.r/255.f!=v.r||c.g/255.f!=v.g||c.b/255.f!=v.b)return false;
                }
            }
            recolored+=changed;++checked;
        }
    std::cout<<"Boar coat: "<<checked<<" pose/tier pairs, "<<recolored
        <<" recolored vertices; exact silhouette, normals, UV, indices and CPU pigment PASS\n";
    return checked==64;
}
bool continuousBoarContourSmoke(){
    using namespace aincrad_render;
    for(bool high:{false,true})for(bool large:{false,true}){
        const auto c=ModelBuilder::makeBoarContour(high,large);
        const unsigned sectors=high?10u:6u,stride=sectors+1;
        if(c.v.size()!=11u*stride||c.f.size()!=18u*sectors)return false;
        const auto weld=[&](unsigned i){const unsigned row=i/stride,j=i%stride;
            return row==0?0u:row==10?9u*sectors+1u:1u+(row-1)*sectors+j%sectors;};
        std::map<std::pair<unsigned,unsigned>,std::pair<unsigned,int>> edges;
        for(unsigned row=0;row<11;++row){
            const auto& a=c.v[row*stride];const auto& b=c.v[row*stride+sectors];
            if(a.p.x!=b.p.x||a.p.y!=b.p.y||a.p.z!=b.p.z||
                a.color.r!=b.color.r||a.color.g!=b.color.g||a.color.b!=b.color.b||
                a.uv[0]!=0.f||b.uv[0]!=1.f||a.uv[1]!=b.uv[1])return false;
        }
        for(const auto& tri:c.f){
            for(unsigned i:tri)if(i>=c.v.size())return false;
            const auto& a=c.v[tri[0]];const auto& b=c.v[tri[1]];const auto& d=c.v[tri[2]];
            const auto normal=cross(d.p-a.p,b.p-a.p);
            if(dot(normal,normal)<1e-14f||dot(normal,a.n)<=0||dot(normal,b.n)<=0||dot(normal,d.n)<=0)return false;
            for(unsigned j=0;j<3;++j){
                const auto x=weld(tri[j]),y=weld(tri[(j+1)%3]);
                if(x==y)return false;
                auto& value=edges[{std::min(x,y),std::max(x,y)}];
                ++value.first;value.second+=x<y?1:-1;
            }
        }
        for(const auto& edge:edges)if(edge.second.first!=2||edge.second.second!=0)return false;
        // Preserve exact cheek/muzzle cross-sections to float tolerance
        // while changing only their lighting interpolation and UV phase.
        IndexedMesh oldHead;ModelBuilder oldBuilder(oldHead,{0,0},0.f,1.f,high);
        oldBuilder.boarHead(0.f,{85,72,57,255},Surface::Fur,true);
        for(unsigned row=1;row<7;++row)for(unsigned j=0;j<stride;++j){
            const auto& a=oldHead.vertices[row*stride+j];const auto b=c.v[(row+4)*stride+j].p+Vec3{0,.60f,0};
            if(dot(Vec3{a.x,a.y,a.z}-b,Vec3{a.x,a.y,a.z}-b)>1e-12f)return false;
        }
    }
    unsigned poses=0;
    IndexedMesh old,joined;std::vector<Triangle> cpu;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();joined.clear();cpu.clear();
            boarModel(old,e,detailed,natural,true,full,true,true,true,true,true,true,false);
            boarModel(joined,e,detailed,natural,true,full,true,true,true,true,true,true,true);
            boarModel(cpu,e,detailed,natural,true,full,true,true,true,true,true,true,true);
            if(!validModelMesh(joined)||!validModelMesh(cpu)||cpu.size()*3!=joined.indices.size())return false;
            if(!natural){if(!sameActorVertices(old,joined))return false;continue;}
            const unsigned sec=detailed&&full?10u:6u,stride=sec+1;
            if(old.vertices.size()!=joined.vertices.size()+4u*stride||
                old.indices.size()!=joined.indices.size()+12u*sec)return false;
            for(unsigned i=0;i<joined.indices.size();++i){
                const auto& v=joined.vertices[joined.indices[i]];
                const auto& t=cpu[i/3];const std::array<Vec3,3> ps{t.a,t.b,t.c};const auto p=ps[i%3];
                if(p.x!=v.x||p.y!=v.y||p.z!=v.z)return false;
                const auto colour=t.blended?t.cornerColors[i%3]:t.color;
                if(colour.r/255.f!=v.r||colour.g/255.f!=v.g||colour.b/255.f!=v.b)return false;
            }
            // Every appendage vertex except the realigned dorsal bristle
            // anchors remains byte-exact. The fixed count of 33 flat
            // bristle triangles comes immediately before the legs.
            const unsigned oldContour=15u*stride,newContour=11u*stride;
            unsigned changed=0;
            for(unsigned i=newContour;i<joined.vertices.size();++i){
                const auto& v=joined.vertices[i];const auto& p=old.vertices[i+(oldContour-newContour)];
                if(std::memcmp(&v,&p,sizeof(Vertex))!=0){
                    if(!(detailed&&full&&v.surface==float(Surface::Flat)&&p.surface==v.surface&&
                         v.r==p.r&&v.g==p.g&&v.b==p.b))return false;
                    ++changed;
                }
            }
            if(changed>99)return false;
            ++poses;
        }
    std::cout<<"Continuous boar contour: closed welded surface, exact cheek sections, "<<poses
        <<" pose/tier comparisons; -40 High/-24 Low triangles, CPU/index parity PASS\n";
    return poses==32;
}
bool boarUpperLegSmoke(){
    using namespace aincrad_render;
    unsigned contactChecks=0;
    const auto p=[](BoarJoint a){return Vec3{a.x,a.y,a.z};};
    for(bool high:{false,true})for(bool front:{false,true})for(bool large:{false,true}){
        const auto s=ModelBuilder::makeBoarUpperLeg(high,front,large,true);
        const auto left=ModelBuilder::makeBoarUpperLeg(high,front,large,false);
        const unsigned sec=high?10u:6u,stride=sec+1;
        if(s.v.size()!=5u*stride||s.f.size()!=6u*sec)return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
        for(unsigned row=0;row<5;++row){
            const auto& a=s.v[row*stride];const auto& b=s.v[row*stride+sec];
            if(a.p.x!=b.p.x||a.p.y!=b.p.y||a.p.z!=b.p.z||
                a.uv[0]!=0.f||b.uv[0]!=1.f||a.uv[1]!=b.uv[1])return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
            for(unsigned j=0;j<stride;++j){
                const auto& v=s.v[row*stride+j];
                if(std::abs(dot(v.n,v.n)-1.f)>.002f||v.color.r!=a.color.r||v.color.g!=a.color.g||v.color.b!=a.color.b)return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
            }
        }
        if(s.v[stride].color.r<=s.v[3*stride].color.r||
            s.v[3*stride].color.r!=s.v[4*stride].color.r)return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
        const auto torso=ModelBuilder::boarHeadMesh(high);
        for(float strideRate:{0.f,.25f,.625f,1.f})for(unsigned k=0;k<32;++k){
            const auto gait=boarGait({0,float(k)*poseTau/32.f,strideRate,1.f},large?1.32f:1.f);
            for(unsigned i=front?0u:2u;i<(front?2u:4u);++i){
                const auto& leg=gait.legs[i];const auto hip=p(leg.hip),knee=p(leg.knee),foot=p(leg.hoof);
                const auto axes=ModelBuilder::boarUpperLegBasis(hip,knee);
                const float length=std::sqrt(dot(knee-hip,knee-hip)),side=i%2?1.f:-1.f;
                const auto& cap=(side>0?s:left).v[0].p;
                const auto top=hip+transform(axes,{cap.x,cap.y*length,cap.z})-Vec3{0,gait.bob,0};
                const auto reach=ModelBuilder::boarSideX(torso,top.y,top.z,side);
                if(!reach||*reach<=side*top.x+.001f)return (std::cerr<<"Proximal hip fit failed: high/front/large/side "<<high<<"/"<<front<<"/"<<large<<"/"<<side<<"; stride "<<strideRate<<" pose "<<k<<" outer "<<reach.value_or(-1.f)<<" cap "<<side*top.x<<" y/z "<<top.y<<"/"<<top.z<<"\n",false);
                IndexedMesh upper,lower;
                ModelBuilder ub(upper,{0,0},0.f,1.f,high),lb(lower,{0,0},0.f,1.f,high);
                ub.boarUpperLeg(hip,knee,front,large);
                lb.fittedLimb(knee,foot,.061f,.071f,{60,48,35,255},Surface::Fur,.72f);
                // Both closed meshes straddle the exact knee joint, so
                // opposite fore/hind bends cannot expose a joint gap.
                const auto a=ModelBuilder::boarSideX(upper,knee.y,knee.z,side);
                const auto b=ModelBuilder::boarSideX(lower,knee.y,knee.z,side);
                if(!a||!b||*a<=side*knee.x+.001f||*b<=side*knee.x+.001f)return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
                ++contactChecks;
            }
        }
    }
    unsigned poses=0;
    IndexedMesh old,modern,cached;std::vector<Triangle> cpu;
    for(bool detailed:{false,true})for(bool natural:{false,true})for(bool full:{false,true})
        for(unsigned k=0;k<8;++k){
            const DrawEnemy e{{-3.f,5.f},{k*poseTau/8.f,k*.4f,k%2?1.f:.4f,1.f},k%2?60u:40u,true};
            old.clear();modern.clear();cached.clear();cpu.clear();
            boarModel(old,e,detailed,natural,true,full,true,true,true,true,true,true,true,false);
            boarModel(modern,e,detailed,natural,false,full,true,true,true,true,true,true,true,true);
            boarModel(cached,e,detailed,natural,true,full,true,true,true,true,true,true,true,true);
            boarModel(cpu,e,detailed,natural,true,full,true,true,true,true,true,true,true,true);
            if(!validModelMesh(modern)||!validModelMesh(cpu)||!sameActorVertices(modern,cached)||
                old.indices!=modern.indices||old.vertices.size()!=modern.vertices.size()||cpu.size()*3!=modern.indices.size())return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
            if(!natural){if(!sameActorVertices(old,modern))return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);continue;}
            const unsigned stride=(detailed&&full?10u:6u)+1u;unsigned changed=0,regions=0;bool prior=false;
            for(unsigned i=0;i<modern.vertices.size();++i){
                const auto& a=old.vertices[i];const auto& b=modern.vertices[i];
                const bool diff=std::memcmp(&a,&b,sizeof(Vertex))!=0;
                if(diff){if(a.surface!=float(Surface::Fur)||b.surface!=a.surface||a.roughness!=b.roughness)return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
                    ++changed;if(!prior)++regions;}
                prior=diff;
            }
            if(changed<4u*3u*stride||changed>4u*5u*stride||regions<4)return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
            for(unsigned i=0;i<modern.indices.size();++i){
                const auto& v=modern.vertices[modern.indices[i]];
                const auto& t=cpu[i/3];const std::array<Vec3,3> ps{t.a,t.b,t.c};const auto pnt=ps[i%3];
                const auto col=t.blended?t.cornerColors[i%3]:t.color;
                if(pnt.x!=v.x||pnt.y!=v.y||pnt.z!=v.z||col.r/255.f!=v.r||col.g/255.f!=v.g||col.b/255.f!=v.b)return (std::cerr<<"Proximal leg regression failed at "<<__LINE__<<"\n",false);
            }
            ++poses;
        }
    std::cout<<"Boar proximal legs: "<<contactChecks<<" hip and knee overlap checks, "<<poses
        <<" natural pose/tier comparisons; unchanged triangle count and CPU/index parity PASS\n";
    return contactChecks==2048&&poses==32;
}
bool adaptiveActorSmoke(){
    using namespace aincrad_render;
    IndexedMesh scene,light,reference,compact;
    std::vector<SpatialRange> sr,lr,rr,cr;
    // Actual rendered geometry and both fixed caster representations must
    // agree across all eight tier combinations, multiple poses and death visibility.
    // The separate profile-cache grid checks uncached generation. The independent light
    // mesh is exactly identical, including every index and vertex.
    unsigned samples=0;
    for(unsigned phase=0;phase<8;++phase)for(float attack:{0.f,.09f,.18f,.27f,.35f,1.f}){
        auto s=actorPoseSample(phase,attack);
        if(phase==7)s.enemies[1].visible=false;
        makeDynamicWorld(s,compact,true,cr,true,true,true,true,compactActors);
        for(unsigned mask=0;mask<8;++mask){
            const ActorDetail full{{bool(mask&1),bool(mask&2),bool(mask&4)}};
            makeDynamicWorld(s,reference,true,rr,true,true,true,true,full);
            makeAdaptiveGpuWorld(s,scene,light,sr,lr,full,true,true,true);
            if(!sameActorVertices(scene,reference)||!sameActorVertices(light,compact)||
               !sameActorRanges(sr,rr)||!sameActorRanges(lr,cr)||
               !validModelMesh(scene)||!validModelMesh(light)||
               !completeRanges(sr,scene.indices.size())||!completeRanges(lr,light.indices.size()))return false;
            // Both tiers are inside the conservative pre-mesh envelope at
            // every sampled heading/stride. Bounds do not depend on the camera.
            std::size_t slot=0;
            for(const auto& enemy:s.enemies)if(enemy.visible){
                const auto b=boarEnvelope(enemy);
                for(const auto* r:{&sr[slot],&lr[slot]})
                    if(r->bounds.lo.x<b.lo.x||r->bounds.lo.y<b.lo.y||r->bounds.lo.z<b.lo.z||
                       r->bounds.hi.x>b.hi.x||r->bounds.hi.y>b.hi.y||r->bounds.hi.z>b.hi.z)return false;
                ++slot;
            }
            ++samples;
        }
    }
    // Extra full heading/stride coverage for both size classes.
    for(unsigned angle=0;angle<72;++angle)for(float stride:{0.f,.5f,1.f}){
        const DrawEnemy enemy{{-13.f,7.f},{angle*poseTau/72.f,angle*poseTau/17.f,stride,1.f},angle%2?60u:40u,true};
        const auto b=boarEnvelope(enemy);
        for(bool full:{true,false}){
            reference.clear();boarModel(reference,enemy,true,true,true,full);
            if(!reference.valid())return false;
            for(const auto& v:reference.vertices)
                if(v.x<b.lo.x||v.y<b.lo.y||v.z<b.lo.z||v.x>b.hi.x||v.y>b.hi.y||v.z>b.hi.z)return false;
        }
    }
    const auto pose=actorPoseSample(0,1.f);
    makeDynamicWorld(pose,reference,true,rr);
    makeDynamicWorld(pose,compact,true,cr,true,true,true,true,compactActors);
    if(compact.indices.size()>=reference.indices.size())return false;
    std::cout<<"Actor LOD: "<<samples<<" mixed pose meshes; fixed compact shadow parity and envelope PASS; full/compact triangles="
        <<reference.indices.size()/3<<"/"<<compact.indices.size()/3<<"\n";
    return true;
}
// A bounded headless benchmark of the actual actor mesh path. No
// window, GL, frame cap, or simulation/driver latency in these timings.
// Fixed poses and warmed allocations, ABBA bracketing within each tier.
int runMeshBenchmark(unsigned frames){
    const std::array<float,6> attack{0.f,.09f,.18f,.27f,.35f,1.f};
    bool valid=true;
    for(bool rich:{false,true}){
        std::uint64_t firstHash=0;std::size_t firstVertices=0,firstIndices=0;
        unsigned run=0;
        for(bool cached:{false,true,true,false}){
            aincrad_render::IndexedMesh mesh;mesh.vertices.reserve(8500);mesh.indices.reserve(25500);
            std::vector<aincrad_render::SpatialRange> ranges;ranges.reserve(4);
            for(unsigned i=0;i<96;i++)makeDynamicWorld(actorPoseSample((i/6)%8,attack[i%6]),mesh,rich,ranges,true,true,true,cached);
            std::vector<double> samples;samples.reserve(frames);
            std::uint64_t digest=1469598103934665603ull;
            for(unsigned i=0;i<frames;i++){
                const auto pose=actorPoseSample((i/6)%8,attack[i%6]);
                const auto begin=std::chrono::steady_clock::now();
                makeDynamicWorld(pose,mesh,rich,ranges,true,true,true,cached);
                const auto end=std::chrono::steady_clock::now();
                samples.push_back(std::chrono::duration<double,std::milli>(end-begin).count());
                // Observe the real generated output, outside the interval.
                // The exhaustive pose smoke independently compares every
                // indexed vertex, triangle and range against the reference.
                const auto& v=mesh.vertices[(i*97u)%mesh.vertices.size()];
                std::uint32_t px{},ny{};std::memcpy(&px,&v.x,sizeof px);std::memcpy(&ny,&v.ny,sizeof ny);
                digest=(digest^px)*1099511628211ull;digest=(digest^ny)*1099511628211ull;
                digest=(digest^mesh.indices.size())*1099511628211ull;
            }
            const auto stats=aincrad_render::summarizeFrames(std::move(samples));if(!stats)return 1;
            if(run==0){firstHash=digest;firstVertices=mesh.vertices.size();firstIndices=mesh.indices.size();}
            else valid=valid&&digest==firstHash&&mesh.vertices.size()==firstVertices&&mesh.indices.size()==firstIndices;
            std::cout<<std::fixed<<std::setprecision(6)<<"Actor mesh "<<(rich?"high":"low")<<" "
                <<(cached?"cached":"reference")<<" run "<<(run+1)<<": n="<<stats->count<<" mean/p50/p95="
                <<stats->mean<<"/"<<stats->p50<<"/"<<stats->p95<<" ms; vertices/indices="
                <<mesh.vertices.size()<<"/"<<mesh.indices.size()<<"; digest="<<digest<<"\n";
            ++run;
        }
    }
    std::cout<<"Headless mesh benchmark output parity: "<<(valid?"PASS":"FAIL")<<" (CPU mesh generation only)\n";
    return valid?0:1;
}
void toGpuVertices(const std::vector<Triangle>& mesh,std::vector<aincrad_render::Vertex>& vertices,bool castersOnly=false,bool excludeRocks=false){
    vertices.clear();vertices.reserve(mesh.size()*3);
    for(const auto& t:mesh)if((!castersOnly||t.castsShadow)&&(!excludeRocks||t.surface!=Surface::Rock))appendGpuTriangle<true>(t,vertices);
}
void toGpuSpatial(const SpatialWorld& world,std::vector<aincrad_render::Vertex>& vertices,std::vector<aincrad_render::SpatialRange>& ranges,bool excludeRocks=false,bool excludeFerns=false,std::vector<aincrad_render::DrawSpan>* facing=nullptr,bool refine=false){
    vertices.clear();vertices.reserve(world.triangles.size()*3);ranges.clear();ranges.reserve(world.ranges.size());if(facing)facing->clear();
    std::vector<aincrad_render::Bounds> kept;
    for(const auto& r:world.ranges){
        aincrad_render::SpatialRange out{vertices.size(),0,r.bounds};
        kept.clear();
        for(std::size_t i=r.first;i<r.first+r.count;i++)if((!excludeRocks||world.triangles[i].surface!=Surface::Rock)&&(!excludeFerns||!world.triangles[i].fern)){
            const auto first=vertices.size();appendGpuTriangle<true>(world.triangles[i],vertices);
            if(facing&&world.triangles[i].stoneFacing)aincrad_render::stone_facing::append(*facing,first,vertices.size()-first);
            if(refine&&vertices.size()-first==3){
                aincrad_render::Bounds bounds;
                for(auto k=first;k<vertices.size();k++)bounds.include({vertices[k].x,vertices[k].y,vertices[k].z});
                kept.push_back(bounds);
            }
        }
        out.count=vertices.size()-out.first;
        if(!out.count)continue;
        // Filtered-out rock and fern extents no longer make a cell
        // artificially visible. Split only the retained triangle stream
        // where contiguous child ranges reduce conservative area.
        const auto pieces=refine&&kept.size()*3==out.count?aincrad_render::refineContiguous(kept):std::vector<aincrad_render::SpatialRange>{};
        if(pieces.empty()||!aincrad_render::completeRanges(pieces,kept.size()))ranges.push_back(out);
        else for(const auto& piece:pieces)ranges.push_back({out.first+piece.first*3,piece.count*3,piece.bounds});
    }
}
bool cameraViewSmoke(){
    unsigned samples=0;float minRatio=10.f,maxRatio=0.f;
    for(const auto size:std::array<std::array<int,2>,4>{{{960,600},{1920,1080},{390,844},{844,390}}})
        for(const auto p:std::array<Vec2,3>{{{0,0},{-23,23},{23,-23}}})
            for(unsigned yaw=0;yaw<24;++yaw){
                const float angle=float(yaw)*6.2831853f/24.f;
                const Camera wide(p,angle,size[0],size[1]);
                const Camera near(p,angle,size[0],size[1],CameraView::Close);
                for(const auto& cam:{wide,near}){
                    for(auto v:{cam.forward,cam.right,cam.up})if(std::abs(dot(v,v)-1.f)>1e-5f)return false;
                    if(std::abs(dot(cam.forward,cam.right))>1e-5f||std::abs(dot(cam.forward,cam.up))>1e-5f||std::abs(dot(cam.right,cam.up))>1e-5f)return false;
                    const float horizontal=std::hypot(p.x-cam.eye.x,p.z-cam.eye.z);
                    if(horizontal<5.49f||horizontal>8.01f||cam.eye.y<3.19f)return false;
                    const Vec3 feet=cam.local({p.x,0,p.z}),head=cam.local({p.x,1.96f,p.z});
                    if(feet.z<=.42f||head.z<=.42f)return false;
                    const auto f=cam.project(feet,{255,255,255,255}).position;
                    const auto h=cam.project(head,{255,255,255,255}).position;
                    if(std::abs(f.x-size[0]*.5f)>.01f||std::abs(h.x-size[0]*.5f)>.01f||
                       f.y>size[1]*.86f||h.y<size[1]*.3f||h.y>=f.y)return false;
                    // Same projection/frustum rules at actual head LOD.
                    aincrad_render::DrawSnapshot snap;snap.position=p;
                    const auto bounds=aincrad_render::humanHeadEnvelope(snap);
                    if(!aincrad_render::Frustum(cam,size[0],size[1]).visible(bounds))return false;
                }
                const auto height=[&](const Camera& cam){
                    return cam.project(cam.local({p.x,0,p.z}),{}).position.y-
                        cam.project(cam.local({p.x,1.96f,p.z}),{}).position.y;
                };
                const float ratio=height(near)/height(wide);
                if(ratio<1.35f||ratio>1.60f)return false;
                minRatio=std::min(minRatio,ratio);maxRatio=std::max(maxRatio,ratio);++samples;
            }
    std::cout<<"Camera presets: "<<samples<<" yaw/aspect/placement pairs, close projected height ratio "
        <<minRatio<<".."<<maxRatio<<"; basis, head visibility and player framing PASS\n";
    return true;
}
bool staticRangeSmoke(const SpatialWorld& world,bool timeGroups=false){
    using namespace aincrad_render;
    std::uint64_t beforeSum=0,afterSum=0;unsigned fewer=0,views=0,insideGroups=0,outsideGroups=0,partialGroups=0;
    for(bool omitRocks:{false,true})for(bool omitFerns:{false,true}){
        std::vector<Vertex> oldVertices,newVertices;
        std::vector<SpatialRange> oldRanges,newRanges;
        std::vector<DrawSpan> oldStone,newStone;
        toGpuSpatial(world,oldVertices,oldRanges,omitRocks,omitFerns,&oldStone,false);
        toGpuSpatial(world,newVertices,newRanges,omitRocks,omitFerns,&newStone,true);
        if(oldVertices.size()!=newVertices.size()||std::memcmp(oldVertices.data(),newVertices.data(),oldVertices.size()*sizeof(Vertex))||
            !completeRanges(oldRanges,oldVertices.size())||!completeRanges(newRanges,newVertices.size())||
            oldStone.size()!=newStone.size())return false;
        for(unsigned i=0;i<oldStone.size();i++)if(oldStone[i].first!=newStone[i].first||oldStone[i].count!=newStone[i].count)return false;
        std::vector<Bounds> independent;
        for(std::size_t i=0;i<newVertices.size();i+=3){
            Bounds b;for(unsigned k=0;k<3;k++){const auto v=newVertices[i+k];b.include({v.x,v.y,v.z});}independent.push_back(b);
        }
        for(const auto& r:newRanges){
            if(r.first%3||r.count%3)return false;
            for(std::size_t i=r.first;i<r.first+r.count;i++){
                const auto& p=newVertices[i];
                if(p.x<r.bounds.lo.x||p.y<r.bounds.lo.y||p.z<r.bounds.lo.z||p.x>r.bounds.hi.x||p.y>r.bounds.hi.y||p.z>r.bounds.hi.z)return false;
            }
        }
        const auto groups=makeRangeGroups(newRanges);if(groups.empty())return false;
        std::vector<DrawSpan> oldSpans,newSpans,grouped;
        oldSpans.reserve(oldRanges.size());newSpans.reserve(newRanges.size());grouped.reserve(newRanges.size());
        const auto sameSpans=[](const auto& a,const auto& b){
            return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),[](auto p,auto q){return p.first==q.first&&p.count==q.count;});
        };
        std::vector<Frustum> route;
        for(Vec2 pos:std::array<Vec2,3>{{{0,0},{14,10},{-22,-13}}})for(unsigned a=0;a<12;a++)for(bool portrait:{false,true}){
            const int w=portrait?600:960,h=portrait?960:600;
            const Camera cam(pos,float(a)*6.2831853f/12.f,w,h);const Frustum fr(cam,w,h);
            visibleSpans(oldRanges,fr,oldSpans,true);visibleSpans(newRanges,fr,newSpans,true);
            visibleSpansGrouped(newRanges,groups,fr,grouped,true);
            if(!sameSpans(newSpans,grouped))return false;
            for(const auto& g:groups){const auto state=fr.classifyGroup(g.bounds);
                insideGroups+=state==FrustumGroup::Inside;outsideGroups+=state==FrustumGroup::Outside;partialGroups+=state==FrustumGroup::Partial;}
            route.push_back(fr);
            std::vector<bool> selected(independent.size(),false);
            std::uint64_t b=0,n=0;
            for(const auto span:oldSpans)b+=span.count;
            for(const auto span:newSpans){n+=span.count;for(std::size_t i=span.first/3;i<(span.first+span.count)/3;i++)selected[i]=true;}
            if(n>b)return false;
            for(std::size_t i=0;i<independent.size();i++)if(fr.visible(independent[i])&&!selected[i])return false;
            beforeSum+=b;afterSum+=n;fewer+=n<b;++views;
            visibleSpans(newRanges,fr,newSpans,false);visibleSpansGrouped(newRanges,groups,fr,grouped,false);
            if(!sameSpans(newSpans,grouped))return false;
            if(newSpans.size()!=1||newSpans[0].first!=0||newSpans[0].count!=newVertices.size())return false;
        }
        if(timeGroups){
            constexpr unsigned blocks=12,repeats=64;
            std::array<double,2> totals{};unsigned faster=0;
            std::uint64_t reference=0;
            const auto measure=[&](bool useGroups){
                const auto start=std::chrono::steady_clock::now();std::uint64_t digest=0;
                for(unsigned j=0;j<repeats;j++)for(const auto& fr:route){
                    if(useGroups)visibleSpansGrouped(newRanges,groups,fr,grouped,true);
                    else visibleSpans(newRanges,fr,grouped,true);
                    for(const auto span:grouped)digest+=span.first+span.count;
                }
                const double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/(repeats*route.size());
                return std::make_pair(us,digest);
            };
            reference=measure(false).second;if(reference!=measure(true).second)return false;
            for(unsigned i=0;i<blocks;i++){
                std::array<double,2> paired{};
                for(bool group:(i%2?std::array<bool,4>{{true,false,false,true}}:std::array<bool,4>{{false,true,true,false}})){
                    const auto result=measure(group);if(result.second!=reference)return false;
                    paired[group]+=result.first;
                }
                faster+=paired[1]<paired[0];totals[0]+=paired[0];totals[1]+=paired[1];
            }
            std::cout<<"Static cull benchmark "<<omitRocks<<"/"<<omitFerns<<": "<<groups.size()<<" groups; flat/grouped mean "
                <<totals[0]/(2*blocks)<<"/"<<totals[1]/(2*blocks)<<" us per view; "<<faster<<"/"<<blocks
                <<" paired blocks faster; checksum "<<reference<<"\n";
        }
        std::cout<<"Refined static variant "<<omitRocks<<"/"<<omitFerns<<": "<<oldRanges.size()<<" -> "
            <<newRanges.size()<<" contiguous ranges; exact GPU payload/stone spans PASS\n";
    }
    std::cout<<"Refined static visibility: "<<views<<" views, "<<fewer<<" reduced, submitted "
        <<beforeSum<<" -> "<<afterSum<<" vertex-count sum; independent per-triangle conservative coverage PASS\n";
    std::cout<<"Grouped static visibility: "<<views<<" exact ordered-span views, inside/outside/partial groups "
        <<insideGroups<<"/"<<outsideGroups<<"/"<<partialGroups<<"; culling disabled parity PASS\n";
    return fewer>views/10&&afterSum<beforeSum;
}
void toGpuVegetation(const VegetationWorld& world,std::vector<aincrad_render::Vertex>& vertices,
                     std::vector<aincrad_render::VegetationObject>& ranges){
    if(!aincrad_render::completeVegetation(world.objects,world.triangles.size()))throw std::runtime_error("Invalid tree lod source");
    vertices.clear();vertices.reserve(world.triangles.size()*3);ranges=world.objects;
    for(auto& o:ranges)for(auto& span:o.levels){
        const auto source=span;span.first=vertices.size();
        for(std::size_t i=source.first;i<source.first+source.count;i++)appendGpuTriangle(world.triangles[i],vertices);
        span.count=vertices.size()-span.first;
    }
}
void appendVegetationCasters(const VegetationWorld& world,std::vector<aincrad_render::Vertex>& vertices,bool high,bool proxy=false){
    for(const auto& o:world.objects){
        auto tier=aincrad_render::baselineTier(o,high);
        // High tree silhouettes retain the same major crown/branch
        // structure in the compact shadow proxy, independent of camera LOD.
        if(proxy&&tier==aincrad_render::VegetationTier::High)tier=aincrad_render::VegetationTier::Low;
        const auto span=o.levels[aincrad_render::tierIndex(tier)];
        for(std::size_t i=span.first;i<span.first+span.count;i++){
            const auto& t=world.triangles[i];if(t.castsShadow)appendGpuTriangle(t,vertices);
        }
    }
}
void renderWorld(SDL_Renderer* r,const aincrad_render::DrawSnapshot& snapshot,int w,int h,RenderScratch& scratch,bool detailed,bool culling,bool lod,bool cover,bool natural,bool crafted,bool sculpted,bool cache,bool sweptHair,bool humanSkin,const ModelBuilder::ImportedHead* imported,bool fittedCuirass,bool naturalGait,bool articulatedArms,bool coherentTorso,bool fittedBoots,bool fittedGloves,bool fittedTassets,bool fittedPauldrons,bool eyeLight,bool fittedVambraces,CameraView cameraView){
    const auto meshStart=std::chrono::steady_clock::now();
    auto& world=scratch.dynamic;makeDynamicWorld(snapshot,world,detailed,scratch.actorRanges,natural,crafted,sculpted,cache,aincrad_render::fullActors,sweptHair,humanSkin,imported,fittedCuirass,naturalGait,articulatedArms,coherentTorso,fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,nullptr,nullptr,fittedVambraces);
    Camera cam(snapshot.position,snapshot.yaw,w,h,cameraView);
    auto& tris=scratch.projected;tris.clear();
    const auto projectMesh=[&](const std::vector<Triangle>& mesh,std::size_t first,std::size_t count){
    for(std::size_t i=first;i<first+count;i++){const auto& t=mesh[i];
        std::array<Vec3,3> a{cam.local(t.a),cam.local(t.b),cam.local(t.c)};
        std::array<Vec3,4> clipped{};std::array<Color,4> clippedColors{};int count=0;constexpr float nearPlane=.42f;
        std::array<Color,3> colors{};
        if(t.blended)for(unsigned k=0;k<3;k++)colors[k]=shade(t.cornerColors[k],.68f+.32f*std::max(0.f,t.smoothNormals[k].y));
        for(int i=0;i<3;i++){
            Vec3 v=a[i],prev=a[(i+2)%3]; bool inside=v.z>=nearPlane,prevInside=prev.z>=nearPlane;
            if(inside!=prevInside){
                float f=(nearPlane-prev.z)/(v.z-prev.z);
                if(t.blended){
                    const auto p=colors[(i+2)%3],q=colors[i];
                    const auto blend=[&](Uint8 x,Uint8 y){return Uint8(float(x)+(float(y)-x)*f);};
                    clippedColors[count]={blend(p.r,q.r),blend(p.g,q.g),blend(p.b,q.b),255};
                }
                clipped[count++]={prev.x+(v.x-prev.x)*f,prev.y+(v.y-prev.y)*f,nearPlane};
            }
            if(inside){if(t.blended)clippedColors[count]=colors[i];clipped[count++]=v;}
        }
        for(int i=1;i+1<count;i++){
            auto v=clipped[0],b=clipped[i],c=clipped[i+1];
            const auto col=t.smooth?shade(t.color,.68f+.32f*std::max(0.f,t.smoothNormals[0].y)):t.color;
            tris.push_back({{cam.project(v,t.blended?clippedColors[0]:col),cam.project(b,t.blended?clippedColors[i]:col),cam.project(c,t.blended?clippedColors[i+1]:col)},(v.z+b.z+c.z)/3});
        }
    }
    };
    const auto& terrain=detailed?scratch.highTerrain:scratch.lowTerrain;
    aincrad_render::visibleSpans(terrain.ranges,aincrad_render::Frustum(cam,w,h),scratch.visible,culling);
    for(const auto& span:scratch.visible)projectMesh(terrain.triangles,span.first,span.count);
    aincrad_render::vegetationSpans(scratch.vegetation.objects,aincrad_render::Frustum(cam,w,h),
        aincrad_render::cullPoint(cam.eye),h,detailed,lod,culling,scratch.vegetationSelection,scratch.visible,cover);
    for(const auto& span:scratch.visible)projectMesh(scratch.vegetation.triangles,span.first,span.count);
    aincrad_render::visibleSpans(scratch.actorRanges,aincrad_render::Frustum(cam,w,h),scratch.visible,culling);
    for(const auto& span:scratch.visible)projectMesh(world,span.first,span.count);
    std::sort(tris.begin(),tris.end(),[](auto const& a,auto const& b){return a.depth>b.depth;});
    meshMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-meshStart).count();
    SDL_SetRenderDrawColor(r,98,145,176,255);SDL_RenderClear(r);
    for(int y=0;y<h/2;y+=8){
        float f=float(y)/float(std::max(1,h/2));
        SDL_SetRenderDrawColor(r,Uint8(70+70*f),Uint8(118+61*f),Uint8(161+46*f),255);
        SDL_Rect b{0,y,w,8};SDL_RenderFillRect(r,&b);
    }
    auto& vertices=scratch.vertices;vertices.clear();
    for(const auto& t:tris)vertices.insert(vertices.end(),t.v.begin(),t.v.end());
    SDL_RenderGeometry(r,nullptr,vertices.data(),int(vertices.size()),nullptr,0);
}
// Original five-by-seven block letterforms; no third-party font asset.
const char* glyph(char c){
    switch(c){
    case 'A':return "01110100011000111111100011000110001";
    case 'B':return "11110100011000111110100011000111110";
    case 'C':return "01111100001000010000100001000001111";
    case 'D':return "11110100011000110001100011000111110";
    case 'E':return "11111100001000011110100001000011111";
    case 'F':return "11111100001000011110100001000010000";
    case 'G':return "01111100001000010111100011000101111";
    case 'H':return "10001100011000111111100011000110001";
    case 'I':return "11111001000010000100001000010011111";
    case 'J':return "00111000100001000010100101001001100";
    case 'K':return "10001100101010011000101001001010001";
    case 'L':return "10000100001000010000100001000011111";
    case 'M':return "10001110111010110101100011000110001";
    case 'N':return "10001110011010110011100011000110001";
    case 'O':return "01110100011000110001100011000101110";
    case 'P':return "11110100011000111110100001000010000";
    case 'Q':return "01110100011000110001101011001001101";
    case 'R':return "11110100011000111110101001001010001";
    case 'S':return "01111100001000001110000010000111110";
    case 'T':return "11111001000010000100001000010000100";
    case 'U':return "10001100011000110001100011000101110";
    case 'V':return "10001100011000110001100010101000100";
    case 'W':return "10001100011000110101101011010101010";
    case 'X':return "10001100010101000100010101000110001";
    case 'Y':return "10001100010101000100001000010000100";
    case 'Z':return "11111000010001000100010001000011111";
    case '0':return "01110100011001110101110011000101110";
    case '1':return "00100011000010000100001000010001110";
    case '2':return "01110100010000100110010001000011111";
    case '3':return "11110000010000101110000010000111110";
    case '4':return "00010001100101010010111110001000010";
    case '5':return "11111100001000011110000010000111110";
    case '6':return "01110100001000011110100011000101110";
    case '7':return "11111000010001000100010000100001000";
    case '8':return "01110100011000101110100011000101110";
    case '9':return "01110100011000101111000010000101110";
    case ':':return "00000001000010000000001000010000000";
    case '/':return "00001000100001000100010000100010000";
    case '-':return "00000000000000011111000000000000000";
    case '.':return "00000000000000000000000000010000100";
    default:return "00000000000000000000000000000000000";
    }
}
// The same UI geometry/input hit targets work over either rendering backend.
struct Ui {
    SDL_Renderer* r;
    aincrad_render::Gpu* gpu;
    void rect(SDL_Rect rect,Color c){
        if(gpu)gpu->rect(rect,c);
        else{SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);}
    }
    void clear(){
        if(!gpu){SDL_SetRenderDrawColor(r,12,25,40,255);SDL_RenderClear(r);}
    }
    void blend(bool enabled){if(!gpu)SDL_SetRenderDrawBlendMode(r,enabled?SDL_BLENDMODE_BLEND:SDL_BLENDMODE_NONE);}
    void geometry(const SDL_Vertex* points,int n,const int* indices,int count){
        if(gpu)gpu->geometry(points,indices,count);
        else SDL_RenderGeometry(r,nullptr,points,n,indices,count);
    }
    void lines(const SDL_FPoint* points,int count,Color c){
        if(gpu)gpu->lines(points,count,c);
        else{SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderDrawLinesF(r,points,count);}
    }
};
void text(Ui& ui,int x,int y,int scale,std::string const& s,Color col){
    // Merge horizontal runs of set pixels; fewer UI vertices and SDL calls
    // without changing any glyph pixels. In the SDL path set color once.
    if(!ui.gpu)SDL_SetRenderDrawColor(ui.r,col.r,col.g,col.b,col.a);
    for(char ch:s){
        const char* g=glyph(ch);
        for(int row=0;row<7;row++)for(int i=0;i<5;){
            if(g[row*5+i]!='1'){++i;continue;}
            const int start=i;
            while(i<5&&g[row*5+i]=='1')++i;
            SDL_Rect r{x+start*scale,y+row*scale,(i-start)*scale,scale};
            if(ui.gpu)ui.gpu->rect(r,col);else SDL_RenderFillRect(ui.r,&r);
        }
        x+=6*scale;
    }
}
void panel(Ui& ui,SDL_Rect rect,Color c){ui.rect(rect,c);}
struct App{
    RenderScratch renderScratch;
    ActorWorldCache actorWorldCache;
    bool reuseActorWorld=true,reusePlayerChunks=true;
    aincrad_render::ScenePose pose;
    aincrad_render::Presentation presentation;
    aincrad_render::DrawSnapshot displayed{};
    std::optional<VerticalSlice> game;
    std::optional<ModelBuilder::ImportedHead> importedHead,compactHead;
    aincrad_render::HeadLod headLod;
    bool adaptiveHead=true,fittedCuirass=true,naturalGait=true,articulatedArms=true,coherentTorso=true,fittedBoots=true,fittedGloves=true,fittedTassets=true,fittedPauldrons=true,eyeLight=true,fittedVambraces=true;
    bool headLodEnabled()const{return adaptiveHead&&importedHead&&compactHead&&detailed();}
    const ModelBuilder::ImportedHead* headAsset()const{
        return headLodEnabled()&&!headLod.full?&*compactHead:(importedHead?&*importedHead:nullptr);
    }
    const ModelBuilder::ImportedHead* headCaster()const{
        return headLodEnabled()?&*compactHead:headAsset();
    }
    bool running=true,perm=false,privatePerm=false,touchVisible=false,shadows=true,culling=true,relief=true,lod=true,atmosphere=true,skyLast=true,cover=true,multi=true,photoGround=true,photoMeadow=true,denseGrass=true,grassCache=true,leafCards=true,naturalBoars=true,craftedPlayer=true,sculptedHead=true,profileCache=true,sweptHair=true,humanSkin=true;
    bool mouseAttack=false,mouseOrbit=false;
    float mouseTurn{};
    int selection=0,width=960,height=600;
    Settings settings;
    unsigned terrainFilterRequested{1},terrainFilterSynced{};
    aincrad_render::terrain_filter::Result terrainFilterState{};
    // Keep the user's choice independent of render-scale and simulation.
    void cycleTerrainFilter(){
        if(terrainFilterState.supported&&terrainFilterState.verified)
            terrainFilterRequested=aincrad_render::terrain_filter::next(terrainFilterRequested,terrainFilterState.available);
    }
    void syncTerrainFilter(aincrad_render::Gpu* gpu){
        if(!gpu){terrainFilterState={};terrainFilterSynced=0;return;}
        if(terrainFilterSynced==terrainFilterRequested)return;
        terrainFilterState=gpu->configureTerrainFilter(terrainFilterRequested);
        terrainFilterSynced=terrainFilterRequested;
        const auto& f=terrainFilterState;
        std::cout<<"Terrain anisotropy requested="<<f.requested<<" supported="<<f.supported
            <<" maximum="<<f.available<<" applied="<<f.applied<<" textures="<<f.textures
            <<" state="<<(f.verified?"verified":"rollback not verified")<<"\n";
    }
    std::string terrainFilterLabel()const{
        const auto& f=terrainFilterState;
        if(!f.verified)return "TERRAIN FILTER - STATE UNKNOWN";
        if(!f.supported||f.available<=1.f)return "TERRAIN FILTER - GPU OPTION UNAVAILABLE";
        std::string applied=std::to_string(f.applied);
        while(!applied.empty()&&applied.back()=='0')applied.pop_back();
        if(!applied.empty()&&applied.back()=='.')applied.pop_back();
        if(f.applied<aincrad_render::terrain_filter::select(f.requested,true,f.available))
            return "TERRAIN FILTER "+applied+"X - FALLBACK / F6";
        return "TERRAIN FILTER "+applied+"X - TAP / F6 / RB";
    }
    CameraView cameraView=CameraView::Wide;
    void toggleCamera(){cameraView=cameraView==CameraView::Wide?CameraView::Close:CameraView::Wide;}
    TouchInput touch;
    ActionEdges keyboardEdges,mouseEdges,padEdges;
    std::array<bool,SDL_NUM_SCANCODES> keys{};
    SDL_GameController* pad=nullptr;
    SDL_JoystickID padId=-1;
    std::array<float,SDL_CONTROLLER_AXIS_MAX> axes{};
    std::array<bool,SDL_CONTROLLER_BUTTON_MAX> buttons{};
    SDL_Texture* sceneTarget=nullptr;
    int targetW=0,targetH=0;
    bool benchmarkFixedLod=false,clearAerial=true,actorLodEnabled=false,adaptiveFlowers=false;
    bool sceneScaled{},variedCrowns{},clusteredWoodland{},organicTrees{true},fullTreeShadows{},fullRockShadows{},sceneryEnabled{true},modernLandscape{true},naturalRoots{true},connectedBranches{true};
    explicit App(bool organic=true,bool scenic=true,bool modern=true,bool refinedGate=true,bool naturalMeadow=true,bool roots=true,bool branches=true,bool refinedFlowers=false,bool flowerLod=false,bool refinedTrim=false,bool erodedHills=false,bool terrainSky=false,bool woodlandSky=false,bool wornRoad=false,bool beveledCurbs=false,bool rootContact=true,bool coherentHills=false,bool economyTrim=false,bool sharedTrimPlane=true,bool economyFlowers=false,bool variedCrowns=false,bool clusteredWoodland=false,bool groveFloor=false,bool scrub=false,bool sculptedArch=false,bool scenicMosaic=false,bool rockApron=false,bool chamferedShaft=false):renderScratch(organic,scenic,modern,refinedGate,naturalMeadow,roots,branches,refinedFlowers,flowerLod,refinedTrim,erodedHills,terrainSky,woodlandSky,wornRoad,beveledCurbs,rootContact,coherentHills,economyTrim,sharedTrimPlane,economyFlowers,variedCrowns,clusteredWoodland,groveFloor,scrub,sculptedArch,scenicMosaic,rockApron,chamferedShaft),variedCrowns(variedCrowns),clusteredWoodland(clusteredWoodland),organicTrees(organic),sceneryEnabled(scenic),modernLandscape(modern),naturalRoots(roots),connectedBranches(branches){adaptiveFlowers=flowerLod&&scenic;}
    void clearInput(){keys.fill(false);touch.clear();axes.fill(0);buttons.fill(false);mouseAttack=false;mouseOrbit=false;mouseTurn=0;
        keyboardEdges.clear();mouseEdges.clear();padEdges.clear();}
    void openPad(int i){
        if(!pad&&SDL_IsGameController(i)){
            pad=SDL_GameControllerOpen(i);
            if(pad)padId=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
        }
    }
    void closePad(){if(pad)SDL_GameControllerClose(pad);pad=nullptr;padId=-1;axes.fill(0);buttons.fill(false);padEdges.clear();}
    void back(){if(game){game.reset();presentation.clear();clearInput();}else running=false;}
    void startSolo(bool permadeath){game.emplace(permadeath);pose.reset(*game);presentation.reset(*game,pose);renderScratch.actorLod.reset();headLod.reset();actorWorldCache.reset();clearInput();}
    void activate(){if(!game&&selection==0)startSolo(perm);}
    void toggle(){if(selection==0)perm=!perm;else if(selection==2)privatePerm=!privatePerm;}
    void quality(unsigned scale){settings.renderScale=static_cast<std::uint16_t>(scale);settings.quality=scale==100?Quality::High:scale==85?Quality::Medium:Quality::Low;}
    void cycleQuality(){quality(settings.renderScale==100?70:settings.renderScale==70?85:100);}
    bool detailed()const{return settings.quality==Quality::High||settings.quality==Quality::Ultra;}
    int menuX()const{return std::max(22,width/2-264);}
    int menuY()const{return std::max(12,std::min(height/2-170,height-375));}
    void menuTap(float nx,float ny){
        int x=int(nx*width),y=int(ny*height),mx=menuX(),my=menuY();
        if(x<mx||x>=std::min(width-10,mx+520))return;
        for(int i=0;i<3;i++){
            if(y>=my+80+i*47&&y<my+119+i*47){
                if(selection==i&&i==0)activate();else selection=i;
                return;
            }
        }
        if(y>=my+222&&y<my+257)toggle();
        if(y>=my+305&&y<my+333){if(x<mx+250)cycleQuality();else if(x>=mx+260&&x<mx+440)shadows=!shadows;}
        if(y>=my+340&&y<my+374&&x<std::min(width-15,mx+440))cycleTerrainFilter();
    }
    void event(SDL_Event e){
        if(e.type==SDL_QUIT){running=false;return;}
        if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){clearInput();return;}
        if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED){touch.setLayout(TouchLayout(e.window.data1,e.window.data2));return;}
        if(e.type==SDL_CONTROLLERDEVICEADDED){openPad(e.cdevice.which);return;}
        if(e.type==SDL_CONTROLLERDEVICEREMOVED){if(e.cdevice.which==padId)closePad();return;}
        if(e.type==SDL_CONTROLLERAXISMOTION&&padId>=0&&e.caxis.which==padId&&e.caxis.axis<SDL_CONTROLLER_AXIS_MAX){
            const auto a=e.caxis.axis;
            const float value=analogAxis(e.caxis.value);
            if(game&&a==SDL_CONTROLLER_AXIS_TRIGGERRIGHT&&value>.3f&&axes[a]<=.3f)padEdges.attack();
            axes[a]=value;return;
        }
        if((e.type==SDL_CONTROLLERBUTTONDOWN||e.type==SDL_CONTROLLERBUTTONUP)&&padId>=0&&e.cbutton.which==padId&&e.cbutton.button<SDL_CONTROLLER_BUTTON_MAX){
            auto b=e.cbutton.button;
            const bool firstDown=!buttons[b]&&e.type==SDL_CONTROLLERBUTTONDOWN;
            buttons[b]=e.type==SDL_CONTROLLERBUTTONDOWN;
            if(firstDown&&b==SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)cycleTerrainFilter();
            if(game&&firstDown){
                if(b==SDL_CONTROLLER_BUTTON_X)padEdges.attack();
                if(b==SDL_CONTROLLER_BUTTON_Y)padEdges.respawn();
                if(b==SDL_CONTROLLER_BUTTON_RIGHTSTICK)toggleCamera();
            }
            if(buttons[b]){
                if(b==SDL_CONTROLLER_BUTTON_B)back();
                else if(!game){
                    if(b==SDL_CONTROLLER_BUTTON_DPAD_UP)selection=(selection+2)%3;
                    if(b==SDL_CONTROLLER_BUTTON_DPAD_DOWN)selection=(selection+1)%3;
                    if(b==SDL_CONTROLLER_BUTTON_A)activate();
                    if(b==SDL_CONTROLLER_BUTTON_X)toggle();
                    if(b==SDL_CONTROLLER_BUTTON_Y)cycleQuality();
                }
            }
            return;
        }
        if(e.type==SDL_FINGERDOWN||e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP){
            const auto& f=e.tfinger;
            if(f.touchId==SDL_MOUSE_TOUCHID)return;
            touchVisible=true;
            if(e.type==SDL_FINGERDOWN){if(game)touch.down(f.fingerId,f.x,f.y);else menuTap(f.x,f.y);}
            else if(e.type==SDL_FINGERMOTION)touch.motion(f.fingerId,f.x,f.y);
            else touch.up(f.fingerId);
            return;
        }
        if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&e.button.which!=SDL_TOUCH_MOUSEID){
            bool down=e.type==SDL_MOUSEBUTTONDOWN;
            if(!game&&down&&e.button.button==SDL_BUTTON_LEFT){
                int w=width,h=height;
                if(auto* win=SDL_GetWindowFromID(e.button.windowID))SDL_GetWindowSize(win,&w,&h);
                menuTap(float(e.button.x)/std::max(w,1),float(e.button.y)/std::max(h,1));
            }else if(game){
                if(e.button.button==SDL_BUTTON_LEFT){
                    if(down&&!mouseAttack)mouseEdges.attack();
                    mouseAttack=down;
                }
                if(e.button.button==SDL_BUTTON_RIGHT)mouseOrbit=down;
            }
            return;
        }
        if(e.type==SDL_MOUSEMOTION&&mouseOrbit&&e.motion.which!=SDL_TOUCH_MOUSEID){
            mouseTurn=std::clamp(mouseTurn+e.motion.xrel*.06f,-1.f,1.f);return;
        }
        if(e.type==SDL_KEYUP){
            const auto k=static_cast<unsigned>(e.key.keysym.scancode);
            if(k<keys.size())keys[k]=false;
            return;
        }
        if(e.type!=SDL_KEYDOWN)return;
        const auto k=e.key.keysym.scancode;
        if(static_cast<unsigned>(k)>=keys.size())return;
        // A repeat never reactivates a key cleared on focus/session loss.
        // Genuine held keys remain true until their release.
        if(e.key.repeat)return;
        const bool firstDown=!keys[k];
        keys[k]=true;
        if(game&&firstDown){
            if(k==SDL_SCANCODE_SPACE)keyboardEdges.attack();
            if(k==SDL_SCANCODE_R)keyboardEdges.respawn();
            if(k==SDL_SCANCODE_F5)toggleCamera();
        }
        if(k==SDL_SCANCODE_ESCAPE){back();return;}
        if(k==SDL_SCANCODE_T)touchVisible=!touchVisible;
        if(k==SDL_SCANCODE_F1)quality(70);
        if(k==SDL_SCANCODE_F2)quality(85);
        if(k==SDL_SCANCODE_F3)quality(100);
        if(k==SDL_SCANCODE_F4)shadows=!shadows;
        if(firstDown&&k==SDL_SCANCODE_F6)cycleTerrainFilter();
        if(!game){
            if(k==SDL_SCANCODE_UP)selection=(selection+2)%3;
            if(k==SDL_SCANCODE_DOWN)selection=(selection+1)%3;
            if(k==SDL_SCANCODE_P)toggle();
            if(k==SDL_SCANCODE_RETURN)activate();
        }
    }
    void step(float dt){
        if(!std::isfinite(dt)||dt<=0.f)return;
        if(touch.consumeMenu()){back();return;}
        if(game){
            if(touch.consumeView())toggleCamera();
            ControlFrame keyboard{float(keys[SDL_SCANCODE_W])-float(keys[SDL_SCANCODE_S]),
                float(keys[SDL_SCANCODE_D])-float(keys[SDL_SCANCODE_A]),
                float(keys[SDL_SCANCODE_RIGHT])-float(keys[SDL_SCANCODE_LEFT])+mouseTurn,
                keys[SDL_SCANCODE_SPACE]||mouseAttack,keys[SDL_SCANCODE_LSHIFT],keys[SDL_SCANCODE_R]};
            mouseTurn=0;
            ControlFrame controller{-axes[SDL_CONTROLLER_AXIS_LEFTY],axes[SDL_CONTROLLER_AXIS_LEFTX],axes[SDL_CONTROLLER_AXIS_RIGHTX],
                buttons[SDL_CONTROLLER_BUTTON_X]||axes[SDL_CONTROLLER_AXIS_TRIGGERRIGHT]>.3f,buttons[SDL_CONTROLLER_BUTTON_LEFTSHOULDER],buttons[SDL_CONTROLLER_BUTTON_Y]};
            // Only a real simulation step consumes edges. A zero-tick
            // presentation frame cannot erase a fast press/release.
            keyboardEdges.consume(keyboard);mouseEdges.consume(keyboard);
            padEdges.consume(controller);
            game->tick(combineControls(combineControls(keyboard,controller),touch.controls()),dt);
            pose.tick(*game,dt);presentation.advance(*game,pose);
        }
    }
    void drawScene(SDL_Renderer* r,int w,int h,const aincrad_render::DrawSnapshot& snapshot){
        sceneScaled=false;
        headLod.select(snapshot,Camera(snapshot.position,snapshot.yaw,w,h,cameraView),h,headLodEnabled());
        int sw=w*settings.renderScale/100,sh=h*settings.renderScale/100;
        if(settings.renderScale<100&&SDL_RenderTargetSupported(r)){
            if(!sceneTarget||targetW!=sw||targetH!=sh){
                if(sceneTarget)SDL_DestroyTexture(sceneTarget);
                sceneTarget=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA8888,SDL_TEXTUREACCESS_TARGET,std::max(1,sw),std::max(1,sh));
                targetW=sw;targetH=sh;
            }
            if(sceneTarget&&SDL_SetRenderTarget(r,sceneTarget)==0){
                renderWorld(r,snapshot,sw,sh,renderScratch,detailed(),culling,lod,cover,naturalBoars,craftedPlayer,sculptedHead,profileCache,sweptHair,humanSkin,headAsset(),fittedCuirass,naturalGait,articulatedArms,coherentTorso,fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,fittedVambraces,cameraView);
                SDL_SetRenderTarget(r,nullptr);SDL_RenderCopy(r,sceneTarget,nullptr,nullptr);sceneScaled=true;return;
            }
        }
        renderWorld(r,snapshot,w,h,renderScratch,detailed(),culling,lod,cover,naturalBoars,craftedPlayer,sculptedHead,profileCache,sweptHair,humanSkin,headAsset(),fittedCuirass,naturalGait,articulatedArms,coherentTorso,fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,fittedVambraces,cameraView);
    }
    void drawTouch(Ui& ui,int w,int h){
        const Color fill{10,32,50,102},line{97,212,225,210};
        const int labelScale=std::max(1,std::min(w,h)/200);
        const auto circle=[&](TouchAction action,std::string label){
            constexpr int segments=24;
            const auto button=touch.layout().button(action);
            const float cx=button.x,cy=button.y,rad=button.radius;
            const int scale=std::clamp(int(rad*1.9f/(label.size()*6.f)),1,labelScale);
            std::array<SDL_Vertex,segments+2> vertices{};
            std::array<int,segments*3> indices{};
            std::array<SDL_FPoint,segments+1> edge{};
            vertices[0]={{cx,cy},fill,{0,0}};
            for(int i=0;i<=segments;i++){
                float angle=6.2831853f*float(i)/segments;
                edge[i]={cx+std::cos(angle)*rad,cy+std::sin(angle)*rad};
                vertices[i+1]={edge[i],fill,{0,0}};
                if(i<segments){indices[i*3]=0;indices[i*3+1]=i+1;indices[i*3+2]=i+2;}
            }
            ui.geometry(vertices.data(),int(vertices.size()),indices.data(),int(indices.size()));
            ui.lines(edge.data(),int(edge.size()),line);
            text(ui,int(cx-float(label.size()*6*scale)/2),int(cy-3*scale),scale,label,line);
        };
        circle(TouchAction::Move,"MOVE");
        circle(TouchAction::Attack,"ATK");
        circle(TouchAction::Sprint,"SPRINT");
        circle(TouchAction::Respawn,"R");
        circle(TouchAction::Menu,"MENU");
        circle(TouchAction::View,cameraView==CameraView::Wide?"NEAR":"WIDE");
        const auto orbit=touch.layout().point(.60f,.38f);
        text(ui,int(orbit[0]),int(orbit[1]),std::max(1,std::min(w,h)/300),"DRAG TO ORBIT",line);
    }
    void draw(SDL_Renderer* r,aincrad_render::Gpu* gpu,int w,int h,float alpha){
        syncTerrainFilter(gpu);
        Ui ui{r,gpu};
        width=w;height=h;touch.setLayout(TouchLayout(w,h));
        const Color white{232,240,247,255},accent{100,211,226,255},dim{141,161,180,255};
        if(!game){
            ui.clear();
            int x=menuX(),y=menuY();
            text(ui,x,y,4,"PROJECT: AINCRAD",accent);
            text(ui,x,y+45,2,"NATIVE DEVELOPMENT TEST",dim);
            const std::array<std::string,3> labels{"SINGLE PLAYER","PUBLIC MMO - NOT CONNECTED","PRIVATE MMO - NOT CONNECTED"};
            for(int i=0;i<3;i++){
                panel(ui,{x,y+80+i*47,std::min(520,w-x-15),39},i==selection?Color{39,86,108,255}:Color{23,44,63,255});
                text(ui,x+12,y+91+i*47,2,labels[i],i==selection?white:dim);
            }
            text(ui,x,y+232,2,selection==1?"PUBLIC PERMADEATH: ALWAYS ON":selection==2?std::string("PRIVATE PERMADEATH: ")+(privatePerm?"ON":"OFF"):std::string("SOLO PERMADEATH: ")+(perm?"ON":"OFF"),white);
            text(ui,x,y+260,1,"TAP SELECTED SOLO TO PLAY / ARROWS ENTER P / GAMEPAD",dim);
            text(ui,x,y+283,1,"ONLINE TRANSPORT IS NOT IMPLEMENTED",dim);
            panel(ui,{x,y+305,250,29},{39,86,108,255});
            text(ui,x+8,y+312,1,"RESOLUTION "+std::to_string(settings.renderScale)+" PCT - TAP TO CHANGE",white);
            panel(ui,{x+260,y+305,180,29},{39,86,108,255});
            text(ui,x+268,y+312,1,gpu?(gpu->supportsShadows()?(shadows?"SHADOWS ON - F4":"SHADOWS OFF - F4"):"SHADOWS UNAVAILABLE"):"SHADOWS - GPU ONLY",white);
            panel(ui,{x,y+340,std::min(440,w-x-15),34},terrainFilterState.supported&&terrainFilterState.verified?Color{39,86,108,255}:Color{23,44,63,255});
            text(ui,x+8,y+351,1,terrainFilterLabel(),white);
        }else{
            displayed=presentation.sample(alpha);
            if(gpu){
                const auto start=std::chrono::steady_clock::now();
                const bool rich=detailed();
                const Camera cam(displayed.position,displayed.yaw,w,h,cameraView);
                const bool adaptive=actorLodEnabled&&rich&&naturalBoars;
                renderScratch.actorLod.select(displayed,cam,h,adaptive);
                headLod.select(displayed,cam,h,headLodEnabled());
                // Shadow LOD and camera LOD stay independent. Re-evaluate the
                // tier selection every draw, even on a cache hit.
                bool mixed=false;
                if(rich&&shadows&&gpu->supportsShadows()){
                    mixed=headAsset()!=headCaster();
                    for(std::size_t i=0;i<displayed.enemies.size();++i)
                        mixed|=adaptive&&displayed.enemies[i].visible&&renderScratch.actorLod.full[i];
                }
                const ActorMeshOptions actorOptions{rich,mixed,adaptive,naturalBoars,craftedPlayer,sculptedHead,
                    profileCache,sweptHair,humanSkin,fittedCuirass,naturalGait,articulatedArms,coherentTorso,
                    fittedBoots,fittedGloves,fittedTassets,fittedPauldrons,eyeLight,renderScratch.actorLod.full,headAsset(),headCaster(),fittedVambraces};
                const auto* casters=actorWorldCache.update(displayed,actorOptions,renderScratch,reuseActorWorld,reusePlayerChunks)?
                    &renderScratch.gpuActorCasters:nullptr;
                meshMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                gpu->world(cam,renderScratch.gpuDynamic.vertices,rich,settings.quality!=Quality::Low,settings.renderScale,shadows,renderScratch.gpuDynamic.indices,culling,renderScratch.actorRanges,relief,lod,atmosphere,skyLast,cover,multi,photoGround,photoMeadow,denseGrass,displayed.windPhase,grassCache,leafCards,benchmarkFixedLod,clearAerial,casters);
            }else{actorWorldCache.reset();drawScene(r,w,h,displayed);}
            ui.blend(true);
            panel(ui,{14,14,330,109},{9,20,34,225});
            text(ui,26,24,2,"FLOOR 001 - FIELD TEST",accent);
            panel(ui,{26,48,200,17},{60,70,80,255});
            int hp=int(game->player().health);
            panel(ui,{26,48,2*hp,17},{57,195,132,255});
            text(ui,26,72,2,"HP "+std::to_string(hp)+" / 100",white);
            text(ui,26,94,2,"LV "+std::to_string(game->player().level)+"  DEFEATED "+std::to_string(game->defeats())+"/3",white);
            if(touchVisible)drawTouch(ui,w,h);
            else{
                panel(ui,{14,h-66,w-28,52},{9,20,34,225});
                text(ui,25,h-55,2,"WASD MOVE  ARROWS ORBIT  SPACE ATTACK",white);
                text(ui,25,h-32,1,"MOUSE ATTACK/ORBIT  SHIFT R ESC  T TOUCH  F1-F3 SCALE  F4 SHADOWS  F5 VIEW  F6 FILTER",dim);
            }
            if(game->player().life!=Life::Alive||game->finished()){
                panel(ui,{w/2-180,h/2-38,360,76},{9,20,34,235});
                text(ui,w/2-160,h/2-22,2,game->finished()?"FIRST FLOOR TEST CLEAR":game->player().life==Life::Retired?"CHARACTER RETIRED":"DEFEATED - PRESS R",accent);
                text(ui,w/2-160,h/2+5,1,"ESC OR MENU TO RETURN TO TITLE",white);
            }
            ui.blend(false);
        }
    }
};
using BenchClock=std::chrono::steady_clock;
double milliseconds(BenchClock::time_point a,BenchClock::time_point b){return std::chrono::duration<double,std::milli>(b-a).count();}
void capFrame(BenchClock::time_point start,unsigned cap){
    if(cap){
        const double remaining=1000.0/cap-milliseconds(start,BenchClock::now());
        if(remaining>=1.0)SDL_Delay(static_cast<Uint32>(remaining));
    }
}
void printStats(const char* label,const std::vector<double>& samples,bool cadence=false){
    const auto s=aincrad_render::summarizeFrames(samples);
    if(!s){std::cout<<label<<": unavailable (no valid samples)\n";return;}
    std::cout<<label<<": n="<<s->count<<" mean="<<s->mean<<" p50="<<s->p50
        <<" p95="<<s->p95<<" p99="<<s->p99<<" ms";
    if(cadence)std::cout<<"; >8.33ms="<<s->overBudget<<"/"<<s->count
        <<" ("<<s->overPercent()<<"%) mean loop rate="<<(s->total>0?1000.0*s->count/s->total:0)<<" frames/s";
    std::cout<<"\n";
}
int runBenchmark(App& app,SDL_Window* window,SDL_Renderer* renderer,aincrad_render::Gpu* gpu,
                 const aincrad_render::BenchSettings& options,int swapSetResult){
    using namespace aincrad_render;
    app.settings.frameLimit=static_cast<std::uint16_t>(options.cap);
    app.settings.vsync=options.vsync;app.touchVisible=options.touch;
    if(options.highQuality)app.settings.quality=Quality::High;
    app.benchmarkFixedLod=options.fixedLod;
    auto* timer=gpu?&gpu->benchmarkTimer():nullptr;
    if(timer&&options.gpuTimer)timer->initialize(options.frames,options.gpuPasses,
        options.gpuPass<0?GpuPass::Count:static_cast<GpuPass>(options.gpuPass));
    std::vector<double> cadence,submit,mesh,present,simulation;
    for(auto* v:{&cadence,&submit,&mesh,&present,&simulation})v->reserve(options.frames);
    int expectedW=0,expectedH=0,sceneW=0,sceneH=0,activeShadow=-1,activePhoto=-1,activeMeadow=-1;
    bool measuredScale=false,measuredDense=false;
    std::uint64_t sumStaticVertices=0,sumStaticSpans=0,sumStaticDraws=0,actorSceneIndices=0,actorLightIndices=0,compactBoarFrames=0,flowerVertices=0,lowFlowerFrames=0,highFlowerFrames=0;
    std::size_t maxTreeVertices=0,maxLeafVertices=0,maxLeafDraws=0,maxRockInstances=0,maxRockTriangles=0,maxRockDraws=0,sumRockBytes=0,sumRockIndexed=0,sumRockTemplateInputs=0;
    std::size_t maxFernInstances=0,maxFernTriangles=0,maxFernDraws=0,sumFernBytes=0,sumFernIndexed=0,sumFernTemplateInputs=0;
    std::size_t maxForestInstances=0,maxForestTriangles=0,maxForestDraws=0,sumForestBytes=0,maxForestImpostors=0,sumForestIndexed=0,sumForestInputs=0;
    std::size_t maxStoneVertices=0,maxStoneDraws=0,maxTerrainVertices=0,maxTerrainDraws=0;
    std::size_t maxGrassInstances=0,maxGrassTriangles=0,maxGrassBytes=0,maxGrassDraws=0,sumGrassBytes=0,sumGrassUploads=0,sumGrassReuses=0,sumGrassIndexed=0,sumGrassTemplateInputs=0;
    unsigned startStaticBakes=0,startStaticCopies=0,startStaticFullDraws=0,startShadowUpdates=0,startShadowReuses=0;
    unsigned startPartialCopies=0,startEmptyRestores=0;
    std::uint64_t startCopiedPixels=0;
    std::uint64_t startStaticVertices=0,startDepthDiscards=0,workloadDigest=14695981039346656037ull;
    std::uint64_t startPackedRefreshes=0,startSharedRefreshes=0,startPackedBytes=0,startSharedBytes=0,startPackedUploads=0,startPackedReuses=0;
    unsigned startCameraUploads=0,startCameraReuses=0;
    std::uint64_t startActorBuilds=0,startActorReuses=0,startBoarBuilds=0,startBoarReuses=0,startBoarPromotions=0,startPlayerBuilds=0,startPlayerReuses=0,startPlayerPromotions=0;
    BenchClock::time_point previousStart{};
    const auto size=[&](int& w,int& h){if(gpu)SDL_GL_GetDrawableSize(window,&w,&h);else SDL_GetRendererOutputSize(renderer,&w,&h);};
    size(expectedW,expectedH);
    if(expectedW<=0||expectedH<=0){std::cerr<<"Benchmark requires a drawable window\n";return 1;}
    // Warm the actual scene and pipeline, then replay the same exact route
    // from a fresh synthetic session. No files or user saves are opened.
    for(unsigned frame=0;frame<options.warmup+options.frames;frame++){
        const auto start=BenchClock::now();
        const bool measured=frame>=options.warmup;
        const unsigned route=measured?frame-options.warmup:frame;
        if(measured){
            if(route)cadence.push_back(milliseconds(previousStart,start));
            previousStart=start;
        }
        SDL_Event event;
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_QUIT||(event.type==SDL_KEYDOWN&&event.key.keysym.scancode==SDL_SCANCODE_ESCAPE)||
               (event.type==SDL_WINDOWEVENT&&(event.window.event==SDL_WINDOWEVENT_MINIMIZED||event.window.event==SDL_WINDOWEVENT_CLOSE))){
                std::cerr<<"Benchmark interrupted; no completed result\n";return 1;
            }
        }
        int width=0,height=0;size(width,height);
        if(width!=expectedW||height!=expectedH){std::cerr<<"Benchmark drawable size changed; no completed result\n";return 1;}
        const auto simulationStart=BenchClock::now();
        if(route%benchmarkRouteLength==0){
            app.startSolo(false);
        }
        const auto control=benchmarkControl(route);
        app.keys[SDL_SCANCODE_W]=control.forward>0;
        app.keys[SDL_SCANCODE_A]=control.strafe<0;app.keys[SDL_SCANCODE_D]=control.strafe>0;
        app.keys[SDL_SCANCODE_RIGHT]=control.orbit>0;app.keys[SDL_SCANCODE_LEFT]=control.orbit<0;
        app.keys[SDL_SCANCODE_SPACE]=control.attack;app.keys[SDL_SCANCODE_LSHIFT]=control.sprint;
        app.step(1.f/60.f);
        const auto simulationEnd=BenchClock::now();
        if(!app.game){std::cerr<<"Benchmark unexpectedly left the scene\n";return 1;}
        if(measured&&timer&&options.gpuTimer){
            if(route==0)timer->beginMeasurement();
            timer->begin();
        }
        if(measured&&route==0&&gpu){
            startDepthDiscards=gpu->sceneDepthDiscards();
            startStaticBakes=gpu->bakedStaticShadows();startStaticCopies=gpu->copiedStaticShadows();
            startPartialCopies=gpu->partialStaticShadowCopies();startEmptyRestores=gpu->emptyStaticShadowRestores();
            startCopiedPixels=gpu->copiedStaticShadowPixels();
            startStaticFullDraws=gpu->fullStaticShadowDraws();startStaticVertices=gpu->drawnStaticShadowVertices();
            startShadowUpdates=gpu->updatedShadows();startShadowReuses=gpu->reusedShadows();
            startPackedRefreshes=gpu->packedCasterRefreshes();startSharedRefreshes=gpu->sharedCasterRefreshes();
            startPackedBytes=gpu->packedCasterVertexBytes();startSharedBytes=gpu->sharedCasterVertexBytes();
            startPackedUploads=gpu->packedCasterTopologyUploads();startPackedReuses=gpu->packedCasterTopologyReuses();
            startCameraUploads=gpu->uploadedTopologies();startCameraReuses=gpu->reusedTopologies();
            startActorBuilds=app.actorWorldCache.builds;startActorReuses=app.actorWorldCache.reuses;
            startBoarBuilds=app.actorWorldCache.boars.builds;startBoarReuses=app.actorWorldCache.boars.reuses;startBoarPromotions=app.actorWorldCache.boars.promotions;
            startPlayerBuilds=app.actorWorldCache.player.builds;startPlayerReuses=app.actorWorldCache.player.reuses;startPlayerPromotions=app.actorWorldCache.player.promotions;
        }
        const auto drawStart=BenchClock::now();
        if(gpu)gpu->begin(width,height);
        app.draw(renderer,gpu,width,height,1.f);
        if(gpu)gpu->flush();
        const auto drawEnd=BenchClock::now();
        if(measured&&timer&&options.gpuTimer)timer->end();
        const bool scaled=gpu?gpu->didScale():app.sceneScaled,dense=gpu&&gpu->denseGrassActive();
        const int shadow=gpu?gpu->activeShadowQuality():0,photo=gpu?gpu->groundPhotoTier():0,meadow=gpu?gpu->meadowPhotoTier():0;
        const int actualW=gpu?gpu->sceneWidth():scaled?app.targetW:width;
        const int actualH=gpu?gpu->sceneHeight():scaled?app.targetH:height;
        if(options.highQuality&&(!gpu||!scaled||actualW!=std::max(1,width*int(app.settings.renderScale)/100)||
           actualH!=std::max(1,height*int(app.settings.renderScale)/100))){
            std::cerr<<"Controlled high-quality benchmark requires the scaled GLES target; no completed result\n";return 1;
        }
        if(measured){
            if(route==0){
                measuredScale=scaled;measuredDense=dense;activeShadow=shadow;activePhoto=photo;activeMeadow=meadow;
                sceneW=actualW;sceneH=actualH;
            }else if(sceneW!=actualW||sceneH!=actualH||measuredScale!=scaled||measuredDense!=dense||activeShadow!=shadow||activePhoto!=photo||activeMeadow!=meadow){std::cerr<<"Benchmark scene tier changed; no completed result\n";return 1;}
        }
        if(measured&&gpu){
            sumStaticVertices+=gpu->staticSubmitted()-gpu->vegetationSubmitted();
            sumStaticSpans+=gpu->staticDraws();sumStaticDraws+=gpu->staticSubmissions();
            actorSceneIndices+=gpu->dynamicIndices();
            flowerVertices+=gpu->flowerSubmitted();
            lowFlowerFrames+=gpu->flowerCounts()[1];highFlowerFrames+=gpu->flowerCounts()[2];
            if(shadow>0)actorLightIndices+=app.renderScratch.gpuActorCasters.indices.empty()?gpu->dynamicIndices():app.renderScratch.gpuActorCasters.indices.size();
            if(app.actorLodEnabled&&app.detailed()&&app.naturalBoars){
                for(std::size_t i=0;i<app.displayed.enemies.size();++i)
                    compactBoarFrames+=app.displayed.enemies[i].visible&&!app.renderScratch.actorLod.full[i];
            }
            // Hash per-frame submitted counts (not individual vertex positions).
            for(const auto count:{gpu->staticSubmitted(),gpu->actorSubmitted(),gpu->vegetationSubmitted(),
                                  gpu->denseGrassInstances(),gpu->denseGrassTriangles(),gpu->scannedRockInstances(),
                                  gpu->scannedRockTriangles(),gpu->photoFernInstances(),gpu->photoFernTriangles(),
                                  gpu->distantForestInstances(),gpu->distantForestTriangles(),gpu->distantForestImpostors(),
                                  gpu->leafCardVertices(),gpu->stoneFacingVertices()}){
                workloadDigest^=std::uint64_t(count);workloadDigest*=1099511628211ull;
            }
            maxGrassInstances=std::max(maxGrassInstances,gpu->denseGrassInstances());
            maxGrassTriangles=std::max(maxGrassTriangles,gpu->denseGrassTriangles());
            maxGrassBytes=std::max(maxGrassBytes,gpu->denseGrassBytes());
            maxGrassDraws=std::max(maxGrassDraws,gpu->denseGrassDraws());
            maxRockInstances=std::max(maxRockInstances,gpu->scannedRockInstances());maxRockTriangles=std::max(maxRockTriangles,gpu->scannedRockTriangles());
            maxRockDraws=std::max(maxRockDraws,gpu->scannedRockDraws());sumRockBytes+=gpu->scannedRockBytes();sumRockIndexed+=gpu->scannedRockIndexedDraws();sumRockTemplateInputs+=gpu->scannedRockTemplateInputs();
            maxFernInstances=std::max(maxFernInstances,gpu->photoFernInstances());
            maxFernTriangles=std::max(maxFernTriangles,gpu->photoFernTriangles());
            maxFernDraws=std::max(maxFernDraws,gpu->photoFernDraws());sumFernBytes+=gpu->photoFernBytes();sumFernIndexed+=gpu->photoFernIndexedDraws();sumFernTemplateInputs+=gpu->photoFernTemplateInputs();
            maxTerrainVertices=std::max(maxTerrainVertices,gpu->terrainShaderVertices());
            maxTerrainDraws=std::max(maxTerrainDraws,gpu->terrainShaderDraws());
            maxStoneVertices=std::max(maxStoneVertices,gpu->stoneFacingVertices());maxStoneDraws=std::max(maxStoneDraws,gpu->stoneFacingDraws());
            maxForestInstances=std::max(maxForestInstances,gpu->distantForestInstances());
            maxForestTriangles=std::max(maxForestTriangles,gpu->distantForestTriangles());
            maxForestImpostors=std::max(maxForestImpostors,gpu->distantForestImpostors());
            maxForestDraws=std::max(maxForestDraws,gpu->distantForestDraws());sumForestBytes+=gpu->distantForestBytes();sumForestIndexed+=gpu->distantForestIndexedDraws();sumForestInputs+=gpu->distantForestTemplateInputs();
            maxTreeVertices=std::max(maxTreeVertices,gpu->vegetationSubmitted()-gpu->coverSubmitted());
            maxLeafVertices=std::max(maxLeafVertices,gpu->leafCardVertices());maxLeafDraws=std::max(maxLeafDraws,gpu->leafCardDraws());
            sumGrassBytes+=gpu->denseGrassBytes();sumGrassUploads+=gpu->denseGrassUploads();sumGrassReuses+=gpu->denseGrassReuses();
            sumGrassIndexed+=gpu->denseGrassIndexedDraws();sumGrassTemplateInputs+=gpu->denseGrassTemplateInputs();
        }
        const auto presentStart=BenchClock::now();
        if(gpu)SDL_GL_SwapWindow(window);else SDL_RenderPresent(renderer);
        const auto presentEnd=BenchClock::now();
        // This is normal presentation, no glFinish, screenshot or readback.
        // The complete loop sample includes event polling and the cap delay.
        if(measured){
            submit.push_back(milliseconds(drawStart,drawEnd));mesh.push_back(meshMs);
            simulation.push_back(milliseconds(simulationStart,simulationEnd));
            present.push_back(milliseconds(presentStart,presentEnd));
        }
        capFrame(start,options.cap);
    }
    cadence.push_back(milliseconds(previousStart,BenchClock::now()));
    // Harvest only queries already available. Never stall presentation or
    // spin waiting for the last result; incomplete coverage is explicit.
    if(timer&&options.gpuTimer)timer->poll();
    if(gpu&&!gpu->check()){std::cerr<<"Benchmark GL error; no completed result\n";return 1;}
    SDL_DisplayMode mode{};const int display=SDL_GetWindowDisplayIndex(window);
    const bool refreshKnown=display>=0&&SDL_GetCurrentDisplayMode(display,&mode)==0&&mode.refresh_rate>0;
    const char* video=SDL_GetCurrentVideoDriver();
    std::cout<<std::fixed<<std::setprecision(3);
    std::cout<<"Benchmark route v1: "<<options.warmup<<" warm-up, "<<options.frames
        <<" measured frames; "<<benchmarkRouteLength<<"-tick synthetic route, one fixed 60Hz tick per frame (latest-tick draw snapshot)\n";
    std::cout<<"Backend="<<(gpu?(gpu->isSoftware()?"GLES software driver":"GLES hardware/unknown driver"):"SDL renderer")
        <<"; video="<<(video?video:"unknown")<<"; requested window="<<options.width<<"x"<<options.height<<"; output="<<expectedW<<"x"<<expectedH<<" scene="<<sceneW<<"x"<<sceneH
        <<"; edge resolve="<<(gpu&&gpu->edgeResolveUsed())<<"; preset="<<app.settings.renderScale<<"%; scale applied="<<measuredScale<<"; touch UI="<<app.touchVisible<<"\n";
    std::cout<<"Detail tier="<<(app.detailed()?"high":app.settings.quality==Quality::Low?"low":"medium")
        <<"; LOD reference height="<<(options.fixedLod?expectedH:sceneH)<<"; actor LOD="<<(app.actorLodEnabled?"experimental fixed shadow":"baseline")
        <<"; fixed LOD="<<options.fixedLod<<"\n";
    if(gpu){
        const auto discarded=gpu->sceneDepthDiscards()-startDepthDiscards;
        if(discarded!=(measuredScale&&gpu->sceneDepthDiscardRequested()&&gpu->sceneDepthDiscardAvailable()?options.frames:0u)){
            std::cerr<<"Unexpected scaled depth discard count; no completed result\n";return 1;
        }
        std::cout<<"Submitted count digest="<<workloadDigest<<"\n";
    if(gpu)std::cout<<"Static caster index buffers="<<gpu->staticCasterIndexedCount()<<"; bytes "<<gpu->staticCasterBytesBefore()<<" -> "<<gpu->staticCasterBytesAfter()<<"\n";
    if(gpu)std::cout<<"Static indexed active="<<gpu->indexedStaticActive()<<"; unique stored vertices="<<gpu->staticUniqueStored()
        <<"; active storage bytes "<<gpu->staticStorageBefore()<<" -> "<<gpu->staticStorageAfter()<<"\n";
    if(gpu)std::cout<<"Foliage indexed buffers="<<gpu->foliageIndexedCount()<<"; all foliage storage bytes "<<gpu->foliageStorageBefore()<<" -> "<<gpu->foliageStorageAfter()<<"\n";
    if(gpu)std::cout<<"Static scene vertices (non-vegetation) total="<<sumStaticVertices
        <<"; static incl vegetation spans/API draws total="<<sumStaticSpans<<"/"<<sumStaticDraws<<"\n";
        std::cout<<"Adaptive flowers="<<app.adaptiveFlowers<<"; selected flower vertices total="<<flowerVertices
            <<"; low/high cluster-frames="<<lowFlowerFrames<<"/"<<highFlowerFrames<<"\n";
        std::cout<<"Actor world cache builds/reuses="<<app.actorWorldCache.builds-startActorBuilds<<"/"<<app.actorWorldCache.reuses-startActorReuses<<"\n";
        std::cout<<"Boar chunk builds/reuses/promotions="<<app.actorWorldCache.boars.builds-startBoarBuilds<<"/"<<app.actorWorldCache.boars.reuses-startBoarReuses<<"/"<<app.actorWorldCache.boars.promotions-startBoarPromotions<<"\n";
        std::cout<<"Player chunk builds/reuses/promotions="<<app.actorWorldCache.player.builds-startPlayerBuilds<<"/"<<app.actorWorldCache.player.reuses-startPlayerReuses<<"/"<<app.actorWorldCache.player.promotions-startPlayerPromotions<<"; retained mesh capacity bytes="<<app.actorWorldCache.player.retainedBytes()<<"\n";
        std::cout<<"Actor mesh sum camera/light indices="<<actorSceneIndices<<"/"<<actorLightIndices
                 <<"; compact visible-world boar slots summed per-frame="<<compactBoarFrames<<"\n";
        std::cout<<"Alternate caster stream requested="<<(gpu->packedCasterStreamRequested()?"packed":"shared")
            <<"; fallback="<<gpu->packedCasterStreamFailed()
            <<"; packed/shared refreshes="<<gpu->packedCasterRefreshes()-startPackedRefreshes<<"/"<<gpu->sharedCasterRefreshes()-startSharedRefreshes
            <<"; packed/shared vertex bytes="<<gpu->packedCasterVertexBytes()-startPackedBytes<<"/"<<gpu->sharedCasterVertexBytes()-startSharedBytes
            <<"; packed topology uploads/reuses="<<gpu->packedCasterTopologyUploads()-startPackedUploads<<"/"<<gpu->packedCasterTopologyReuses()-startPackedReuses
            <<"; scene/shared topology uploads/reuses="<<gpu->uploadedTopologies()-startCameraUploads<<"/"<<gpu->reusedTopologies()-startCameraReuses<<"\n";
        std::cout<<"Scaled depth discard requested="<<gpu->sceneDepthDiscardRequested()<<"; API="<<gpu->sceneDepthDiscardPath()<<"; measured calls="<<discarded<<"\n";
    }
    std::cout<<"Shadows requested="<<app.shadows<<" actual tier="<<activeShadow<<"; culling="<<app.culling
        <<"; relief="<<app.relief<<"; vegetation LOD="<<app.lod<<"; atmosphere="<<app.atmosphere<<"; clear aerial="<<(app.atmosphere&&app.clearAerial&&app.detailed())
        <<"; sky last="<<app.skyLast<<"; ground cover="<<app.cover<<"; multi-draw="<<app.multi<<"; landscape="<<(app.modernLandscape?"stitched":"legacy")<<"; scenery="<<app.sceneryEnabled<<"; organic trees="<<app.organicTrees<<"; compact tree shadow proxy="<<(app.organicTrees&&!app.fullTreeShadows)<<"; compact rock shadow proxy="<<(app.sceneryEnabled&&!app.fullRockShadows)
        <<"; CC0 ground requested="<<app.photoGround<<" actual tier="<<activePhoto<<"; meadow requested="<<app.photoMeadow<<" actual tier="<<activeMeadow<<"; full meadow samples="<<(gpu&&gpu->fullMeadowSamples())<<"\n";
    if(gpu)std::cout<<"Shadow resolution requested high="<<gpu->highShadowResolutionRequested()<<" available="<<gpu->highShadowResolutionAvailable()<<" actual="<<gpu->activeShadowResolution()<<"\n";
    if(gpu)std::cout<<"Shadow maps updated/reused="<<gpu->updatedShadows()-startShadowUpdates<<"/"<<gpu->reusedShadows()-startShadowReuses
        <<"; static bakes/copies/full draws="<<gpu->bakedStaticShadows()-startStaticBakes<<"/"<<gpu->copiedStaticShadows()-startStaticCopies<<"/"<<gpu->fullStaticShadowDraws()-startStaticFullDraws
        <<"; submitted static caster vertices="<<gpu->drawnStaticShadowVertices()-startStaticVertices<<"\n";
    if(gpu)std::cout<<"Static shadow partial restore requested="<<gpu->partialStaticShadowRequested()
        <<"; partial/empty restores="<<gpu->partialStaticShadowCopies()-startPartialCopies<<"/"<<gpu->emptyStaticShadowRestores()-startEmptyRestores
        <<"; restored color+depth texels="<<gpu->copiedStaticShadowPixels()-startCopiedPixels<<"\n";
    std::cout<<"Sky tier="<<(gpu?gpu->activeSkyQuality():0)<<"; volume cloud texture="<<(gpu&&gpu->volumeCloudsAvailable())<<"\n";
    std::cout<<"Dense grass blade lighting="<<(gpu&&gpu->bladeLightingAvailable())<<"; curved high tufts="<<(gpu&&gpu->curvedGrassAvailable())<<"; fine high blades="<<(gpu&&gpu->fineGrassAvailable())<<"; grass pigment="<<(gpu&&gpu->grassPigmentAvailable())<<"; baked pigment="<<(gpu&&gpu->grassBakedAvailable())<<"; spread high meadow="<<(gpu&&gpu->spreadGrassAvailable())<<"; seamless high anchors="<<(gpu&&gpu->seamlessGrassAvailable())<<"\n";
    std::cout<<"Dense grass requested="<<app.denseGrass<<" active="<<measuredDense
        <<"; path="<<(gpu?gpu->denseGrassPath():"SDL legacy")<<"; peak instances="<<maxGrassInstances
        <<"; peak triangles="<<maxGrassTriangles<<"; peak instance upload bytes="<<maxGrassBytes<<"; peak draws="<<maxGrassDraws
        <<"; cache="<<app.grassCache<<"; total uploaded bytes="<<sumGrassBytes<<"; upload/reuse draws="<<sumGrassUploads<<"/"<<sumGrassReuses<<"\n";
    std::cout<<"Dense grass indexed draws total="<<sumGrassIndexed<<"; distinct template input references total="<<sumGrassTemplateInputs<<"\n";
    std::cout<<"Scanned rock active="<<(maxRockDraws>0)<<"; peak instances="<<maxRockInstances<<"; peak triangles="<<maxRockTriangles<<"; peak draws="<<maxRockDraws<<"; total instance bytes="<<sumRockBytes<<"\n";
    std::cout<<"Photo fern active="<<(maxFernDraws>0)<<"; peak instances="<<maxFernInstances<<"; peak triangles="<<maxFernTriangles<<"; peak draws="<<maxFernDraws<<"; total instance bytes="<<sumFernBytes<<"\n";
    if(gpu)std::cout<<"Photo templates: rock bytes "<<gpu->scannedRockTemplateBefore()<<" -> "<<gpu->scannedRockTemplateAfter()
        <<"; indexed draws="<<sumRockIndexed<<"; distinct inputs="<<sumRockTemplateInputs
        <<"; fern bytes "<<gpu->photoFernTemplateBefore()<<" -> "<<gpu->photoFernTemplateAfter()<<"; indexed draws="<<sumFernIndexed
        <<"; distinct inputs="<<sumFernTemplateInputs<<"\n";
    std::cout<<"Photo tree bark tier="<<(gpu?gpu->barkPhotoTier():0)<<"\n";
    std::cout<<"Terrain specialization active="<<(maxTerrainVertices>0)<<"; peak vertices="<<maxTerrainVertices<<"; peak draws="<<maxTerrainDraws<<"\n";
    std::cout<<"Photo tower facing active="<<(maxStoneDraws>0)<<"; peak vertices="<<maxStoneVertices<<"; peak draws="<<maxStoneDraws<<"\n";
    std::cout<<"Distant woodland active="<<(maxForestDraws>0)<<"; peak instances="<<maxForestInstances<<"; peak triangles="<<maxForestTriangles<<"; peak draws="<<maxForestDraws<<"; total instance bytes="<<sumForestBytes<<"; full LOD="<<(gpu&&gpu->fullDistantForestLod())<<"; impostor path="<<(gpu&&gpu->distantForestImpostorsAvailable())<<"; wide atlas="<<(gpu&&gpu->wideForestImpostorsAvailable())<<"; peak impostors="<<maxForestImpostors<<"\n";
    if(gpu)std::cout<<"Forest template bytes "<<gpu->distantForestTemplateBefore()<<" -> "<<gpu->distantForestTemplateAfter()
        <<"; indexed draws="<<sumForestIndexed<<"; distinct template inputs="<<sumForestInputs<<"\n";
    std::cout<<"Airy canopy available="<<(gpu&&gpu->airyCanopyAvailable())<<"; peak opaque tree vertices="<<maxTreeVertices<<"; leaf cards requested="<<app.leafCards<<"; photo source="<<(gpu&&gpu->photoLeafAvailable())<<"; fine spray="<<(gpu&&gpu->fineLeafAvailable())<<"; peak vertices="<<maxLeafVertices<<"; peak draws="<<maxLeafDraws<<"\n";
    std::cout<<"Cap requested="<<options.cap<<" (0 uncapped); VSync requested="<<options.vsync;
    if(gpu)std::cout<<" actual swap interval="<<SDL_GL_GetSwapInterval()<<" set result="<<swapSetResult;
    else{
        SDL_RendererInfo info{};
        if(SDL_GetRendererInfo(renderer,&info)==0)std::cout<<" SDL renderer="<<(info.name?info.name:"unknown")
            <<" VSync flag="<<bool(info.flags&SDL_RENDERER_PRESENTVSYNC)<<" software flag="<<bool(info.flags&SDL_RENDERER_SOFTWARE)
            <<" set result="<<swapSetResult;
        else std::cout<<" actual VSync unknown";
    }
    if(refreshKnown)std::cout<<"; display refresh="<<mode.refresh_rate<<"Hz";else std::cout<<"; display refresh=unknown";
    std::cout<<"\n";
    printStats("Full loop cadence including event polling, present call and cap",cadence,true);
    printStats("Simulation CPU",simulation);
    printStats("Draw CPU submission (may include driver stalls)",submit);
    printStats("Mesh CPU",mesh);
    printStats("Present call CPU wall time",present);
    if(timer&&options.gpuTimer&&timer->valid()&&!timer->samples().empty()){
        if(options.gpuPasses){
            if(options.gpuPass<0){
                printStats("GPU elapsed pass sum (diagnostic only)",timer->samples());
                for(unsigned j=0;j<gpuPassCount;j++){
                    const std::string label=std::string("GPU pass ")+gpuPassNames[j];
                    printStats(label.c_str(),timer->passSamples(static_cast<GpuPass>(j)));
                }
                const auto sum=summarizeFrames(timer->samples()),loop=summarizeFrames(cadence);
                if(sum&&loop&&sum->count*10>=loop->count*9&&sum->mean>loop->mean*1.15)
                    std::cout<<"GPU pass sum exceeds measured loop cadence; this driver's intervals are not additive. Do not calculate stage shares; use targeted single-pass runs and workload A/B.\n";
                std::cout<<"GPU pass queries replace the full-frame query; all passes share complete-frame coverage. ";
            }else{
                const auto p=static_cast<GpuPass>(options.gpuPass);
                const std::string label=std::string("GPU selected pass ")+gpuPassNames[options.gpuPass];
                printStats(label.c_str(),timer->passSamples(p));
                std::cout<<"One selected pass query per frame replaces the full-frame query. ";
            }
            std::cout<<"Stage intervals can include scheduling/idle and query overhead; not exclusive shader time or physical frame cadence.\n";
        }else printStats("GPU elapsed query, render commands only",timer->samples());
        std::cout<<"GPU query coverage="<<timer->samples().size()<<"/"<<options.frames
            <<"; skipped full ring="<<timer->skippedCount()<<"; pending at end="<<timer->pendingCount()<<"\n";
    }else{
        std::cout<<(options.gpuPasses?"GPU pass timing unavailable: ":"GPU elapsed query unavailable: ")<<(timer?(options.gpuTimer?
            (timer->valid()?"no completed samples":timer->status()):"disabled"):"SDL fallback")<<"\n";
        if(timer&&options.gpuTimer)std::cout<<"GPU query coverage=0/"<<options.frames
            <<"; skipped full ring="<<timer->skippedCount()<<"; pending at end="<<timer->pendingCount()<<"\n";
    }
    std::cout<<"Route final state: x="<<app.game->position().x<<" z="<<app.game->position().z<<" yaw="<<app.game->yaw()<<" defeated="<<app.game->defeats()<<"\n";
    std::cout<<"Loop cadence is not physical display scan-out or input latency. Offscreen/software results do not qualify a device for 120 FPS.\nBenchmark complete\n";
    return 0;
}

void pushFinger(Uint32 type,SDL_FingerID id,float x,float y){SDL_Event e{};e.type=type;e.tfinger.touchId=1;e.tfinger.fingerId=id;e.tfinger.x=x;e.tfinger.y=y;e.tfinger.pressure=1;SDL_PushEvent(&e);}
void pushKey(SDL_Scancode key,bool down){SDL_Event e{};e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.keysym.scancode=key;e.key.state=down?SDL_PRESSED:SDL_RELEASED;SDL_PushEvent(&e);}
int runInputEdgeSmoke(){
    // No window, renderer, save files or physical controller required.
    // Push the same SDL events as the runtime and drain the real queue.
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS,"0");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
    if(SDL_Init(SDL_INIT_EVENTS)!=0){
        std::cerr<<"Input edge smoke SDL init: "<<SDL_GetError()<<"\n";return 1;
    }
    bool valid=true;unsigned checks=0;
    {
        App app(false,false,false,false);
        constexpr SDL_JoystickID fixturePad=417;
        constexpr SDL_FingerID fixtureFinger=287;
        constexpr float dt=1.f/60.f;
        enum class Source{Keyboard,Mouse,PadButton,PadTrigger,Touch};
        constexpr std::array<Source,5> attackSources{Source::Keyboard,Source::Mouse,
            Source::PadButton,Source::PadTrigger,Source::Touch};
        const auto name=[](Source s){
            switch(s){
            case Source::Keyboard:return "keyboard";
            case Source::Mouse:return "mouse";
            case Source::PadButton:return "gamepad button";
            case Source::PadTrigger:return "gamepad trigger";
            case Source::Touch:return "touch";
            }
            return "unknown";
        };
        const auto check=[&](bool ok,const std::string& description){
            ++checks;
            if(!ok){valid=false;std::cerr<<"Input edge FAIL: "<<description<<"\n";}
        };
        const auto push=[&](SDL_Event e){
            if(SDL_PushEvent(&e)!=1){valid=false;std::cerr<<"Synthetic SDL event was not queued: "<<SDL_GetError()<<"\n";}
        };
        const auto drain=[&](){
            SDL_Event e{};while(SDL_PollEvent(&e))app.event(e);
        };
        const auto send=[&](Source s,bool respawn,bool down,bool duplicate=false){
            SDL_Event e{};
            switch(s){
            case Source::Keyboard:
                e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.state=down?SDL_PRESSED:SDL_RELEASED;
                e.key.keysym.scancode=respawn?SDL_SCANCODE_R:SDL_SCANCODE_SPACE;e.key.repeat=duplicate?1:0;break;
            case Source::Mouse:
                e.type=down?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP;e.button.button=SDL_BUTTON_LEFT;
                e.button.which=duplicate?SDL_TOUCH_MOUSEID:1;e.button.state=down?SDL_PRESSED:SDL_RELEASED;break;
            case Source::PadButton:
                e.type=down?SDL_CONTROLLERBUTTONDOWN:SDL_CONTROLLERBUTTONUP;
                e.cbutton.which=fixturePad;e.cbutton.button=respawn?SDL_CONTROLLER_BUTTON_Y:SDL_CONTROLLER_BUTTON_X;
                e.cbutton.state=down?SDL_PRESSED:SDL_RELEASED;break;
            case Source::PadTrigger:
                e.type=SDL_CONTROLLERAXISMOTION;e.caxis.which=fixturePad;
                e.caxis.axis=SDL_CONTROLLER_AXIS_TRIGGERRIGHT;e.caxis.value=down?32767:0;break;
            case Source::Touch:
                e.type=down?SDL_FINGERDOWN:SDL_FINGERUP;e.tfinger.touchId=duplicate?SDL_MOUSE_TOUCHID:1;
                e.tfinger.fingerId=fixtureFinger;e.tfinger.x=respawn?.51f:.90f;e.tfinger.y=respawn?.91f:.80f;
                e.tfinger.pressure=down?1.f:0.f;break;
            }
            push(e);
        };
        const auto reset=[&](bool permadeath=false){
            SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
            app.startSolo(permadeath);app.padId=fixturePad;app.touch.setLayout(TouchLayout(960,600));
            // Real movement step through the same input state. Stop in
            // range of the first opponent, with no attack on cooldown.
            pushKey(SDL_SCANCODE_W,true);drain();
            for(unsigned i=0;i<60;i++)app.step(dt);
            pushKey(SDL_SCANCODE_W,false);drain();
            check(app.game&&app.game->position().z>4.f&&app.game->position().z<4.4f,"fixture reaches combat range");
        };
        const auto hp=[&](){
            if(!app.game){valid=false;return 0u;}
            unsigned total=0;for(const auto& e:app.game->enemies())total+=e.hp;return total;
        };
        const auto life=[&](){
            if(!app.game){valid=false;return Life::Retired;}
            return app.game->player().life;
        };
        const auto ticks=[&](SimulationClock& clock,std::uint64_t ns){
            const auto count=clock.advance(ns);
            for(unsigned i=0;i<count;i++)app.step(dt);
            return count;
        };
        const auto focusLost=[&](){
            SDL_Event e{};e.type=SDL_WINDOWEVENT;e.window.event=SDL_WINDOWEVENT_FOCUS_LOST;push(e);
        };
        const auto removePad=[&](){
            SDL_Event e{};e.type=SDL_CONTROLLERDEVICEREMOVED;e.cdevice.which=fixturePad;push(e);
        };
        for(const auto source:attackSources){
            const std::string tag=name(source);
            for(bool split:{false,true}){
                reset();const auto before=hp();SimulationClock clock;
                // Either a complete press/release during one drain,
                // or two short frames without a simulation tick.
                send(source,false,true);
                if(!split)send(source,false,false);
                drain();check(ticks(clock,SimulationClock::tickNs/3)==0&&hp()==before,tag+" zero-tick frame");
                if(split){send(source,false,false);drain();}
                check(ticks(clock,SimulationClock::tickNs/3)==0&&hp()==before,tag+" second zero-tick frame");
                check(ticks(clock,SimulationClock::tickNs-2*(SimulationClock::tickNs/3))==1&&hp()+25==before,
                    tag+(split?" split-frame quick attack":" same-drain quick attack"));
                const auto hit=hp();
                for(unsigned i=0;i<7;i++)ticks(clock,SimulationClock::tickNs*SimulationClock::maxCatchUp);
                check(hp()==hit,tag+" consumed once without ghost replay after cooldown");
            }
            // A genuine 120 Hz half-tick render frame followed by
            // the release before the next simulation tick.
            reset();const auto before120=hp();SimulationClock halfClock;
            send(source,false,true);drain();
            check(ticks(halfClock,SimulationClock::tickNs/2)==0&&hp()==before120,tag+" 120Hz half-tick");
            send(source,false,false);drain();
            check(ticks(halfClock,SimulationClock::tickNs-SimulationClock::tickNs/2)==1&&hp()+25==before120,
                tag+" 120Hz rapid tap");
            reset();const auto beforeCatch=hp();SimulationClock catchClock;
            // Three complete presses coalesce, never queue delayed
            // future attacks. Invalid zero dt must not consume them.
            for(unsigned i=0;i<3;i++){send(source,false,true);send(source,false,false);}
            drain();app.step(0.f);check(hp()==beforeCatch,tag+" zero-dt does not step");
            check(ticks(catchClock,SimulationClock::tickNs*SimulationClock::maxCatchUp)==SimulationClock::maxCatchUp&&
                hp()+25==beforeCatch,tag+" catch-up tick press coalesced");
            const auto caught=hp();
            send(source,false,true);send(source,false,false);drain();ticks(catchClock,SimulationClock::tickNs);
            check(hp()==caught,tag+" cooldown rejects a new tap");
            for(unsigned i=0;i<7;i++)ticks(catchClock,SimulationClock::tickNs*SimulationClock::maxCatchUp);
            check(hp()==caught,tag+" cooldown tap not queued for later");
            reset();const auto before=hp();SimulationClock clock;
            send(source,false,true);drain();ticks(clock,SimulationClock::tickNs);
            check(hp()+25==before,tag+" held first hit");
            for(unsigned i=0;i<40;i++)ticks(clock,SimulationClock::tickNs);
            check(hp()<before-25,tag+" held attack retains repeat/cooldown");
            send(source,false,false);drain();const auto after=hp();
            for(unsigned i=0;i<40;i++)ticks(clock,SimulationClock::tickNs);
            check(hp()==after,tag+" release stops repeated attack");
            reset();const auto unhurt=hp();
            send(source,false,true);send(source,false,false);focusLost();drain();app.step(dt);
            check(hp()==unhurt,tag+" focus loss discards pending press");
        }
        for(const auto source:{Source::Keyboard,Source::PadButton,Source::Touch}){
            const std::string tag=name(source);
            // Pressing respawn while alive cannot cause an unintended
            // future resurrection unless it remains deliberately held.
            reset();send(source,true,true);send(source,true,false);drain();app.step(dt);
            for(unsigned i=0;i<3000&&life()==Life::Alive;i++)app.step(dt);
            for(unsigned i=0;i<60;i++)app.step(dt);
            check(life()==Life::Defeated,tag+" live respawn tap is not queued until death");
            for(bool permadeath:{false,true}){
                reset(permadeath);
                for(unsigned i=0;i<3000&&life()==Life::Alive;i++)app.step(dt);
                check(life()==(permadeath?Life::Retired:Life::Defeated),tag+" defeat fixture");
                const auto dead=life();
                send(source,true,true);send(source,true,false);drain();
                SimulationClock clock;check(ticks(clock,SimulationClock::tickNs/2)==0&&life()==dead,tag+" respawn before tick");
                ticks(clock,SimulationClock::tickNs-SimulationClock::tickNs/2);
                check(life()==(permadeath?Life::Retired:Life::Alive),tag+(permadeath?" permadeath cannot respawn":" quick respawn"));
            }
        }
        // Clear only the disconnected source, and ignore touch/mouse
        // echoes. A reset or menu return cannot replay earlier actions.
        for(const auto source:{Source::PadButton,Source::PadTrigger}){
            reset();const auto before=hp();send(source,false,true);send(source,false,false);removePad();drain();app.step(dt);
            check(hp()==before,std::string(name(source))+" disconnected press discarded");
        }
        reset();const auto before=hp();send(Source::Keyboard,false,true);send(Source::Keyboard,false,false);
        send(Source::PadButton,false,true);send(Source::PadButton,false,false);removePad();drain();app.step(dt);
        check(hp()+25==before,"controller removal preserves keyboard press");
        reset();const auto unhurt=hp();
        for(const auto source:{Source::Mouse,Source::Touch,Source::Keyboard}){
            send(source,false,true,true);send(source,false,false,true);drain();app.step(dt);
            check(hp()==unhurt,std::string(name(source))+" duplicate synthetic/repeat press ignored");
        }
        reset();const auto untouched=hp();
        SDL_Event axis{};axis.type=SDL_CONTROLLERAXISMOTION;axis.caxis.which=fixturePad;
        axis.caxis.axis=SDL_CONTROLLER_AXIS_TRIGGERRIGHT;axis.caxis.value=8000;push(axis);
        axis.caxis.value=0;push(axis);drain();app.step(dt);check(hp()==untouched,"subthreshold trigger does not latch");
        axis.caxis.which=fixturePad+1;axis.caxis.value=32767;push(axis);
        axis.caxis.value=0;push(axis);drain();app.step(dt);check(hp()==untouched,"unowned controller cannot latch");
        send(Source::Keyboard,false,true);focusLost();send(Source::Keyboard,false,true,true);drain();app.step(dt);
        check(hp()==untouched,"focus loss and OS repeat cannot revive an action");
        send(Source::Keyboard,false,false);drain();
        reset();const auto safe=hp();send(Source::Touch,false,true);send(Source::Touch,false,false);
        SDL_Event resize{};resize.type=SDL_WINDOWEVENT;resize.window.event=SDL_WINDOWEVENT_SIZE_CHANGED;resize.window.data1=800;resize.window.data2=600;push(resize);drain();app.step(dt);
        check(hp()==safe,"layout change clears pending touch press");
        reset();send(Source::Keyboard,false,true);send(Source::Keyboard,false,false);
        SDL_Event menu{};menu.type=SDL_FINGERDOWN;menu.tfinger.touchId=1;menu.tfinger.fingerId=fixtureFinger+1;
        menu.tfinger.x=.94f;menu.tfinger.y=.09f;menu.tfinger.pressure=1.f;push(menu);drain();app.step(dt);
        check(!app.game,"touch menu takes priority over pending attack");reset();const auto fresh=hp();app.step(dt);check(hp()==fresh,"no replay in fresh session");
        // Treat camera choice as render-only state: keyboard and pad
        // toggles are edge-driven; touch is a one-shot, layout-safe action.
        reset();app.cameraView=CameraView::Wide;
        const auto pos=app.game->position();const auto oldYaw=app.game->yaw();const auto oldHp=hp();
        pushKey(SDL_SCANCODE_F5,true);pushKey(SDL_SCANCODE_F5,true);drain();
        check(app.cameraView==CameraView::Close,"camera key duplicate down toggles once");
        SDL_Event repeat{};repeat.type=SDL_KEYDOWN;repeat.key.keysym.scancode=SDL_SCANCODE_F5;repeat.key.repeat=1;push(repeat);drain();
        check(app.cameraView==CameraView::Close,"camera key OS repeat ignored");
        pushKey(SDL_SCANCODE_F5,false);drain();
        SDL_Event viewPad{};viewPad.type=SDL_CONTROLLERBUTTONDOWN;viewPad.cbutton.which=fixturePad;viewPad.cbutton.button=SDL_CONTROLLER_BUTTON_RIGHTSTICK;
        push(viewPad);push(viewPad);drain();check(app.cameraView==CameraView::Wide,"right-stick press toggles once");
        viewPad.type=SDL_CONTROLLERBUTTONUP;push(viewPad);drain();
        viewPad.type=SDL_CONTROLLERBUTTONDOWN;viewPad.cbutton.which=fixturePad+1;push(viewPad);drain();
        check(app.cameraView==CameraView::Wide,"unowned pad camera press ignored");
        check(app.game->position().x==pos.x&&app.game->position().z==pos.z&&app.game->yaw()==oldYaw&&hp()==oldHp,"camera choice does not mutate simulation");
        pushFinger(SDL_FINGERDOWN,fixtureFinger,.86f,.22f);pushFinger(SDL_FINGERUP,fixtureFinger,.86f,.22f);drain();
        check(app.cameraView==CameraView::Wide,"view tap waits for a simulation tick");
        app.step(dt);check(app.cameraView==CameraView::Close,"view tap toggles once");
        app.step(dt);check(app.cameraView==CameraView::Close,"view tap does not replay");
        pushFinger(SDL_FINGERDOWN,fixtureFinger,.86f,.22f);pushFinger(SDL_FINGERUP,fixtureFinger,.86f,.22f);focusLost();drain();app.step(dt);
        check(app.cameraView==CameraView::Close,"focus loss cancels pending view tap");
        // Synthetic input capability: no GPU is required to verify that
        // a held/repeated input changes the visual setting only once.
        app.terrainFilterState.supported=true;app.terrainFilterState.available=3.5f;
        app.terrainFilterRequested=1;
        const auto filterPosition=app.game->position();const auto filterHp=hp();
        pushKey(SDL_SCANCODE_F6,true);pushKey(SDL_SCANCODE_F6,true);drain();
        check(app.terrainFilterRequested==2,"terrain-filter F6 duplicate down changes once");
        repeat.key.keysym.scancode=SDL_SCANCODE_F6;push(repeat);drain();
        check(app.terrainFilterRequested==2,"terrain-filter OS repeat ignored");
        pushKey(SDL_SCANCODE_F6,false);drain();
        SDL_Event filterPad{};filterPad.type=SDL_CONTROLLERBUTTONDOWN;filterPad.cbutton.which=fixturePad;
        filterPad.cbutton.button=SDL_CONTROLLER_BUTTON_RIGHTSHOULDER;push(filterPad);push(filterPad);drain();
        check(app.terrainFilterRequested==4,"right shoulder selects next distinct capped level once");
        filterPad.type=SDL_CONTROLLERBUTTONUP;push(filterPad);drain();
        filterPad.type=SDL_CONTROLLERBUTTONDOWN;filterPad.cbutton.which=fixturePad+1;push(filterPad);drain();
        check(app.terrainFilterRequested==4,"unowned pad filter press ignored");
        check(app.game->position().x==filterPosition.x&&app.game->position().z==filterPosition.z&&hp()==filterHp,
              "terrain filter is presentation-only");
        app.back();app.width=640;app.height=420;
        check(!app.game&&app.menuY()+374<=app.height,"filter title row fits 640x420");
        const float fx=float(app.menuX()+20)/app.width,fy=float(app.menuY()+350)/app.height;
        pushFinger(SDL_FINGERDOWN,fixtureFinger,fx,fy);pushFinger(SDL_FINGERUP,fixtureFinger,fx,fy);drain();
        check(app.terrainFilterRequested==1,"title touch wraps to trilinear at the cap");
        app.terrainFilterState.supported=false;
        pushFinger(SDL_FINGERDOWN,fixtureFinger,fx,fy);pushFinger(SDL_FINGERUP,fixtureFinger,fx,fy);drain();
        check(app.terrainFilterRequested==1,"unavailable filter tap does not change request");
        app.terrainFilterState.supported=true;app.terrainFilterState.verified=false;
        pushKey(SDL_SCANCODE_F6,true);pushKey(SDL_SCANCODE_F6,false);drain();
        check(app.terrainFilterRequested==1,"unverified sampler state is not cycled");
        app.closePad();
    }
    SDL_Quit();
    std::cout<<"SDL input edges: "<<checks<<" checks; "<<(valid?"PASS":"FAIL")<<" (synthetic event queue and fixed simulation, not device latency)\n";
    return valid?0:1;
}

}
int main(int argc,char** argv){
    if(argc==2&&std::string(argv[1])=="--input-edge-smoke")return runInputEdgeSmoke();
    if(argc==2&&std::string(argv[1])=="--actor-world-cache-smoke"){
        RenderScratch scratch(false,false,false,false);
        return fittedVambracePoseSmoke()&&actorWorldCacheSmoke(scratch,nullptr,nullptr)?0:1;
    }
    bool indexedForestTemplates=true,indexedForestCards=false,indexedRockTemplates=true,indexedFernTemplates=true,indexedGrassTemplate=true,grassTerrainLane=false,linearOpaqueAerial=true,contrastDaylight=false,veinedCanopy=true,sculptedClouds=true,filterCycleSmoke=false,highShadowResolution=false,variedRocks=false,rockContactPigment=false,scenicGrass=false,timeStaticGroups=false;std::optional<bool> indexedStaticCasters;
    bool scaledForestNormal=false,smoke=false,touchSmoke=false,motionSmoke=false,noInterpolation=false,profile=false,forceSoftware=false,requireGpu=false,noShadows=false,noCulling=false,orbitSmoke=false,noRelief=false,noLod=false,noAtmosphere=false,skyFirst=false,noCover=false,noMulti=false,noPhoto=false,noMeadow=false,turfMeadow=true,photoGrassBlades=false,bakedGrassPigment=true,noDense=false,noGrassCache=false,legacyTrees=false,fullTreeShadows=false,noLeafCards=false,noScenery=false,fullRockShadows=false,noScannedRock=false,noPhotoLeaves=false,solidCanopy=false,noPhotoFerns=false,noStaticShadowCache=false,legacyLandscape=false,fullMeadowSampling=false,noDistantForest=false,fullForestLod=false,noPhotoStone=false,legacyBoars=false,noForestImpostors=false,legacyGate=false,legacyPlayer=false,legacyHead=false,legacyMeadow=false,legacyRoots=false,noPhotoBark=false,legacyGrassLight=false,uncachedProfiles=false,unifiedMaterialShader=false,discardSceneDepth=false,legacyBranches=false,legacyAerial=false,actorLod=false,legacyCasterStream=false,legacyClouds=false,refinedFlowers=false,flowerLod=false,legacyTufts=false,refinedTrim=false,weatherStone=true,erodedHills=true,naturalForest=true,wideForest=true,layeredConifer=false,compactConifer=true,roundedConifer=true,coherentConifer=true,microfacetMetal=true,forgeDetail=true,hammeredForge=true,pebbledLeather=true,sweptHair=true,humanSkin=true,terrainShader=true,partialShadow=true,importedHeadRequested=true,adaptiveHead=true,fittedCuirass=true,naturalGait=true,articulatedArms=true,coherentTorso=true,fittedBoots=true,fittedGloves=true,fittedTassets=true,fittedPauldrons=true,eyeLight=true,hillDetail=true,terrainSky=true,clusteredBroadleaf=true,highForestAtlas=true,woodlandSky=true,wornRoad=true,beveledCurbs=true,fineGrass=true,spreadGrass=false,terrainShadowReject=false,fastMeadowFrame=true,refinedStaticRanges=true;std::string shot;unsigned startupScale=0;
    bool reuseActorWorld=true,reusePlayerChunks=true,seamlessGrass=true,fittedVambraces=true,rootContact=false,bilinearShadow=false,fineLeaf=true,staticIndex=true,foliageIndex=true,scenicMineral=false,wideFoliageIndex=false,edgeResolve=false,coherentHills=true;
    aincrad_render::BenchSettings bench;bool benchOption=false;unsigned meshFrames=0,terrainAnisotropy=1;
    bool economyTrim=false,sharedTrimPlane=true,closeCamera=false,layeredImportedHair=true,economyFlowers=true,variedCrowns=true,clusteredWoodland=true,groveFloor=false,scrub=false,sculptedArch=false,scenicMosaic=true,rockApron=true,chamferedShaft=true;
    for(int i=1;i<argc;i++){std::string a=argv[i];if(a=="--terrain-aniso"){
        if(i+1>=argc){std::cerr<<"--terrain-aniso expects 1, 2, 4, 8 or 16\n";return 2;}
        const auto v=aincrad_render::boundedUnsigned(argv[++i],1,16);
        if(!v||!aincrad_render::terrain_filter::valid(*v)){std::cerr<<"--terrain-aniso expects 1, 2, 4, 8 or 16\n";return 2;}terrainAnisotropy=*v;
    }else if(a=="--static-cull-benchmark")timeStaticGroups=true;else if(a=="--scenic-grass")scenicGrass=true;else if(a=="--no-scenic-grass")scenicGrass=false;else if(a=="--varied-rocks")variedRocks=true;else if(a=="--uniform-rocks")variedRocks=false;else if(a=="--rock-contact-pigment")rockContactPigment=true;else if(a=="--legacy-rock-contact")rockContactPigment=false;else if(a=="--high-shadow-resolution")highShadowResolution=true;else if(a=="--standard-shadow-resolution")highShadowResolution=false;else if(a=="--scenic-mosaic")scenicMosaic=true;else if(a=="--legacy-scenic-pigment")scenicMosaic=false;else if(a=="--rock-apron")rockApron=true;else if(a=="--legacy-rock-apron")rockApron=false;else if(a=="--terrain-filter-cycle-smoke"){filterCycleSmoke=true;smoke=true;requireGpu=true;}else if(a=="--indexed-static-casters")indexedStaticCasters=true;else if(a=="--legacy-static-casters")indexedStaticCasters=false;else if(a=="--sculpted-arch")sculptedArch=true;else if(a=="--legacy-arch-blocks")sculptedArch=false;else if(a=="--understory")scrub=true;else if(a=="--legacy-understory")scrub=false;else if(a=="--grove-floor")groveFloor=true;else if(a=="--legacy-grove-floor")groveFloor=false;else if(a=="--clustered-woodland")clusteredWoodland=true;else if(a=="--ring-woodland")clusteredWoodland=false;else if(a=="--indexed-forest-templates")indexedForestTemplates=true;else if(a=="--array-forest-templates"){indexedForestTemplates=false;indexedForestCards=false;}else if(a=="--indexed-forest-cards")indexedForestCards=true;else if(a=="--array-forest-cards")indexedForestCards=false;else if(a=="--indexed-photo-templates"){indexedRockTemplates=true;indexedFernTemplates=true;}else if(a=="--array-photo-templates"){indexedRockTemplates=false;indexedFernTemplates=false;}else if(a=="--array-rock-templates")indexedRockTemplates=false;else if(a=="--array-fern-templates")indexedFernTemplates=false;else if(a=="--indexed-grass-template")indexedGrassTemplate=true;else if(a=="--array-grass-template")indexedGrassTemplate=false;else if(a=="--chamfered-shafts")chamferedShaft=true;else if(a=="--legacy-shafts")chamferedShaft=false;else if(a=="--sculpted-sword")sculptedSword=true;else if(a=="--legacy-sword")sculptedSword=false;else if(a=="--grass-terrain-lane")grassTerrainLane=true;else if(a=="--mixed-terrain-lane")grassTerrainLane=false;else if(a=="--linear-opaque-aerial")linearOpaqueAerial=true;else if(a=="--legacy-opaque-aerial")linearOpaqueAerial=false;else if(a=="--contrast-daylight")contrastDaylight=true;else if(a=="--legacy-daylight")contrastDaylight=false;else if(a=="--veined-canopy")veinedCanopy=true;else if(a=="--legacy-canopy-pigment")veinedCanopy=false;else if(a=="--sculpted-clouds")sculptedClouds=true;else if(a=="--legacy-volume-clouds")sculptedClouds=false;else if(a=="--authored-armor-pigment")authoredArmorPigment=true;else if(a=="--legacy-armor-pigment")authoredArmorPigment=false;else if(a=="--varied-tree-crowns")variedCrowns=true;else if(a=="--uniform-tree-crowns")variedCrowns=false;else if(a=="--layered-imported-hair")layeredImportedHair=true;else if(a=="--legacy-imported-hair")layeredImportedHair=false;else if(a=="--close-camera")closeCamera=true;else if(a=="--wide-camera")closeCamera=false;else if(a=="--shared-trim-normals")sharedTrimPlane=true;else if(a=="--split-trim-normals")sharedTrimPlane=false;else if(a=="--sloped-tower-trim"){economyTrim=true;refinedTrim=false;}else if(a=="--box-tower-trim"){economyTrim=false;refinedTrim=false;}else if(a=="--coherent-hills")coherentHills=true;else if(a=="--analytic-hill-normals")coherentHills=false;else if(a=="--edge-resolve")edgeResolve=true;else if(a=="--legacy-resolve")edgeResolve=false;else if(a=="--smoke")smoke=true;else if(a=="--touch-smoke"){smoke=true;touchSmoke=true;}else if(a=="--motion-smoke"){smoke=true;motionSmoke=true;}else if(a=="--no-interpolation")noInterpolation=true;else if(a=="--profile")profile=true;else if(a=="--software")forceSoftware=true;else if(a=="--gpu")requireGpu=true;else if(a=="--no-shadows")noShadows=true;else if(a=="--bilinear-shadow")bilinearShadow=true;else if(a=="--legacy-shadow-filter")bilinearShadow=false;else if(a=="--no-static-shadow-cache")noStaticShadowCache=true;else if(a=="--partial-static-shadow")partialShadow=true;else if(a=="--full-static-shadow-copy")partialShadow=false;else if(a=="--discard-scene-depth")discardSceneDepth=true;else if(a=="--no-culling")noCulling=true;else if(a=="--no-material-relief")noRelief=true;else if(a=="--no-vegetation-lod")noLod=true;else if(a=="--no-atmosphere")noAtmosphere=true;else if(a=="--legacy-aerial")legacyAerial=true;else if(a=="--actor-lod")actorLod=true;else if(a=="--legacy-caster-stream")legacyCasterStream=true;else if(a=="--legacy-clouds")legacyClouds=true;else if(a=="--refined-flowers"){refinedFlowers=true;flowerLod=false;}else if(a=="--adaptive-flowers"){refinedFlowers=false;flowerLod=true;}else if(a=="--economy-flowers"){economyFlowers=true;refinedFlowers=false;flowerLod=false;}else if(a=="--legacy-flowers"){economyFlowers=false;refinedFlowers=false;flowerLod=false;}else if(a=="--sky-first")skyFirst=true;else if(a=="--no-ground-cover")noCover=true;else if(a=="--no-multi-draw")noMulti=true;else if(a=="--no-photo-ground")noPhoto=true;else if(a=="--no-photo-stone")noPhotoStone=true;else if(a=="--legacy-boars")legacyBoars=true;else if(a=="--legacy-gate")legacyGate=true;else if(a=="--dressed-trim")refinedTrim=true;else if(a=="--legacy-trim"){refinedTrim=false;economyTrim=false;}else if(a=="--weathered-stone")weatherStone=true;else if(a=="--legacy-stone-weather")weatherStone=false;else if(a=="--microfacet-metal")microfacetMetal=true;else if(a=="--legacy-metal-light")microfacetMetal=false;else if(a=="--forge-micro-detail")forgeDetail=true;else if(a=="--legacy-forge-detail")forgeDetail=false;else if(a=="--legacy-forge-grain")hammeredForge=false;else if(a=="--hammered-forge")hammeredForge=true;else if(a=="--pebbled-leather")pebbledLeather=true;else if(a=="--legacy-leather-grain")pebbledLeather=false;else if(a=="--terrain-sky-occlusion")terrainSky=true;else if(a=="--legacy-terrain-sky")terrainSky=false;else if(a=="--beveled-curbs")beveledCurbs=true;else if(a=="--legacy-curbs")beveledCurbs=false;else if(a=="--worn-road")wornRoad=true;else if(a=="--legacy-road-wear")wornRoad=false;else if(a=="--woodland-contact")rootContact=true;else if(a=="--legacy-woodland-contact")rootContact=false;else if(a=="--woodland-sky")woodlandSky=true;else if(a=="--legacy-woodland-sky")woodlandSky=false;else if(a=="--scenic-mineral")scenicMineral=true;else if(a=="--legacy-scenic-mineral")scenicMineral=false;else if(a=="--hill-detail")hillDetail=true;else if(a=="--legacy-hill-detail")hillDetail=false;else if(a=="--eroded-hills")erodedHills=true;else if(a=="--legacy-hill-palette")erodedHills=false;else if(a=="--legacy-player")legacyPlayer=true;else if(a=="--legacy-head")legacyHead=true;else if(a=="--imported-head")importedHeadRequested=true;else if(a=="--procedural-head")importedHeadRequested=false;else if(a=="--full-head")adaptiveHead=false;else if(a=="--legacy-cuirass")fittedCuirass=false;else if(a=="--fitted-cuirass")fittedCuirass=true;else if(a=="--legacy-gait")naturalGait=false;else if(a=="--contact-gait")naturalGait=true;else if(a=="--legacy-arms")articulatedArms=false;else if(a=="--articulated-arms")articulatedArms=true;else if(a=="--legacy-torso")coherentTorso=false;else if(a=="--coherent-torso")coherentTorso=true;else if(a=="--legacy-boots")fittedBoots=false;else if(a=="--fitted-boots")fittedBoots=true;else if(a=="--fitted-gloves")fittedGloves=true;else if(a=="--legacy-gloves")fittedGloves=false;else if(a=="--fitted-tassets")fittedTassets=true;else if(a=="--legacy-tassets")fittedTassets=false;else if(a=="--fitted-pauldrons")fittedPauldrons=true;else if(a=="--legacy-pauldrons")fittedPauldrons=false;else if(a=="--fitted-vambraces")fittedVambraces=true;else if(a=="--legacy-vambraces")fittedVambraces=false;else if(a=="--eye-light")eyeLight=true;else if(a=="--legacy-eye-light")eyeLight=false;else if(a=="--adaptive-head")adaptiveHead=true;else if(a=="--swept-hair")sweptHair=true;else if(a=="--legacy-hair-shape"){sweptHair=false;importedHeadRequested=false;}else if(a=="--human-skin-light")humanSkin=true;else if(a=="--legacy-skin-light")humanSkin=false;else if(a=="--legacy-meadow")legacyMeadow=true;else if(a=="--legacy-roots")legacyRoots=true;else if(a=="--legacy-branches")legacyBranches=true;else if(a=="--no-photo-bark")noPhotoBark=true;else if(a=="--photo-grass-blades"){photoGrassBlades=true;bakedGrassPigment=false;}else if(a=="--baked-grass-pigment"){bakedGrassPigment=true;photoGrassBlades=false;}else if(a=="--legacy-grass-pigment"){photoGrassBlades=false;bakedGrassPigment=false;}else if(a=="--legacy-grass-light")legacyGrassLight=true;else if(a=="--legacy-tufts")legacyTufts=true;else if(a=="--seamless-meadow-anchors")seamlessGrass=true;else if(a=="--legacy-meadow-anchors")seamlessGrass=false;else if(a=="--spread-meadow")spreadGrass=true;else if(a=="--legacy-meadow-spread")spreadGrass=false;else if(a=="--fine-meadow-blades")fineGrass=true;else if(a=="--legacy-meadow-blades")fineGrass=false;else if(a=="--uncached-player-chunks")reusePlayerChunks=false;else if(a=="--cached-player-chunks")reusePlayerChunks=true;else if(a=="--uncached-actor-world")reuseActorWorld=false;else if(a=="--cached-actor-world")reuseActorWorld=true;else if(a=="--uncached-profiles")uncachedProfiles=true;else if(a=="--unified-material-shader")unifiedMaterialShader=true;else if(a=="--indexed-static")staticIndex=true;else if(a=="--legacy-static-arrays")staticIndex=false;else if(a=="--wide-foliage-index")wideFoliageIndex=true;else if(a=="--legacy-wide-foliage")wideFoliageIndex=false;else if(a=="--indexed-foliage")foliageIndex=true;else if(a=="--legacy-foliage-arrays")foliageIndex=false;else if(a=="--refined-static-ranges")refinedStaticRanges=true;else if(a=="--legacy-static-ranges")refinedStaticRanges=false;else if(a=="--analytic-meadow-frame")fastMeadowFrame=true;else if(a=="--legacy-meadow-frame")fastMeadowFrame=false;else if(a=="--terrain-shadow-reject")terrainShadowReject=true;else if(a=="--legacy-terrain-shadow")terrainShadowReject=false;else if(a=="--terrain-shader")terrainShader=true;else if(a=="--legacy-terrain-shader")terrainShader=false;else if(a=="--turf-meadow")turfMeadow=true;else if(a=="--legacy-meadow-material")turfMeadow=false;else if(a=="--no-photo-meadow")noMeadow=true;else if(a=="--full-meadow-sampling")fullMeadowSampling=true;else if(a=="--no-dense-grass")noDense=true;else if(a=="--no-grass-cache")noGrassCache=true;else if(a=="--solid-canopy")solidCanopy=true;else if(a=="--no-photo-ferns")noPhotoFerns=true;else if(a=="--fine-leaf-spray")fineLeaf=true;else if(a=="--legacy-leaf-spray")fineLeaf=false;else if(a=="--no-photo-leaves")noPhotoLeaves=true;else if(a=="--no-scanned-rocks")noScannedRock=true;else if(a=="--full-rock-shadows")fullRockShadows=true;else if(a=="--no-scenery")noScenery=true;else if(a=="--no-leaf-cards")noLeafCards=true;else if(a=="--legacy-trees")legacyTrees=true;else if(a=="--legacy-landscape")legacyLandscape=true;else if(a=="--no-distant-forest")noDistantForest=true;else if(a=="--full-forest-lod")fullForestLod=true;else if(a=="--no-forest-impostors")noForestImpostors=true;else if(a=="--natural-forest-impostors")naturalForest=true;else if(a=="--legacy-forest-impostors")naturalForest=false;else if(a=="--wide-forest-impostors")wideForest=true;else if(a=="--legacy-forest-band")wideForest=false;else if(a=="--scaled-forest-normal")scaledForestNormal=true;else if(a=="--reference-forest-normal")scaledForestNormal=false;else if(a=="--high-forest-atlas")highForestAtlas=true;else if(a=="--legacy-forest-atlas-resolution")highForestAtlas=false;else if(a=="--clustered-broadleaf")clusteredBroadleaf=true;else if(a=="--legacy-distant-broadleaf")clusteredBroadleaf=false;else if(a=="--coherent-conifers")coherentConifer=true;else if(a=="--split-conifer-normals")coherentConifer=false;else if(a=="--rounded-conifers")roundedConifer=true;else if(a=="--flat-conifers")roundedConifer=false;else if(a=="--layered-conifers"){layeredConifer=true;compactConifer=false;}else if(a=="--compact-conifers"){layeredConifer=false;compactConifer=true;}else if(a=="--legacy-conifers"){layeredConifer=false;compactConifer=false;}else if(a=="--full-tree-shadows")fullTreeShadows=true;else if(a=="--orbit-smoke"){smoke=true;orbitSmoke=true;}else if(a=="--mesh-benchmark"&&i+1<argc){
        const auto v=aincrad_render::boundedUnsigned(argv[++i],96,20000);
        if(!v){std::cerr<<"--mesh-benchmark expects 96..20000 poses\n";return 2;}meshFrames=*v;
    }else if(a=="--benchmark"&&i+1<argc){
        const auto v=aincrad_render::boundedUnsigned(argv[++i],60,3600);
        if(!v){std::cerr<<"--benchmark expects 60..3600 frames\n";return 2;}bench.frames=*v;
    }else if(a=="--benchmark-warmup"&&i+1<argc){
        const auto v=aincrad_render::boundedUnsigned(argv[++i],30,600);
        if(!v){std::cerr<<"--benchmark-warmup expects 30..600 frames\n";return 2;}bench.warmup=*v;benchOption=true;
    }else if(a=="--benchmark-cap"&&i+1<argc){
        const auto v=aincrad_render::boundedUnsigned(argv[++i],0,360);
        if(!v){std::cerr<<"--benchmark-cap expects 0..360 FPS\n";return 2;}bench.cap=*v;benchOption=true;
    }else if(a=="--benchmark-size"&&i+1<argc){
        const auto v=aincrad_render::benchmarkSize(argv[++i]);
        if(!v){std::cerr<<"--benchmark-size expects WxH (640..3840 x 420..2160)\n";return 2;}
        bench.width=v->first;bench.height=v->second;benchOption=true;
    }else if(a=="--benchmark-no-vsync"){bench.vsync=false;benchOption=true;}
    else if(a=="--benchmark-touch"){bench.touch=true;benchOption=true;}
    else if(a=="--benchmark-no-gpu-timer"){bench.gpuTimer=false;benchOption=true;}
    else if(a=="--benchmark-gpu-passes"){
        if(bench.gpuPasses&&bench.gpuPass>=0){std::cerr<<"Choose all-pass or selected-pass timing\n";return 2;}
        bench.gpuPasses=true;benchOption=true;
    }else if(a=="--benchmark-gpu-pass"&&i+1<argc){
        if(bench.gpuPasses){std::cerr<<"Choose all-pass or selected-pass timing\n";return 2;}
        const std::string key=argv[++i];
        const auto& keys=aincrad_render::gpuPassKeys;
        const auto at=std::find_if(keys.begin(),keys.end(),[&](const char* p){return key==p;});
        if(at==keys.end()){
            std::cerr<<"--benchmark-gpu-pass expects one of:";for(auto p:keys)std::cerr<<" "<<p;std::cerr<<"\n";return 2;
        }
        bench.gpuPasses=true;bench.gpuPass=int(at-keys.begin());benchOption=true;
    }
    else if(a=="--benchmark-high-quality"){bench.highQuality=true;benchOption=true;}
    else if(a=="--benchmark-fixed-lod"){bench.fixedLod=true;benchOption=true;}
    else if(a=="--scale"&&i+1<argc){
        const std::string scale=argv[++i];
        if(scale=="70")startupScale=70;else if(scale=="85")startupScale=85;else if(scale=="100")startupScale=100;
        else{std::cerr<<"--scale must be 70, 85 or 100\n";return 2;}
    }else if(a=="--screenshot"&&i+1<argc)shot=argv[++i];else{std::cerr<<"Unknown argument\n";return 2;}}
    aincrad_render::shaders::contrastDaylight=contrastDaylight;
    aincrad_render::shaders::linearOpaqueAerial=linearOpaqueAerial;
    if(meshFrames){
        if(bench.frames||benchOption||smoke||profile||!shot.empty()||startupScale){
            std::cerr<<"Headless mesh benchmark cannot be combined with rendering options\n";return 2;
        }
        return runMeshBenchmark(meshFrames);
    }
    if((bench.frames&&(smoke||profile||!shot.empty()))||(!bench.frames&&benchOption)){
        std::cerr<<"Benchmark options require --benchmark and cannot be mixed with smoke/profile/screenshot\n";return 2;
    }
    if(bench.gpuPasses&&!bench.gpuTimer){std::cerr<<"--benchmark-gpu-passes requires the GPU timer\n";return 2;}
    if((bench.fixedLod&&!bench.highQuality)||(bench.highQuality&&(!requireGpu||forceSoftware||(startupScale!=70&&startupScale!=85)))){
        std::cerr<<"Controlled high-quality benchmark requires --gpu, --benchmark and --scale 70 or 85; fixed LOD also requires --benchmark-high-quality\n";return 2;
    }
    if(motionSmoke&&(touchSmoke||orbitSmoke||noInterpolation)){std::cerr<<"--motion-smoke requires interpolated keyboard smoke\n";return 2;}
    if(filterCycleSmoke&&(forceSoftware||touchSmoke||motionSmoke||(startupScale&&startupScale!=100))){
        std::cerr<<"Terrain filter cycle smoke requires the regular high-quality GPU fixture\n";return 2;
    }
    if(profile&&!smoke){std::cerr<<"--profile requires --smoke\n";return 2;}
    SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS,"0");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS|SDL_INIT_GAMECONTROLLER)!=0){std::cerr<<SDL_GetError()<<"\n";return 1;}
    if(forceSoftware&&requireGpu){SDL_Quit();std::cerr<<"Choose one backend\n";return 2;}
    App app(!legacyTrees,!noScenery,!legacyLandscape,!legacyGate,!legacyMeadow,!legacyRoots,!legacyBranches,refinedFlowers,flowerLod,refinedTrim,erodedHills,terrainSky,woodlandSky,wornRoad,beveledCurbs,rootContact,coherentHills,economyTrim,sharedTrimPlane,economyFlowers,variedCrowns,clusteredWoodland,groveFloor,scrub,sculptedArch,scenicMosaic,rockApron,chamferedShaft);app.cameraView=closeCamera?CameraView::Close:CameraView::Wide;app.reuseActorWorld=reuseActorWorld;app.reusePlayerChunks=reusePlayerChunks;app.fullTreeShadows=fullTreeShadows;app.fullRockShadows=fullRockShadows;app.shadows=!noShadows;app.culling=!noCulling;app.relief=!noRelief;app.lod=!noLod;app.atmosphere=!noAtmosphere;app.clearAerial=!legacyAerial;app.actorLodEnabled=actorLod;app.skyLast=!skyFirst;app.cover=!noCover;app.multi=!noMulti;app.photoGround=!noPhoto;app.photoMeadow=!noMeadow;app.denseGrass=!noDense;app.grassCache=!noGrassCache;app.leafCards=!noLeafCards;app.naturalBoars=!legacyBoars;app.craftedPlayer=!legacyPlayer;app.sculptedHead=!legacyHead;app.profileCache=!uncachedProfiles;app.sweptHair=sweptHair;app.humanSkin=humanSkin;app.fittedCuirass=fittedCuirass;app.naturalGait=naturalGait;app.articulatedArms=articulatedArms;app.coherentTorso=coherentTorso;app.fittedBoots=fittedBoots;app.fittedGloves=fittedGloves;app.fittedTassets=fittedTassets;app.fittedPauldrons=fittedPauldrons;app.eyeLight=eyeLight;app.fittedVambraces=fittedVambraces;if(startupScale)app.quality(startupScale);app.terrainFilterRequested=terrainAnisotropy;
    std::optional<ModelBuilder::ImportedHead> originalSmokeHead,originalSmokeCompact;
    if(importedHeadRequested&&!legacyPlayer&&!legacyHead){
        if(char* base=SDL_GetBasePath()){
            const std::string path=std::string(base)+"assets/";SDL_free(base);
            app.importedHead=ModelBuilder::loadImportedHead(path+"original_head.human",layeredImportedHair);
            if(app.importedHead&&adaptiveHead)app.compactHead=ModelBuilder::loadImportedHead(path+"original_head_compact.human",layeredImportedHair);
            if(smoke&&layeredImportedHair){
                if(app.importedHead)originalSmokeHead=ModelBuilder::loadImportedHead(path+"original_head.human",false);
                if(app.compactHead)originalSmokeCompact=ModelBuilder::loadImportedHead(path+"original_head_compact.human",false);
            }
        }
        app.adaptiveHead=adaptiveHead;
        std::cout<<"Compact CC0 head: "<<(app.compactHead?"loaded validated local asset":"disabled or unavailable; full head fallback")<<"\n";
        std::cout<<"Imported CC0 head: "<<(app.importedHead?"loaded validated local asset":"unavailable; procedural fallback")<<"\n";
    }
    SDL_Window* w=nullptr;
    SDL_GLContext context=nullptr;
    std::unique_ptr<aincrad_render::Gpu> gpu;
    SDL_Renderer* r=nullptr;
    int swapSetResult=0;
    if(!forceSoftware){
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
        w=SDL_CreateWindow("Project: Aincrad",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,int(bench.width),int(bench.height),
            SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|SDL_WINDOW_OPENGL);
        if(w)context=SDL_GL_CreateContext(w);
        if(context){
            try{
                std::vector<aincrad_render::Vertex> low,high,lowCast,highCast,trees;
                std::vector<aincrad_render::VegetationObject> treeRanges;
                std::vector<aincrad_render::SpatialRange> lowRanges,highRanges;
                std::array<std::vector<aincrad_render::DrawSpan>,4> stoneSpans;
                toGpuSpatial(app.renderScratch.lowTerrain,low,lowRanges,false,false,&stoneSpans[0]);toGpuSpatial(app.renderScratch.highTerrain,high,highRanges,false,false,&stoneSpans[1],refinedStaticRanges);
                toGpuVertices(app.renderScratch.lowTerrain.triangles,lowCast,true);
                toGpuVertices(app.renderScratch.highTerrain.triangles,highCast,true,!app.fullRockShadows);
                if(!app.fullRockShadows)for(const auto& t:app.renderScratch.lowTerrain.triangles)
                    if(t.surface==Surface::Rock&&t.castsShadow)appendGpuTriangle(t,highCast);
                toGpuVegetation(app.renderScratch.vegetation,trees,treeRanges);
                appendVegetationCasters(app.renderScratch.vegetation,lowCast,false);
                appendVegetationCasters(app.renderScratch.vegetation,highCast,true,app.organicTrees&&!app.fullTreeShadows);
                std::cout<<"Static shadow caster vertices low/high="<<lowCast.size()<<"/"<<highCast.size()<<"\n";
                std::optional<aincrad_render::GroundAsset> asset,stoneAsset,barkAsset;
                aincrad_render::MeadowAssetChoice meadow;
                std::optional<aincrad_render::scanned_rock::Asset> rockAsset;
                std::optional<aincrad_render::leaf_cards::Image> photoLeaves;
                std::optional<aincrad_render::grass_pigment::Asset> grassPigment;
                std::optional<aincrad_render::photo_fern::Asset> fernAsset;
                // The asset is installed beside the binary, independent of its
                // working directory and never fetched during game execution.
                if(char* base=SDL_GetBasePath()){
                    const std::string path=std::string(base)+"assets/";SDL_free(base);
                    asset=aincrad_render::loadGroundAsset(path+"rock_ground_02.ground");
                    meadow=aincrad_render::chooseMeadowAsset(path+"meadow_turf.ground",path+"ground037.ground",turfMeadow);
                    if(!noPhotoStone)stoneAsset=aincrad_render::loadGroundAsset(path+"stone_wall.ground");
                    if(!noPhotoBark&&!legacyTrees)barkAsset=aincrad_render::loadGroundAsset(path+"bark_brown_02.ground");
                    if(!noScannedRock&&!noScenery)rockAsset=aincrad_render::scanned_rock::load(path+"boulder_01.rock");
                    if(!noPhotoFerns&&!noScenery)fernAsset=aincrad_render::photo_fern::load(path+"fern_02.fern");
                    if(!noPhotoLeaves&&!legacyTrees)photoLeaves=aincrad_render::leaf_cards::loadPhoto(path+"tree_small_02.spray");
                    if(photoGrassBlades||bakedGrassPigment)grassPigment=aincrad_render::grass_pigment::load(path+"grass_blade.pigment");
                }
                gpu=std::make_unique<aincrad_render::Gpu>();gpu->useIndexedForestTemplates(indexedForestTemplates,indexedForestCards);gpu->useIndexedPhotoTemplates(indexedRockTemplates,indexedFernTemplates);gpu->useIndexedGrassTemplate(indexedGrassTemplate);gpu->useGrassTerrainLane(grassTerrainLane);gpu->useIndexedStaticCasters(indexedStaticCasters.value_or(!noStaticShadowCache),!indexedStaticCasters.has_value());gpu->init(low,high,lowCast,highCast,lowRanges,highRanges,trees,treeRanges,asset?&*asset:nullptr,meadow.asset?&*meadow.asset:nullptr,app.renderScratch.vegetation.cards,app.renderScratch.vegetation.cardRanges,photoLeaves?&*photoLeaves:nullptr,fullMeadowSampling,!unifiedMaterialShader,!legacyMeadow,!legacyGrassLight,!legacyTufts,weatherStone,microfacetMetal,forgeDetail,terrainShader,hammeredForge,pebbledLeather,hillDetail&&!legacyLandscape,woodlandSky&&!legacyMeadow,fineGrass,terrainShadowReject,fastMeadowFrame,seamlessGrass,rootContact,bilinearShadow,fineLeaf,staticIndex,foliageIndex,scenicMineral&&!legacyLandscape,wideFoliageIndex,spreadGrass,grassPigment?&*grassPigment:nullptr,bakedGrassPigment,sculptedClouds,scenicGrass&&!legacyLandscape&&!noScenery,veinedCanopy);
                app.syncTerrainFilter(gpu.get());
                if(edgeResolve)gpu->enableEdgeResolve();
                std::cout<<"Edge resolve requested="<<edgeResolve<<"; available="<<gpu->edgeResolveAvailable()<<"\n";
                gpu->staticShadowCache(!noStaticShadowCache);
                gpu->partialStaticShadow(partialShadow);gpu->highShadowResolution(highShadowResolution);
                gpu->discardSceneDepth(discardSceneDepth);gpu->usePackedCasterStream(!legacyCasterStream);gpu->useVolumeClouds(!legacyClouds);
                std::cout<<"Scaled depth discard: "<<gpu->sceneDepthDiscardPath()<<"; requested="<<gpu->sceneDepthDiscardRequested()<<"\n";
                std::cout<<"Material shaders: "<<(gpu->splitMaterialShaders()?"specialized environment and actors":"unified fallback/reference")
                    <<"; terrain specialization="<<gpu->terrainShaderAvailable()<<"\n";
                std::cout<<"Static shadow cache: "<<(gpu->staticShadowCacheAvailable()?"GLES3 color + depth copy":"full caster raster fallback")<<"\n";
                if(gpu->photoLeafAvailable()&&!solidCanopy&&!noLeafCards&&!legacyTrees){
                    const auto porous=makeVegetation(true,true,true,app.modernLandscape,app.naturalRoots,app.connectedBranches,app.adaptiveFlowers,app.variedCrowns,app.clusteredWoodland);
                    std::vector<aincrad_render::Vertex> photoTrees;
                    std::vector<aincrad_render::VegetationObject> photoRanges;
                    toGpuVegetation(porous,photoTrees,photoRanges);
                    gpu->initAiryCanopy(photoTrees,photoRanges,porous.cards,porous.cardRanges);
                }
                std::cout<<"Photo canopy: "<<(gpu->airyCanopyAvailable()?"layered airy variant":"original crowns")<<"\n";
                if(rockAsset){
                    // Preserve original static buffers as an exact fallback
                    // if the optional instanced material path cannot start.
                    std::vector<aincrad_render::scanned_rock::Placement> rocks;
                    std::vector<aincrad_render::Vertex> filtered,scannedCast;
                    std::vector<aincrad_render::SpatialRange> filteredRanges;
                    toGpuSpatial(app.renderScratch.highTerrain,filtered,filteredRanges,true,false,&stoneSpans[2],refinedStaticRanges);
                    toGpuVertices(app.renderScratch.highTerrain.triangles,scannedCast,true,true);
                    appendVegetationCasters(app.renderScratch.vegetation,scannedCast,true,app.organicTrees&&!app.fullTreeShadows);
                    for(const auto& p:aincrad_render::scenery::placements())if(p.kind==aincrad_render::scenery::Kind::Boulder||p.kind==aincrad_render::scenery::Kind::Pebble){
                        auto r=aincrad_render::scanned_rock::placement(*rockAsset,p,visualGroundHeight(p.x,p.z,app.modernLandscape),variedRocks);
                        rocks.push_back(r);
                        if(r.caster)for(const auto& v:rockAsset->tiers[app.fullRockShadows?2:0]){
                            auto q=aincrad_render::scanned_rock::rockTransform(r.instance,{v.x,v.y,v.z},variedRocks);
                            scannedCast.push_back({q.x,q.y,q.z,0,1,0,0,0,0,1});
                        }
                    }
                    gpu->initScannedRock(*rockAsset,rocks,filtered,filteredRanges,scannedCast,variedRocks,rockContactPigment);
                    std::cout<<"Scanned rock templates="<<rockAsset->tiers[0].size()/3<<"/"<<rockAsset->tiers[1].size()/3<<"/"<<rockAsset->tiers[2].size()/3
                        <<" triangles; "<<rocks.size()<<" placements; varied shape="<<variedRocks<<"; contact pigment="<<rockContactPigment<<"; static scanned caster vertices="<<scannedCast.size()<<"\n";
                }
                if(fernAsset){
                    std::vector<aincrad_render::photo_fern::Placement> ferns;
                    for(const auto& p:aincrad_render::scenery::placements())if(p.kind==aincrad_render::scenery::Kind::Fern)
                        ferns.push_back(aincrad_render::photo_fern::placement(*fernAsset,p,visualGroundHeight(p.x,p.z,app.modernLandscape)));
                    std::vector<aincrad_render::Vertex> filtered;
                    std::vector<aincrad_render::SpatialRange> ranges;
                    toGpuSpatial(app.renderScratch.highTerrain,filtered,ranges,gpu->scannedRockAvailable(),true,&stoneSpans[3],refinedStaticRanges);
                    gpu->initFerns(*fernAsset,ferns,filtered,ranges);
                }
                if(stoneAsset)gpu->initStone(*stoneAsset,stoneSpans,legacyGate?aincrad_render::stone_facing::shaftVertices:aincrad_render::gate_geometry::shaftPhotoVertices);
                std::cout<<"CC0 tower facing: "<<(gpu->stonePhotoAvailable()?"photo masonry":"original procedural fallback")<<"\n";
                if(barkAsset)gpu->initBark(*barkAsset);
                std::cout<<"CC0 tree bark: "<<(gpu->barkPhotoAvailable()?"photo material":"original procedural fallback")<<"\n";
                if(app.modernLandscape&&!noScenery&&!noDistantForest)gpu->initForest(fullForestLod,!noForestImpostors,naturalForest,wideForest,layeredConifer,compactConifer,clusteredBroadleaf,highForestAtlas,roundedConifer,scaledForestNormal,coherentConifer);
                std::cout<<"Distant woodland: "<<(gpu->distantForestAvailable()?"instanced original trees":"sparse backdrop fallback")<<"\n";
                std::cout<<"CC0 ferns: "<<(gpu->photoFernAvailable()?"instanced photo fronds":"original procedural fallback")<<"\n";
                std::cout<<"CC0 leaf spray: "<<(gpu->fineLeafAvailable()?"fine photo-derived compound":gpu->photoLeafAvailable()?"photo-derived":"original procedural fallback")<<"\n";
                std::cout<<"Scanned CC0 rock: "<<(gpu->scannedRockAvailable()?"instanced":"original procedural fallback")<<"\n";
                std::cout<<"CC0 ground texture: "<<(gpu->groundPhotoAvailable()?"loaded":"missing or invalid; procedural fallback")<<"\n";
                std::cout<<"CC0 grass pigment: "<<(gpu->grassPigmentAvailable()?"photo loaded":gpu->grassBakedAvailable()?"baked vertex color":"original blade colors")<<"\n";
                std::cout<<"CC0 meadow texture: "<<(gpu->meadowPhotoAvailable()?(meadow.source==aincrad_render::MeadowSource::Turf?"composite grass and litter":"Ground037 photo"):"unavailable; procedural fallback")<<"\n";
                if(gpu->isSoftware()&&!requireGpu){
                    std::cout<<"Software GL detected; using SDL fallback (override with --gpu)\n";
                    gpu.reset();forceSoftware=true;if(!startupScale&&!bench.frames)app.quality(85);
                }else{
                    if(smoke&&gpu->denseGrassAvailable()){
                        if(!gpu->denseGrassSmoke())throw std::runtime_error("Dense grass instancing readback failed");
                        if(!gpu->grassIndexedSmoke())throw std::runtime_error("Indexed grass template readback failed");
                        if(!gpu->grassLinearAerialSmoke())throw std::runtime_error("Grass linear aerial parity failed");
                        std::cout<<"Dense grass instance placement, color, cached redraw and wind readback: PASS\n";
                        if(gpu->bladeLightingAvailable()){
                            if(!gpu->grassLightSmoke())throw std::runtime_error("Blade lighting A/B readback failed");
                            std::cout<<"Dense grass blade frame lighting and exact silhouette: PASS\n";
                        }
                        if(!gpu->grassPigmentSmoke())throw std::runtime_error("Grass blade photo pigment readback failed");
                        if(!gpu->grassBakedSmoke())throw std::runtime_error("Grass baked pigment readback failed");
                    }
                    if(smoke&&gpu->scannedRockAvailable()){
                        if(!gpu->scannedRockSmoke())throw std::runtime_error("Scanned rock instance readback failed");
                        if(!rockAsset||!gpu->scannedRockIndexedSmoke(*rockAsset))throw std::runtime_error("Scanned rock indexed readback failed");
                        std::cout<<"Scanned rock placement, cached redraw and tangent relief readback: PASS\n";
                    }
                    if(smoke&&gpu->distantForestAvailable()){
                        if(!gpu->distantForestSmoke())throw std::runtime_error("Distant forest readback failed");
                        if(!gpu->forestIndexedSmoke(layeredConifer,compactConifer,clusteredBroadleaf,roundedConifer,coherentConifer))throw std::runtime_error("Indexed forest readback failed");
                        if(!gpu->forestScaledNormalSmoke(scaledForestNormal))throw std::runtime_error("Forest scaled normal parity failed");
                        if(roundedConifer&&compactConifer&&!gpu->roundedConiferSmoke(coherentConifer))throw std::runtime_error("Rounded conifer readback failed");
                        if(!gpu->clusteredBroadleafSmoke())throw std::runtime_error("Clustered broadleaf readback failed");
                        if(!gpu->wideForestSmoke())throw std::runtime_error("Wide forest band readback failed");
                        if(!gpu->highForestAtlasSmoke())throw std::runtime_error("High forest atlas readback failed");
                        std::cout<<"Distant forest instancing, silhouettes, LOD and cached redraw: PASS\n";
                    }
                    if(smoke&&gpu->photoFernAvailable()){
                        if(!gpu->photoFernSmoke())throw std::runtime_error("Photo fern instance readback failed");
                        if(!fernAsset||!gpu->photoFernIndexedSmoke(*fernAsset))throw std::runtime_error("Photo fern indexed readback failed");
                        std::cout<<"Photo fern placement and cached cutout readback: PASS\n";
                    }
                    if(smoke&&gpu->leafCardAvailable()){
                        if(!gpu->leafCardSmoke())throw std::runtime_error("Leaf cutout depth readback failed");
                        std::cout<<"Leaf cutout depth holes and order readback: PASS\n";
                    }
                    if(smoke&&!gpu->depthSmoke())throw std::runtime_error("Depth occlusion test failed");
                    if(smoke)std::cout<<"Depth occlusion order test: PASS\n";
                    if(smoke&&!gpu->multiDrawSmoke())throw std::runtime_error("Ordered multi-draw readback failed");
                    if(smoke&&!gpu->wideElementSmoke())throw std::runtime_error("Wide index span readback failed");
                    if(smoke)std::cout<<"Ordered multi-draw/fallback readback: PASS (arrays "
                        <<(gpu->multiDrawArraysAvailable()?"extension":"fallback")<<", elements "
                        <<(gpu->multiDrawElementsAvailable()?"extension":"fallback")<<")\n";
                    if(smoke&&!gpu->aerialSmoke())throw std::runtime_error("Aerial perspective reference readback failed");
                    if(smoke&&!gpu->opaqueAerialSmoke())throw std::runtime_error("Opaque linear aerial parity failed");
                    if(smoke&&!gpu->skySmoke())throw std::runtime_error("Sky depth/cloud readback failed");
                    if(smoke)std::cout<<"Sky depth/cloud readback: PASS\n";
                    if(smoke&&!gpu->materialSmoke())throw std::runtime_error("Material texture readback failed");
                    if(smoke)std::cout<<"Material texture readback: PASS\n";
                    if(smoke&&!gpu->canopySmoke())throw std::runtime_error("Canopy texture readback failed");
                    if(smoke&&!gpu->canopyPigmentSmoke(veinedCanopy))throw std::runtime_error("Canopy pigment readback failed");
                    if(smoke&&!gpu->daylightContrastSmoke())throw std::runtime_error("Daylight palette readback failed");
                    if(smoke)std::cout<<"Canopy texture readback: PASS\n";
                    if(smoke&&!gpu->rockSmoke())throw std::runtime_error("Natural rock material readback failed");
                    if(smoke&&!gpu->furSmoke())throw std::runtime_error("Directional fur material readback failed");
                    if(smoke&&!gpu->cutStoneSmoke())throw std::runtime_error("Dressed stone material readback failed");
                    if(smoke&&!gpu->stoneWeatherSmoke())throw std::runtime_error("Stone weathering isolation readback failed");
                    if(smoke&&!gpu->playerMaterialSmoke())throw std::runtime_error("Player crafted materials readback failed");
                    if(smoke&&!gpu->actorMaterialReflectionSmoke())throw std::runtime_error("Microfacet metal isolation readback failed");
                    if(smoke&&!gpu->actorMaterialReflectionSmoke(true))throw std::runtime_error("Forged micro-normal isolation readback failed");
                    if(smoke&&!gpu->actorMaterialReflectionSmoke(true,true))throw std::runtime_error("Hammered forge isolation readback failed");
                    if(smoke&&!gpu->actorMaterialReflectionSmoke(false,false,true))throw std::runtime_error("Pebbled leather isolation readback failed");
                    if(smoke&&!gpu->humanSkinSmoke())throw std::runtime_error("Human skin material isolation readback failed");
                    if(smoke&&!gpu->humanEyeSmoke())throw std::runtime_error("Human eye material isolation readback failed");
                    if(smoke&&!gpu->terrainSpecializationSmoke())throw std::runtime_error("Terrain specialization readback failed");
                    if(smoke&&!gpu->terrainSkySmoke())throw std::runtime_error("Terrain sky visibility readback failed");
                    if(smoke&&!gpu->materialSpecializationSmoke())throw std::runtime_error("Specialized material readback failed");
                    if(smoke)std::cout<<"Natural rock texture and relief readback: PASS\n";
                    if(smoke&&!gpu->reliefSmoke())throw std::runtime_error("Material relief readback failed");
                    if(smoke)std::cout<<"Material relief readback: PASS\n";
                    if(smoke&&gpu->groundPhotoAvailable()){
                        if(!gpu->photoGroundSmoke())throw std::runtime_error("CC0 ground readback failed");
                        if(!gpu->roadWearSmoke())throw std::runtime_error("Compacted gravel readback failed");
                        std::cout<<"CC0 ground isolated albedo/detail readback: PASS\n";
                    }
                    if(smoke&&gpu->stonePhotoAvailable()){
                        if(!gpu->stoneFacingSmoke())throw std::runtime_error("Stone wall photo/relief readback failed");
                        std::cout<<"Stone facing four-axis albedo/relief readback: PASS\n";
                    }
                    if(smoke&&gpu->meadowPhotoAvailable()){
                        if(!gpu->meadowSmoke())throw std::runtime_error("CC0 meadow readback failed");
                        std::cout<<"CC0 meadow albedo/detail and independent Earth readback: PASS\n";
                        if(!gpu->meadowDistanceSmoke())throw std::runtime_error("Meadow distance A/B readback failed");
                        if(!gpu->hillDetailSmoke())throw std::runtime_error("Scenic hillside detail readback failed");
                        if(!gpu->scenicMineralSmoke())throw std::runtime_error("Scenic mineral detail readback failed");
                        if(gpu->groundPhotoAvailable()&&!gpu->meadowPaletteSmoke())throw std::runtime_error("Meadow gravel fringe A/B readback failed");
                        std::cout<<"Meadow near/fade/far sampling equivalence readback: PASS\n";
                    }
                    if(smoke&&gpu->barkPhotoAvailable()){
                        if(!gpu->barkPhotoSmoke())throw std::runtime_error("CC0 tree bark chart/relief readback failed");
                        std::cout<<"CC0 tree bark chart, relief and fade readback: PASS\n";
                    }
                    if(smoke&&!gpu->weightedShadowSmoke())throw std::runtime_error("Bilinear PCF depth comparison failed");
                    if(smoke&&!gpu->shadowSmoke())throw std::runtime_error("Directional shadow readback failed");
                    if(smoke)std::cout<<"Directional shadow readback: PASS\n";
                    if(smoke&&gpu->staticShadowCacheAvailable()){
                        if(!gpu->staticShadowSmoke())throw std::runtime_error("Static shadow color/depth copy readback failed");
                        if(!gpu->partialShadowSmoke())throw std::runtime_error("Partial shadow restoration readback failed");
                        std::cout<<"Static shadow color/depth copy, occlusion, key/resize and reuse readback: PASS\n";
                    }
                    if(smoke&&gpu->edgeResolveAvailable()&&!gpu->edgeResolveSmoke())throw std::runtime_error("Edge resolve coverage readback failed");
                    if(smoke&&!gpu->uiSmoke())throw std::runtime_error("Compact overlay blend readback failed");
                    if(smoke)std::cout<<"Compact overlay blend readback: PASS\n";
                    if(smoke&&!gpu->indexedSmoke())throw std::runtime_error("Indexed mesh readback/version check failed");
                    if(smoke)std::cout<<"Indexed mesh readback/version check: PASS\n";
                    swapSetResult=SDL_GL_SetSwapInterval(bench.frames?int(bench.vsync):smoke?0:1);
                }
            }catch(const std::exception& error){std::cerr<<"GPU initialization: "<<error.what()<<"\n";gpu.reset();}
        }
        if(!gpu){
            if(context)SDL_GL_DeleteContext(context);
            context=nullptr;if(w)SDL_DestroyWindow(w);w=nullptr;
            if(requireGpu){std::cerr<<"Required GPU backend unavailable: "<<SDL_GetError()<<"\n";SDL_Quit();return 1;}
        }
    }
    if(!gpu){
        SDL_GL_ResetAttributes();
        w=SDL_CreateWindow("Project: Aincrad",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,int(bench.width),int(bench.height),SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
        if(!w){std::cerr<<SDL_GetError()<<"\n";SDL_Quit();return 1;}
        r=forceSoftware?nullptr:SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|((!bench.frames||bench.vsync)?SDL_RENDERER_PRESENTVSYNC:0));
        if(!r)r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);
        if(!r){std::cerr<<SDL_GetError()<<"\n";SDL_DestroyWindow(w);SDL_Quit();return 1;}
        if(bench.frames)swapSetResult=SDL_RenderSetVSync(r,int(bench.vsync));
        std::cout<<"SDL fallback renderer\n";
    }
    SDL_SetWindowMinimumSize(w,640,420);
    const auto cleanup=[&](){
        app.closePad();
        if(app.sceneTarget)SDL_DestroyTexture(app.sceneTarget);
        gpu.reset();if(context)SDL_GL_DeleteContext(context);
        if(r)SDL_DestroyRenderer(r);
        SDL_DestroyWindow(w);SDL_Quit();
    };
    if(bench.frames){const int result=runBenchmark(app,w,r,gpu.get(),bench,swapSetResult);cleanup();return result;}
    for(int i=0;i<SDL_NumJoysticks();i++)app.openPad(i);
    std::vector<double> renderMs,meshTimes,frameTimes;renderMs.reserve(160);meshTimes.reserve(160);frameTimes.reserve(160);SimulationClock clock;auto old=std::chrono::steady_clock::now();int frame=0;bool saved=shot.empty(),shadowToggleTest=true,shadowTierTest=true,modelTest=!smoke||((!originalSmokeHead||layeredHeadPoseSmoke(*originalSmokeHead,*app.importedHead))&&(!originalSmokeCompact||layeredHeadPoseSmoke(*originalSmokeCompact,*app.compactHead))&&cameraViewSmoke()&&variedTreeWorldSmoke()&&clusteredWoodlandSmoke()&&staticRangeSmoke(app.renderScratch.highTerrain,timeStaticGroups)&&curbMeshSmoke()&&economyFlowerMeshSmoke()&&economyTrimMeshSmoke()&&sharedTrimPlaneSmoke()&&coherentHillMeshSmoke()&&groveFloorMeshSmoke()&&rockApronMeshSmoke()&&scenicMosaicMeshSmoke()&&understoryMeshSmoke()&&chamferedShaftMeshSmoke()&&sculptedArchMeshSmoke()&&wornRoadMeshSmoke()&&woodlandContactMeshSmoke()&&sculptedSwordSmoke()&&fittedVambracePoseSmoke()&&fittedPauldronPoseSmoke()&&fittedTassetPoseSmoke()&&fittedGlovePoseSmoke()&&fittedBootPoseSmoke()&&torsoRigPoseSmoke()&&articulatedArmPoseSmoke()&&contactGaitPoseSmoke()&&armorPigmentSmoke()&&cuirassPoseSmoke()&&paddedJacketSmoke()&&craftedPoseSmoke()&&cuppedBoarEarSmoke()&&recessedBoarSnoutSmoke()&&attachedBoarEyeSmoke()&&clovenBoarHoofSmoke()&&articulatedBoarGaitSmoke()&&boarCoatSmoke()&&continuousBoarContourSmoke()&&boarUpperLegSmoke()&&adaptiveActorSmoke()&&actorWorldCacheSmoke(app.renderScratch,app.importedHead?&*app.importedHead:nullptr,app.compactHead?&*app.compactHead:nullptr)&&(!app.importedHead||(humanEyeTagSmoke(*app.importedHead)&&importedHeadPoseSmoke(*app.importedHead)&&riggedHeadEnvelopeSmoke(*app.importedHead)))&&(!app.compactHead||(humanEyeTagSmoke(*app.compactHead)&&importedHeadPoseSmoke(*app.compactHead)&&riggedHeadEnvelopeSmoke(*app.compactHead)&&headLodPoseSmoke(*app.importedHead,*app.compactHead))));
    bool motionTrace=true;unsigned smoothSamples=0,turnSamples=0;float previousPresentedZ=0,previousPresentedYaw=0;
    while(app.running){
        const int scripted=motionSmoke?frame/2:frame;
        const bool issue=!motionSmoke||frame%2==0;
        if(issue){
        if(touchSmoke){
            if(scripted==0)pushFinger(SDL_FINGERDOWN,4,.58f,.75f);
            if(scripted==1){pushFinger(SDL_FINGERUP,4,.58f,.75f);pushFinger(SDL_FINGERDOWN,5,.58f,.75f);}
            if(scripted==2)pushFinger(SDL_FINGERUP,5,.58f,.75f);
            if(scripted==2)pushFinger(SDL_FINGERDOWN,1,.40f,.38f);
            if(scripted==3)pushFinger(SDL_FINGERUP,1,.40f,.38f);
            if(scripted==4){pushFinger(SDL_FINGERDOWN,2,.19f,.78f);pushFinger(SDL_FINGERMOTION,2,.19f,.60f);}
            if(scripted==10)pushFinger(SDL_FINGERDOWN,6,.20f,.79f);
            if(scripted==30)pushFinger(SDL_FINGERUP,6,.20f,.79f);
            if(scripted==32)pushFinger(SDL_FINGERDOWN,7,.89f,.16f);
            if(scripted==33)pushFinger(SDL_FINGERUP,7,.89f,.16f);
            if(scripted==34){SDL_Event synthetic{};synthetic.type=SDL_FINGERDOWN;synthetic.tfinger.touchId=SDL_MOUSE_TOUCHID;synthetic.tfinger.fingerId=8;synthetic.tfinger.x=.94f;synthetic.tfinger.y=.09f;SDL_PushEvent(&synthetic);}
            if(scripted==64){pushFinger(SDL_FINGERUP,2,.19f,.60f);pushFinger(SDL_FINGERDOWN,3,.90f,.80f);app.quality(70);}
        }
        else if(smoke){if(scripted==0){for(auto key:{SDL_SCANCODE_DOWN,SDL_SCANCODE_DOWN,SDL_SCANCODE_P,SDL_SCANCODE_RETURN,SDL_SCANCODE_UP,SDL_SCANCODE_UP}){pushKey(key,true);pushKey(key,false);}}if(scripted==2)pushKey(SDL_SCANCODE_RETURN,true);if(scripted==3)pushKey(SDL_SCANCODE_RETURN,false);if(scripted==4)pushKey(SDL_SCANCODE_W,true);if(scripted==64){pushKey(SDL_SCANCODE_W,false);pushKey(SDL_SCANCODE_SPACE,true);}}
        if(orbitSmoke||motionSmoke){if(scripted==90)pushKey(SDL_SCANCODE_RIGHT,true);if(scripted==150)pushKey(SDL_SCANCODE_RIGHT,false);}
        if(smoke&&!touchSmoke&&(scripted==0||scripted==1)){pushKey(SDL_SCANCODE_F4,true);pushKey(SDL_SCANCODE_F4,false);}
        }
        SDL_Event event;while(SDL_PollEvent(&event))app.event(event);
        if(smoke&&issue&&scripted==0)shadowToggleTest=app.shadows==noShadows;
        if(smoke&&issue&&scripted==1)shadowToggleTest=shadowToggleTest&&(app.shadows==!noShadows);
        auto now=std::chrono::steady_clock::now();auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(now-old).count();old=now;
        const auto ticks=motionSmoke?clock.advance(frame%2?SimulationClock::tickNs-SimulationClock::tickNs/2:SimulationClock::tickNs/2):
            smoke?1:clock.advance(std::uint64_t(std::max<std::int64_t>(0,elapsed)));
        for(unsigned i=0;i<ticks;i++)app.step(1.f/60.f);
        int width,height;if(gpu)SDL_GL_GetDrawableSize(w,&width,&height);else SDL_GetRendererOutputSize(r,&width,&height);
        if(width<=0||height<=0){SDL_Delay(10);continue;}
        const auto drawStart=std::chrono::steady_clock::now();
        if(gpu)gpu->begin(width,height);
        const float alpha=(motionSmoke||(!smoke&&!noInterpolation))?float(clock.interpolation()):1.f;
        app.draw(r,gpu.get(),width,height,alpha);
        if(motionSmoke&&app.game){
            if(scripted>=7&&scripted<=60){
                const float delta=app.displayed.position.z-previousPresentedZ;
                motionTrace=motionTrace&&delta>.03f&&delta<.04f;++smoothSamples;
            }
            if(scripted>=93&&scripted<=146){
                const float delta=std::remainder(app.displayed.yaw-previousPresentedYaw,aincrad_render::poseTau);
                motionTrace=motionTrace&&delta>.016f&&delta<.021f;++turnSamples;
            }
            previousPresentedZ=app.displayed.position.z;previousPresentedYaw=app.displayed.yaw;
        }
        if(gpu)gpu->flush();
        if(filterCycleSmoke&&issue&&scripted==65&&gpu&&app.game){
            const unsigned savedFilter=app.terrainFilterRequested;
            const auto render=[&](unsigned request){
                app.terrainFilterRequested=request;
                gpu->begin(width,height);app.draw(r,gpu.get(),width,height,alpha);gpu->flush();
                return gpu->readCurrentRgba();
            };
            const auto before=render(1),sharper=render(4);
            const auto high=app.terrainFilterState;
            const auto after=render(1);
            const auto restored=app.terrainFilterState;
            std::size_t diff=0;
            if(before.size()==sharper.size())for(std::size_t k=0;k<before.size();k+=4){
                bool pixel=false;
                for(unsigned c=0;c<3;++c)pixel|=std::abs(int(before[k+c])-int(sharper[k+c]))>3;
                diff+=pixel;
            }
            const auto selected=render(savedFilter);
            const bool supported=high.supported&&high.available>1.f;
            const bool ok=!before.empty()&&before==after&&selected.size()==before.size()&&
                high.verified&&restored.verified&&restored.applied==1.f&&
                (supported?(high.applied==aincrad_render::terrain_filter::select(4,true,high.available)&&high.textures>0&&
                            restored.textures==high.textures&&diff>0):sharper==before)&&gpu->check();
            modelTest=modelTest&&ok;
            std::cout<<"Live terrain filter 1x->4x->1x: "<<diff<<" visibly changed pixels; exact restoration="<<(before==after)
                <<"; supported="<<supported<<"; "<<(ok?"PASS":"FAIL")<<"\n";
        }
        if(smoke&&issue&&app.game&&(scripted==63||scripted==65)){std::cout<<"Actor sample triangles="<<(gpu?app.renderScratch.gpuDynamic.indices.size()/3:app.renderScratch.dynamic.size())<<"\n";modelTest=modelTest&&(gpu?validModelMesh(app.renderScratch.gpuDynamic,app.importedHead&&app.detailed()?importedActorTriangleBudget:8500):
                    validModelMesh(app.renderScratch.dynamic,app.importedHead&&app.detailed()?importedActorTriangleBudget:8500))
            &&aincrad_render::completeRanges(app.renderScratch.actorRanges,gpu?app.renderScratch.gpuDynamic.indices.size():app.renderScratch.dynamic.size());}
        if(smoke&&issue&&gpu&&app.game&&(scripted==63||scripted==65)){
            const int expected=app.shadows&&app.settings.renderScale>70?(app.settings.renderScale==100?2:1):0;
            const int expectedSize=expected==2?(gpu->highShadowResolutionAvailable()?2048:1024):expected==1?512:0;
            shadowTierTest=shadowTierTest&&gpu->activeShadowQuality()==expected&&gpu->activeShadowResolution()==expectedSize;
        }
        if(profile&&app.game&&frame>=10){renderMs.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-drawStart).count());meshTimes.push_back(meshMs);}
        if(!shot.empty()&&(smoke?(issue&&scripted==(orbitSmoke?145:65)):frame==0)){
            if(gpu)saved=gpu->screenshot(shot);else{
            SDL_Surface* s=SDL_CreateRGBSurfaceWithFormat(0,width,height,32,SDL_PIXELFORMAT_ARGB8888);
            if(s){saved=SDL_RenderReadPixels(r,nullptr,s->format->format,s->pixels,s->pitch)==0&&SDL_SaveBMP(s,shot.c_str())==0;SDL_FreeSurface(s);}
            }
        }
        if(gpu){if(profile)gpu->finish();SDL_GL_SwapWindow(w);}else SDL_RenderPresent(r);
        if(profile&&app.game&&frame>=10)frameTimes.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-now).count());
        if(smoke&&issue&&scripted==0&&app.game){std::cerr<<"Offline menu launched a network session unexpectedly\n";cleanup();return 1;}
        if(smoke&&frame>=(motionSmoke?311:155)) {
            bool ok=(!motionSmoke||(motionTrace&&smoothSamples==108&&turnSamples==108&&clock.ticks()==156))&&modelTest&&shadowToggleTest&&shadowTierTest&&(!orbitSmoke||(app.game&&std::abs(app.game->yaw())>1.f))&&(touchSmoke?(app.touchVisible&&app.settings.renderScale==70&&(gpu?gpu->didScale():app.sceneTarget!=nullptr)):app.privatePerm)&&!app.perm&&app.selection==0&&app.game&&app.game->position().z>4.f&&app.game->position().z<4.4f&&saved&&app.game->defeats()>0&&(!gpu||gpu->check());
            if(gpu)std::cout<<"Shadow resolution requested high="<<gpu->highShadowResolutionRequested()<<" available="<<gpu->highShadowResolutionAvailable()<<" actual="<<gpu->activeShadowResolution()<<"\n";
            if(gpu)std::cout<<"Scaled depth discard calls during smoke: "<<gpu->sceneDepthDiscards()<<"\n";
            if(motionSmoke)std::cout<<"120 Hz synthetic presentation: "<<smoothSamples<<" half-tick moving samples, "<<turnSamples<<" orbit samples, "<<clock.ticks()<<" simulation ticks; "<<(motionTrace&&smoothSamples==108&&turnSamples==108&&clock.ticks()==156?"PASS":"FAIL")<<"\n";
            if(profile&&!renderMs.empty()){
                std::sort(renderMs.begin(),renderMs.end());
                std::sort(meshTimes.begin(),meshTimes.end());
                std::sort(frameTimes.begin(),frameTimes.end());
                std::cout<<"Frame work incl present, excl cap delay, ms: median="<<frameTimes[frameTimes.size()/2]<<" p95="<<frameTimes[(frameTimes.size()*95-1)/100]<<" (120 FPS budget 8.33 ms)\n";
                std::cout<<"Mesh preparation ms: median="<<meshTimes[meshTimes.size()/2]<<" p95="<<meshTimes[(meshTimes.size()*95-1)/100]<<"\n";
                if(gpu){
                    std::cout<<"Shadow maps updated="<<gpu->updatedShadows()<<" reused="<<gpu->reusedShadows()<<"\n";
                    std::cout<<"Static shadow bakes/copies/full draws="<<gpu->bakedStaticShadows()<<"/"<<gpu->copiedStaticShadows()<<"/"<<gpu->fullStaticShadowDraws()<<"; submitted static caster vertices="<<gpu->drawnStaticShadowVertices()<<"\n";
                    std::cout<<"Dynamic vertices="<<gpu->dynamicVertices()<<" indices="<<gpu->dynamicIndices()
                        <<" index uploads="<<gpu->uploadedTopologies()<<" reused="<<gpu->reusedTopologies()<<"\n";
                    std::cout<<"Airy canopy active="<<gpu->airyCanopyActive()<<"\n";
                    std::cout<<"Vegetation: "<<gpu->vegetationCounts()[0]<<" distant, "<<gpu->vegetationCounts()[1]<<" low, "<<gpu->vegetationCounts()[2]<<" high; vertices "<<gpu->vegetationSubmitted()-gpu->coverSubmitted()<<" / "<<gpu->vegetationBaseline()<<" (unculled previous preset)\n";
                    std::cout<<"Ground cover: "<<gpu->coverCounts()[1]<<" low, "<<gpu->coverCounts()[2]<<" high patches, "<<gpu->coverSubmitted()<<" vertices\n";
                    std::cout<<"Scanned rock active="<<gpu->scannedRockActive()<<"; instances/triangles/draws="<<gpu->scannedRockInstances()<<"/"<<gpu->scannedRockTriangles()<<"/"<<gpu->scannedRockDraws()<<"; bytes="<<gpu->scannedRockBytes()<<"\n";
                    std::cout<<"Photo tree bark tier="<<gpu->barkPhotoTier()<<"\n";
                    std::cout<<"Photo tower facing tier/vertices/draws="<<gpu->stonePhotoTier()<<"/"<<gpu->stoneFacingVertices()<<"/"<<gpu->stoneFacingDraws()<<"\n";
                    std::cout<<"Distant woodland instances/triangles/draws/bytes="<<gpu->distantForestInstances()<<"/"<<gpu->distantForestTriangles()<<"/"<<gpu->distantForestDraws()<<"/"<<gpu->distantForestBytes()<<"; ultra impostors="<<gpu->distantForestImpostors()<<"\n";
                    std::cout<<"Photo fern instances/triangles/draws/bytes="<<gpu->photoFernInstances()<<"/"<<gpu->photoFernTriangles()<<"/"<<gpu->photoFernDraws()<<"/"<<gpu->photoFernBytes()<<"\n";
                    std::cout<<"Leaf cards vertices/draws="<<gpu->leafCardVertices()<<"/"<<gpu->leafCardDraws()<<"\n";
                    std::cout<<"Dense grass active="<<gpu->denseGrassActive()<<"; low/high patches="<<gpu->denseGrassPatches()[0]<<"/"<<gpu->denseGrassPatches()[1]<<"; instances="<<gpu->denseGrassInstances()
                        <<"; triangles="<<gpu->denseGrassTriangles()<<"; instance upload bytes="<<gpu->denseGrassBytes()
                        <<"; draws="<<gpu->denseGrassDraws()<<"\n";
                    std::cout<<"Adaptive flower clusters low/high="<<gpu->flowerCounts()[1]<<"/"<<gpu->flowerCounts()[2]<<"; vertices="<<gpu->flowerSubmitted()<<"\n";
                    std::cout<<"Head LOD: "<<(app.headLodEnabled()?(app.headLod.full?"full camera / compact shadow":"compact camera / compact shadow"):"baseline")<<"\n";
                    std::cout<<"Actor LOD requested="<<app.actorLodEnabled<<"; full boar slots="<<std::count(app.renderScratch.actorLod.full.begin(),app.renderScratch.actorLod.full.end(),true)<<"/3 (hidden slots reset); independent caster indices="<<(app.actorLodEnabled?app.renderScratch.gpuActorCasters.indices.size():0)<<"\n";
                    std::cout<<"World draw API calls: "<<gpu->staticSubmissions()<<" static, "<<gpu->actorSubmissions()<<" actor (multi-draw "<<(app.multi?"allowed":"disabled")<<")\n";
                    std::cout<<"Static vertices submitted="<<gpu->staticSubmitted()<<" / "<<gpu->staticTotal()<<" in "<<gpu->staticDraws()<<" spans; actor indices submitted="<<gpu->actorSubmitted()<<" / "<<gpu->dynamicIndices()<<" in "<<gpu->actorDraws()<<" spans\n";
                }
                std::cout<<"CPU draw submission ms: n="<<renderMs.size()<<" median="<<renderMs[renderMs.size()/2]<<" p95="<<renderMs[(renderMs.size()*95-1)/100]<<"\n";
            }
            std::cout<<(ok?"SDL title -> solo selection -> third-person movement/render/combat: PASS":"SDL smoke test failed")<<"\n";
            cleanup();return ok?0:1;
        }
        ++frame;
        if(!smoke)capFrame(now,app.settings.frameLimit);
    }
    cleanup();return 0;
}
