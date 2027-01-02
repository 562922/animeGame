#pragma once
#include "organic_flora.hpp"
#include "landscape.hpp"
#include "scanned_rock.hpp"

namespace aincrad_render::distant_forest {
// Original low-cost woodland silhouettes, not canonical map content.
// All instances are scenery beyond the playable area and noncasting.
inline constexpr std::size_t maxPlacements=160;
inline constexpr unsigned templateCount=6;
inline constexpr std::size_t layeredConiferBudget=430,layeredMidConiferBudget=240,compactConiferBudget=320,compactMidConiferBudget=176;
inline constexpr std::array<std::size_t,templateCount> faceBudget{84,150,210,60,110,layeredConiferBudget};
struct Vertex {float x,y,z,nx,ny,nz,u,v;std::uint8_t r,g,b,kind;};
static_assert(sizeof(Vertex)==36,"Packed forest template vertex");
using flora::Point;using flora::Rgb;using flora::Face;
using flora::pi;using flora::random;using flora::unit;using flora::dot;using flora::cross;using flora::tint;
using Instance=scanned_rock::Instance;
struct Templates {
    std::array<std::vector<Vertex>,templateCount> meshes;
    std::array<Bounds,2> bounds;
};
inline std::vector<Face> broadleaf(std::uint32_t seed,unsigned tier){
    const bool near=tier==2,ultra=tier==0;
    std::vector<Face> faces;faces.reserve(210);
    const float a=2*pi*random(seed),h=.94f+.12f*random(seed+1);
    const Point lean{.35f*std::cos(a),0,.35f*std::sin(a)};
    const Point fork=lean+Point{0,2.4f*h,0},tip=lean*1.35f+Point{0,4.15f*h,0};
    const Rgb bark{91,68,43},leaves=tint({64,102,42},.9f+.18f*random(seed+3));
    flora::smoothTube(faces,{0,0,0},fork,.27f,.15f,near?5:3,bark,seed+7);
    flora::smoothTube(faces,fork,tip,.15f,.045f,near?5:3,bark,seed+8);
    const int sides=near?7:5,rings=ultra?2:3;
    flora::organicLobe(faces,tip+Point{0,.21f,0},{1.3f,1.14f*h,1.22f},leaves,seed+9,sides,rings);
    for(unsigned i=0;i<4;i++){
        const auto k=seed+i*199u+23;
        const float ang=a+pi*.5f*i+.25f*(random(k)-.5f);
        const Point dir{std::cos(ang),0,std::sin(ang)};
        const Point end=fork+dir*(1.22f+.48f*random(k+2))+Point{0,.54f+.79f*random(k+3),0};
        if(!ultra||i%2==0)flora::smoothTube(faces,fork-Point{0,.28f,0},end,.105f,.033f,near?4:3,bark,k+4);
        flora::organicLobe(faces,end+Point{0,.28f,0},{1.01f+.19f*random(k+5),.87f*h,1.09f},
            tint(leaves,.87f+.25f*random(k+6)),k+7,sides,rings);
    }
    return faces;
}
// Tapering evergreen tiers with uneven radial skirts. Each level keeps
// its apex, footprint and angular phase between geometrical detail levels.
inline void coniferTier(std::vector<Face>& out,Point base,float radius,float height,
                        Rgb baseColor,std::uint32_t seed,unsigned tier,int sideOverride=0){
    const bool ultra=tier==0;const int sides=sideOverride?sideOverride:tier==2?8:tier==1?6:5;
    const float spin=2*pi*random(seed);
    const auto point=[&](int row,int i){
        const float a=spin+2*pi*float(i%sides)/sides;
        const float noise=.88f+.22f*random(seed+unsigned(i%sides)*93u);
        const float y=row==0?.10f*(random(seed+unsigned(i%sides)*71u+4)-.5f):.38f*height;
        const float k=row==0?radius:radius*.58f;
        return base+Point{std::cos(a)*k*noise,y,std::sin(a)*k*noise};
    };
    const Point apex=base+Point{.07f*radius,height,.04f*radius};
    const Point center=base+Point{0,-.04f*radius,0};
    const auto add=[&](Point a,Point b,Point c,Point outward,Rgb rgb,std::array<float,2> ua,std::array<float,2> ub,std::array<float,2> uc){
        if(dot(cross(c-a,b-a),outward)<0){std::swap(b,c);std::swap(ub,uc);}
        const auto n=unit(cross(c-a,b-a));
        const auto smoothN=[&](Point p){
            const auto r=p-base;
            const auto radial=unit(Point{r.x,.55f*radius,r.z});
            return outward.y<0?n:unit(n*.55f+radial*.45f);
        };
        out.push_back({{a,b,c},rgb,Surface::Canopy,false,true,{smoothN(a),smoothN(b),smoothN(c)},{ua,ub,uc}});
    };
    for(int i=0;i<sides;i++){
        const auto a=point(0,i),b=point(0,i+1);
        const auto p=(a+b)*.5f-base;
        const Point outward{p.x,.15f,p.z};
        const float u=float(i)/sides,v=float(i+1)/sides;
        const auto c=tint(baseColor,.89f+.22f*random(seed+64u+unsigned(i)*19u));
        add(center,a,b,{0,-1,0},tint(c,.73f),{.5f,.1f},{u,0},{v,0});
        if(!ultra){
            const auto d=point(1,i),e=point(1,i+1);
            add(a,b,e,outward,c,{u,0},{v,0},{v,.45f});
            add(a,e,d,outward,c,{u,0},{v,.45f},{u,.45f});
            add(d,e,apex,outward,tint(c,1.08f),{u,.45f},{v,.45f},{(u+v)*.5f,1});
        }else add(a,b,apex,outward,c,{u,0},{v,0},{(u+v)*.5f,1});
    }
}
inline std::vector<Face> conifer(std::uint32_t seed,unsigned tier){
    std::vector<Face> faces;faces.reserve(150);
    const float h=.94f+.12f*random(seed+1),w=.87f+.20f*random(seed+2);
    const Rgb bark{84,64,43},green=tint({48,88,50},.94f+.14f*random(seed+5));
    flora::smoothTube(faces,{0,0,0},{.07f,5.15f*h,.04f},.21f,.025f,tier==2?5:3,bark,seed+11);
    for(unsigned i=0;i<4;i++){
        const float y=(1.2f+1.01f*i)*h;
        const float radius=(1.65f-.28f*i)*w;
        coniferTier(faces,{.02f*i,y,.012f*i},radius,(2.0f-.13f*i)*h,
                    tint(green,.91f+.065f*i),seed+i*137u+81,tier);
    }
    return faces;
}
// Tapered closed foliage spray shared by the high conifer mesh and the
// much denser bake-only source. The asymmetric diamond cross section
// makes each branch an opaque 3D volume rather than a flat card.
inline void needleSpray(std::vector<flora::Face>& out,flora::Point root,flora::Point tip,
                        float width,float thickness,flora::Rgb color,std::uint32_t seed){
    using namespace flora;
    const auto axis=unit(tip-root),side=unit(cross(axis,Point{0,1,0})),up=unit(cross(side,axis));
    const auto center=root+(tip-root)*.43f;
    const std::array<Point,4> ring{center+side*width,center+up*thickness,center-side*width,center-up*thickness};
    const auto face=[&](Point a,Point b,Point c,Point outward,float tone,unsigned i){
        if(dot(cross(c-a,b-a),outward)<0)std::swap(b,c);
        const auto n=unit(cross(c-a,b-a));
        const auto uv=[&](Point p){const auto delta=p-root;return std::array<float,2>{dot(delta,axis)*1.7f,dot(delta,side)*3.f};};
        out.push_back({{a,b,c},tint(color,tone*(.93f+.15f*random(seed+i))),Surface::Canopy,false,true,
            {n,n,n},{uv(a),uv(b),uv(c)}});
    };
    for(unsigned i=0;i<4;i++){
        const unsigned j=(i+1)%4;
        const auto outward=(ring[i]+ring[j])*.5f-center;
        const float tone=outward.y>=0?1.07f:.82f;
        face(root,ring[i],ring[j],outward,tone,i);
        face(tip,ring[j],ring[i],outward,tone,i+4);
    }
}
// Compact closed spray: keep the two side shoulders, elevated ridge,
// original root and tip, but replace the four-point ring with a
// triangular cross section. This retains volume and underside shading
// while removing two faces per branch (no flat two-sided billboard).
inline void triangularNeedleSpray(std::vector<Face>& out,Point root,Point tip,
                                  float width,float thickness,Rgb color,std::uint32_t seed,bool rounded=false,bool coherent=false){
    const auto axis=unit(tip-root),side=unit(cross(axis,Point{0,1,0})),up=unit(cross(side,axis));
    const auto center=root+(tip-root)*.43f;
    // The underside corners are lowered to preserve most of the prior
    // vertical volume and the top ridge retains its previous position.
    const std::array<Point,3> ring{center+side*width-up*(thickness*.72f),center+up*thickness,
        center-side*width-up*(thickness*.72f)};
    // Precompute the same six outward faces. Smooth only their lighting:
    // angle-independent equal-face averaging avoids letting the largest
    // triangular facet dominate a narrow shoot's ridge. The underside
    // remains dark from the real normal/light angle rather than a sharp
    // flat-color seam between neighboring needle surfaces.
    const std::array<Point,5> points{root,tip,ring[0],ring[1],ring[2]};
    struct Triangle{std::array<unsigned,3> ids;Point normal;float tone;unsigned seedOffset;};
    std::array<Triangle,6> triangles{};
    std::array<Point,5> total{};
    unsigned next=0;
    const auto face=[&](unsigned a,unsigned b,unsigned c,Point outward,float tone,unsigned i){
        if(dot(cross(points[c]-points[a],points[b]-points[a]),outward)<0)std::swap(b,c);
        const auto n=unit(cross(points[c]-points[a],points[b]-points[a]));
        triangles[next++]={{a,b,c},n,tone,i};
        for(unsigned k:{a,b,c})total[k]=total[k]+n;
    };
    for(unsigned i=0;i<3;i++){
        const unsigned j=(i+1)%3;
        const auto outward=(ring[i]+ring[j])*.5f-center;
        const float tone=outward.y>=0?1.07f:.82f;
        face(0,2+i,2+j,outward,tone,i);
        face(1,2+j,2+i,outward,tone,i+4);
    }
    for(auto& n:total)n=unit(n);
    // A shared corner normal removes a lighting seam and permits exact
    // vertex reuse only when it is comfortably outward on every face.
    // Keep the existing per-face rounded blend at sharp creases.
    std::array<bool,5> share{};share.fill(rounded&&coherent);
    for(const auto& t:triangles)for(unsigned k:t.ids)
        share[k]=share[k]&&dot(total[k],t.normal)>=.20f;
    const auto uv=[&](Point p){const auto delta=p-root;return std::array<float,2>{dot(delta,axis)*1.7f,dot(delta,side)*3.f};};
    const Rgb shared=tint(color,.96f*(.96f+.08f*random(seed+19)));
    for(const auto& t:triangles){
        const auto norm=[&](unsigned k){
            if(!rounded)return t.normal;
            if(share[k])return total[k];
            // Preserve a small crease at the branch shoulders and keep
            // every interpolated vertex normal in its face hemisphere.
            const auto n=total[k];
            const float smoothing=dot(n,t.normal)>=.05f?.78f:.45f;
            return unit(t.normal*(1.f-smoothing)+n*smoothing);
        };
        const auto a=t.ids[0],b=t.ids[1],c=t.ids[2];
        out.push_back({{points[a],points[b],points[c]},rounded?shared:tint(color,t.tone*(.93f+.15f*random(seed+t.seedOffset))),
            Surface::Canopy,false,true,{norm(a),norm(b),norm(c)},{uv(points[a]),uv(points[b]),uv(points[c])}});
    }
}
// Only the High-detail live conifer tiers use these radial branches.
// Five or six overlapping central whorls maintain a dense inner crown,
// and the separate tapered boughs leave natural gaps at the silhouette.
inline std::vector<Face> layeredConifer(std::uint32_t seed,bool near=true,bool compact=false,bool rounded=false,bool coherent=false){
    std::vector<Face> faces;faces.reserve(compact?(near?compactConiferBudget:compactMidConiferBudget):(near?layeredConiferBudget:layeredMidConiferBudget));
    const float h=.94f+.12f*random(seed+1),w=.87f+.20f*random(seed+2);
    const Rgb bark{84,64,43},green=tint({48,88,50},.94f+.14f*random(seed+5));
    flora::smoothTube(faces,{0,0,0},{.07f,5.42f*h,.04f},.21f,.018f,near?7:5,bark,seed+11);
    constexpr std::array<unsigned,6> branches{8,8,7,7,6,5},midBranches{5,5,4,4,3,0};
    for(unsigned tier=0;tier<(near?6u:5u);tier++){
        const float y=(1.14f+(near?.68f:.84f)*tier)*h,radius=(1.72f-(near?.235f:.294f)*tier)*w;
        const float spin=2*pi*random(seed+tier*137u+81);
        const auto count=near?branches[tier]:midBranches[tier];
        const Point center{.017f*tier,y,.010f*tier};
        // A narrower core than the old cone, with real bough volume
        // filling its perimeter. Preserve dark interior foliage.
        coniferTier(faces,center+Point{0,.04f*h,0},radius*(near?.48f:.54f),(near?.98f:1.15f)*h,
            tint(green,.79f+.035f*tier),seed+tier*173u+29,0,compact?3:0);
        for(unsigned i=0;i<count;i++){
            const auto k=seed+tier*941u+i*113u+71;
            const float a=spin+2*pi*float(i)/count+.24f*(random(k)-.5f);
            const Point dir{std::cos(a),0,std::sin(a)};
            const float reach=radius*(.87f+.22f*random(k+1));
            const Point root=center+Point{0,.29f*(random(k+2)-.5f),0};
            const Point tip=root+dir*reach+Point{0,.23f-.20f*reach+.31f*(random(k+5)-.5f),0};
            const Rgb color=tint(green,(.94f+.027f*tier)*(.86f+.24f*random(k+4)));
            const float width=reach*((near?.25f:.31f)+.045f*random(k+8));
            const float thickness=reach*((near?.21f:.25f)+.045f*random(k+9));
            if(compact)triangularNeedleSpray(faces,root+dir*.035f,tip,width,thickness,color,k+20,rounded,coherent);
            else needleSpray(faces,root+dir*.035f,tip,width,thickness,color,k+20);
        }
    }
    coniferTier(faces,{.07f,4.91f*h,.04f},.39f*w,.83f*h,tint(green,1.13f),seed+9471,near?1:0);
    return faces;
}
inline std::vector<Vertex> fitLayeredConifer(const Bounds& reference,bool near=true,bool compact=false,bool rounded=false,bool coherent=false){
    const auto faces=layeredConifer(7139,near,compact,rounded,coherent);
    Bounds source;
    for(const auto& face:faces)for(const auto p:face.points)source.include({p.x,p.y,p.z});
    // Fit each horizontal axis around the old ground anchor, while
    // matching the prior crown height and remaining inside the exact
    // enclosing bounds used by culling and all lower LODs.
    const float sx=std::min(reference.hi.x/source.hi.x,reference.lo.x/source.lo.x);
    const float sz=std::min(reference.hi.z/source.hi.z,reference.lo.z/source.lo.z);
    const float sy=reference.hi.y/source.hi.y;
    std::vector<Vertex> mesh;mesh.reserve(faces.size()*3);
    for(const auto& face:faces){
        const auto normal=unit(cross(face.points[2]-face.points[0],face.points[1]-face.points[0]));
        const auto m=mapping(face.surface);
        for(unsigned k=0;k<3;k++){
            const auto p=face.points[k],n=face.smooth?face.normals[k]:normal;
            const auto corrected=unit({n.x/sx,n.y/sy,n.z/sz});
            mesh.push_back({std::clamp(p.x*sx,reference.lo.x,reference.hi.x),
                std::clamp(p.y*sy,reference.lo.y,reference.hi.y),std::clamp(p.z*sz,reference.lo.z,reference.hi.z),
                corrected.x,corrected.y,corrected.z,face.uv[k][0]*m.repeats,face.uv[k][1]*m.repeats,
                face.color[0],face.color[1],face.color[2],std::uint8_t(face.surface==Surface::Bark?0:255)});
        }
    }
    return mesh;
}
// Rounded low-poly foliage mass with staggered upper/lower rings.
// Unlike a two-ring bipyramid, neither end collapses to a pointed
// apex. Four/five sides give 12/16 nondegenerate closed triangles.
inline void roundedCrown(std::vector<Face>& out,Point center,Point radius,Rgb base,std::uint32_t seed,unsigned sides){
    if(sides<4||sides>5)return;
    std::array<std::array<Point,5>,2> rows{},normals{};
    const float spin=2*pi*random(seed+17);
    for(unsigned j=0;j<2;j++)for(unsigned i=0;i<sides;i++){
        const auto k=seed+j*193u+i*71u;
        const float a=spin+2*pi*(float(i)+.5f*float(j))/sides;
        const float radial=(j?.92f:.96f)*(.89f+.18f*random(k));
        const float y=(j?.77f:-.71f)*radius.y+.10f*radius.y*(random(k+9)-.5f);
        const Point local{std::cos(a)*radius.x*radial,y,std::sin(a)*radius.z*radial};
        rows[j][i]=center+local;
        normals[j][i]=unit({local.x/(radius.x*radius.x),local.y/(radius.y*radius.y),local.z/(radius.z*radius.z)});
    }
    const auto face=[&](Point a,Point b,Point c,Point na,Point nb,Point nc,float value,unsigned id){
        const auto direction=(a+b+c)*(1.f/3.f)-center;
        if(dot(cross(c-a,b-a),direction)<0){std::swap(b,c);std::swap(nb,nc);}
        const auto n=unit(cross(c-a,b-a));
        const auto uv=[&](Point p){
            if(std::abs(n.y)>=std::max(std::abs(n.x),std::abs(n.z)))return std::array<float,2>{p.x,p.z};
            if(std::abs(n.x)>=std::abs(n.z))return std::array<float,2>{p.z,p.y};
            return std::array<float,2>{p.x,p.y};
        };
        out.push_back({{a,b,c},tint(base,value*(.95f+.10f*random(seed+id))),Surface::Canopy,false,true,
            {na,nb,nc},{uv(a),uv(b),uv(c)}});
    };
    for(unsigned i=0;i<sides;i++){
        const unsigned j=(i+1)%sides;
        const auto a=rows[0][i],b=rows[0][j],c=rows[1][i],d=rows[1][j];
        const auto na=normals[0][i],nb=normals[0][j],nc=normals[1][i],nd=normals[1][j];
        face(a,b,c,na,nb,nc,.86f,i*2u);face(b,d,c,nb,nd,nc,1.02f,i*2u+1u);
    }
    for(unsigned j=0;j<2;j++)for(unsigned i=1;i+1<sides;i++)
        face(rows[j][0],rows[j][i],rows[j][i+1],normals[j][0],normals[j][i],normals[j][i+1],j?1.09f:.77f,61u+j*7u+i);
}
// At the same triangle budget, divide selected broadleaf clumps
// into overlapping principal masses and smaller asymmetrical satellites.
// The original trunk and boughs, culling envelope and atlas reference
// remain intact. Only the live High scene tiers use these meshes.
inline std::vector<Vertex> fitClusteredBroadleaf(const Bounds& reference,bool near=true){
    constexpr std::uint32_t seed=4137;
    const unsigned tier=near?2:1;
    const auto old=broadleaf(seed,tier);
    std::vector<Face> crowns;crowns.reserve(near?140:100);
    const float a=2*pi*random(seed),h=.94f+.12f*random(seed+1);
    const Point lean{.35f*std::cos(a),0,.35f*std::sin(a)};
    const Point fork=lean+Point{0,2.4f*h,0},tip=lean*1.35f+Point{0,4.15f*h,0};
    const Rgb leaves=tint({64,102,42},.9f+.18f*random(seed+3));
    const auto cluster=[&](Point center,Point radius,Point outward,Point side,Rgb color,std::uint32_t k,bool split){
        const float sign=random(k+87)<.5f?-1.f:1.f;
        const Point major=center-outward*.08f-side*(sign*.07f);
        const Point minor=center+outward*(.52f+.10f*random(k+4))+side*(sign*(.28f+.14f*random(k+5)))+
            Point{0,(.16f+.13f*random(k+6))*h,0};
        // Preserve the fuller rounded central masses. The High main
        // crown uses 20 faces plus an inset 8-face satellite, while
        // medium only splits alternate clumps into 12+8. Its other
        // clumps retain the original 20-face ellipsoid silhouette.
        if(!split){flora::organicLobe(crowns,center,radius,color,k,5,3);return;}
        const Point majorRadius{radius.x*.94f,radius.y*.94f,radius.z*.94f};
        if(near)flora::organicLobe(crowns,major,majorRadius,color,k+1,5,3);
        else roundedCrown(crowns,major,majorRadius,color,k+1,4);
        flora::organicLobe(crowns,minor,{radius.x*.56f,radius.y*.58f,radius.z*.56f},
            tint(color,.91f+.19f*random(k+17)),k+3,4,2);
    };
    const Point topDir{std::cos(a+.84f),0,std::sin(a+.84f)};
    if(near)cluster(tip+Point{0,.21f,0},{1.30f,1.14f*h,1.22f},topDir,{-topDir.z,0,topDir.x},leaves,seed+9,true);
    else flora::organicLobe(crowns,tip+Point{0,.21f,0},{1.30f,1.14f*h,1.22f},leaves,seed+9,5,3);
    for(unsigned i=0;i<4;i++){
        const auto k=seed+i*199u+23;
        const float ang=a+pi*.5f*i+.25f*(random(k)-.5f);
        const Point dir{std::cos(ang),0,std::sin(ang)};
        const Point end=fork+dir*(1.22f+.48f*random(k+2))+Point{0,.54f+.79f*random(k+3),0};
        cluster(end+Point{0,.28f,0},{1.01f+.19f*random(k+5),.87f*h,1.09f},
            dir,{-dir.z,0,dir.x},tint(leaves,.87f+.25f*random(k+6)),k+7,near||i%2==0);
    }
    Bounds source;
    for(const auto& face:crowns)for(auto p:face.points)source.include({p.x,p.y,p.z});
    // Fit only the foliage. The old branch anchors stay byte-exact;
    // scale independently around the ground origin, correcting normals
    // by inverse scale. Preserve the former shared crown height to
    // avoid changing projected extent across LOD transitions.
    const float sx=std::min(1.f,std::min(reference.hi.x/source.hi.x,reference.lo.x/source.lo.x));
    const float sz=std::min(1.f,std::min(reference.hi.z/source.hi.z,reference.lo.z/source.lo.z));
    const float sy=reference.hi.y/source.hi.y;
    std::vector<Vertex> mesh;mesh.reserve(old.size()*3);
    const auto append=[&](const Face& face,bool crown){
        const auto normal=unit(cross(face.points[2]-face.points[0],face.points[1]-face.points[0]));
        const auto m=mapping(face.surface);
        for(unsigned i=0;i<3;i++){
            const auto p=face.points[i],n=face.smooth?face.normals[i]:normal;
            const auto q=crown?Point{p.x*sx,p.y*sy,p.z*sz}:p;
            const auto corrected=crown?unit({n.x/sx,n.y/sy,n.z/sz}):n;
            mesh.push_back({q.x,q.y,q.z,corrected.x,corrected.y,corrected.z,
                face.uv[i][0]*m.repeats,face.uv[i][1]*m.repeats,face.color[0],face.color[1],face.color[2],
                std::uint8_t(crown?255:0)});
        }
    };
    for(const auto& face:old)if(face.surface==Surface::Bark)append(face,false);
    for(const auto& face:crowns)append(face,true);
    return mesh;
}
inline Templates makeTemplates(bool layered=false,bool compact=false,bool clustered=false,bool rounded=false,bool coherent=false){
    Templates t;
    for(unsigned i=0;i<t.meshes.size();i++){
        const unsigned tier=i%3;
        const auto faces=i<3?broadleaf(4137,tier):conifer(7139,tier);
        auto& mesh=t.meshes[i];mesh.reserve(faces.size()*3);
        for(const auto& face:faces){
            const auto n=unit(cross(face.points[2]-face.points[0],face.points[1]-face.points[0]));
            const auto m=mapping(face.surface);
            for(unsigned k=0;k<3;k++){
                const auto p=face.points[k],normal=face.smooth?face.normals[k]:n;
                const auto uv=face.uv[k];
                mesh.push_back({p.x,p.y,p.z,normal.x,normal.y,normal.z,uv[0]*m.repeats,uv[1]*m.repeats,
                    face.color[0],face.color[1],face.color[2],std::uint8_t(face.surface==Surface::Bark?0:255)});
                t.bounds[i/3].include({p.x,p.y,p.z});
            }
        }
    }
    // Keep the original union of all tiers, even with the high mesh
    // replaced. Placement, projected extent and atlas charts stay exact.
    if(layered||compact)t.meshes[5]=fitLayeredConifer(t.bounds[1],true,compact,rounded,coherent);
    if(clustered)t.meshes[2]=fitClusteredBroadleaf(t.bounds[0],true);
    return t;
}
inline bool validTemplates(const Templates& t){
    for(unsigned i=0;i<templateCount;i++){
        const auto& mesh=t.meshes[i];if(mesh.empty()||mesh.size()%3||mesh.size()/3>faceBudget[i]||!t.bounds[i/3].valid())return false;
        bool bark=false,canopy=false;
        for(const auto& v:mesh){
            const float n=v.nx*v.nx+v.ny*v.ny+v.nz*v.nz;
            if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||
                std::abs(v.x)>4||std::abs(v.z)>4||v.y<-.15f||v.y>8||
                !std::isfinite(n)||std::abs(n-1)>.003f||!std::isfinite(v.u)||!std::isfinite(v.v)||(v.kind!=0&&v.kind!=255))return false;
            bark|=v.kind==0;canopy|=v.kind==255;
        }
        if(!bark||!canopy)return false;
        for(std::size_t j=0;j<mesh.size();j+=3){
            const auto& a=mesh[j];const auto& b=mesh[j+1];const auto& c=mesh[j+2];
            const auto n=cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
            if(dot(n,n)<1e-12f)return false;
        }
    }
    return true;
}
struct Placement {Instance instance;Bounds bounds;unsigned variant;};
inline Placement place(const Templates& t,Instance instance,unsigned variant){
    Placement p{instance,{},variant};
    const auto& b=t.bounds[variant];
    for(float x:{b.lo.x,b.hi.x})for(float y:{b.lo.y,b.hi.y})for(float z:{b.lo.z,b.hi.z})
        p.bounds.include(scanned_rock::transform(instance,{x,y,z}));
    return p;
}
inline std::vector<Placement> placements(const Templates& t){
    struct Candidate{Placement placement;float priority;unsigned seed;};
    std::vector<Candidate> candidates;
    for(int ix=-111;ix<=111;ix+=6)for(int iz=-111;iz<=111;iz+=6){
        const auto seed=hash(std::uint32_t(ix)*0x9e3779b9u^std::uint32_t(iz)*0x85ebca77u^9169u);
        const float x=ix+3.2f*(random(seed+31)-.5f),z=iz+3.2f*(random(seed+337)-.5f);
        const float distance=std::max(std::abs(x),std::abs(z));
        if(distance<43||distance>112)continue;
        const float cover=landscape::smooth((landscape::valueNoise(x*.047f,z*.047f,337)-.22f)/.66f);
        const auto n=landscape::normal(x,z);if(n.y<.76f)continue;
        const float density=.16f+.52f*cover;
        const float chance=random(seed+791);
        if(chance>density)continue;
        const unsigned type=random(seed+819)<.31f+.20f*landscape::smooth((distance-52)/56)?1:0;
        const float scale=.83f+.77f*random(seed+9);
        const float a=2*pi*random(seed+501);
        const auto p=place(t,{x,landscape::ground(x,z)-.065f,z,scale,std::cos(a),std::sin(a)},type);
        // Prioritize clustered coverage, particularly the visible nearer
        // distant band, without traversal-order bias at the hard cap.
        candidates.push_back({p,chance/density+.65f*(distance-43)/69,seed});
    }
    std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){
        return a.priority==b.priority?a.seed<b.seed:a.priority<b.priority;
    });
    if(candidates.size()>maxPlacements)candidates.resize(maxPlacements);
    std::vector<Placement> out;out.reserve(candidates.size());
    for(const auto& c:candidates)out.push_back(c.placement);
    return out;
}
// Keep the baseline hysteresis independent of the optional wider
// atlas band so a quality/path change has no residual LOD history.
inline constexpr float wideEnterPixels=50.f,wideExitPixels=62.f,highWideEnterPixels=72.f,highWideExitPixels=84.f;
struct Selection {
    std::vector<unsigned char> tier,wideUltra;
    unsigned wideMode{};
    std::array<std::vector<Instance>,templateCount> visible;
    void reset(std::size_t n){tier.assign(n,0);wideUltra.assign(n,0);wideMode=0;for(auto& v:visible){v.clear();v.reserve(n);}}
};
inline void select(const std::vector<Placement>& trees,const Frustum& f,CullPoint eye,int height,
                   bool culling,bool lod,bool detailed,Selection& state,bool full=false,const std::array<float,2>* impostorRadius=nullptr,bool wide=false,bool highAtlas=false){
    if(state.tier.size()!=trees.size()||state.wideUltra.size()!=trees.size())state.reset(trees.size());
    for(auto& v:state.visible)v.clear();
    const bool wideActive=wide&&impostorRadius&&detailed&&lod&&!full;
    const unsigned mode=wideActive?(highAtlas?2u:1u):0u;
    if(state.wideMode!=mode){std::fill(state.wideUltra.begin(),state.wideUltra.end(),0);state.wideMode=mode;}
    for(std::size_t i=0;i<trees.size();i++){
        const auto& tree=trees[i];
        const float pixels=projectedExtent(tree.bounds,eye,height);
        const auto previous=state.tier[i];
        if(!lod)state.tier[i]=detailed?2:1;
        else if(detailed&&pixels>=(previous==2?(full?48.f:62.f):(full?64.f:84.f)))state.tier[i]=2;
        else state.tier[i]=full||pixels>=(previous>=1?32.f:42.f)?1:0;
        unsigned selected=state.tier[i];
        if(wideActive){
            // 64-pixel tiles have about 56 effective visible texels.
            // A prior card can remain until 62 px; a prior mesh switches
            // only below 50 px. Near tier is never lowered by this band.
            // Twice the tile resolution permits a wider High-scene
            // card band without lowering any baseline near mesh.
            const float enter=highAtlas?highWideEnterPixels:wideEnterPixels;
            const float exit=highAtlas?highWideExitPixels:wideExitPixels;
            if(selected==1&&pixels<(state.wideUltra[i]?exit:enter))selected=0;
            state.wideUltra[i]=selected==0;
        }else state.wideUltra[i]=0;
        Bounds bounds=tree.bounds;
        if(impostorRadius&&selected==0){
            const float r=(*impostorRadius)[tree.variant]*tree.instance.scale;
            bounds.include({tree.instance.x-r,bounds.lo.y,tree.instance.z-r});
            bounds.include({tree.instance.x+r,bounds.hi.y,tree.instance.z+r});
        }
        if(!culling||f.visible(bounds))state.visible[3*tree.variant+selected].push_back(tree.instance);
    }
}
} // namespace aincrad_render::distant_forest
