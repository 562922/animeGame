#pragma once
#include "distant_forest.hpp"

namespace aincrad_render::forest_impostor {
// Baked from the original mid-tier tree meshes, never from external art.
// Eight horizontal viewing directions per species, 64x64 tiles with gutter.
// RGB is premultiplied by geometric coverage in both maps, so normal and
// color filtering do not introduce dark silhouettes or transparent normals.
inline constexpr int tileSize=64,atlasSize=256,views=8;
struct Extent {float halfWidth,bottom,top;};
struct QuadVertex {float x,y,u,v;};
static_assert(sizeof(QuadVertex)==16,"Compact billboard vertex");
struct Atlas {
    std::array<Extent,2> extent{};
    std::array<std::vector<std::uint8_t>,2> rgba{};
};
inline Extent extent(const distant_forest::Templates& t,unsigned variant){
    const auto& mesh=t.meshes[variant*3+1];
    float radius=0,lo=0,hi=0;
    for(const auto& v:mesh){radius=std::max(radius,std::hypot(v.x,v.z));lo=std::min(lo,v.y);hi=std::max(hi,v.y);}
    // 4 texels of transparent gutter on each side; preserve ground anchor.
    const float margin=(hi-lo)/14.f;
    return {radius*8.f/7.f,lo-margin,hi+margin};
}
inline std::array<QuadVertex,6> quad(Extent e){
    const QuadVertex a{-e.halfWidth,e.bottom,0,0},b{e.halfWidth,e.bottom,1,0},
        c{e.halfWidth,e.top,1,1},d{-e.halfWidth,e.top,0,1};
    return {a,b,c,a,c,d};
}
inline unsigned direction(float localX,float localZ){
    if(std::abs(localX)+std::abs(localZ)<1e-6f)return 0;
    const int octant=int(std::floor(std::atan2(localX,localZ)*4.f/flora::pi+.5f));
    return unsigned((octant%views+views)%views);
}
inline float sample(const std::vector<std::uint8_t>& rgba,int size,float u,float v,unsigned channel){
    const float x=(u-std::floor(u))*size-.5f,y=(v-std::floor(v))*size-.5f;
    const int ix=int(std::floor(x)),iy=int(std::floor(y));
    const float fx=x-ix,fy=y-iy;
    const auto at=[&](int a,int b){return rgba[(std::size_t((b+size)%size)*size+(a+size)%size)*4+channel]/255.f;};
    const auto mix=[](float a,float b,float f){return a+(b-a)*f;};
    return mix(mix(at(ix,iy),at(ix+1,iy),fx),mix(at(ix,iy+1),at(ix+1,iy+1),fx),fy);
}
struct Sample {float depth{-1e20f};std::array<float,3> rgb{},normal{};bool hit{};};
inline Atlas makeAtlas(const distant_forest::Templates& t){
    Atlas result;
    for(auto& m:result.rgba)m.resize(std::size_t(atlasSize)*atlasSize*4);
    const auto materials=makeMaterialTexture(),canopy=flora::makeCanopyTexture();
    constexpr int res=tileSize*2;
    const auto encode=[](float v){return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255.f));};
    std::vector<Sample> samples(std::size_t(res)*res);
    for(unsigned type=0;type<2;type++){
        const auto e=extent(t,type);result.extent[type]=e;
        const auto& mesh=t.meshes[type*3+1];
        for(unsigned angle=0;angle<views;angle++){
            const float theta=2*flora::pi*angle/views,cs=std::cos(theta),sn=std::sin(theta);
            std::fill(samples.begin(),samples.end(),Sample{});
            struct Pixel {float x,y,z;};
            const auto project=[&](const distant_forest::Vertex& v){
                return Pixel{(.5f+(-cs*v.x+sn*v.z)/(2*e.halfWidth))*res,
                    (v.y-e.bottom)/(e.top-e.bottom)*res,sn*v.x+cs*v.z};
            };
            const auto edge=[](Pixel a,Pixel b,float x,float y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);};
            for(std::size_t f=0;f<mesh.size();f+=3){
                const auto& a=mesh[f];const auto& b=mesh[f+1];const auto& c=mesh[f+2];
                const auto p=project(a),q=project(b),r=project(c);
                const float area=edge(p,q,r.x,r.y);if(std::abs(area)<1e-6f)continue;
                const int minX=std::max(0,int(std::floor(std::min({p.x,q.x,r.x}))));
                const int maxX=std::min(res-1,int(std::ceil(std::max({p.x,q.x,r.x}))));
                const int minY=std::max(0,int(std::floor(std::min({p.y,q.y,r.y}))));
                const int maxY=std::min(res-1,int(std::ceil(std::max({p.y,q.y,r.y}))));
                for(int y=minY;y<=maxY;y++)for(int x=minX;x<=maxX;x++){
                    const float wa=edge(q,r,x+.5f,y+.5f)/area,wb=edge(r,p,x+.5f,y+.5f)/area,wc=1-wa-wb;
                    if(std::min({wa,wb,wc})<-.00001f)continue;
                    auto& out=samples[std::size_t(y)*res+x];
                    const float z=wa*p.z+wb*q.z+wc*r.z;if(z<=out.depth)continue;
                    const auto mix=[&](float v,float w,float u){return wa*v+wb*w+wc*u;};
                    const flora::Point interpolated{mix(a.nx,b.nx,c.nx),mix(a.ny,b.ny,c.ny),mix(a.nz,b.nz,c.nz)};
                    const float length2=flora::dot(interpolated,interpolated);
                    const auto n=length2>1e-8f?interpolated*(1.f/std::sqrt(length2)):flora::Point{0,1,0};
                    const float u=mix(a.u,b.u,c.u),v=mix(a.v,b.v,c.v);
                    std::array<float,3> col{a.r/255.f,a.g/255.f,a.b/255.f};
                    if(a.kind){const float leaf=sample(canopy,flora::canopyTextureSize,u,v,0);
                        col[0]*=.59f+.65f*leaf;col[1]*=.64f+.54f*leaf;col[2]*=.63f+.41f*leaf;
                    }else{const float bark=sample(materials,materialTextureSize,u,v,3);
                        for(auto& channel:col)channel*=std::clamp(1.f+(bark-.68f)*1.3f,.45f,1.30f);}
                    out={z,col,{n.x*.5f+.5f,n.y*.5f+.5f,n.z*.5f+.5f},true};
                }
            }
            const unsigned tile=type*views+angle,ox=(tile%4)*tileSize,oy=(tile/4)*tileSize;
            for(int y=0;y<tileSize;y++)for(int x=0;x<tileSize;x++){
                std::array<float,3> color{},normal{};unsigned hits=0;
                for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
                    const auto& s=samples[std::size_t(y*2+dy)*res+x*2+dx];if(!s.hit)continue;
                    for(unsigned k=0;k<3;k++){color[k]+=s.rgb[k];normal[k]+=s.normal[k];}++hits;
                }
                const auto offset=(std::size_t(oy+y)*atlasSize+ox+x)*4;
                for(unsigned k=0;k<3;k++){
                    result.rgba[0][offset+k]=encode(color[k]*.25f);
                    result.rgba[1][offset+k]=encode(normal[k]*.25f);
                }
                result.rgba[0][offset+3]=result.rgba[1][offset+3]=encode(hits*.25f);
            }
        }
    }
    return result;
}
inline bool validAtlas(const Atlas& a){
    const auto size=std::size_t(atlasSize)*atlasSize*4;
    if(a.rgba[0].size()!=size||a.rgba[1].size()!=size)return false;
    for(const auto& e:a.extent)if(!std::isfinite(e.halfWidth)||!std::isfinite(e.top)||!std::isfinite(e.bottom)||
        e.halfWidth<=0||e.bottom>=0||e.top<=0)return false;
    for(unsigned tile=0;tile<16;tile++){
        unsigned covered=0,partial=0;
        for(int y=0;y<tileSize;y++)for(int x=0;x<tileSize;x++){
            const auto i=(std::size_t((tile/4)*tileSize+y)*atlasSize+(tile%4)*tileSize+x)*4;
            const auto coverage=a.rgba[0][i+3];
            if(a.rgba[1][i+3]!=coverage)return false;
            for(unsigned k=0;k<3;k++)if(a.rgba[0][i+k]>coverage||a.rgba[1][i+k]>coverage)return false;
            if((x<2||x>=tileSize-2||y<2||y>=tileSize-2)&&coverage)return false;
            if(coverage>127)++covered;
            if(coverage>0&&coverage<255)++partial;
        }
        if(covered<200||covered>3000||partial<20)return false;
    }
    return true;
}
} // namespace aincrad_render::forest_impostor
