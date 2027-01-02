#pragma once
#include "landscape.hpp"
#include "scenery.hpp"

namespace aincrad_render::rock_apron {
// A visual-only soil/weathering apron around the existing scenic boulders.
// The ellipses are aligned with the scanned rock placements; the broad
// fringe also works with the original procedural rock fallback.
struct Anchor {float x,z,scale,cosine,sine;};
inline std::vector<Anchor> anchors(){
    std::vector<Anchor> out;out.reserve(42);
    for(const auto& p:scenery::placements())if(p.kind==scenery::Kind::Boulder){
        const float a=2*flora::pi*flora::random(p.seed+867);
        out.push_back({p.x,p.z,p.scale,std::cos(a),std::sin(a)});
    }
    return out;
}
struct Influence {float soil{},skyLoss{};};
inline Influence influence(float x,float z,const std::vector<Anchor>& rocks){
    const float edge=std::max(std::abs(x),std::abs(z));
    if(!std::isfinite(x)||!std::isfinite(z)||edge<=24.f||edge>=45.f)return {};
    using landscape::smooth;
    const float edgeFade=smooth((edge-24.f)/2.f)*(1.f-smooth((edge-42.f)/3.f));
    float soil=0.f,sky=0.f;
    for(const auto& a:rocks){
        const float dx=x-a.x,dz=z-a.z;
        if(std::max(std::abs(dx),std::abs(dz))>2.3f*a.scale)continue;
        const float u=(a.cosine*dx-a.sine*dz)/(.88f*a.scale),
                    v=(a.sine*dx+a.cosine*dz)/(1.12f*a.scale);
        const float d=std::sqrt(u*u+v*v);
        const float foot=1.f-smooth((d-.30f)/1.12f);
        const float fringe=1.f-smooth((d-.55f)/1.34f);
        soil=std::max(soil,.72f*fringe);
        sky=std::max(sky,.42f*foot);
    }
    if(soil==0.f&&sky==0.f)return {};
    // The edge breaks up through the soil, not through direct shadow.
    const float grain=.84f+.16f*landscape::valueNoise(x*.22f,z*.18f,27191);
    return {soil*edgeFade*grain,sky*edgeFade};
}
inline landscape::Sample pigment(landscape::Sample base,Influence f,bool sky){
    if(f.soil<=0.f&&f.skyLoss<=0.f)return base;
    constexpr std::array<float,3> mineral{88.f,73.f,56.f};
    for(unsigned k=0;k<3;++k)base.rgb[k]=std::uint8_t(std::lround(landscape::mix(float(base.rgb[k]),mineral[k],f.soil)));
    if(sky)base.sky=std::uint8_t(std::lround(float(base.sky)*(1.f-f.skyLoss)));
    return base;
}
using Face=std::array<landscape::Sample,3>;
using Weights=std::array<float,3>;
inline Weights barycentric(const Face& face,float x,float z){
    const auto a=face[0].p,b=face[1].p,c=face[2].p;
    const float denom=(b.z-c.z)*(a.x-c.x)+(c.x-b.x)*(a.z-c.z);
    if(std::abs(denom)<1e-6f)return {};
    const float u=((b.z-c.z)*(x-c.x)+(c.x-b.x)*(z-c.z))/denom;
    const float v=((c.z-a.z)*(x-c.x)+(a.x-c.x)*(z-c.z))/denom;
    return {u,v,1.f-u-v};
}
inline landscape::Sample interpolate(const Face& f,const Weights& w){
    landscape::Sample s;
    // Interior point lies on exactly the original piecewise planar face.
    // Preserve the interpolated normal rather than evaluating new hills;
    // the shader will normalize the lighting direction as before.
    s.p=f[0].p*w[0]+f[1].p*w[1]+f[2].p*w[2];
    s.n=f[0].n*w[0]+f[1].n*w[1]+f[2].n*w[2];
    for(unsigned k=0;k<3;++k)s.rgb[k]=std::uint8_t(std::lround(f[0].rgb[k]*w[0]+f[1].rgb[k]*w[1]+f[2].rgb[k]*w[2]));
    s.sky=std::uint8_t(std::lround(f[0].sky*w[0]+f[1].sky*w[1]+f[2].sky*w[2]));
    return s;
}
struct Refined {std::array<Face,3> faces{};unsigned count{1};};
// A coarse 4m triangle can entirely miss a boulder base. At most one
// interior sample per original triangle resolves that contact. The
// original triangle edges and all adjoining cells remain untouched;
// all output faces are coplanar with the old terrain.
inline Refined refine(const Face& raw,const std::vector<Anchor>& rocks,bool sky){
    Refined result;
    auto& tinted=result.faces[0];
    std::array<Influence,3> edge{};
    for(unsigned i=0;i<3;++i){
        edge[i]=influence(raw[i].p.x,raw[i].p.z,rocks);
        tinted[i]=pigment(raw[i],edge[i],sky);
    }
    float minX=raw[0].p.x,maxX=minX,minZ=raw[0].p.z,maxZ=minZ;
    for(const auto& s:raw){
        minX=std::min(minX,s.p.x);maxX=std::max(maxX,s.p.x);
        minZ=std::min(minZ,s.p.z);maxZ=std::max(maxZ,s.p.z);
    }
    if(maxX-minX>4.001f||maxZ-minZ>4.001f||
       std::max({std::abs(minX),std::abs(maxX),std::abs(minZ),std::abs(maxZ)})>46.f)return result;
    float best=.115f;Weights chosen{};Influence chosenField{};
    const auto consider=[&](Weights w){
        const auto p=raw[0].p*w[0]+raw[1].p*w[1]+raw[2].p*w[2];
        const auto f=influence(p.x,p.z,rocks);
        const auto score=[sky](Influence q){return q.soil+(sky?.6f*q.skyLoss:0.f);};
        const float baseline=score(edge[0])*w[0]+score(edge[1])*w[1]+score(edge[2])*w[2];
        const float gain=score(f)-baseline;
        if(gain>best){best=gain;chosen=w;chosenField=f;}
    };
    consider({1.f/3.f,1.f/3.f,1.f/3.f});
    for(const auto& a:rocks){
        if(a.x<minX-a.scale||a.x>maxX+a.scale||a.z<minZ-a.scale||a.z>maxZ+a.scale)continue;
        auto w=barycentric(raw,a.x,a.z);
        if(std::min({w[0],w[1],w[2]})<-.40f)continue;
        // Move candidates away from the edge (no T junctions or
        // vanishing-area triangles). Clamping is followed by normalization.
        float sum=0.f;for(auto& v:w){v=std::max(.12f,v);sum+=v;}
        if(sum<=0.f)continue;
        for(auto& v:w)v/=sum;
        consider(w);
    }
    if(best<=.115f)return result;
    const auto middle=pigment(interpolate(raw,chosen),chosenField,sky);
    const auto a=tinted[0],b=tinted[1],c=tinted[2];
    result.faces={Face{a,b,middle},Face{b,c,middle},Face{c,a,middle}};result.count=3;
    return result;
}
} // namespace aincrad_render::rock_apron
