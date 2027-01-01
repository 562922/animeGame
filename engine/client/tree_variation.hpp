#pragma once
#include "organic_flora.hpp"

namespace aincrad_render::flora {
// Original botanical forms applied once to nearby tree meshes and leaf
// cards. Root contacts and shared rings below the collar stay exact.
// A continuous positive-Jacobian deformation maps all LODs and casters.
struct TreeForm {
    float sx{1.f},sy{1.f},sz{1.f},leanX{},leanZ{};
    unsigned family{};
};
inline TreeForm treeForm(std::uint32_t seed){
    const auto family=hash(seed+19291u)%3u;
    const float r=random(seed+7133u),q=random(seed+9721u),a=2*pi*random(seed+9127u);
    const float bend=.15f+.25f*random(seed+121u);
    if(family==0)return {.78f+.08f*r,1.23f+.07f*q,.80f+.08f*q,
        bend*std::cos(a)*.65f,bend*std::sin(a)*.65f,family};
    if(family==1)return {1.17f+.11f*r,.89f-.035f*q,1.15f+.10f*q,
        bend*std::cos(a),bend*std::sin(a),family};
    return {1.04f+.12f*r,1.03f+.07f*q,.88f+.10f*q,
        bend*std::cos(a),bend*std::sin(a),family};
}
inline constexpr float formCollar=.85f,formRamp=2.2f;
struct TreeFormSample {float blend,derivative,integral;};
inline TreeFormSample formSample(float y){
    const float height=y-formCollar;
    if(height<=0.f)return {};
    if(height>=formRamp)return {1.f,0.f,height-formRamp*.5f};
    const float t=height/formRamp;
    return {t*t*(3.f-2.f*t),6.f*t*(1.f-t)/formRamp,formRamp*t*t*t*(1.f-.5f*t)};
}
inline Point shapeTreePoint(Point p,const TreeForm& f){
    if(p.y<=formCollar)return p;
    const auto a=formSample(p.y);
    return {p.x*(1.f+(f.sx-1.f)*a.blend)+f.leanX*a.blend,
        p.y+(f.sy-1.f)*a.integral,
        p.z*(1.f+(f.sz-1.f)*a.blend)+f.leanZ*a.blend};
}
inline Point shapeTreeNormal(Point p,Point n,const TreeForm& f){
    if(p.y<=formCollar)return n;
    const auto a=formSample(p.y);
    const float sx=1.f+(f.sx-1.f)*a.blend,sz=1.f+(f.sz-1.f)*a.blend,sy=1.f+(f.sy-1.f)*a.blend;
    const float dx=((f.sx-1.f)*p.x+f.leanX)*a.derivative,dz=((f.sz-1.f)*p.z+f.leanZ)*a.derivative;
    // Inverse transpose of the local deformation, including its vertical
    // shear. Positive scales preserve winding; normal length remains one.
    const float nx=n.x/sx,nz=n.z/sz;
    return unit({nx,(n.y-dx*nx-dz*nz)/sy,nz});
}
inline void shapeTreeFaces(std::vector<Face>& faces,const TreeForm& form){
    for(auto& face:faces){
        const auto chart=barkChart(face);
        for(unsigned i=0;i<3;++i){
            const auto prior=face.points[i];
            const auto p=shapeTreePoint(prior,form);
            if(prior.y<=formCollar)continue;
            if(face.smooth)face.normals[i]=shapeTreeNormal(prior,face.normals[i],form);
            face.points[i]=p;
            // Keep the authored chart tag while using its new local
            // physical coordinates, instead of stretching the bark tile.
            if(chart==64)face.uv[i]={p.x,p.z};
            else if(chart==128)face.uv[i]={p.z,p.y};
            else if(chart==192)face.uv[i]={p.x,p.y};
        }
    }
}
} // namespace aincrad_render::flora
