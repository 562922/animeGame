#pragma once
#include "leaf_cards.hpp"
#include "scanned_rock.hpp"

namespace aincrad_render::photo_fern {
inline constexpr std::array<std::uint8_t,8> magic{'A','I','N','C','F','E','R','1'};
inline constexpr std::array<std::size_t,4> limits{330,810,330,810};
struct Vertex {float x,y,z,nx,ny,nz,u,v;};
static_assert(sizeof(Vertex)==32,"Fern template vertex format");
struct Asset {
    std::array<std::vector<Vertex>,4> meshes;
    std::array<Bounds,2> bounds;
    leaf_cards::Image atlas;
};
inline constexpr std::size_t headerSize=28;
inline constexpr std::size_t maxSize=headerSize+(330+810+330+810)*sizeof(Vertex)+leaf_cards::photoBytes;
inline std::optional<Asset> decode(const std::vector<std::uint8_t>& bytes){
    using scanned_rock::read32;using scanned_rock::readFloat;
    if(bytes.size()<headerSize+12*sizeof(Vertex)+leaf_cards::photoBytes||bytes.size()>maxSize||
        !std::equal(magic.begin(),magic.end(),bytes.begin())||
        groundChecksum(bytes.data()+12,bytes.size()-12)!=read32(bytes.data()+8))return std::nullopt;
    std::array<std::size_t,4> counts{};std::size_t total=0;
    for(unsigned i=0;i<4;i++){
        counts[i]=read32(bytes.data()+12+4*i);
        if(!counts[i]||counts[i]>limits[i]||counts[i]%3||(i%2&&counts[i]<=counts[i-1]))return std::nullopt;
        total+=counts[i];
    }
    if(bytes.size()!=headerSize+total*sizeof(Vertex)+leaf_cards::photoBytes)return std::nullopt;
    Asset asset;std::size_t pos=headerSize;
    for(unsigned i=0;i<4;i++){
        auto& mesh=asset.meshes[i];mesh.reserve(counts[i]);
        for(std::size_t k=0;k<counts[i];k++){
            std::array<float,8> v{};
            for(unsigned j=0;j<v.size();j++)v[j]=readFloat(bytes.data()+pos+4*j);
            pos+=sizeof(Vertex);
            if(!std::all_of(v.begin(),v.end(),[](float f){return std::isfinite(f);})||
                std::abs(v[0])>.90f||std::abs(v[2])>.90f||v[1]<-.03f||v[1]>1.3f||
                std::abs(v[3]*v[3]+v[4]*v[4]+v[5]*v[5]-1)>.015f||
                v[6]<-.001f||v[6]>1.001f||v[7]<-.001f||v[7]>1.001f)return std::nullopt;
            asset.bounds[i/2].include({v[0],v[1],v[2]});
            mesh.push_back({v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]});
        }
        for(std::size_t j=0;j<mesh.size();j+=3){
            const auto& a=mesh[j];const auto& b=mesh[j+1];const auto& c=mesh[j+2];
            const auto n=flora::cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
            if(flora::dot(n,n)<1e-14f)return std::nullopt;
        }
    }
    asset.atlas={leaf_cards::photoSize,{bytes.begin()+pos,bytes.end()}};
    const double coverage=double(leaf_cards::coverage(asset.atlas))/(leaf_cards::photoSize*leaf_cards::photoSize);
    if(coverage<.10||coverage>.28||!asset.bounds[0].valid()||!asset.bounds[1].valid())return std::nullopt;
    return asset;
}
inline std::optional<Asset> load(const std::string& path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return std::nullopt;
    const auto length=f.tellg();if(length<0||std::uint64_t(length)>maxSize)return std::nullopt;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    f.seekg(0);if(!f.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||f.peek()!=std::char_traits<char>::eof()||f.bad())return std::nullopt;
    return decode(bytes);
}
using Instance=scanned_rock::Instance;
struct Placement {Instance instance;Bounds bounds;unsigned variant;};
inline Placement placement(const Asset& a,const scenery::Placement& p,float ground){
    const auto variant=hash(p.seed+993)%2;
    const float angle=2*flora::pi*flora::random(p.seed+773);
    Placement out{{p.x,ground-.018f,p.z,p.scale,std::cos(angle),std::sin(angle)},{},variant};
    const auto& b=a.bounds[variant];
    for(float x:{b.lo.x,b.hi.x})for(float y:{b.lo.y,b.hi.y})for(float z:{b.lo.z,b.hi.z})
        out.bounds.include(scanned_rock::transform(out.instance,{x,y,z}));
    return out;
}
struct Selection {
    std::vector<unsigned char> near;
    std::array<std::vector<Instance>,4> visible;
    void reset(std::size_t n){near.assign(n,0);for(auto& v:visible){v.clear();v.reserve(n);}}
};
inline void select(const std::vector<Placement>& ferns,const Frustum& frustum,CullPoint eye,int height,bool culling,bool lod,Selection& state){
    if(state.near.size()!=ferns.size())state.reset(ferns.size());
    for(auto& v:state.visible)v.clear();
    for(std::size_t i=0;i<ferns.size();i++){
        const auto& fern=ferns[i];
        const float pixels=projectedExtent(fern.bounds,eye,height);
        state.near[i]=!lod||pixels>=(state.near[i]?48.f:62.f);
        if(!culling||frustum.visible(fern.bounds))state.visible[2*fern.variant+state.near[i]].push_back(fern.instance);
    }
}
} // namespace aincrad_render::photo_fern
