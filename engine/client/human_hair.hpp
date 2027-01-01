#pragma once
#include "human_head_asset.hpp"
#include <map>

namespace aincrad_render::human_head {
// Original swept scalp variation for the existing local CC0-derived asset.
// This operates once at load time; geometry and pigment remain in the
// existing vertex stream, with no added shader, textures, or draw calls.
namespace hair_detail {
using P=std::array<float,3>;
inline P add(P a,P b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
inline P sub(P a,P b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline P mul(P a,float s){return {a[0]*s,a[1]*s,a[2]*s};}
inline float dot(P a,P b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline P cross(P a,P b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline P unit(P p){const float d=dot(p,p);return d>1e-16f?mul(p,1.f/std::sqrt(d)):P{};}
inline float smooth(float a){a=std::clamp(a,0.f,1.f);return a*a*(3.f-2.f*a);}
inline constexpr P crownCenter{0.f,1.76f,-.006f};
inline std::vector<unsigned> edgeDistance(const Part& part){
    std::map<std::pair<unsigned,unsigned>,unsigned> uses;
    for(std::size_t i=0;i<part.indices.size();i+=3)for(unsigned k=0;k<3;k++){
        auto a=unsigned(part.indices[i+k]),b=unsigned(part.indices[i+(k+1)%3]);
        if(a>b)std::swap(a,b);
        ++uses[{a,b}];
    }
    std::vector<unsigned> hops(part.vertices.size(),3);
    for(const auto& e:uses)if(e.second!=2){hops[e.first.first]=hops[e.first.second]=0;}
    // Propagate from all open/nonmanifold edges simultaneously, keeping
    // the actual original attachment boundary and its nearest ring tame.
    for(unsigned pass=0;pass<2;++pass){
        auto next=hops;
        for(const auto& e:uses){const auto a=e.first.first,b=e.first.second;
            next[a]=std::min(next[a],hops[b]+1);next[b]=std::min(next[b],hops[a]+1);}
        hops=std::move(next);
    }
    return hops;
}
inline std::vector<P> faceSums(const Part& part){
    std::vector<P> sums(part.vertices.size());
    for(std::size_t i=0;i<part.indices.size();i+=3){
        const unsigned a=part.indices[i],b=part.indices[i+1],c=part.indices[i+2];
        const auto n=cross(sub(part.vertices[c].p,part.vertices[a].p),sub(part.vertices[b].p,part.vertices[a].p));
        for(unsigned j:{a,b,c})sums[j]=add(sums[j],n);
    }
    return sums;
}
} // namespace hair_detail
inline std::optional<Part> layeredHair(const Part& source){
    using namespace hair_detail;
    if(source.vertices.size()<3||source.vertices.size()>vertexLimits[1]||
        source.indices.size()<3||source.indices.size()%3||source.indices.size()/3>triangleLimits[1])return std::nullopt;
    for(const auto& v:source.vertices)if(!validVertex(v))return std::nullopt;
    for(auto i:source.indices)if(i>=source.vertices.size())return std::nullopt;
    for(std::size_t i=0;i<source.indices.size();i+=3)
        if(!validTriangle(source.vertices[source.indices[i]],source.vertices[source.indices[i+1]],source.vertices[source.indices[i+2]]))return std::nullopt;
    const auto hops=edgeDistance(source);const auto before=faceSums(source);
    Part refined=source;
    for(std::size_t i=0;i<source.vertices.size();++i){
        const auto& v=source.vertices[i];auto& out=refined.vertices[i];
        if(hops[i]==0)continue;
        const auto radial=unit(sub(v.p,crownCenter));
        const float height=smooth((v.p[1]-1.747f)/.132f);
        const float w=height*smooth(float(hops[i])*.5f)*smooth((dot(radial,v.n)-.25f)/.45f);
        if(w<=0.f)continue;
        const float angle=std::atan2(v.p[0],v.p[2]+.006f),t=(v.p[1]-1.747f)/.16f;
        // Continuous azimuthal flow bends toward the crown, rather than
        // independent noisy spikes. Dark channels and warm crest pigments
        // are baked at the same local samples in both head tiers.
        const float flow=4.f*angle+5.8f*t+.45f*std::sin(angle);
        const float wave=.5f+.5f*std::cos(flow),ridge=wave*wave;
        const float lift=w*(.002f+.016f*ridge);
        out.p=add(v.p,mul(radial,lift));
        for(unsigned k=0;k<3;++k){
            constexpr std::array<float,3> highlights{.62f,.47f,.34f};
            const float gain=1.f+w*(-.16f+highlights[k]*ridge);
            out.rgba[k]=std::uint8_t(std::clamp(std::lround(float(v.rgba[k])*gain),0l,255l));
        }
    }
    const auto after=faceSums(refined);
    for(std::size_t i=0;i<refined.vertices.size();++i){
        if(hops[i]!=0){
            // Preserve the authored smooth normal and add the mesh's
            // actual normal change. Avoid changing boundary shading or
            // calculating a completely new normal field from decimation.
            const auto delta=sub(unit(after[i]),unit(before[i]));
            const auto original=source.vertices[i].n;
            if(dot(delta,delta)>1e-14f)
                refined.vertices[i].n=unit(add(original,mul(delta,.85f*smooth(float(hops[i])*.5f))));
        }
        if(!validVertex(refined.vertices[i]))return std::nullopt;
    }
    for(std::size_t i=0;i<refined.indices.size();i+=3)
        if(!validTriangle(refined.vertices[refined.indices[i]],refined.vertices[refined.indices[i+1]],refined.vertices[refined.indices[i+2]]))return std::nullopt;
    return refined;
}
} // namespace aincrad_render::human_head
