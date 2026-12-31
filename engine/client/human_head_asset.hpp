#pragma once
#include "ground_asset.hpp"
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <optional>

namespace aincrad_render::human_head {
// One bounded local asset, independent of the imported source format,
// offline authoring application, and runtime graphics API.
inline constexpr std::array<std::uint8_t,4> magic{'A','H','M','1'};
inline constexpr std::array<std::size_t,3> vertexLimits{1600,600,600};
inline constexpr std::array<std::size_t,3> triangleLimits{2000,500,650};
inline constexpr std::size_t maxBytes=128*1024,vertexBytes=36;
struct Vertex{
    std::array<float,3> p{},n{};
    std::array<float,2> uv{};
    std::array<std::uint8_t,4> rgba{};
};
struct Part{std::vector<Vertex> vertices;std::vector<std::uint16_t> indices;};
struct Asset{std::array<Part,3> parts;}; // skin, hair, authored eyes
inline std::uint32_t read32(const std::uint8_t* p)noexcept{
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
inline float readFloat(const std::uint8_t* p)noexcept{
    const auto bits=read32(p);float f{};
    static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559,"IEEE binary32 required");
    std::memcpy(&f,&bits,4);return f;
}
inline bool validVertex(const Vertex& v)noexcept{
    for(float x:v.p)if(!std::isfinite(x))return false;
    for(float x:v.n)if(!std::isfinite(x))return false;
    for(float x:v.uv)if(!std::isfinite(x)||x<0||x>1)return false;
    const float n=v.n[0]*v.n[0]+v.n[1]*v.n[1]+v.n[2]*v.n[2];
    return std::abs(v.p[0])<=.17f&&v.p[1]>=1.48f&&v.p[1]<=1.94f&&std::abs(v.p[2])<=.18f&&
        std::abs(n-1.f)<.002f&&v.rgba[3]==255;
}
inline bool validTriangle(const Vertex& a,const Vertex& b,const Vertex& c)noexcept{
    const std::array<float,3> x{c.p[0]-a.p[0],c.p[1]-a.p[1],c.p[2]-a.p[2]},
        y{b.p[0]-a.p[0],b.p[1]-a.p[1],b.p[2]-a.p[2]};
    const std::array<float,3> n{x[1]*y[2]-x[2]*y[1],x[2]*y[0]-x[0]*y[2],x[0]*y[1]-x[1]*y[0]};
    const float area=n[0]*n[0]+n[1]*n[1]+n[2]*n[2],winding=n[0]*(a.n[0]+b.n[0]+c.n[0])+
        n[1]*(a.n[1]+b.n[1]+c.n[1])+n[2]*(a.n[2]+b.n[2]+c.n[2]);
    return std::isfinite(area)&&area>1e-14f&&std::isfinite(winding)&&winding>0.f;
}
inline std::optional<Asset> decode(const std::vector<std::uint8_t>& bytes){
    if(bytes.size()<12||bytes.size()>maxBytes||!std::equal(magic.begin(),magic.end(),bytes.begin())||
        groundChecksum(bytes.data()+8,bytes.size()-8)!=read32(bytes.data()+4)||read32(bytes.data()+8)!=3)return std::nullopt;
    Asset asset;std::size_t cursor=12;
    for(unsigned k=0;k<3;k++){
        if(bytes.size()-cursor<12)return std::nullopt;
        const auto tag=read32(bytes.data()+cursor),nv=read32(bytes.data()+cursor+4),ni=read32(bytes.data()+cursor+8);
        cursor+=12;
        if(tag!=k||nv<3||nv>vertexLimits[k]||ni<3||ni%3||ni/3>triangleLimits[k])return std::nullopt;
        const auto required=std::size_t(nv)*vertexBytes+std::size_t(ni)*2;
        if(required>bytes.size()-cursor)return std::nullopt;
        auto& part=asset.parts[k];part.vertices.reserve(nv);part.indices.reserve(ni);
        for(unsigned j=0;j<nv;j++){
            const auto* ptr=bytes.data()+cursor;Vertex v;
            for(unsigned c=0;c<3;c++){v.p[c]=readFloat(ptr+c*4);v.n[c]=readFloat(ptr+(c+3)*4);}
            for(unsigned c=0;c<2;c++)v.uv[c]=readFloat(ptr+(c+6)*4);
            std::copy_n(ptr+32,4,v.rgba.begin());cursor+=vertexBytes;
            if(!validVertex(v))return std::nullopt;
            part.vertices.push_back(v);
        }
        for(unsigned j=0;j<ni;j++){
            const auto id=std::uint16_t(bytes[cursor])|(std::uint16_t(bytes[cursor+1])<<8);cursor+=2;
            if(unsigned(id)>=nv)return std::nullopt;
            part.indices.push_back(std::uint16_t(id));
        }
        for(std::size_t j=0;j<part.indices.size();j+=3)
            if(!validTriangle(part.vertices[part.indices[j]],part.vertices[part.indices[j+1]],part.vertices[part.indices[j+2]]))
                return std::nullopt;
    }
    if(cursor!=bytes.size())return std::nullopt;
    return asset;
}
inline std::optional<Asset> load(const std::string& path){
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file)return std::nullopt;
    const auto size=file.tellg();
    if(size<12||size>std::streamoff(maxBytes))return std::nullopt;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||
        file.peek()!=std::char_traits<char>::eof()||file.bad())return std::nullopt;
    return decode(bytes);
}
} // namespace aincrad_render::human_head
