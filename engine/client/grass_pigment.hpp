#pragma once
#include "ground_asset.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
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
// Match the clamped, texel-centered linear sampler at the original
// UV when baking a cheaper scalar pigment into existing static data.
// This is a CPU preparation step, not vertex/fragment shader sampling.
inline float scalarAt(const Asset& asset,float u,float v)noexcept{
    if(asset.rgb.size()!=rgbBytes||!std::isfinite(u)||!std::isfinite(v))return 1.f;
    const float x=std::clamp(u*width-.5f,0.f,float(width-1));
    const float y=std::clamp(v*height-.5f,0.f,float(height-1));
    const int x0=int(x),y0=int(y),x1=std::min(x0+1,width-1),y1=std::min(y0+1,height-1);
    const float a=x-x0,b=y-y0;
    const auto texel=[&](int s,int t){
        const auto j=(std::size_t(t)*width+std::size_t(s))*3u;
        // Weighted display-space pigment preserves the original field
        // hue and uses the existing scalar aInstance.w multiplication.
        return float(25u*asset.rgb[j]+65u*asset.rgb[j+1]+10u*asset.rgb[j+2])/12800.f;
    };
    const float lo=texel(x0,y0)*(1.f-a)+texel(x1,y0)*a;
    const float hi=texel(x0,y1)*(1.f-a)+texel(x1,y1)*a;
    return std::clamp(lo*(1.f-b)+hi*b,.88f,1.30f);
}
} // namespace aincrad_render::grass_pigment
