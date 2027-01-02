#pragma once
#include "landscape.hpp"

namespace aincrad_render::scenic_mosaic {
// An original, broad meadow/ecotone palette. Long, meandering saturated
// hollows connect otherwise drier grass and weathered mineral shoulders.
// This acts on shared scenic terrain samples only: no new surface,
// texture, geometry, shader sample, collision or lore.
struct Cover {float wet{},dry{},growth{},weight{};};
inline Cover cover(landscape::Sample s){
    const auto x=s.p.x,z=s.p.z,y=s.p.y;
    if(!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(y)||
       !std::isfinite(s.n.x)||!std::isfinite(s.n.y)||!std::isfinite(s.n.z))return {};
    const float edge=std::max(std::abs(x),std::abs(z))-landscape::playable;
    if(edge<=0.f||edge>=74.f)return {};
    using landscape::smooth;using landscape::valueNoise;
    // The high, steep outer watershed retains its existing sediment.
    const float envelope=smooth(edge/8.f)*(1.f-smooth((edge-52.f)/22.f))*
        (1.f-.82f*smooth((y-6.f)/18.f))*(1.f-.66f*smooth((.97f-s.n.y)/.24f));
    const float warpX=(valueNoise(x*.043f,z*.038f,12103)-.5f)*15.f;
    const float warpZ=(valueNoise(x*.036f,z*.048f,9817)-.5f)*14.f;
    // Different scales avoid a regular contour stripe or noise lattice.
    // The low, bent field encourages long contiguous moist vegetation.
    const float water=valueNoise((x+warpX)*.037f,(z+warpZ)*.061f,7139);
    const float coverNoise=valueNoise((x-warpZ)*.071f,(z+warpX)*.063f,1801);
    const float fine=valueNoise(x*.107f,z*.094f,11927);
    const float hollow=smooth((landscape::curvatureAt(x,z,y)+.055f)/.19f);
    const float aspect=std::clamp(.5f-s.n.x*.53f-s.n.z*.82f,0.f,1.f);
    const float moisture=.58f*water+.24f*hollow+.18f*(1.f-aspect);
    const float wet=smooth((moisture-.38f)/.36f);
    const float dry=(1.f-wet)*smooth((.64f*coverNoise+.36f*aspect-.28f)/.48f);
    const float growth=smooth((.66f*coverNoise+.34f*fine-.14f)/.72f);
    return {wet,dry,growth,envelope};
}
inline landscape::Sample pigment(landscape::Sample base){
    const auto f=cover(base);
    if(f.weight<=0.f)return base;
    // Cool lush grasses (not painted shadows), greener transitional
    // blades, and warm ochre scrub on drier exposures. Preserve the
    // substrate's previous low-frequency pigment beneath this layer.
    constexpr std::array<float,3> wet{47.f,81.f,45.f},
        growth{94.f,132.f,65.f},dry{153.f,144.f,86.f};
    for(unsigned c=0;c<3;++c){
        const float green=landscape::mix(growth[c]*.86f,growth[c]*1.07f,f.growth);
        const float warm=landscape::mix(green,dry[c],f.dry);
        const float tinted=landscape::mix(warm,wet[c],f.wet);
        base.rgb[c]=std::uint8_t(std::lround(landscape::mix(float(base.rgb[c]),tinted,f.weight*.90f)));
    }
    return base;
}
} // namespace aincrad_render::scenic_mosaic
