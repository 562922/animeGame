#pragma once
#include "landscape.hpp"
#include "organic_flora.hpp"

namespace aincrad_render::backdrop_woodland {
// Original, non-playable scenic woodland around the field. The eighteen
// existing trees retain their seed, scale, meshes, LOD, and shadow policy.
// Staggered pairs open glades between crowns and break the circular row.
// Anchors are on gentle terrain, outside the gameplay square and clear of
// the authored boulder clusters. The outer instanced forest starts at 43 m.
struct Plot {float x,z,scale;unsigned seed;};
inline constexpr unsigned count=18;
inline constexpr std::array<std::array<float,2>,count> groves{{
    {{35.f,2.5f}},{{38.5f,10.5f}},{{28.5f,28.5f}},{{23.f,33.f}},
    {{3.f,32.f}},{{-3.5f,40.f}},{{-20.f,28.5f}},{{-28.5f,28.5f}},
    {{-35.5f,10.f}},{{-40.f,3.5f}},{{-35.5f,-16.5f}},{{-35.f,-24.5f}},
    {{-15.f,-31.5f}},{{-10.5f,-38.5f}},{{9.5f,-32.5f}},{{18.f,-35.5f}},
    {{35.f,-24.5f}},{{36.5f,-17.f}}
}};
inline Plot plot(unsigned i,bool clustered=false){
    const float angle=float(i)*6.2831853f/18.f;
    const auto& p=groves[i];
    return {clustered?p[0]:36.f*std::cos(angle),clustered?p[1]:36.f*std::sin(angle),
        1.15f+float(i%5)*.17f,600u+i*37u};
}
// Both visible backdrop LODs share one conservative foundation. The
// world ground is piecewise planar rather than the analytic hill function.
// Sample the real basal bark vertices once when building the scenic field;
// the downhill rim is slightly buried instead of visibly floating. Both
// trees and the alpha-cutout card stream use exactly this same translation.
inline float foundation(const Plot& p){
    float rootY=landscape::ground(p.x,p.z);
    for(const auto tier:{flora::Detail::Low,flora::Detail::Distant}){
        const auto mesh=flora::organicBroadleaf(p.seed,tier);
        for(const auto& f:mesh)if(f.surface==Surface::Bark)for(const auto& v:f.points)
            if(v.y<=.03f&&std::hypot(v.x,v.z)<.8f)
                rootY=std::min(rootY,landscape::ground(p.x+v.x*p.scale,p.z+v.z*p.scale)-v.y*p.scale);
    }
    return rootY-.012f;
}
} // namespace aincrad_render::backdrop_woodland
