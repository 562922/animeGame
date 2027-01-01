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
// A second original cloud volume approximation, entirely baked on the CPU.
// R: optical coverage, G: along-sun transmittance, B: independent cirrus,
// A: local column thickness. The old texture remains an exact reference.
inline float cloudSmooth(float edge0,float edge1,float x) noexcept{
    const float t=std::clamp((x-edge0)/(edge1-edge0),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline std::array<float,2> cloudColumn(float u,float v,bool sculpted=false) noexcept{
    // Seamless domain-warped billows, with a broad synoptic mask and
    // progressively finer breakup. Keep low-density open blue regions.
    const float wx=(periodicNoise(u,v,4,4,81273)-.5f)*.095f;
    const float wy=(periodicNoise(u,v,5,5,19443)-.5f)*.095f;
    const float x=u+wx,y=v+wy;
    const float weather=periodicNoise(u,v,3,3,25111);
    const float broad=periodicNoise(x,y,6,6,8921),middle=periodicNoise(x,y,12,12,14123),
        fine=periodicNoise(x,y,24,24,9833),small=periodicNoise(x,y,48,48,22191),
        tiny=periodicNoise(x,y,96,96,7231);
    const float body=.46f*broad+.27f*middle+.15f*fine+.08f*small+.04f*tiny;
    float field=.84f*body+.16f*weather;
    if(sculpted){
        // Connected major billows with smaller rounded lobes along their
        // edges. The same periodic noise samples and the existing baked
        // up-sun slab produce broken cumulus rather than a uniform sheet.
        // Erode the thin outskirts more than the opaque cloud crowns.
        const float crown=cloudSmooth(.44f,.74f,broad);
        const float lobe=.57f*middle+.28f*fine+.15f*small;
        const float rim=4.f*crown*(1.f-crown);
        const float breakUp=.55f*fine+.30f*small+.15f*tiny;
        field=.54f*broad+.28f*lobe+.18f*weather+
            (.15f+.065f*rim)*(breakUp-.5f)-.025f*(1.f-crown);
    }
    // A restrained crown modulation retains interior billow relief in
    // thick columns instead of saturating the entire cloud core.
    const float thickness=sculpted?cloudSmooth(.423f,.705f,field)*
        (.80f+.20f*cloudSmooth(.30f,.72f,.62f*middle+.38f*fine)):cloudSmooth(.435f,.715f,field);
    const float cirrus=.50f*periodicNoise(u+wx*.3f,v+wy*.3f,8,26,7311)+
        .31f*periodicNoise(u,v,16,52,15391)+.19f*periodicNoise(u,v,32,104,8329);
    return {thickness,cloudSmooth(.56f,.83f,cirrus)};
}
inline constexpr int volumeCloudSize=512;
inline float cloudOpticalCoverage(float thickness) noexcept{
    // Bounded slab approximation, not full volumetric ray marching.
    return 1.f-std::exp(-4.8f*std::clamp(thickness,0.f,1.f));
}
inline float cloudSunTransmittance(float optical) noexcept{
    return std::exp(-2.6f*std::max(0.f,optical));
}
inline std::vector<std::uint8_t> makeVolumeCloudTexture(bool sculpted=false){
    constexpr int size=volumeCloudSize;
    const std::size_t count=std::size_t(size)*size;
    std::vector<std::array<float,2>> columns(count);
    for(int y=0;y<size;++y)for(int x=0;x<size;++x)
        columns[std::size_t(y)*size+x]=cloudColumn((x+.5f)/size,(y+.5f)/size,sculpted);
    const auto periodic=[&](int x,int y){
        return columns[std::size_t((y%size+size)%size)*size+(x%size+size)%size][0];
    };
    // The sun's horizontal direction is (-.42,-.27). Integrate a few
    // fixed up-sun column taps in the baked periodic field; this directional
    // optical depth creates light rims and shaded cores without runtime taps.
    constexpr std::array<int,5> dx{{-2,-5,-10,-18,-28}},dy{{-1,-3,-6,-12,-18}};
    constexpr std::array<float,5> weights{{.29f,.25f,.20f,.16f,.10f}};
    const auto byte=[](float f){return std::uint8_t(std::lround(std::clamp(f,0.f,1.f)*255.f));};
    std::vector<std::uint8_t> bytes(count*4);
    for(int y=0;y<size;++y)for(int x=0;x<size;++x){
        const auto i=std::size_t(y)*size+x;
        const float thickness=columns[i][0];
        float optical=.18f*thickness;
        for(unsigned k=0;k<dx.size();++k)optical+=weights[k]*periodic(x+dx[k],y+dy[k])*.82f;
        bytes[i*4]=byte(cloudOpticalCoverage(thickness));
        if(sculpted){
            // The up-sun thickness gradient is a bounded proxy for a
            // convex lit cloud face. Reduce its effective optical path;
            // shaded cavities keep the same integrated transmittance.
            const float upSun=.62f*periodic(x-2,y-1)+.38f*periodic(x-5,y-3);
            const float facing=cloudSmooth(0.f,.13f,thickness-upSun);
            optical*=1.f-.46f*facing;
        }
        bytes[i*4+1]=byte(cloudSunTransmittance(optical));
        bytes[i*4+2]=byte(columns[i][1]);
        bytes[i*4+3]=byte(thickness);
    }
    return bytes;
}
} // namespace aincrad_render
