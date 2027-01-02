#include "../client/distant_forest.hpp"
#include "../client/forest_impostor.hpp"
#include "../client/instanced_index.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
using namespace aincrad_render;
int main(){
    using namespace distant_forest;
    const auto t=makeTemplates(),t2=makeTemplates();assert(validTemplates(t)&&validTemplates(t2));
    const std::array<std::size_t,templateCount> counts{74,136,192,46,102,138};
    for(unsigned i=0;i<templateCount;i++){
        assert(t.meshes[i].size()==counts[i]*3&&t.meshes[i].size()==t2.meshes[i].size());
        assert(std::memcmp(t.meshes[i].data(),t2.meshes[i].data(),t.meshes[i].size()*sizeof(distant_forest::Vertex))==0);
    }
    // Packed RGB/kind is not a ninth floating-point attribute.
    // Validate all real template variants and preserve the complete
    // packed color word, even when its bits resemble an IEEE NaN.
    static_assert(offsetof(distant_forest::Vertex,r)==32);
    unsigned packedCases=0,arrayCases=0;
    const auto checkPack=[&](const std::vector<distant_forest::Vertex>& vertices){
        const auto mesh=instanced_index::pack<distant_forest::Vertex,8>(vertices);
        if(mesh){assert(instanced_index::exact(vertices,*mesh));++packedCases;}
        else ++arrayCases;
    };
    for(bool layer:{false,true})for(bool compact:{false,true})for(bool cluster:{false,true})for(bool rounded:{false,true})for(bool coherent:{false,true}){
        const auto current=makeTemplates(layer,compact,cluster,rounded,coherent);
        for(const auto& v:current.meshes)checkPack(v);
        if(layer||compact)checkPack(fitLayeredConifer(current.bounds[1],false,compact,rounded,coherent));
        if(cluster)checkPack(fitClusteredBroadleaf(current.bounds[0],false));
    }
    auto colorful=t.meshes[2].front();colorful.b=255;colorful.kind=255;
    auto changed=colorful;changed.r^=1;
    const std::vector<distant_forest::Vertex> synthetic{colorful,changed,colorful,colorful,changed,colorful};
    assert(!instanced_index::pack(synthetic));
    const auto packed=instanced_index::pack<distant_forest::Vertex,8>(synthetic);
    assert(packed&&packed->vertices.size()==2&&instanced_index::exact(synthetic,*packed));
    auto invalidTemplate=synthetic;invalidTemplate[0].u=std::numeric_limits<float>::infinity();
    assert((!instanced_index::pack<distant_forest::Vertex,8>(invalidTemplate)));
    for(unsigned variant=0;variant<2;++variant){
        const auto quad=forest_impostor::quad(forest_impostor::extent(t,variant));
        const std::vector<forest_impostor::QuadVertex> expanded(quad.begin(),quad.end());
        const auto mesh=instanced_index::pack(expanded);
        assert(mesh&&mesh->vertices.size()==4&&instanced_index::exact(expanded,*mesh));
    }
    assert(packedCases>40&&arrayCases>0);
    std::cout<<"Indexed forest: "<<packedCases<<" exact mesh layouts, "<<arrayCases<<" non-saving controls; packed color and exact billboard quads PASS\n";
    const auto rich=makeTemplates(true),richAgain=makeTemplates(true);
    assert(validTemplates(rich)&&validTemplates(richAgain));
    assert(rich.meshes[5].size()==426*3&&rich.meshes[5].size()/3<=layeredConiferBudget);
    for(unsigned i=0;i<templateCount;i++){
        const auto& mesh=rich.meshes[i];
        assert(mesh.size()==richAgain.meshes[i].size());
        assert(std::memcmp(mesh.data(),richAgain.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        if(i!=5)assert(mesh.size()==t.meshes[i].size()&&
            std::memcmp(mesh.data(),t.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        const auto& b=rich.bounds[i/3];const auto& old=t.bounds[i/3];
        assert(b.lo.x==old.lo.x&&b.lo.y==old.lo.y&&b.lo.z==old.lo.z&&b.hi.x==old.hi.x&&b.hi.y==old.hi.y&&b.hi.z==old.hi.z);
        for(const auto& q:mesh)assert(q.x>=b.lo.x&&q.x<=b.hi.x&&q.y>=b.lo.y&&q.y<=b.hi.y&&q.z>=b.lo.z&&q.z<=b.hi.z);
    }
    const auto mid=fitLayeredConifer(t.bounds[1],false),midAgain=fitLayeredConifer(t.bounds[1],false);
    assert(mid.size()==238*3&&mid.size()/3<=layeredMidConiferBudget&&mid.size()==midAgain.size());
    assert(std::memcmp(mid.data(),midAgain.data(),mid.size()*sizeof(distant_forest::Vertex))==0);
    const auto b=t.bounds[1];
    for(const auto& q:mid){
        const float normal=q.nx*q.nx+q.ny*q.ny+q.nz*q.nz;
        assert(q.x>=b.lo.x&&q.x<=b.hi.x&&q.y>=b.lo.y&&q.y<=b.hi.y&&q.z>=b.lo.z&&q.z<=b.hi.z);
        assert(std::isfinite(normal)&&std::abs(normal-1.f)<.002f&&std::isfinite(q.u)&&std::isfinite(q.v));
    }
    for(std::size_t i=0;i<mid.size();i+=3){
        const auto a=mid[i],b=mid[i+1],c=mid[i+2];
        const auto n=flora::cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
        assert(flora::dot(n,n)>1e-12f);
    }
    std::cout<<"Layered High-detail medium conifer: "<<mid.size()/3<<" faces, finite normals, exact original envelope and deterministic source PASS\n";
    unsigned bark=0,crown=0;float root=9.f,top=0;
    for(std::size_t i=0;i<rich.meshes[5].size();i+=3){
        const auto& v=rich.meshes[5][i];(v.kind?crown:bark)++;
        for(std::size_t k=i;k<i+3;k++){
            const auto& q=rich.meshes[5][k];root=std::min(root,q.y);top=std::max(top,q.y);
        }
    }
    assert(bark==14&&crown==412&&root<.01f&&std::abs(top-t.bounds[1].hi.y)<1e-5f);
    std::cout<<"Layered high conifer: "<<bark<<" bark + "<<crown<<" foliage faces, original exact envelope and five other meshes unchanged PASS\n";
    // A single compact spray is a true closed five-vertex volume.
    std::vector<flora::Face> spray;
    triangularNeedleSpray(spray,{0,2,0},{1,1.8f,.3f},.35f,.20f,{52,92,48},773);
    assert(spray.size()==6);
    using Coord=std::tuple<float,float,float>;
    std::map<Coord,flora::Point> vertices;
    std::map<std::pair<Coord,Coord>,unsigned> edges;
    const auto key=[](flora::Point p){return Coord{p.x,p.y,p.z};};
    for(const auto& face:spray)for(unsigned i=0;i<3;i++){
        const auto a=face.points[i],b=face.points[(i+1)%3];
        vertices.emplace(key(a),a);
        auto x=key(a),y=key(b);if(y<x)std::swap(x,y);++edges[{x,y}];
    }
    assert(vertices.size()==5&&edges.size()==9);
    flora::Point center{};for(const auto& pair:vertices)center=center+pair.second*.2f;
    for(const auto& pair:edges)assert(pair.second==2);
    for(const auto& face:spray){
        const auto middle=(face.points[0]+face.points[1]+face.points[2])*(1.f/3.f);
        assert(flora::dot(face.normals[0],middle-center)>0.f);
    }
    const auto compact=makeTemplates(false,true),compactAgain=makeTemplates(false,true);
    const auto compactMid=fitLayeredConifer(t.bounds[1],false,true),compactMidAgain=fitLayeredConifer(t.bounds[1],false,true);
    assert(validTemplates(compact)&&validTemplates(compactAgain));
    assert(compact.meshes[5].size()==compactConiferBudget*3&&compactMid.size()==compactMidConiferBudget*3);
    for(unsigned i=0;i<templateCount;i++){
        const auto& mesh=compact.meshes[i];
        assert(mesh.size()==compactAgain.meshes[i].size());
        assert(std::memcmp(mesh.data(),compactAgain.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        if(i!=5)assert(mesh.size()==t.meshes[i].size()&&std::memcmp(mesh.data(),t.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        const auto& b=compact.bounds[i/3];const auto& old=t.bounds[i/3];
        assert(b.lo.x==old.lo.x&&b.lo.y==old.lo.y&&b.lo.z==old.lo.z&&b.hi.x==old.hi.x&&b.hi.y==old.hi.y&&b.hi.z==old.hi.z);
    }
    assert(compactMid.size()==compactMidAgain.size()&&std::memcmp(compactMid.data(),compactMidAgain.data(),compactMid.size()*sizeof(distant_forest::Vertex))==0);
    for(const auto* mesh:{&compactMid,&compact.meshes[5]}){
        const auto& b=t.bounds[1];
        float bottom=9.f,top=0.f;
        for(const auto& q:*mesh){
            const float normal=q.nx*q.nx+q.ny*q.ny+q.nz*q.nz;
            assert(q.x>=b.lo.x&&q.x<=b.hi.x&&q.y>=b.lo.y&&q.y<=b.hi.y&&q.z>=b.lo.z&&q.z<=b.hi.z);
            assert(std::isfinite(normal)&&std::abs(normal-1.f)<.002f&&std::isfinite(q.u)&&std::isfinite(q.v));
            bottom=std::min(bottom,q.y);top=std::max(top,q.y);
        }
        assert(bottom<.01f&&std::abs(top-b.hi.y)<1e-5f);
        for(std::size_t i=0;i<mesh->size();i+=3){
            const auto a=(*mesh)[i],b=(*mesh)[i+1],c=(*mesh)[i+2];
            const auto n=flora::cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
            assert(flora::dot(n,n)>1e-12f);
        }
    }
    std::cout<<"Compact conifers: "<<compactMid.size()/3<<"/"<<compact.meshes[5].size()/3
        <<" medium/high faces, deterministic closed volumes within exact original bounds PASS\n";
    // Rounded compact sprays retain exact positions, UVs, draw order,
    // bounds, reference atlas tiers and counts. Only the local normals
    // and branch-wide diffuse tint change. All normals remain in the
    // hemisphere of their own outward-facing triangle.
    const auto rounded=makeTemplates(false,true,false,true),roundedAgain=makeTemplates(false,true,false,true);
    const auto roundMid=fitLayeredConifer(t.bounds[1],false,true,true);
    assert(validTemplates(rounded)&&validTemplates(roundedAgain));
    for(unsigned i=0;i<templateCount;i++){
        const auto& mesh=rounded.meshes[i];
        assert(mesh.size()==compact.meshes[i].size());
        assert(std::memcmp(mesh.data(),roundedAgain.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        if(i!=5)assert(std::memcmp(mesh.data(),compact.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        const auto& a=rounded.bounds[i/3];const auto& b=compact.bounds[i/3];
        assert(a.lo.x==b.lo.x&&a.lo.y==b.lo.y&&a.lo.z==b.lo.z&&a.hi.x==b.hi.x&&a.hi.y==b.hi.y&&a.hi.z==b.hi.z);
    }
    unsigned shaded=0;float minHemisphere=1.f;
    for(bool near:{false,true}){
        const auto& mesh=near?rounded.meshes[5]:roundMid;
        const auto& old=near?compact.meshes[5]:compactMid;
        assert(mesh.size()==old.size());
        for(std::size_t i=0;i<mesh.size();i+=3){
            const auto& a=mesh[i];const auto& b=mesh[i+1];const auto& c=mesh[i+2];
            const auto n=flora::unit(flora::cross({c.x-a.x,c.y-a.y,c.z-a.z},{b.x-a.x,b.y-a.y,b.z-a.z}));
            for(std::size_t k=i;k<i+3;k++){
                const auto q=mesh[k],p=old[k];
                assert(q.x==p.x&&q.y==p.y&&q.z==p.z&&q.u==p.u&&q.v==p.v&&q.kind==p.kind);
                if(q.kind==0)assert(std::memcmp(&q,&p,sizeof(q))==0);
                if(q.nx!=p.nx||q.ny!=p.ny||q.nz!=p.nz){
                    ++shaded;
                    const float agreement=flora::dot(n,{q.nx,q.ny,q.nz});
                    minHemisphere=std::min(minHemisphere,agreement);
                    assert(agreement>0.f&&std::abs(q.nx*q.nx+q.ny*q.ny+q.nz*q.nz-1.f)<.003f);
                }
            }
        }
    }
    assert(shaded>1000);
    // At shared points the angular difference falls: measurable
    // lighting continuity rather than a change to geometry/detail.
    std::vector<flora::Face> roundSpray;
    triangularNeedleSpray(roundSpray,{0,2,0},{1,1.8f,.3f},.35f,.20f,{52,92,48},773,true);
    double flatSeam=0,smoothSeam=0;unsigned seamPairs=0;
    for(unsigned i=0;i<roundSpray.size();i++)for(unsigned k=0;k<3;k++){
        assert(key(roundSpray[i].points[k])==key(spray[i].points[k]));
        assert(roundSpray[i].color==roundSpray[0].color&&roundSpray[i].uv[k]==spray[i].uv[k]);
        for(unsigned j=i+1;j<roundSpray.size();j++)for(unsigned l=0;l<3;l++)
            if(key(roundSpray[i].points[k])==key(roundSpray[j].points[l])){
                ++seamPairs;
                flatSeam+=1.f-flora::dot(spray[i].normals[k],spray[j].normals[l]);
                smoothSeam+=1.f-flora::dot(roundSpray[i].normals[k],roundSpray[j].normals[l]);
            }
    }
    assert(seamPairs>0&&smoothSeam<flatSeam*.45);
    std::cout<<"Rounded compact conifers: exact geometry/UV/bounds, "<<shaded<<" relit vertices; "
        <<seamPairs<<" shared-point pairs, relative normal seam "<<smoothSeam/flatSeam
        <<"; minimum outward agreement "<<minHemisphere<<" PASS\n";
    // Coherent branch normals must be identical only at the safely
    // sharable corners, never alter topology, texture/color or lower LODs.
    const auto shared=makeTemplates(false,true,false,true,true);
    assert(validTemplates(shared));
    for(unsigned i=0;i<5;++i)
        assert(std::memcmp(shared.meshes[i].data(),rounded.meshes[i].data(),rounded.meshes[i].size()*sizeof(distant_forest::Vertex))==0);
    const auto sharedMid=fitLayeredConifer(t.bounds[1],false,true,true,true);
    unsigned relit=0;float sharedMinimum=1.f;
    for(bool near:{false,true}){
        const auto& ref=near?rounded.meshes[5]:roundMid;
        const auto& mesh=near?shared.meshes[5]:sharedMid;
        const auto rebuilt=fitLayeredConifer(t.bounds[1],near,true,true,true);
        assert(mesh.size()==ref.size()&&rebuilt.size()==mesh.size());
        assert(std::memcmp(mesh.data(),rebuilt.data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        const auto packed=instanced_index::pack<distant_forest::Vertex,8>(mesh);
        assert(packed&&instanced_index::exact(mesh,*packed)&&packed->vertices.size()<mesh.size()*.60);
        for(std::size_t i=0;i<mesh.size();i+=3){
            const auto& a=mesh[i];const auto& b=mesh[i+1];const auto& c=mesh[i+2];
            const auto n=flora::unit(flora::cross({c.x-a.x,c.y-a.y,c.z-a.z},{b.x-a.x,b.y-a.y,b.z-a.z}));
            for(std::size_t k=i;k<i+3;k++){
                const auto q=mesh[k],p=ref[k];
                assert(q.x==p.x&&q.y==p.y&&q.z==p.z&&q.u==p.u&&q.v==p.v&&q.kind==p.kind&&q.r==p.r&&q.g==p.g&&q.b==p.b);
                if(std::memcmp(&q,&p,sizeof(q))!=0){
                    assert(q.kind==255);++relit;
                    const float agreement=flora::dot(n,{q.nx,q.ny,q.nz});
                    sharedMinimum=std::min(sharedMinimum,agreement);
                    assert(agreement>.1f&&std::abs(q.nx*q.nx+q.ny*q.ny+q.nz*q.nz-1.f)<.003f);
                }
            }
        }
        for(bool compact:{false,true})for(bool smooth:{false,true})if(!compact||!smooth){
            const auto old=fitLayeredConifer(t.bounds[1],near,compact,smooth,false);
            const auto control=fitLayeredConifer(t.bounds[1],near,compact,smooth,true);
            assert(old.size()==control.size()&&std::memcmp(old.data(),control.data(),old.size()*sizeof(distant_forest::Vertex))==0);
        }
        std::cout<<"Coherent conifer "<<(near?"near":"mid")<<": "<<mesh.size()<<" -> "<<packed->vertices.size()<<" exact vertices\n";
    }
    double splitSeam=0,sharedSeam=0;unsigned safePairs=0;
    for(unsigned seed=1;seed<=128;++seed){
        const float reach=.3f+2.f*flora::random(seed),yaw=2*flora::pi*flora::random(seed+1000);
        const flora::Point root{0,2,0},tip=root+flora::Point{reach*std::cos(yaw),.3f*(flora::random(seed+360)-.5f),reach*std::sin(yaw)};
        const float width=reach*(.24f+.12f*flora::random(seed+200)),thickness=reach*(.18f+.13f*flora::random(seed+400));
        std::vector<flora::Face> old,newer;
        triangularNeedleSpray(old,root,tip,width,thickness,{52,92,48},seed,true,false);
        triangularNeedleSpray(newer,root,tip,width,thickness,{52,92,48},seed,true,true);
        assert(old.size()==6&&newer.size()==6);
        for(unsigned i=0;i<newer.size();++i)for(unsigned k=0;k<3;k++){
            const auto& f=newer[i];const auto n=flora::unit(flora::cross(f.points[2]-f.points[0],f.points[1]-f.points[0]));
            assert(key(f.points[k])==key(old[i].points[k])&&f.uv[k]==old[i].uv[k]&&f.color==old[i].color);
            assert(flora::dot(n,f.normals[k])>.19f);
            for(unsigned j=i+1;j<newer.size();++j)for(unsigned l=0;l<3;l++)
                if(key(f.points[k])==key(newer[j].points[l])){
                    ++safePairs;
                    splitSeam+=1.f-flora::dot(old[i].normals[k],old[j].normals[l]);
                    sharedSeam+=1.f-flora::dot(f.normals[k],newer[j].normals[l]);
                }
        }
    }
    assert(relit>800&&safePairs>1000&&sharedSeam<splitSeam*.65);
    std::cout<<"Coherent conifer: "<<relit<<" relit corners, minimum outward agreement "<<sharedMinimum
        <<"; "<<safePairs<<" seams, relative energy "<<sharedSeam/splitSeam<<" PASS\n";
    // Compact rounded foliage is a closed two-ring volume, not a
    // pointy billboarding fan. Check every seam shares exactly two
    // incident faces and each face winds outward.
    for(unsigned sides:{4u,5u}){
        std::vector<flora::Face> rounded;
        const flora::Point center{.3f,2.1f,-.2f};
        roundedCrown(rounded,center,{1.f,.9f,.8f},{64,100,46},4137,sides);
        assert(rounded.size()==4*sides-4);
        std::map<std::pair<Coord,Coord>,unsigned> ringEdges;
        std::set<Coord> ringVertices;
        for(const auto& face:rounded){
            const auto n=flora::cross(face.points[2]-face.points[0],face.points[1]-face.points[0]);
            const auto mid=(face.points[0]+face.points[1]+face.points[2])*(1.f/3.f);
            assert(flora::dot(n,mid-center)>0.f);
            for(unsigned i=0;i<3;i++){
                auto a=key(face.points[i]),b=key(face.points[(i+1)%3]);
                ringVertices.insert(a);if(b<a)std::swap(a,b);++ringEdges[{a,b}];
            }
        }
        assert(ringVertices.size()==2*sides&&ringEdges.size()==6*sides-6);
        for(const auto& edge:ringEdges)assert(edge.second==2);
    }
    const auto clustered=makeTemplates(false,false,true),clusteredAgain=makeTemplates(false,false,true);
    assert(validTemplates(clustered)&&validTemplates(clusteredAgain));
    const auto broadMid=fitClusteredBroadleaf(t.bounds[0],false),broadMidAgain=fitClusteredBroadleaf(t.bounds[0],false);
    assert(broadMid.size()==t.meshes[1].size()&&broadMid.size()==broadMidAgain.size());
    assert(std::memcmp(broadMid.data(),broadMidAgain.data(),broadMid.size()*sizeof(distant_forest::Vertex))==0);
    for(unsigned i=0;i<templateCount;i++){
        const auto& mesh=clustered.meshes[i];
        assert(mesh.size()==t.meshes[i].size()&&mesh.size()==clusteredAgain.meshes[i].size());
        assert(std::memcmp(mesh.data(),clusteredAgain.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        if(i!=2)assert(std::memcmp(mesh.data(),t.meshes[i].data(),mesh.size()*sizeof(distant_forest::Vertex))==0);
        const auto& b=clustered.bounds[i/3];const auto& old=t.bounds[i/3];
        assert(b.lo.x==old.lo.x&&b.lo.y==old.lo.y&&b.lo.z==old.lo.z&&b.hi.x==old.hi.x&&b.hi.y==old.hi.y&&b.hi.z==old.hi.z);
    }
    for(unsigned tier:{1u,2u}){
        const auto& mesh=tier==1?broadMid:clustered.meshes[2];
        const auto& prior=t.meshes[tier];
        std::vector<distant_forest::Vertex> bark,oldBark;
        float top=0;
        const auto b=t.bounds[0];
        for(const auto& q:mesh){
            if(q.kind==0)bark.push_back(q);
            const float normal=q.nx*q.nx+q.ny*q.ny+q.nz*q.nz;
            assert(q.x>=b.lo.x-1e-5f&&q.x<=b.hi.x+1e-5f&&q.y>=b.lo.y-1e-5f&&q.y<=b.hi.y+1e-5f&&q.z>=b.lo.z-1e-5f&&q.z<=b.hi.z+1e-5f);
            assert(std::isfinite(normal)&&std::abs(normal-1.f)<.002f&&std::isfinite(q.u)&&std::isfinite(q.v));
            top=std::max(top,q.y);
        }
        for(const auto& q:prior)if(q.kind==0)oldBark.push_back(q);
        assert(bark.size()==oldBark.size()&&std::memcmp(bark.data(),oldBark.data(),bark.size()*sizeof(distant_forest::Vertex))==0);
        assert(std::abs(top-b.hi.y)<1e-5f);
        // Every secondary crown must intersect its principal mass.
        // At least one satellite vertex lies within all principal face
        // half-spaces, so the added silhouettes are not floating lobes.
        const auto point=[](distant_forest::Vertex v){return flora::Point{v.x,v.y,v.z};};
        std::size_t clump=bark.size();
        for(unsigned g=0;g<5;g++){
            if(tier==2||(g!=0&&(g-1)%2==0)){
                const unsigned major=tier==2?20:12;unsigned overlap=0;
                for(std::size_t k=clump+major*3;k<clump+(major+8)*3;k++){
                    const auto q=point(mesh[k]);bool inside=true;
                    for(std::size_t j=clump;j<clump+major*3;j+=3){
                        const auto a=point(mesh[j]),b=point(mesh[j+1]),c=point(mesh[j+2]);
                        const auto n=flora::unit(flora::cross(c-a,b-a));
                        if(flora::dot(n,q-a)>.003f){inside=false;break;}
                    }
                    overlap+=inside;
                }
                assert(overlap>=4);
            }
            clump+=(tier==2?28:20)*3;
        }
        assert(clump==mesh.size());
        for(std::size_t i=0;i<mesh.size();i+=3){
            const auto a=mesh[i],b=mesh[i+1],c=mesh[i+2];
            const auto n=flora::cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
            assert(flora::dot(n,n)>1e-12f);
        }
    }
    std::cout<<"Clustered broadleaf: "<<broadMid.size()/3<<"/"<<clustered.meshes[2].size()/3
        <<" exact prior medium/high triangles, attached crowns, bark bytes and shared bounds unchanged PASS\n";
    const auto p=placements(t),repeat=placements(t);
    assert(p.size()==160&&repeat.size()==p.size());
    const auto richPlacements=placements(rich),compactPlacements=placements(compact),clusteredPlacements=placements(clustered);assert(richPlacements.size()==p.size()&&compactPlacements.size()==p.size()&&clusteredPlacements.size()==p.size());
    for(std::size_t i=0;i<p.size();i++){
        const auto& a=p[i];
        for(const auto* other:{&richPlacements[i],&compactPlacements[i],&clusteredPlacements[i]}){
            const auto& b=*other;
            assert(a.variant==b.variant&&std::memcmp(&a.instance,&b.instance,sizeof(Instance))==0);
            assert(a.bounds.lo.x==b.bounds.lo.x&&a.bounds.lo.y==b.bounds.lo.y&&a.bounds.lo.z==b.bounds.lo.z&&
                a.bounds.hi.x==b.bounds.hi.x&&a.bounds.hi.y==b.bounds.hi.y&&a.bounds.hi.z==b.bounds.hi.z);
        }
    }
    unsigned variants[2]{};
    for(std::size_t i=0;i<p.size();i++){
        const auto& a=p[i];const auto& b=repeat[i];
        assert(a.bounds.valid()&&a.variant<2&&a.variant==b.variant);
        assert(std::memcmp(&a.instance,&b.instance,sizeof(Instance))==0);
        ++variants[a.variant];
        assert(std::max(std::abs(a.instance.x),std::abs(a.instance.z))>=43);
        assert(a.bounds.lo.x>24||a.bounds.hi.x< -24||a.bounds.lo.z>24||a.bounds.hi.z< -24);
        assert(std::abs(a.instance.y+.065f-landscape::ground(a.instance.x,a.instance.z))<1e-5f);
        for(unsigned k=0;k<3;k++)for(const auto& v:t.meshes[3*a.variant+k]){
            const auto pos=scanned_rock::transform(a.instance,{v.x,v.y,v.z});
            assert(pos.x>=a.bounds.lo.x-.001f&&pos.x<=a.bounds.hi.x+.001f);
            assert(pos.y>=a.bounds.lo.y-.001f&&pos.y<=a.bounds.hi.y+.001f);
            assert(pos.z>=a.bounds.lo.z-.001f&&pos.z<=a.bounds.hi.z+.001f);
        }
        for(std::size_t j=0;j<i;j++){
            const float x=a.instance.x-p[j].instance.x,z=a.instance.z-p[j].instance.z;
            assert(x*x+z*z>=2.7f*2.7f);
        }
    }
    assert(variants[0]>20&&variants[1]>20);
    struct Camera{CullPoint eye{0,5,-8},right{1,0,0},up{0,1,0},forward{0,0,1};};
    const Camera cam;const Frustum f(cam,960,600);Selection sel;
    select(p,f,cam.eye,600,false,false,true,sel);
    assert(sel.visible[0].empty()&&sel.visible[1].empty()&&sel.visible[3].empty()&&sel.visible[4].empty()&&sel.visible[2].size()+sel.visible[5].size()==160);
    select(p,f,cam.eye,600,false,false,false,sel);
    assert(sel.visible[0].empty()&&sel.visible[2].empty()&&sel.visible[3].empty()&&sel.visible[5].empty()&&sel.visible[1].size()+sel.visible[4].size()==160);
    select(p,f,cam.eye,100,false,true,true,sel);
    assert(sel.visible[0].size()+sel.visible[3].size()==160);
    select(p,f,cam.eye,600,false,true,true,sel,true);
    assert(sel.visible[0].empty()&&sel.visible[3].empty());
    select(p,f,cam.eye,600,true,true,true,sel);
    std::size_t count=0;for(const auto& list:sel.visible)count+=list.size();
    assert(count>10&&count<160);
    const auto first=sel.visible;
    select(p,f,cam.eye,600,true,true,true,sel);
    for(unsigned i=0;i<templateCount;i++){
        assert(sel.visible[i].size()==first[i].size());
        if(!first[i].empty())assert(std::memcmp(sel.visible[i].data(),first[i].data(),first[i].size()*sizeof(Instance))==0);
    }
    // Independent baseline hysteresis must survive changing the wider
    // atlas band, quality, explicit full LOD, or absence of an atlas.
    const std::array<float,2> radii{forest_impostor::extent(t,0).halfWidth,forest_impostor::extent(t,1).halfWidth};
    const auto one=std::vector<Placement>{place(t,{0,0,50,1,1,0},0)};
    const auto& bounds=one[0].bounds;
    const float extent=std::max({bounds.hi.x-bounds.lo.x,bounds.hi.y-bounds.lo.y,bounds.hi.z-bounds.lo.z});
    Selection wideSel,baselineSel;
    const auto tier=[](const Selection& state){unsigned i=0;while(i<templateCount&&state.visible[i].empty())++i;return i;};
    const auto run=[&](float pixels,bool wide,bool detailed=true,bool lod=true,bool full=false,bool atlas=true){
        const CullPoint eye{(bounds.lo.x+bounds.hi.x)*.5f,(bounds.lo.y+bounds.hi.y)*.5f,bounds.lo.z-.86f*600.f*extent/pixels};
        select(one,f,eye,600,false,lod,detailed,wideSel,full,atlas?&radii:nullptr,wide);
        select(one,f,eye,600,false,lod,detailed,baselineSel,full,atlas?&radii:nullptr,false);
        assert(wideSel.tier==baselineSel.tier);
        if(!wide||!detailed||!lod||full||!atlas)assert(tier(wideSel)==tier(baselineSel));
        return tier(wideSel);
    };
    assert(run(35,true)==0&&run(45,true)==0&&run(55,true)==0&&run(63,true)==1);
    assert(run(55,true)==1&&run(49,true)==0&&run(55,true)==0);
    assert(run(55,true,false)==1&&run(55,true)==1); // lower tier removes stale expanded history
    assert(run(49,true)==0&&run(49,true,true,false)==2&&run(45,true,true,true,true)==1);
    assert(run(49,true,true,true,false,false)==1&&run(49,false)==1);
    assert(run(90,true)==2&&run(70,true)==2&&run(61,true)==1&&run(49,true)==0);
    // The high-resolution card band keeps baseline near-tier
    // hysteresis, and changing atlas resolution clears only card history.
    Selection highSel,highBaseline;
    const auto runHigh=[&](float pixels,bool high,bool detailed=true,bool available=true){
        const CullPoint eye{(bounds.lo.x+bounds.hi.x)*.5f,(bounds.lo.y+bounds.hi.y)*.5f,bounds.lo.z-.86f*600.f*extent/pixels};
        select(one,f,eye,600,false,true,detailed,highSel,false,available?&radii:nullptr,true,high);
        select(one,f,eye,600,false,true,detailed,highBaseline,false,available?&radii:nullptr,false);
        assert(highSel.tier==highBaseline.tier);
        return tier(highSel);
    };
    assert(runHigh(60,true)==0&&runHigh(78,true)==0&&runHigh(86,true)==2&&runHigh(70,true)==2&&runHigh(58,true)==0);
    assert(runHigh(58,false)==1&&runHigh(60,true)==0&&runHigh(60,true,false)==1);
    assert(runHigh(60,true)==0&&runHigh(60,true,true,false)==1);
    // Fixed real woodland frustum: the wide band may only replace the
    // previous medium mesh with a card (and conservatively admit an
    // intersecting billboard). No original visible instance is lost.
    Selection oldScene,newScene;
    select(p,f,cam.eye,600,true,true,true,oldScene,false,&radii,false);
    select(p,f,cam.eye,600,true,true,true,newScene,false,&radii,true);
    const auto contains=[&](const Selection& state,const Instance& instance){
        for(const auto& list:state.visible)for(const auto& other:list)
            if(std::memcmp(&instance,&other,sizeof(Instance))==0)return true;
        return false;
    };
    std::size_t oldCount=0,newCount=0,oldTris=0,newTris=0,oldCards=0,newCards=0;
    for(unsigned k=0;k<templateCount;k++){
        oldCount+=oldScene.visible[k].size();newCount+=newScene.visible[k].size();
        oldTris+=oldScene.visible[k].size()*(k%3==0?2:counts[k]);
        newTris+=newScene.visible[k].size()*(k%3==0?2:counts[k]);
        if(k%3==0){oldCards+=oldScene.visible[k].size();newCards+=newScene.visible[k].size();}
        for(const auto& instance:oldScene.visible[k])assert(contains(newScene,instance));
    }
    assert(newCount>=oldCount&&newCards>oldCards&&newTris<oldTris&&oldScene.tier==newScene.tier);
    Selection highScene;
    select(p,f,cam.eye,600,true,true,true,highScene,false,&radii,true,true);
    std::size_t highCount=0,highTris=0,highCards=0;
    for(unsigned k=0;k<templateCount;k++){
        highCount+=highScene.visible[k].size();highTris+=highScene.visible[k].size()*(k%3==0?2:counts[k]);
        if(k%3==0)highCards+=highScene.visible[k].size();
        for(const auto& instance:newScene.visible[k])assert(contains(highScene,instance));
        if(k%3==2)assert(highScene.visible[k].size()==newScene.visible[k].size());
    }
    assert(highScene.tier==newScene.tier&&highCount>=newCount&&highCards>newCards&&highTris<newTris);
    std::cout<<"High atlas band "<<newCards<<" -> "<<highCards<<" cards; "<<newTris<<" -> "<<highTris
        <<" triangles; "<<newCount<<" -> "<<highCount<<" visible, baseline near exact PASS\n";
    std::cout<<"Wide natural atlas band "<<oldCards<<" -> "<<newCards<<" cards; "<<oldTris<<" -> "<<newTris
        <<" triangles, "<<oldCount<<" -> "<<newCount<<" visible; baseline hysteresis/fallback/culling PASS\n";
    const auto atlas=forest_impostor::makeAtlas(t),again=forest_impostor::makeAtlas(t);
    assert(forest_impostor::validAtlas(atlas)&&atlas.rgba==again.rgba);
    for(unsigned v=0;v<2;v++){
        const auto e=atlas.extent[v];const auto q=forest_impostor::quad(e);
        assert(q.size()==6&&q[0].x==-e.halfWidth&&q[2].x==e.halfWidth&&q[0].y==e.bottom&&q[2].y==e.top);
        for(const auto& point:t.meshes[v*3+1]){
            assert(std::hypot(point.x,point.z)<e.halfWidth&&point.y>e.bottom&&point.y<e.top);
        }
        for(unsigned i=0;i<8;i++){
            const float angle=2*flora::pi*i/8;
            assert(forest_impostor::direction(std::sin(angle),std::cos(angle))==i);
            assert(forest_impostor::direction(std::sin(angle+.2f),std::cos(angle+.2f))==i);
            assert(forest_impostor::direction(std::sin(angle-.2f),std::cos(angle-.2f))==i);
        }
        unsigned differences=0;
        for(int y=0;y<64;y++)for(int x=0;x<64;x++){
            const auto a=(std::size_t(v*2*64+y)*256+x)*4;
            const auto b=a+64*4;
            if(atlas.rgba[0][a+3]!=atlas.rgba[0][b+3])++differences;
        }
        assert(differences>50); // real directional silhouettes, not copied cards
    }
    const auto natural=forest_impostor::makeAtlas(t,true),naturalAgain=forest_impostor::makeAtlas(t,true);
    assert(forest_impostor::validAtlas(natural)&&natural.rgba==naturalAgain.rgba);
    const auto richOldAtlas=forest_impostor::makeAtlas(rich),richNewAtlas=forest_impostor::makeAtlas(rich,true);
    assert(atlas.rgba==richOldAtlas.rgba&&natural.rgba==richNewAtlas.rgba);
    assert(atlas.rgba==forest_impostor::makeAtlas(compact).rgba&&natural.rgba==forest_impostor::makeAtlas(compact,true).rgba);
    assert(atlas.rgba==forest_impostor::makeAtlas(clustered).rgba&&natural.rgba==forest_impostor::makeAtlas(clustered,true).rgba);
    assert(atlas.rgba==forest_impostor::makeAtlas(rounded).rgba&&natural.rgba==forest_impostor::makeAtlas(rounded,true).rgba);
    assert(atlas.rgba==forest_impostor::makeAtlas(shared).rgba&&natural.rgba==forest_impostor::makeAtlas(shared,true).rgba);
    std::cout<<"Both impostor atlases byte-identical after live conifer/broadleaf refinement PASS\n";
    unsigned silhouetteChanges=0,coniferPartial=0,originalConiferPartial=0;
    for(unsigned v=0;v<2;v++){
        const auto e=natural.extent[v],old=atlas.extent[v];
        assert(e.halfWidth==old.halfWidth&&e.bottom==old.bottom&&e.top==old.top);
        const auto source=forest_impostor::naturalBakeMesh(t,v),source2=forest_impostor::naturalBakeMesh(t,v);
        assert((source.size()==std::array<std::size_t,2>{1614*3,6098*3}[v]&&source.size()==source2.size()));
        assert(std::memcmp(source.data(),source2.data(),source.size()*sizeof(distant_forest::Vertex))==0);
        for(const auto& q:source){
            const float normal=q.nx*q.nx+q.ny*q.ny+q.nz*q.nz;
            assert(std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z)&&std::isfinite(normal));
            assert(std::hypot(q.x,q.z)<e.halfWidth&&q.y>e.bottom&&q.y<e.top&&std::abs(normal-1.f)<.002f);
            assert(std::isfinite(q.u)&&std::isfinite(q.v)&&(q.kind==0||q.kind==255));
        }
        for(std::size_t i=0;i<source.size();i+=3){
            const auto a=source[i],b=source[i+1],c=source[i+2];
            const auto n=flora::cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
            assert(flora::dot(n,n)>1e-12f);
        }
        for(unsigned view=0;view<8;view++){
            const unsigned tile=v*8+view;
            unsigned diff=0,oldCovered=0,newCovered=0,directional=0;
            for(int y=0;y<64;y++)for(int x=0;x<64;x++){
                const auto i=(std::size_t(tile/4*64+y)*256+tile%4*64+x)*4;
                const unsigned nextTile=v*8+(view+1)%8;
                const auto j=(std::size_t(nextTile/4*64+y)*256+nextTile%4*64+x)*4;
                const auto before=atlas.rgba[0][i+3],after=natural.rgba[0][i+3];
                diff+=before!=after;oldCovered+=before>127;newCovered+=after>127;
                directional+=after!=natural.rgba[0][j+3];
                if(v==1){originalConiferPartial+=before>0&&before<255;coniferPartial+=after>0&&after<255;}
            }
            assert(diff>100&&directional>50&&newCovered*4>oldCovered*3&&newCovered*4<oldCovered*5);
            silhouetteChanges+=diff;
        }
    }
    assert(coniferPartial*10>originalConiferPartial*14);
    std::cout<<"Natural atlas "<<silhouetteChanges<<" changed coverage texels; conifer partial samples "
        <<originalConiferPartial<<" -> "<<coniferPartial<<"; 1614/6098 bake faces, exact extent, deterministic directional source PASS\n";
    const auto high=forest_impostor::makeAtlas(t,true,true),highAgain=forest_impostor::makeAtlas(clustered,true,true);
    assert(high.rgba==forest_impostor::makeAtlas(rounded,true,true).rgba);
    assert(high.rgba==forest_impostor::makeAtlas(shared,true,true).rgba);
    assert(high.tile==128&&high.size()==512&&forest_impostor::validAtlas(high)&&high.rgba==highAgain.rgba);
    assert(high.rgba[0].size()==natural.rgba[0].size()*4);
    for(unsigned type=0;type<2;type++){
        const auto e=high.extent[type],old=natural.extent[type];
        assert(e.halfWidth==old.halfWidth&&e.bottom==old.bottom&&e.top==old.top);
    }
    unsigned highPartial=0,lowPartial=0,differing=0;
    for(unsigned view=0;view<16;view++){
        unsigned highCovered=0,lowCovered=0,viewChanges=0;
        for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
            const auto lowIndex=(std::size_t(view/4*64+y)*256+view%4*64+x)*4;
            const auto low=natural.rgba[0][lowIndex+3];
            lowCovered+=low>127;lowPartial+=low>0&&low<255;
            unsigned sum=0;
            for(unsigned dy=0;dy<2;dy++)for(unsigned dx=0;dx<2;dx++){
                const auto highIndex=(std::size_t(view/4*128+y*2+dy)*512+view%4*128+x*2+dx)*4;
                const auto a=high.rgba[0][highIndex+3];
                highCovered+=a>127;highPartial+=a>0&&a<255;sum+=a;
            }
            viewChanges+=std::abs(int((sum+2)/4)-int(low))>3;
        }
        assert(highCovered>lowCovered*3&&highCovered<lowCovered*5&&viewChanges>40);
        differing+=viewChanges;
    }
    assert(highPartial>lowPartial&&differing>1000);
    std::cout<<"128px natural atlas: "<<lowPartial<<" -> "<<highPartial
        <<" partial coverage samples; "<<differing<<" changed downsampled texels; same extents and deterministic source PASS\n";
    auto invalidHigh=high;invalidHigh.tile=64;assert(!forest_impostor::validAtlas(invalidHigh));
    // Compare actual production color/normal impostor texels on both
    // resolutions; only broadleaf pigment may change.
    for(const auto* refined:{&natural,&high}){
        const auto reference=forest_impostor::makeAtlas(t,true,refined->tile==forest_impostor::highTileSize,false);
        assert(forest_impostor::validAtlas(reference)&&reference.rgba[1]==refined->rgba[1]);
        assert(reference.tile==refined->tile&&reference.rgba[0].size()==refined->rgba[0].size());
        for(unsigned type=0;type<2;++type){
            const auto a=reference.extent[type],b=refined->extent[type];
            assert(a.halfWidth==b.halfWidth&&a.bottom==b.bottom&&a.top==b.top);
        }
        unsigned changed=0,largest=0;
        const auto count=refined->rgba[0].size()/4;
        for(std::size_t pixel=0;pixel<count;++pixel){
            const auto offset=pixel*4;
            assert(reference.rgba[0][offset+3]==refined->rgba[0][offset+3]);
            bool different=false;
            for(unsigned c=0;c<3;++c){
                const unsigned before=reference.rgba[0][offset+c],after=refined->rgba[0][offset+c];
                assert(after<=before);
                different|=after!=before;largest=std::max(largest,before-after);
            }
            if(different){assert(pixel<count/2&&reference.rgba[0][offset+3]!=0);++changed;}
        }
        assert(changed>500&&largest>=10&&largest<=50);
        std::cout<<"Crown depth atlas "<<refined->tile<<": "<<changed
            <<" broadleaf pigment texels, max channel "<<largest
            <<"; exact normals, coverage, conifer, dimensions PASS\n";
    }
    auto invalid=atlas;invalid.rgba[1][3]=255;assert(!forest_impostor::validAtlas(invalid));
    // Aligned 64/128 tiles mip independently through a 1x1 tile.
    // Premultiplication keeps transparent colors zero and both alpha fields
    // equal when weighted across each 2x2 mip footprint.
    for(const auto* source:{&atlas,&natural,&high}){
        auto mips=source->rgba;
        for(unsigned size=unsigned(source->size());size>4;size/=2){
            std::array<std::vector<std::uint8_t>,2> next;
            const unsigned half=size/2;
            for(unsigned n=0;n<2;n++){
                next[n].resize(std::size_t(half)*half*4);
                for(unsigned y=0;y<half;y++)for(unsigned x=0;x<half;x++)for(unsigned k=0;k<4;k++){
                    unsigned sum=0;for(unsigned dy=0;dy<2;dy++)for(unsigned dx=0;dx<2;dx++)
                        sum+=mips[n][(std::size_t(y*2+dy)*size+x*2+dx)*4+k];
                    next[n][(std::size_t(y)*half+x)*4+k]=std::uint8_t((sum+2)/4);
                }
            }
            for(std::size_t i=0;i<next[0].size();i+=4){
                assert(next[0][i+3]==next[1][i+3]);
                for(unsigned n=0;n<2;n++)for(unsigned k=0;k<3;k++)assert(next[n][i+k]<=next[n][i+3]);
            }
            mips=std::move(next);
        }
    }
    std::cout<<"Original forest color/normal impostors: 16 views, deterministic coverage, direction and premultiplied mip PASS\n";
    std::cout<<"Forest templates/placements/cull/LOD PASS: "<<p.size()<<" trees ("<<variants[0]<<"/"<<variants[1]<<"), six shapes, "<<count<<" in fixed frustum\n";
}
