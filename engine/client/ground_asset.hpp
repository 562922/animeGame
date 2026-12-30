#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

namespace aincrad_render {
inline constexpr int photoGroundSize=256;
inline constexpr std::size_t photoGroundPixels=std::size_t(photoGroundSize)*photoGroundSize;
inline constexpr std::size_t photoGroundBytes=photoGroundPixels*7;
inline constexpr std::array<std::uint8_t,8> photoGroundMagic{'A','I','N','C','G','N','D','1'};
struct GroundAsset{
    std::vector<std::uint8_t> diffuse,detail;
};
// Meadow uses RGB+AO in one texture, and shares the existing ground
// relief sampler for its signed normal XY. Retain the procedural earth
// slopes in BA verbatim so the gravel and procedural fallback remain independent.
struct MeadowTextures{
    std::vector<std::uint8_t> colorAO,groundRelief;
};
inline std::optional<MeadowTextures> packMeadow(const GroundAsset& source,const std::vector<std::uint8_t>& originalGroundRelief){
    if(source.diffuse.size()!=photoGroundPixels*3||source.detail.size()!=photoGroundPixels*4||
        originalGroundRelief.size()!=photoGroundPixels*4)return std::nullopt;
    MeadowTextures out{std::vector<std::uint8_t>(photoGroundPixels*4),originalGroundRelief};
    for(std::size_t i=0;i<photoGroundPixels;i++){
        std::copy_n(source.diffuse.begin()+i*3,3,out.colorAO.begin()+i*4);
        out.colorAO[i*4+3]=source.detail[i*4+3];
        out.groundRelief[i*4]=source.detail[i*4];
        out.groundRelief[i*4+1]=source.detail[i*4+1];
    }
    return out;
}
inline std::uint32_t groundChecksum(const std::uint8_t* data,std::size_t count)noexcept{
    std::uint32_t h=2166136261u;
    for(std::size_t i=0;i<count;i++)h=(h^data[i])*16777619u;
    return h;
}
inline std::optional<GroundAsset> decodeGroundAsset(const std::vector<std::uint8_t>& bytes){
    if(bytes.size()!=photoGroundBytes+12||!std::equal(photoGroundMagic.begin(),photoGroundMagic.end(),bytes.begin()))return std::nullopt;
    const auto expected=std::uint32_t(bytes[8])|(std::uint32_t(bytes[9])<<8)|(std::uint32_t(bytes[10])<<16)|(std::uint32_t(bytes[11])<<24);
    if(groundChecksum(bytes.data()+12,photoGroundBytes)!=expected)return std::nullopt;
    const auto begin=bytes.begin()+12;
    return GroundAsset{{begin,begin+photoGroundPixels*3},{begin+photoGroundPixels*3,bytes.end()}};
}
inline std::optional<GroundAsset> loadGroundAsset(const std::string& path){
    // Exactly one versioned fixed-size local asset; reject truncation,
    // trailing bytes and checksum failures, no unbounded file allocation.
    std::ifstream file(path,std::ios::binary);
    if(!file)return std::nullopt;
    std::vector<std::uint8_t> bytes(photoGroundBytes+12);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||
        file.peek()!=std::char_traits<char>::eof()||file.bad())return std::nullopt;
    return decodeGroundAsset(bytes);
}
} // namespace aincrad_render
