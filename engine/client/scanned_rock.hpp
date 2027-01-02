#pragma once
#include "ground_asset.hpp"
#include "scenery.hpp"
#include "vegetation_lod.hpp"
#include <cstring>

namespace aincrad_render::scanned_rock {
inline constexpr int textureSize=256;
inline constexpr std::size_t textureBytes=std::size_t(textureSize)*textureSize*4;
inline constexpr std::array<std::size_t,3> maxVertices{210,810,2430};
inline constexpr std::array<std::uint8_t,8> magic{'A','I','N','C','R','O','K','1'};
struct Vertex {
    float x,y,z,nx,ny,nz,tx,ty,tz,hand,u,v;
};
static_assert(sizeof(Vertex)==48,"Rock template uses 48-byte vertices");
struct Asset {
    std::array<std::vector<Vertex>,3> tiers; // fixed shadow/tiny, mid-distance, near
    std::array<std::vector<std::uint8_t>,2> textures; // color/AO, signed XY/rough
    Bounds bounds{};
};
inline std::uint32_t read32(const std::uint8_t* p)noexcept{
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
inline float readFloat(const std::uint8_t* p)noexcept{
    const auto bits=read32(p);float f{};static_assert(sizeof(float)==4,"Requires IEEE binary32");
    std::memcpy(&f,&bits,4);return f;
}
inline bool validVertex(const Vertex& v)noexcept{
    const float n=v.nx*v.nx+v.ny*v.ny+v.nz*v.nz,t=v.tx*v.tx+v.ty*v.ty+v.tz*v.tz;
    const float d=v.nx*v.tx+v.ny*v.ty+v.nz*v.tz;
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&
        std::abs(v.x)<=1.35f&&std::abs(v.z)<=1.35f&&v.y>=-.4f&&v.y<=1.25f&&
        std::isfinite(n)&&std::abs(n-1)<.015f&&std::isfinite(t)&&std::abs(t-1)<.015f&&
        std::isfinite(d)&&std::abs(d)<.025f&&(v.hand==1||v.hand==-1)&&
        std::isfinite(v.u)&&std::isfinite(v.v)&&v.u>=-.02f&&v.u<=1.02f&&v.v>=-.02f&&v.v<=1.02f;
}
inline std::optional<Asset> decode(const std::vector<std::uint8_t>& bytes){
    constexpr std::size_t header=24,minSize=header+2*textureBytes+9*sizeof(Vertex);
    constexpr std::size_t maxSize=header+2*textureBytes+(maxVertices[0]+maxVertices[1]+maxVertices[2])*sizeof(Vertex);
    if(bytes.size()<minSize||bytes.size()>maxSize||!std::equal(magic.begin(),magic.end(),bytes.begin()))return std::nullopt;
    if(groundChecksum(bytes.data()+12,bytes.size()-12)!=read32(bytes.data()+8))return std::nullopt;
    std::array<std::size_t,3> counts{};
    for(unsigned i=0;i<3;i++){
        counts[i]=read32(bytes.data()+12+i*4);
        if(!counts[i]||counts[i]>maxVertices[i]||counts[i]%3||(i&&counts[i]<=counts[i-1]))return std::nullopt;
    }
    if(bytes.size()!=header+(counts[0]+counts[1]+counts[2])*sizeof(Vertex)+2*textureBytes)return std::nullopt;
    Asset a;std::size_t cursor=header;
    for(unsigned i=0;i<3;i++){
        auto& tier=a.tiers[i];tier.reserve(counts[i]);
        for(std::size_t j=0;j<counts[i];j++){
            std::array<float,12> values{};
            for(unsigned k=0;k<values.size();k++)values[k]=readFloat(bytes.data()+cursor+k*4);
            Vertex v{values[0],values[1],values[2],values[3],values[4],values[5],values[6],values[7],values[8],values[9],values[10],values[11]};
            if(!validVertex(v))return std::nullopt;
            a.bounds.include({v.x,v.y,v.z});tier.push_back(v);cursor+=sizeof(Vertex);
        }
        for(std::size_t j=0;j<tier.size();j+=3){
            const auto& u=tier[j];const auto& v=tier[j+1];const auto& w=tier[j+2];
            const flora::Point ab{v.x-u.x,v.y-u.y,v.z-u.z},ac{w.x-u.x,w.y-u.y,w.z-u.z};
            const auto n=flora::cross(ab,ac);
            if(!std::isfinite(flora::dot(n,n))||flora::dot(n,n)<1e-14f)return std::nullopt;
        }
    }
    for(auto& texture:a.textures){texture.assign(bytes.begin()+cursor,bytes.begin()+cursor+textureBytes);cursor+=textureBytes;}
    if(!a.bounds.valid())return std::nullopt;
    return a;
}
inline std::optional<Asset> load(const std::string& path){
    constexpr std::size_t maxSize=24+2*textureBytes+(maxVertices[0]+maxVertices[1]+maxVertices[2])*sizeof(Vertex);
    std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return std::nullopt;
    const auto length=f.tellg();if(length<0||std::uint64_t(length)>maxSize)return std::nullopt;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    f.seekg(0);if(!f.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||f.peek()!=std::char_traits<char>::eof()||f.bad())return std::nullopt;
    return decode(bytes);
}
// Bake a damp mineral/ambient contact band into the existing photo-rock
// color+AO texture. UVs refer to the same material across all three mesh
// tiers, so conservative maximum surface height protects upper surfaces
// wherever simplification or UV overlap gives competing samples. No new
// map, attribute, per-instance data or fragment operation.
inline float rockContactWeight(float height) noexcept{
    const float t=std::clamp((height-.035f)/.39f,0.f,1.f);
    return 1.f-t*t*(3.f-2.f*t);
}
struct RockContactField {
    std::vector<float> heights;
    std::size_t covered{},gutter{};
};
inline RockContactField rockContactField(const Asset& asset){
    constexpr int size=textureSize;
    constexpr float unknown=-2.f;
    RockContactField field{std::vector<float>(std::size_t(size)*size,unknown),0,0};
    const auto edge=[](float ax,float ay,float bx,float by,float x,float y){
        return (bx-ax)*(y-ay)-(by-ay)*(x-ax);
    };
    for(const auto& tier:asset.tiers){
        // The normal runtime path uses the bounded, checksummed decoder.
        // Reject malformed in-memory triangles as well.
        if(tier.size()%3||tier.size()>maxVertices[2])return {};
        for(std::size_t i=0;i<tier.size();i+=3){
            const auto& a=tier[i];const auto& b=tier[i+1];const auto& c=tier[i+2];
            if(!validVertex(a)||!validVertex(b)||!validVertex(c))return {};
            const float ax=a.u*size-.5f,ay=a.v*size-.5f,bx=b.u*size-.5f,by=b.v*size-.5f,cx=c.u*size-.5f,cy=c.v*size-.5f;
            const float area=edge(ax,ay,bx,by,cx,cy);
            if(std::abs(area)<1e-6f)continue;
            const int loX=std::max(0,int(std::floor(std::min({ax,bx,cx})))),hiX=std::min(size-1,int(std::ceil(std::max({ax,bx,cx}))));
            const int loY=std::max(0,int(std::floor(std::min({ay,by,cy})))),hiY=std::min(size-1,int(std::ceil(std::max({ay,by,cy}))));
            for(int y=loY;y<=hiY;++y)for(int x=loX;x<=hiX;++x){
                const float wa=edge(bx,by,cx,cy,float(x),float(y))/area;
                const float wb=edge(cx,cy,ax,ay,float(x),float(y))/area,wc=1.f-wa-wb;
                if(std::min({wa,wb,wc})<-.00001f)continue;
                auto& h=field.heights[std::size_t(y)*size+x];
                if(h==unknown)++field.covered;
                h=std::max(h,wa*a.y+wb*b.y+wc*c.y);
            }
        }
    }
    // Conservative two-pixel padding for bilinear/trilinear filtering.
    // Never overwrite a mapped texel, and take the highest adjacent
    // surface at each successive distance so upper islands stay protected.
    for(unsigned pass=0;pass<2;++pass){
        auto next=field.heights;
        for(int y=0;y<size;++y)for(int x=0;x<size;++x){
            const auto k=std::size_t(y)*size+x;
            if(field.heights[k]!=unknown)continue;
            float h=unknown;
            for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
                const int u=x+dx,v=y+dy;
                if(u>=0&&u<size&&v>=0&&v<size)h=std::max(h,field.heights[std::size_t(v)*size+u]);
            }
            if(h!=unknown){next[k]=h;++field.gutter;}
        }
        field.heights.swap(next);
    }
    return field;
}
inline std::vector<std::uint8_t> rockContactColor(const Asset& asset){
    auto out=asset.textures[0];
    if(out.size()!=textureBytes)return out;
    const auto field=rockContactField(asset);
    if(field.heights.size()!=std::size_t(textureSize)*textureSize||!field.covered)return out;
    // Original color is only modulated near the root of the rock.
    // The AO alpha remains in its existing encoding; its diffuse-only
    // influence is already interpreted by the existing material shader.
    constexpr std::array<float,4> loss{.19f,.16f,.13f,.52f};
    for(std::size_t k=0;k<field.heights.size();++k){
        const float h=field.heights[k];
        if(h<-.5f)continue;
        const float damp=rockContactWeight(h);
        if(damp<=0.f)continue;
        for(unsigned chan=0;chan<4;++chan)
            out[k*4+chan]=std::uint8_t(std::lround(float(out[k*4+chan])*(1.f-loss[chan]*damp)));
    }
    return out;
}
struct Instance {float x,y,z,scale,cosine,sine;};
static_assert(sizeof(Instance)==24,"Compact rock instance");
struct Placement {Instance instance;Bounds bounds;bool caster;};
inline CullPoint transform(const Instance& i,CullPoint p){
    return {i.x+(i.cosine*p.x+i.sine*p.z)*i.scale,i.y+p.y*i.scale,i.z+(-i.sine*p.x+i.cosine*p.z)*i.scale};
}
// Rotation already contains two deterministic per-placement seed channels.
// Shape only the scanned rocks, not the forest/fern users of Instance.
// Entire LOD family and static shadow caster use the same local factors,
// preserving both placement anchors and the existing 24-byte instance.
inline CullPoint rockFactors(const Instance& i){
    return {1.f+.20f*i.cosine,.91f+.25f*i.sine,1.f-.20f*i.cosine};
}
inline CullPoint rockTransform(const Instance& i,CullPoint p,bool varied){
    if(varied){const auto f=rockFactors(i);p={p.x*f.x,p.y*f.y,p.z*f.z};}
    return transform(i,p);
}
inline Placement placement(const Asset& asset,const scenery::Placement& p,float ground,bool varied=false){
    const float angle=2*flora::pi*flora::random(p.seed+867);
    const Instance instance{p.x,ground,p.z,p.scale,std::cos(angle),std::sin(angle)};
    Placement out{instance,{},p.kind==scenery::Kind::Boulder};
    for(float x:{asset.bounds.lo.x,asset.bounds.hi.x})for(float y:{asset.bounds.lo.y,asset.bounds.hi.y})for(float z:{asset.bounds.lo.z,asset.bounds.hi.z})
        out.bounds.include(rockTransform(instance,{x,y,z},varied));
    return out;
}
struct Selection {
    std::vector<std::uint8_t> tiers;
    std::array<std::vector<Instance>,3> visible;
    void reset(std::size_t n){tiers.assign(n,0);for(auto& v:visible){v.clear();v.reserve(n);}}
};
inline void select(const std::vector<Placement>& rocks,const Frustum& frustum,CullPoint eye,int height,bool culling,bool lod,Selection& state){
    if(state.tiers.size()!=rocks.size())state.reset(rocks.size());
    for(auto& v:state.visible)v.clear();
    for(std::size_t i=0;i<rocks.size();i++){
        const auto& r=rocks[i];
        // Screen-space bounds, not world distance; hysteresis and a bounded
        // tier ceiling. Disabling LOD selects the near template.
        const float pixels=projectedExtent(r.bounds,eye,height);
        const auto prev=state.tiers[i];
        state.tiers[i]=!lod||pixels>=(prev==2?90.f:115.f)?2:pixels>=(prev>=1?30.f:40.f)?1:0;
        if(!culling||frustum.visible(r.bounds))state.visible[state.tiers[i]].push_back(r.instance);
    }
}
} // namespace aincrad_render::scanned_rock
