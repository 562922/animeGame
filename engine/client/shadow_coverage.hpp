#pragma once
#include "shadow_restore.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace aincrad_render::shadow_coverage {
// Conservative occupancy in fixed orthographic light-space, solely
// for rejecting shadow sampling on the specialized terrain draw.
// Not a shadow image or an approximation of any occupied texel.
// Every possible sample footprint is marked, including triangles
// clipped by the edge. Guard five texels at the smallest shadow size
// (512) covers +/-0.75 PCF taps, texel-center rounding and projection
// error. Invalid source coordinates disable rejection outright.
inline constexpr int size=64,minimumShadow=512;
inline constexpr double guard=5.0/minimumShadow;
using Mask=std::array<std::uint8_t,size*size*4>;
using Position=shadow_restore::Position;
struct UV{double x,y;};

inline std::optional<Mask> make(const std::vector<Position>& vertices){
    if(vertices.size()%3!=0)return std::nullopt;
    Mask out{};
    for(unsigned i=0;i<out.size();i+=4)out[i+3]=255;
    const double ll=std::sqrt(.42*.42+.82*.82+.27*.27);
    const std::array<double,3> L{-.42/ll,.82/ll,-.27/ll};
    const double rl=std::hypot(L[2],L[0]);
    const std::array<double,3> R{L[2]/rl,0,-L[0]/rl};
    const std::array<double,3> U{L[1]*R[2]-L[2]*R[1],L[2]*R[0]-L[0]*R[2],L[0]*R[1]-L[1]*R[0]};
    const auto uv=[&](const Position& p){
        const auto dot=[&](const auto& v){return v[0]*p[0]+v[1]*p[1]+v[2]*p[2];};
        return UV{.5+dot(R)/68.,.5+dot(U)/68.};
    };
    const auto tile=[](double q){return int(std::clamp(std::floor(q*size),0.,double(size-1)));};
    for(std::size_t i=0;i<vertices.size();i+=3){
        for(unsigned j=0;j<3;j++)for(float c:vertices[i+j])
            if(!std::isfinite(c)||std::abs(c)>4096.f)return std::nullopt;
        const auto a=uv(vertices[i]),b=uv(vertices[i+1]),c=uv(vertices[i+2]);
        const auto x0=std::min({a.x,b.x,c.x})-guard,x1=std::max({a.x,b.x,c.x})+guard;
        const auto y0=std::min({a.y,b.y,c.y})-guard,y1=std::max({a.y,b.y,c.y})+guard;
        if(x1<0.||y1<0.||x0>1.||y0>1.)continue;
        // Inclusive upper tile: a boundary exactly on a cell edge can
        // select either neighbor after finite precision rasterization.
        for(int y=tile(y0);y<=tile(y1);y++)for(int x=tile(x0);x<=tile(x1);x++)
            out[(y*size+x)*4]=255;
    }
    return out;
}
inline std::size_t occupied(const Mask& m){
    std::size_t n=0;for(unsigned i=0;i<m.size();i+=4)n+=m[i]!=0;return n;
}
} // namespace aincrad_render::shadow_coverage
