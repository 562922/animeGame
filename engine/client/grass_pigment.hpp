#pragma once
#include "ground_asset.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

namespace aincrad_render::grass_pigment {
inline constexpr int width=32,height=128;
inline constexpr std::size_t rgbBytes=std::size_t(width)*height*3u;
inline constexpr std::array<std::uint8_t,8> magic{'A','I','N','C','B','L','D','1'};
struct Asset{std::vector<std::uint8_t> rgb;};
inline std::optional<Asset> decode(const std::vector<std::uint8_t>& bytes){
    if(bytes.size()!=rgbBytes+12||!std::equal(magic.begin(),magic.end(),bytes.begin()))return std::nullopt;
    const auto expected=std::uint32_t(bytes[8])|(std::uint32_t(bytes[9])<<8)|
        (std::uint32_t(bytes[10])<<16)|(std::uint32_t(bytes[11])<<24);
    if(groundChecksum(bytes.data()+12,rgbBytes)!=expected)return std::nullopt;
    // Keep relative pigments bounded even in a syntactically valid
    // asset. No alpha channel, so no texture can change coverage.
    if(!std::all_of(bytes.begin()+12,bytes.end(),[](std::uint8_t v){return v>=85&&v<=190;}))return std::nullopt;
    return Asset{{bytes.begin()+12,bytes.end()}};
}
inline std::optional<Asset> load(const std::string& path){
    std::ifstream file(path,std::ios::binary);
    if(!file)return std::nullopt;
    std::vector<std::uint8_t> bytes(rgbBytes+12);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||
        file.peek()!=std::char_traits<char>::eof()||file.bad())return std::nullopt;
    return decode(bytes);
}
} // namespace aincrad_render::grass_pigment
