#pragma once
#include "presentation.hpp"
#include "visibility.hpp"
#include <limits>

namespace aincrad_render {
// Renderer-only stable per-slot boar tier. Compact boars retain eyes, ears and tusks; only their
// tessellation and fine bristles change.
using ActorDetail = std::array<bool,3>; // true = full tessellation
inline constexpr ActorDetail fullActors{{true,true,true}};
inline constexpr ActorDetail compactActors{{false,false,false}};

inline Bounds boarEnvelope(const DrawEnemy& enemy){
    // A heading-independent box contains both tessellations, full stride,
    // tail and tusks. In particular the 60 HP visual scale is not ignored.
    const float s=enemy.maxHp>40?1.32f:1.f;
    const auto p=enemy.position;
    Bounds b;
    b.include({p.x-1.35f*s,-.10f*s,p.z-1.35f*s});
    b.include({p.x+1.35f*s,1.30f*s,p.z+1.35f*s});
    return b;
}

// Project all eight envelope corners. Perspective extrema of a convex box
// wholly beyond the near plane occur at its vertices. Never downsample a
// near-plane crossing or unknown geometry. Use full drawable dimensions to
// avoid optimistic LOD when a scaled scene target fails to allocate.
template<class Camera>
float actorPixels(const Bounds& b,const Camera& cam,int height){
    constexpr float inf=std::numeric_limits<float>::infinity();
    if(!b.valid()||height<=0)return inf;
    float minX=inf,minY=inf,maxX=-inf,maxY=-inf;
    for(float x:{b.lo.x,b.hi.x})for(float y:{b.lo.y,b.hi.y})for(float z:{b.lo.z,b.hi.z}){
        const auto e=cullPoint(cam.eye);
        const CullPoint d{x-e.x,y-e.y,z-e.z};
        const float depth=product(d,cullPoint(cam.forward));
        if(!std::isfinite(depth)||depth<=.42f)return inf;
        const float px=product(d,cullPoint(cam.right))/depth;
        const float py=product(d,cullPoint(cam.up))/depth;
        if(!std::isfinite(px)||!std::isfinite(py))return inf;
        minX=std::min(minX,px);maxX=std::max(maxX,px);
        minY=std::min(minY,py);maxY=std::max(maxY,py);
    }
    return .86f*float(height)*std::max(maxX-minX,maxY-minY);
}
inline bool fullActor(float pixels,bool previousFull){
    // Separate thresholds prevent oscillation at a pixel boundary.
    return !std::isfinite(pixels)||pixels>=(previousFull?100.f:125.f);
}
// Both imported head meshes fit this heading-independent envelope, including
// the collar and maximum locomotion bob. Use drawable pixels (not render
// target pixels) for conservative selection even if scaling fails.
inline Bounds humanHeadEnvelope(const DrawSnapshot& s){
    Bounds b;
    b.include({s.position.x-.20f,1.45f,s.position.z-.20f});
    b.include({s.position.x+.20f,1.96f,s.position.z+.20f});
    return b;
}
inline bool fullHead(float pixels,bool previousFull){
    return !std::isfinite(pixels)||pixels>=(previousFull?44.f:54.f);
}
struct HeadLod {
    bool full=true;
    void reset(){full=true;}
    template<class Camera>
    void select(const DrawSnapshot& s,const Camera& cam,int height,bool enabled){
        full=!enabled||fullHead(actorPixels(humanHeadEnvelope(s),cam,height),full);
    }
};
struct ActorLod {
    ActorDetail full=fullActors;
    void reset(){full=fullActors;}
    template<class Camera>
    void select(const DrawSnapshot& s,const Camera& cam,int height,bool enabled){
        if(!enabled){reset();return;}
        for(std::size_t i=0;i<s.enemies.size();++i){
            const auto& enemy=s.enemies[i];
            full[i]=!enemy.visible||fullActor(actorPixels(boarEnvelope(enemy),cam,height),full[i]);
        }
    }
};
} // namespace aincrad_render
