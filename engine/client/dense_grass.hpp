#pragma once
#include "flora.hpp"
#include "meadow_palette.hpp"
#include "vegetation_lod.hpp"
#include "grass_pigment.hpp"
#include "landscape.hpp"
#include "scenic_mosaic.hpp"
#include "scenery.hpp"
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <optional>
#include <type_traits>

namespace aincrad_render::dense_grass {
using flora::Point;
using flora::Rgb;
using flora::random;

// Original shared tuft silhouette. The local dimensions are normalized;
// the instance chooses horizontal spread, height, yaw and leaf color.
inline constexpr float localRadius=.55f,windRadius=.05f;
inline constexpr unsigned highBlades=7,lowBlades=4;
inline std::vector<Point> tuft(bool detailed,bool curved=true){
    std::vector<Point> out;out.reserve((detailed?highBlades*9:lowBlades*3));
    for(unsigned i=0;i<(detailed?highBlades:lowBlades);i++){
        const float a=2*flora::pi*float(i)/highBlades+.29f*random(i*97+8);
        const Point along{std::cos(a),0,std::sin(a)},side{-along.z,0,along.x};
        const float height=.68f+.30f*random(i*71+11),lean=.18f+.18f*random(i*71+21);
        const float width=.035f+.030f*random(i*71+31);
        const Point root=along*(.035f+.075f*random(i*71+41));
        Point mid=root+Point{0,height*.58f,0}+along*(lean*.28f);
        Point tip=root+Point{0,height,0}+along*lean;
        float rootWidth=width,midWidth=width*.55f;
        if(curved&&detailed){
            // Narrow leaf sheaths and broad lower-middle blades replace
            // the old broad-based stiff triangle silhouette. Preserve
            // each low-tier blade's root-center and tip exactly. The
            // extra three near blades include longer reclining leaves
            // for natural variance without a higher face budget.
            rootWidth=width*(.43f+.12f*random(i*113u+517u));
            midWidth=width*(.88f+.15f*random(i*113u+627u));
            if(i<lowBlades){
                mid=root+Point{0,height*(.52f+.17f*random(i*113u+391u)),0}
                    +along*(lean*(.31f+.18f*random(i*113u+421u)));
            }else{
                const float outerHeight=height*(.75f+.16f*random(i*113u+701u));
                const float outerLean=std::min(.43f,lean+.055f+.018f*random(i*113u+811u));
                tip=root+Point{0,outerHeight,0}+along*outerLean;
                mid=root+Point{0,outerHeight*(.81f+.10f*random(i*113u+479u)),0}
                    +along*(outerLean*(.39f+.13f*random(i*113u+449u)));
            }
        }
        const Point left=root-side*rootWidth,right=root+side*rootWidth;
        const Point ml=mid-side*midWidth,mr=mid+side*midWidth;
        if(detailed)out.insert(out.end(),{left,right,mr,left,mr,ml,ml,mr,tip});
        else out.insert(out.end(),{left,right,tip});
    }
    return out;
}
// Shared static blade frame, not a per-instance attribute. The low
// silhouette and its lighting are unchanged. The new detailed template
// shares the low blade center anchors and tips; the curved midpoint
// blends the segment normals. The reference preserves every old sample.
struct BladeVertex{Point p,n;float tint{};};
static_assert(sizeof(BladeVertex)==28&&offsetof(BladeVertex,n)==12&&offsetof(BladeVertex,tint)==24,
    "Dense grass static blade layout");
inline std::vector<BladeVertex> litTuft(bool detailed,bool curved=true){
    const auto high=tuft(true,detailed&&curved),positions=tuft(detailed,curved);
    std::vector<BladeVertex> out;out.reserve(positions.size());
    constexpr std::array<unsigned,9> rings{0,0,1,0,1,1,1,1,2};
    const unsigned stride=detailed?9:3;
    for(unsigned i=0;i<(detailed?highBlades:lowBlades);i++){
        const auto j=i*9;
        const Point root=(high[j]+high[j+1])*.5f,mid=(high[j+2]+high[j+5])*.5f,tip=high[j+8];
        const Point side=flora::unit(high[j+1]-high[j]);
        const Point n0=flora::unit(flora::cross(side,mid-root));
        const Point n2=flora::unit(flora::cross(side,tip-mid));
        const std::array<Point,3> normal{n0,flora::unit(n0+n2),n2};
        const float tint=.91f+.18f*random(i*197u+517u);
        for(unsigned v=0;v<stride;v++){
            const unsigned ring=detailed?rings[v]:v==2?2u:0u;
            out.push_back({positions[i*stride+v],normal[ring],tint});
        }
    }
    return out;
}
// The High template keeps its four shared core blade strips exactly.
// Reallocate the outer nine triangles into three slender, two-triangle
// lanceolate ribbons and three tall fine blades. Ten leaves instead of
// seven, still 21 triangles/63 vertices and the same static/instance
// layouts. The low template and old curved path remain exact.
inline constexpr unsigned fineRibbons=3,fineWisps=3,fineLeaves=lowBlades+fineRibbons+fineWisps;
inline std::vector<BladeVertex> fineLitTuft(bool detailed,bool curved=true,bool fine=true){
    const auto original=litTuft(detailed,curved);
    if(!detailed||!curved||!fine)return original;
    std::vector<BladeVertex> out;out.reserve(original.size());
    out.insert(out.end(),original.begin(),original.begin()+lowBlades*9u);
    for(unsigned i=lowBlades;i<highBlades;i++){
        const auto j=i*9u;
        const auto& a=original[j];const auto& b=original[j+1];
        const auto& ml=original[j+5];const auto& mr=original[j+2];
        const auto& tip=original[j+8];
        const Point root=(a.p+b.p)*.5f,mid=(ml.p+mr.p)*.5f;
        const float narrow=.62f+.16f*random(i*173u+3981u);
        const BladeVertex base{root,a.n,a.tint*.97f},
            left{mid+(ml.p-mid)*narrow,ml.n,ml.tint},
            right{mid+(mr.p-mid)*narrow,mr.n,mr.tint};
        // Narrow leaf sheath at the root; the old outer tip and mid
        // center remain fixed. The two triangles share one real edge.
        out.insert(out.end(),{base,right,left,left,right,tip});
    }
    for(unsigned i=0;i<fineWisps;i++){
        const auto h=3947u+i*103u;
        const float a=.62f+2.f*flora::pi*float(i)/fineWisps+.25f*(random(h)-.5f);
        const Point along{std::cos(a),0,std::sin(a)},side{-along.z,0,along.x};
        const Point root=along*(.055f+.055f*random(h+3u));
        const float width=.014f+.013f*random(h+7u);
        const float height=.72f+.25f*random(h+13u),lean=.24f+.16f*random(h+19u);
        const Point tip=root+along*lean+Point{0,height,0};
        const auto normal=flora::unit(flora::cross(side,tip-root));
        const float tint=.98f+.14f*random(h+31u);
        out.insert(out.end(),{{root-side*width,normal,tint*.96f},{root+side*width,normal,tint*.96f},{tip,normal,tint}});
    }
    return out;
}
// Ground-cover micro-patch: keep the four curved core blades, but
// allocate the remaining nine triangles to nine separate, shorter
// leaves growing between them. The peripheral roots spread outward
// instead of all emerging from a tight central point. Every new X/Z
// coordinate is a convex combination of existing template points:
// no larger culling envelope, instance width or extra anchor is needed.
inline constexpr unsigned spreadLeaves=lowBlades+9;
inline std::vector<BladeVertex> spreadLitTuft(bool detailed,bool curved=true,bool fine=true,bool spread=true){
    const auto reference=fineLitTuft(detailed,curved,fine);
    if(!detailed||!curved||!fine||!spread)return reference;
    const auto full=litTuft(true,true);
    std::vector<BladeVertex> out;out.reserve(reference.size());
    out.insert(out.end(),reference.begin(),reference.begin()+lowBlades*9u);
    const auto mixPoint=[](Point a,Point b,float t){return a*(1.f-t)+b*t;};
    const auto append=[&](Point a,Point b,Point tip,float tint){
        a.y=b.y=0.f;
        const auto n=flora::unit(flora::cross(b-a,tip-a));
        out.insert(out.end(),{{a,n,tint*.96f},{b,n,tint*.96f},{tip,n,tint}});
    };
    for(unsigned i=0;i<3;i++){
        const unsigned j=(lowBlades+i)*9u,next=(lowBlades+(i+1)%3u)*9u;
        const auto a=full[j].p,b=full[j+1].p,left=full[j+5].p,right=full[j+2].p;
        const Point root=(a+b)*.5f,mid=(left+right)*.5f,tip=full[j+8].p;
        const Point neighbor=(full[next+5].p+full[next+2].p)*.5f;
        const auto seed=9127u+i*197u;
        // A medium peripheral leaf, rooted partway toward the old
        // shoulder. Unlike the old pointed sheath it has a real base.
        Point outer=tip;outer.y*=.68f+.12f*random(seed+1u);
        append(mixPoint(a,left,.48f),mixPoint(b,right,.48f),outer,
            .94f+.12f*random(seed+9u));
        // A low leaf pointing obliquely into the gap between two fans.
        // Convex combinations use only prior coordinates, including
        // the neighboring shoulder/tip; the two base endpoints straddle
        // a radial line rather than the preceding leaf's tangent line.
        Point diagonal=mixPoint(mid,full[next+8].p,.48f);
        diagonal.y=.35f+.14f*random(seed+15u);
        const auto inner=mixPoint(mixPoint(root,mid,.66f),neighbor,.25f);
        const auto outside=mixPoint(mixPoint(mid,tip,.12f),neighbor,.25f);
        append(inner,outside,diagonal,.90f+.10f*random(seed+21u));
        // Replant the fine blade farther out in the same old footprint.
        const auto k=lowBlades*9u+fineRibbons*6u+i*3u;
        auto wisp=reference[k+2].p;
        wisp.y*=.58f+.16f*random(seed+31u);
        append(mixPoint(reference[k].p,reference[k+2].p,.37f),
            mixPoint(reference[k+1].p,reference[k+2].p,.37f),wisp,
            .97f+.10f*random(seed+37u));
    }
    return out;
}
// Independent static UV stream for the optional High pigment program.
// Keep every position/normal/tint byte and the instance layout exact.
// Each blade's V runs from its own root to tip, and the transverse
// U follows the authored left/right points; shared triangle corners
// agree exactly. No new attribute is used by the untextured program.
using BladeUV=std::array<float,2>;
static_assert(sizeof(BladeUV)==8,"Grass pigment UV layout");
inline std::vector<BladeUV> bladeUVs(bool detailed,bool curved=true,bool fine=true,bool spread=false){
    const auto mesh=spreadLitTuft(detailed,curved,fine,spread);
    std::vector<BladeUV> uv;uv.reserve(mesh.size());
    const auto tri=[&]{uv.insert(uv.end(),{{0,0},{1,0},{.5f,1}});};
    const auto full=[&]{
        const auto k=uv.size();
        const float v=std::clamp(mesh[k+2].p.y/std::max(mesh[k+8].p.y,.001f),0.f,1.f);
        uv.insert(uv.end(),{{0,0},{1,0},{1,v},{0,0},{1,v},{0,v},{0,v},{1,v},{.5f,1}});
    };
    if(!detailed){for(unsigned i=0;i<lowBlades;i++)tri();return uv;}
    if(!curved||!fine){for(unsigned i=0;i<highBlades;i++)full();return uv;}
    for(unsigned i=0;i<lowBlades;i++)full();
    if(spread){for(unsigned i=0;i<9;i++)tri();return uv;}
    for(unsigned i=0;i<fineRibbons;i++){
        const auto k=uv.size();
        const float v=std::clamp(mesh[k+1].p.y/std::max(mesh[k+5].p.y,.001f),0.f,1.f);
        uv.insert(uv.end(),{{.5f,0},{1,v},{0,v},{0,v},{1,v},{.5f,1}});
    }
    for(unsigned i=0;i<fineWisps;i++)tri();
    return uv;
}
// A cheaper partial approximation of the photo pigment. Sample
// each authored corner once and store only the relative luminance in
// the already present scalar tint. Area-weight normalization per blade
// keeps its mean tint multiplier at one, reducing the brightness jump
// to the unchanged lower tier. Geometry, buffer layout and shader are
// untouched. Neutral/missing source and lower tiers are byte-exact.
inline std::vector<BladeVertex> bakedPigmentTuft(bool detailed,bool curved,bool fine,bool spread,const grass_pigment::Asset* asset){
    auto mesh=spreadLitTuft(detailed,curved,fine,spread);
    if(!detailed||!asset||asset->rgb.size()!=grass_pigment::rgbBytes)return mesh;
    const auto uv=bladeUVs(detailed,curved,fine,spread);
    if(uv.size()!=mesh.size())return mesh; // keep original on any layout mismatch
    std::vector<unsigned> strides;
    if(!curved||!fine)strides.assign(highBlades,9);
    else{
        strides.assign(lowBlades,9);
        if(spread)strides.insert(strides.end(),9,3);
        else{strides.insert(strides.end(),fineRibbons,6);strides.insert(strides.end(),fineWisps,3);}
    }
    std::size_t total=0;
    for(const unsigned stride:strides){
        if(!stride||stride>9||stride%3)return mesh;
        total+=stride;
    }
    if(total!=mesh.size())return mesh;
    std::size_t offset=0;
    for(const unsigned stride:strides){
        double integral=0,areaSum=0;
        std::array<float,9> sample{};
        for(unsigned k=0;k<stride;k++)sample[k]=grass_pigment::scalarAt(*asset,uv[offset+k][0],uv[offset+k][1]);
        // Twice the area is sufficient for normalization; retaining
        // double accumulators avoids drift across the triangle strips.
        for(unsigned k=0;k<stride;k+=3){
            const auto a=mesh[offset+k].p,b=mesh[offset+k+1].p,c=mesh[offset+k+2].p;
            const auto n=flora::cross(b-a,c-a);
            const double area=std::sqrt(double(flora::dot(n,n)));
            integral+=area*(double(sample[k])+sample[k+1]+sample[k+2])/3.;
            areaSum+=area;
        }
        const float mean=areaSum>0.?float(integral/areaSum):1.f;
        if(mean>0.f)for(unsigned k=0;k<stride;k++)
            mesh[offset+k].tint*=1.f+.80f*(sample[k]/mean-1.f);
        offset+=stride;
    }
    return mesh;
}
// Pack only identical complete blade vertices (including normals,
// tint and signed zero). The static template is tiny, so a bounded
// linear search avoids a hash table and preserves first occurrence
// and the original triangle order. Low and non-saving layouts
// continue to use the existing array template.
struct IndexedTuft {
    std::vector<BladeVertex> vertices;
    std::vector<std::uint16_t> indices;
};
inline std::optional<IndexedTuft> indexedTuft(const std::vector<BladeVertex>& expanded){
    static_assert(std::is_trivially_copyable_v<BladeVertex>);
    if(expanded.empty()||expanded.size()%3||expanded.size()>highBlades*9u)return std::nullopt;
    IndexedTuft out;out.vertices.reserve(expanded.size());out.indices.reserve(expanded.size());
    for(const auto& v:expanded){
        for(float x:{v.p.x,v.p.y,v.p.z,v.n.x,v.n.y,v.n.z,v.tint})
            if(!std::isfinite(x))return std::nullopt;
        auto index=out.vertices.size();
        for(std::size_t j=0;j<out.vertices.size();++j)
            if(std::memcmp(&v,&out.vertices[j],sizeof(v))==0){index=j;break;}
        if(index==out.vertices.size())out.vertices.push_back(v);
        out.indices.push_back(std::uint16_t(index));
    }
    if(out.vertices.size()*sizeof(BladeVertex)+out.indices.size()*sizeof(std::uint16_t)>=
        expanded.size()*sizeof(BladeVertex))return std::nullopt;
    return out;
}
inline bool exactTuft(const std::vector<BladeVertex>& expanded,const IndexedTuft& packed) noexcept{
    if(expanded.size()!=packed.indices.size()||packed.vertices.empty())return false;
    for(std::size_t i=0;i<expanded.size();++i)
        if(packed.indices[i]>=packed.vertices.size()||
           std::memcmp(&expanded[i],&packed.vertices[packed.indices[i]],sizeof(BladeVertex))!=0)return false;
    return true;
}
struct Instance {
    float x{},y{},z{},cs{},sn{},width{},height{};
    std::uint8_t r{},g{},b{},a{255};
};
static_assert(sizeof(Instance)==32&&offsetof(Instance,r)==28,"Dense grass instance layout");
struct Patch {std::size_t first{},low{},high{}; Bounds bounds,lodBounds;bool scenic{};};
struct Field {std::vector<Instance> instances;std::vector<Patch> patches;};
inline constexpr unsigned cells=24,maxLow=cells,maxHigh=cells*4,patchCount=144,scenicPatchLimit=36;
inline CullPoint transformed(const Instance& i,Point p){
    return {i.x+i.width*(i.cs*p.x+i.sn*p.z),i.y+i.height*p.y,i.z+i.width*(-i.sn*p.x+i.cs*p.z)};
}
inline void addInstance(Field& f,Patch& patch,float x0,float x1,float z0,float z1,unsigned cell,unsigned sub,std::uint32_t seed,bool natural,bool woodlandSky,bool seamless=false,
                        float left=.32f,float right=.32f,float bottom=.32f,float top=.32f,bool rootContact=true){
    const auto h=seed+cell*409u+sub*71u;
    constexpr float inset=.32f;
    // Old patches independently leave .64 m of empty ground along
    // every interior boundary. The High replacement preserves real
    // road/field margins, but only a narrow jitter safety inset at
    // computational patch seams. No extra anchors or draw attributes.
    const float xSpan=seamless?x1-x0-left-right:x1-x0-2*inset;
    const float zSpan=seamless?z1-z0-bottom-top:z1-z0-2*inset;
    const float jitterBase=seamless?.035f:.14f,jitterSpan=seamless?.93f:.72f;
    const unsigned ix=cell%4*2+sub%2,iz=cell/4*2+sub/2;
    const float angle=2*flora::pi*random(h+3),dry=random(h+13),shade=.87f+.24f*random(h+29);
    const Rgb palette=dry>.84f?Rgb{126,132,70}:dry<.2f?Rgb{67,105,46}:Rgb{88,128,55};
    const auto col=flora::tint(palette,shade);
    Instance i{x0+(seamless?left:inset)+xSpan*(ix+jitterBase+jitterSpan*random(h+9))/8.f,.008f,
        z0+(seamless?bottom:inset)+zSpan*(iz+jitterBase+jitterSpan*random(h+19))/12.f,
        std::cos(angle),std::sin(angle),.32f+.16f*random(h+5),.21f+.29f*random(h+7),
        col[0],col[1],col[2],255};
    if(seamless){
        // The original nominal patch footprint is the distance/extent
        // reference. A wider culling envelope must not promote whole
        // patches to expensive High geometry just because the artificial
        // empty corridor was removed. Culling still uses actual bounds.
        const float x=x0+inset+(x1-x0-2*inset)*(ix+.14f+.72f*random(h+9))/8.f;
        const float z=z0+inset+(z1-z0-2*inset)*(iz+.14f+.72f*random(h+19))/12.f;
        const auto old=meadow_palette::tuft(x,z,{i.r,i.g,i.b});
        const float r=localRadius*(i.width*old.width)+windRadius;
        patch.lodBounds.include({x-r,i.y,z-r});
        patch.lodBounds.include({x+r,i.y+i.height*old.height,z+r});
    }
    if(natural){const auto t=meadow_palette::tuft(i.x,i.z,{i.r,i.g,i.b});
        i.width*=t.width;i.height*=t.height;i.r=t.color[0];i.g=t.color[1];i.b=t.color[2];
        if(woodlandSky)i.a=meadow_palette::interpolatedSky(i.x,i.z,rootContact);
    }
    f.instances.push_back(i);
    if(seamless){
        // Exact shared template extrema (all selectable curved/legacy/
        // fine shapes) plus the conservative procedural wind margin.
        // A generic radial envelope becomes unnecessarily broad when
        // roots reach the patch edges; these one-time bounds keep the
        // crossing leaves visible without gratuitous neighbor draws.
        struct Envelope{std::vector<Point> hull;float height{};};
        static const auto envelope=[](){
            auto p=tuft(true,false);const auto curved=tuft(true,true);
            p.insert(p.end(),curved.begin(),curved.end());
            const auto low=tuft(false,false);
            p.insert(p.end(),low.begin(),low.end());
            for(const auto& v:fineLitTuft(true,true,true))p.push_back(v.p);
            Envelope result;
            // Rotated horizontal extrema lie on the shared convex hull;
            // discard interior/duplicate points once, not per instance.
            for(auto& q:p){result.height=std::max(result.height,q.y);q.y=0.f;}
            std::sort(p.begin(),p.end(),[](Point a,Point b){return a.x==b.x?a.z<b.z:a.x<b.x;});
            p.erase(std::unique(p.begin(),p.end(),[](Point a,Point b){return a.x==b.x&&a.z==b.z;}),p.end());
            const auto turn=[](Point a,Point b,Point c){
                return (double(b.x)-a.x)*(double(c.z)-a.z)-(double(b.z)-a.z)*(double(c.x)-a.x);
            };
            const auto push=[&](Point q,std::size_t floor){
                auto& h=result.hull;
                while(h.size()>=floor+2&&turn(h[h.size()-2],h.back(),q)<=0.0)h.pop_back();
                h.push_back(q);
            };
            for(auto q:p)push(q,0);
            const auto lower=result.hull.size();
            for(std::size_t k=p.size()-1;k>0;--k)push(p[k-1],lower-1);
            result.hull.pop_back();
            return result;
        }();
        constexpr float margin=windRadius+.0001f;
        for(const auto q:envelope.hull){
            const auto p=transformed(i,q);
            patch.bounds.include({p.x-margin,i.y,p.z-margin});
            patch.bounds.include({p.x+margin,i.y+i.height*envelope.height+.0001f,p.z+margin});
        }
    }else{
        const float r=localRadius*i.width+windRadius;
        patch.bounds.include({i.x-r,i.y,i.z-r});patch.bounds.include({i.x+r,i.y+i.height,i.z+r});
    }
}
// Sparse scenic tussock pockets extend the apparent meadow past its
// flat gameplay boundary. They are decorative, rooted against the actual
// triangulated slope, and use only the existing four-face low template.
// No extra draw or material stream. Wide pockets are capped at 24 roots.
inline void appendScenic(Field& field,bool woodlandSky){
    const auto low=tuft(false,false);
    const auto rocks=scenery::placements();
    for(unsigned side=0;side<4;++side)for(unsigned pocket=0;pocket<9;++pocket){
        const auto seed=hash(9167u+side*1973u+pocket*829u);
        const float along=-32.f+8.f*float(pocket)+2.f*(random(seed+7)-.5f);
        const float outward=27.3f+5.8f*random(seed+11);
        const float sign=side%2?1.f:-1.f;
        const float cx=side<2?sign*outward:along,cz=side<2?along:sign*outward;
        // Do not plant the presentation lane leading out of the gate.
        if(side>=2&&std::abs(cx)<6.f)continue;
        Patch p;p.first=field.instances.size();p.scenic=true;
        const float angle=2.f*flora::pi*random(seed+31);
        const float cs=std::cos(angle),sn=std::sin(angle);
        for(unsigned j=0;j<maxLow;++j){
            const auto h=seed+j*523u;
            // Jittered oval pockets, not a rigid band or cells. Outer
            // row lengths and the open spaces between pockets vary.
            const float u=(float(j%6)+.18f+.64f*random(h+13))/6.f*2.f-1.f;
            const float v=(float(j/6)+.18f+.64f*random(h+17))/4.f*2.f-1.f;
            if(u*u+v*v>1.02f)continue;
            const float x=cx+2.85f*u*cs+1.82f*v*sn,z=cz-2.85f*u*sn+1.82f*v*cs;
            if(std::max(std::abs(x),std::abs(z))<26.f||std::abs(x)<5.5f)continue;
            bool occupied=false;
            for(const auto& r:rocks)if(r.kind==scenery::Kind::Boulder){
                const float dx=x-r.x,dz=z-r.z,d=r.scale*.88f+.32f;
                if(dx*dx+dz*dz<d*d){occupied=true;break;}
            }
            if(occupied)continue;
            const auto yaw=2.f*flora::pi*random(h+19);
            const float ground=landscape::ground(x,z);
            const auto n=landscape::normal(x,z);
            if(n.y<.83f)continue;
            const auto sample=scenic_mosaic::pigment({{x,ground,z},n,landscape::erodedColor(x,z,ground,n),255});
            const auto c=flora::tint(sample.rgb,.91f+.24f*random(h+29));
            Instance i{x,ground,z,std::cos(yaw),std::sin(yaw),.70f+.31f*random(h+23),.34f+.28f*random(h+25),c[0],c[1],c[2],255};
            if(woodlandSky)i.a=landscape::skyVisibility(x,z,ground,n);
            float root=ground;
            for(const auto q:low)if(q.y==0.f){
                const auto t=transformed(i,q);root=std::min(root,landscape::ground(t.x,t.z));
            }
            // The same root and scale are used by every blade, even
            // on a triangle boundary. Reject over-buried steep clumps.
            if(ground-root>i.height*.38f)continue;
            i.y=root-.009f;
            const float r=localRadius*i.width+windRadius;
            p.bounds.include({i.x-r,i.y,i.z-r});p.bounds.include({i.x+r,i.y+i.height,i.z+r});
            field.instances.push_back(i);
        }
        p.low=p.high=field.instances.size()-p.first;
        if(p.low){p.lodBounds=p.bounds;field.patches.push_back(p);}
    }
}
inline Field makeField(bool natural=true,bool woodlandSky=false,bool seamless=false,bool rootContact=true,bool scenic=false){
    seamless=seamless&&natural;
    Field f;f.patches.reserve(patchCount);f.instances.reserve(patchCount*maxHigh);
    for(int sign:{-1,1})for(int ix=0;ix<6;ix++)for(int iz=0;iz<12;iz++){
        const float lo=4.05f+ix*3.2f,hi=lo+3.2f,x0=sign>0?lo:-hi,x1=sign>0?hi:-lo;
        const float z0=-23.6f+iz*3.92f,z1=z0+3.92f;
        const auto seed=hash(197u+unsigned(ix*127+iz*23+(sign>0?10031:0)));
        Patch p;p.first=f.instances.size();
        constexpr float seamInset=.055f,outerInset=.32f;
        const float near=ix==0?outerInset:seamInset,far=ix==5?outerInset:seamInset;
        const float left=sign>0?near:far,right=sign>0?far:near;
        const float bottom=iz==0?outerInset:seamInset,top=iz==11?outerInset:seamInset;
        std::array<int,cells> preferred{};preferred.fill(-1);
        const float density=.70f+.28f*random(seed+113u);
        // One randomly chosen subcell per coarser cell, followed by the
        // additional dense anchors. The low tier is literally a prefix.
        for(unsigned c=0;c<cells;c++){
            if(c&&random(seed+c*313u+17)>density)continue;
            preferred[c]=int(hash(seed+c*313u)%4u);
            addInstance(f,p,x0,x1,z0,z1,c,unsigned(preferred[c]),seed,natural,woodlandSky,seamless,left,right,bottom,top,rootContact);
        }
        p.low=f.instances.size()-p.first;
        std::array<unsigned,maxHigh-maxLow> extras{};unsigned extraCount=0;
        for(unsigned c=0;c<cells;c++){
            if(preferred[c]<0)continue;
            for(unsigned sub=0;sub<4;sub++)if(sub!=unsigned(preferred[c])&&random(seed+c*251u+sub*47u+3)<.72f+.24f*density)
                extras[extraCount++]=c*4+sub;
        }
        // A deterministic shuffled prefix keeps progressively added low
        // anchors dispersed across the patch, not in a strip along one edge.
        std::sort(extras.begin(),extras.begin()+extraCount,[&](unsigned a,unsigned b){
            const auto ha=hash(seed+a*971u+173),hb=hash(seed+b*971u+173);
            return ha==hb?a<b:ha<hb;
        });
        for(unsigned i=0;i<extraCount;i++)addInstance(f,p,x0,x1,z0,z1,extras[i]/4,extras[i]%4,seed,natural,woodlandSky,seamless,left,right,bottom,top,rootContact);
        p.high=f.instances.size()-p.first;
        if(!seamless)p.lodBounds=p.bounds;
        f.patches.push_back(p);
    }
    if(scenic)appendScenic(f,woodlandSky);
    return f;
}
inline bool validField(const Field& f){
    if(f.patches.size()<patchCount||f.patches.size()>patchCount+scenicPatchLimit||f.instances.size()>patchCount*maxHigh+scenicPatchLimit*maxLow)return false;
    std::size_t next=0;
    for(std::size_t i=0;i<f.patches.size();++i){
        const auto& p=f.patches[i];
        if(p.scenic!=(i>=patchCount)||(p.scenic&&p.low!=p.high))return false;
        if(p.first!=next||!p.bounds.valid()||!p.lodBounds.valid()||!p.low||p.low>maxLow||p.high<p.low||p.high>maxHigh||p.high>f.instances.size()-next)return false;
        next+=p.high;
    }
    return next==f.instances.size();
}
struct Selection{
    std::vector<VegetationTier> previous;
    std::array<std::vector<Instance>,2> visible;
    std::array<std::vector<DrawSpan>,2> selected,scratch;
    std::array<std::uint64_t,2> revision{};
    std::array<std::size_t,2> patches{};
    void initialize(std::size_t capacity,std::size_t count=patchCount){
        previous.assign(count,VegetationTier::Distant);
        for(auto& list:visible){list.clear();list.reserve(capacity);}
        for(auto* pair:{&selected,&scratch})for(auto& list:*pair){list.clear();list.reserve(count);}
        revision={};patches={};
    }
};
inline void select(const Field& field,const Frustum& frustum,CullPoint eye,int sceneHeight,bool culling,Selection& state){
    if(state.previous.size()!=field.patches.size())state.initialize(field.instances.size(),field.patches.size());
    state.patches={};for(auto& list:state.scratch)list.clear();
    for(std::size_t i=0;i<field.patches.size();i++){
        const auto& p=field.patches[i];
        VegetationObject object;object.bounds=p.bounds;object.groundCover=true;
        const float pixels=projectedExtent(p.lodBounds,eye,sceneHeight);
        const auto tier=p.scenic?
            (pixels>=(state.previous[i]==VegetationTier::Distant?38.f:30.f)?VegetationTier::Low:VegetationTier::Distant):
            selectTier(object,pixels,true,state.previous[i]);
        state.previous[i]=tier;
        if(tier==VegetationTier::Distant||(culling&&!frustum.visible(p.bounds)))continue;
        const unsigned kind=tier==VegetationTier::High?1u:0u;
        // Near low-tier patches retain all or nearly all anchors; distant
        // low-tier patches thin a stable shuffled subset. This reduces the
        // obvious rectangles at the high/low border without adding geometry
        // to the distant preset.
        const float extra=std::clamp((pixels-65.f)/85.f,0.f,1.f);
        const auto count=kind?p.high:p.low+std::size_t(extra*float(p.high-p.low));
        state.scratch[kind].push_back({p.first,count});++state.patches[kind];
    }
    for(unsigned i=0;i<2;i++){
        const auto same=[](const DrawSpan& a,const DrawSpan& b){return a.first==b.first&&a.count==b.count;};
        if(state.selected[i].size()==state.scratch[i].size()&&
            std::equal(state.selected[i].begin(),state.selected[i].end(),state.scratch[i].begin(),same))continue;
        state.selected[i].swap(state.scratch[i]);
        auto& list=state.visible[i];list.clear();
        for(const auto& span:state.selected[i])
            list.insert(list.end(),field.instances.begin()+span.first,field.instances.begin()+span.first+span.count);
        ++state.revision[i];
    }
}
} // namespace aincrad_render::dense_grass
