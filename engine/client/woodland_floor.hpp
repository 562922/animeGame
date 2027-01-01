#pragma once
#include "backdrop_woodland.hpp"
#include "tree_variation.hpp"

namespace aincrad_render::woodland_floor {
// Original visual-only mid-ground ecology. This is a baked vertex field
// for leaf-strewn soil, a broken moist understory fringe and diffuse sky
// obstruction under the existing scenic grove crowns. Direct shadows,
// simulation, geometry, UVs and the terrain's previous broad pigment stay
// separate. No additional render texture, geometry or runtime shader work.
struct Influence {float litter{},understory{},skyLoss{};};
inline Influence influence(float x,float z,bool varied){
    const float edge=std::max(std::abs(x),std::abs(z));
    if(edge<=24.f||edge>=52.f)return {};
    const float envelope=landscape::smooth((edge-24.f)/5.f)*
        (1.f-landscape::smooth((edge-44.f)/8.f));
    // Domain-warped woodland fringe so adjacent tree crowns do not
    // produce regular polka-dot circles on their shared terrain.
    const float pattern=landscape::valueNoise(x*.17f,z*.13f,4109);
    const float moisture=landscape::valueNoise(x*.065f,z*.071f,6113);
    const float warpX=(landscape::valueNoise(x*.095f,z*.079f,2401)-.5f)*1.8f;
    const float warpZ=(landscape::valueNoise(x*.084f,z*.093f,5179)-.5f)*1.8f;
    float litter=0.f,fringe=0.f,shade=0.f;
    for(unsigned i=0;i<backdrop_woodland::count;++i){
        const auto p=backdrop_woodland::plot(i,true);
        const auto form=varied?flora::treeForm(p.seed):flora::TreeForm{};
        const float dx=(x-p.x)/p.scale,dz=(z-p.z)/p.scale;
        const float root=std::hypot(dx,dz);
        // Elliptical crown ground projection follows the authored form
        // and lean. A broad field survives the 4 m stitched terrain grid.
        const float a=(dx+warpX-form.leanX*.4f)/(3.35f*form.sx);
        const float b=(dz+warpZ-form.leanZ*.4f)/(3.35f*form.sz);
        const float d=std::sqrt(a*a+b*b);
        const float crown=1.f-landscape::smooth((d-.22f)/.92f);
        const float soil=1.f-landscape::smooth((root-.32f)/2.65f);
        const float border=landscape::smooth((d-.35f)/.42f)*
            (1.f-landscape::smooth((d-.80f)/.55f));
        litter=std::max(litter,soil);
        fringe=std::max(fringe,border);
        shade=std::max(shade,.37f*crown+.09f*soil);
    }
    const float growth=landscape::smooth((.58f*pattern+.42f*moisture-.25f)/.55f);
    return {envelope*litter*(.72f+.28f*pattern),envelope*fringe*(.26f+.74f*growth),envelope*shade};
}
inline landscape::Sample pigment(landscape::Sample base,bool varied,bool sky){
    const auto f=influence(base.p.x,base.p.z,varied);
    if(f.litter==0.f&&f.understory==0.f&&f.skyLoss==0.f)return base;
    // More saturated cool leaves at the canopy periphery and organic
    // ochre soil near the roots, rather than uniform grayed grass.
    constexpr std::array<float,3> leaf{45.f,88.f,45.f},soil{113.f,94.f,66.f};
    for(unsigned c=0;c<3;++c){
        const float mixed=landscape::mix(float(base.rgb[c]),leaf[c],f.understory*.82f);
        base.rgb[c]=std::uint8_t(std::lround(landscape::mix(mixed,soil[c],f.litter*.74f)));
    }
    if(sky)base.sky=std::uint8_t(std::lround(float(base.sky)*(1.f-f.skyLoss)));
    return base;
}
} // namespace aincrad_render::woodland_floor
