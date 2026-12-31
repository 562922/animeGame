#pragma once
#include "material.hpp"

namespace aincrad_render {
// CPU reference for the shader's bounded aerial response; not a
// physically fitted scattering or weather simulation.
inline std::array<float,3> aerialColor(const std::array<float,3>& rgb,float depth,int tier) noexcept{
    const float z=std::max(depth,0.f);
    float haze=std::clamp(z*.012f,0.f,.85f);
    std::array<float,3> horizon{.64f,.76f,.81f},out{};
    if(tier!=0){haze=1.f-std::exp(-z*.015f);horizon={.65f,.765f,.82f};}
    if(tier==2){
        const float optical=.0065f*std::max(z-3.f,0.f)+.006f*std::max(z-25.f,0.f);
        if(optical<=0.f)return rgb;
        haze=1.f-std::exp(-optical);
    }
    for(unsigned i=0;i<3;i++){
        if(tier==2)out[i]=std::sqrt(rgb[i]*rgb[i]*(1.f-haze)+horizon[i]*horizon[i]*haze);
        else out[i]=rgb[i]*(1.f-haze)+horizon[i]*haze;
    }
    return out;
}
// Original repeatable weather field, not a photographed skybox. R contains
// broad cumulus density, G the smaller-scale shape breakup, B a separate
// high cirrus field. Baked once for bounded fragment costs.
inline std::array<float,3> cloudFields(float u,float v) noexcept {
    const float a=periodicNoise(u,v,5,5,2201);
    const float b=periodicNoise(u,v,11,11,553);
    const float c=periodicNoise(u,v,24,24,789);
    const float d=periodicNoise(u,v,48,48,876);
    const float base=.51f*a+.29f*b+.14f*c+.06f*d;
    const float breakup=.55f*c+.30f*d+.15f*periodicNoise(u,v,93,93,618);
    const float cirrus=.46f*periodicNoise(u,v,7,19,573)+
        .31f*periodicNoise(u,v,14,38,529)+.23f*periodicNoise(u,v,28,76,431);
    return {base,breakup,cirrus};
}
inline constexpr int cloudTextureSize=256;
inline std::vector<std::uint8_t> makeCloudTexture(){
    std::vector<std::uint8_t> bytes(std::size_t(cloudTextureSize)*cloudTextureSize*4);
    for(int y=0;y<cloudTextureSize;y++)for(int x=0;x<cloudTextureSize;x++){
        const auto fields=cloudFields((x+.5f)/cloudTextureSize,(y+.5f)/cloudTextureSize);
        const auto i=(std::size_t(y)*cloudTextureSize+x)*4;
        for(unsigned c=0;c<3;c++)bytes[i+c]=std::uint8_t(std::lround(std::clamp(fields[c],0.f,1.f)*255.f));
        bytes[i+3]=255;
    }
    return bytes;
}
} // namespace aincrad_render
