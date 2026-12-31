#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

namespace aincrad_render::shadow_restore {
// Half-open integer texel rectangle in the shadow framebuffer. GL blits
// use identical source/destination coordinates for both color and depth.
struct Rect{
    int x0{},y0{},x1{},y1{};
    bool empty()const noexcept{return x0>=x1||y0>=y1;}
    std::uint64_t pixels()const noexcept{
        return empty()?0:std::uint64_t(x1-x0)*std::uint64_t(y1-y0);
    }
    bool operator==(const Rect& r)const noexcept{return x0==r.x0&&y0==r.y0&&x1==r.x1&&y1==r.y1;}
};
inline Rect full(int size)noexcept{return {0,0,size,size};}
using Position=std::array<float,3>;

// Match shaders::lightCoordinates' fixed orthographic light-space XY.
// The extrema of a projected triangle lie at its vertices. Include all
// original vertices (even unreferenced ones for indexed actors) so this
// bounds all actual rasterized samples without consulting topology.
// Double arithmetic plus a four-texel guard conservatively covers GPU
// float rounding, clipping and raster edge rules. Unbounded/nonfinite
// future world coordinates disable the optimization rather than risk
// preserving a stale shadow. Empty offscreen geometry is a valid rect.
inline std::optional<Rect> project(const std::vector<Position>& positions,int size){
    if(size<=0||size>4096)return std::nullopt;
    if(positions.empty())return Rect{};
    const double ll=std::sqrt(.42*.42+.82*.82+.27*.27);
    const std::array<double,3> L{-.42/ll,.82/ll,-.27/ll};
    const double rl=std::hypot(L[2],L[0]);
    const std::array<double,3> R{L[2]/rl,0,-L[0]/rl};
    const std::array<double,3> U{L[1]*R[2]-L[2]*R[1],L[2]*R[0]-L[0]*R[2],L[0]*R[1]-L[1]*R[0]};
    double minX=std::numeric_limits<double>::infinity(),minY=minX,maxX=-minX,maxY=-minX;
    for(const auto& p:positions){
        for(float c:p)if(!std::isfinite(c)||std::abs(c)>4096.f)return std::nullopt;
        const auto dot=[&](const auto& v){return v[0]*p[0]+v[1]*p[1]+v[2]*p[2];};
        const double x=(.5+dot(R)/68.)*size,y=(.5+dot(U)/68.)*size;
        minX=std::min(minX,x);maxX=std::max(maxX,x);
        minY=std::min(minY,y);maxY=std::max(maxY,y);
    }
    constexpr double guard=4.;
    const auto clamp=[&](double x){return int(std::clamp(x,0.,double(size)));};
    return Rect{clamp(std::floor(minX-guard)),clamp(std::floor(minY-guard)),
        clamp(std::ceil(maxX+guard)),clamp(std::ceil(maxY+guard))};
}

// Provenance of the live mutable target: only a successful static seed
// plus a completed dynamic draw records a prior dirty rectangle.
struct State{
    std::optional<Rect> previous;
    unsigned key{};
    int size{};
    void invalidate()noexcept{previous.reset();size=0;}
    void remember(unsigned k,int s,const std::vector<Position>& positions){
        previous=project(positions,s);key=k;size=s;
    }
    Rect choose(unsigned k,int s,bool requested)const noexcept{
        if(requested&&previous&&key==k&&size==s)return *previous;
        return full(s);
    }
};
} // namespace aincrad_render::shadow_restore
