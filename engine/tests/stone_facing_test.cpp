#include "../client/stone_facing.hpp"
#include "../client/terrain_spans.hpp"
#include "../client/gate_geometry.hpp"
#include "../client/curb_geometry.hpp"
#include <map>
#include <set>
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using namespace aincrad_render::stone_facing;
int main(){
    std::vector<DrawSpan> marks;
    append(marks,12,12);append(marks,24,6);append(marks,42,9);append(marks,84,21);
    assert(valid(marks,120));
    const auto check=[&](const std::vector<DrawSpan>& in){
        std::vector<DrawSpan> base,photo;split(in,marks,base,photo);
        std::array<unsigned,120> want{},have{},wantPhoto{},havePhoto{};
        for(auto s:in)for(std::size_t j=s.first;j<s.first+s.count;j++)want[j]=1;
        for(auto s:marks)for(std::size_t j=s.first;j<s.first+s.count;j++)wantPhoto[j]=want[j];
        for(auto s:base)for(std::size_t j=s.first;j<s.first+s.count;j++)++have[j];
        for(auto s:photo)for(std::size_t j=s.first;j<s.first+s.count;j++){++have[j];++havePhoto[j];}
        assert(have==want&&havePhoto==wantPhoto);
    };
    check({{0,120}});check({{0,9},{18,6},{30,15},{48,18},{90,9},{108,12}});
    check({{12,6},{21,9},{42,9},{84,21}});check({});
    check({{0,12},{30,12},{51,33},{105,15}});
    for(unsigned k=0;k<32;k++){
        std::vector<DrawSpan> v;
        for(unsigned i=0;i<40;i++)if((i*17+k*31)%13<6)append(v,i*3,3);
        check(v);
    }
    auto bad=marks;bad[0].first=1;assert(!valid(bad,120));
    bad=marks;bad[0].count=21;assert(!valid(bad,120));
    bad=marks;bad.back().first=120;assert(!valid(bad,120));
    bad=marks;bad.pop_back();assert(!valid(bad,120));
    // Narrow terrain shader spans must be whole Grass/Earth
    // triangles; mixed tags, rock, masonry and other surfaces stay
    // in the original opaque pass. Intersect only visible spans.
    std::vector<Vertex> ground(15);
    for(std::size_t k=0;k<ground.size();k++)ground[k].surface=float(
        k<3?Surface::Grass:k<6?Surface::Earth:k<9?Surface::Rock:k<12?Surface::Grass:Surface::Earth);
    ground[10].surface=float(Surface::Earth);
    const auto terrain=terrain_spans::mark(ground);
    assert(terrain.size()==2&&terrain[0].first==0&&terrain[0].count==6&&terrain[1].first==12&&terrain[1].count==3);
    assert(valid(terrain,ground.size(),9));
    std::vector<DrawSpan> outside,inside;
    split({{3,12}},terrain,outside,inside);
    assert(outside.size()==1&&outside[0].first==6&&outside[0].count==6);
    assert(inside.size()==2&&inside[0].first==3&&inside[0].count==3&&inside[1].first==12&&inside[1].count==3);
    const auto interleaved=terrain_spans::outerGrass(ground);
    assert(interleaved.prefix.size()==1&&interleaved.prefix[0].first==0&&interleaved.suffix.empty());
    std::vector<Vertex> ordered(24);
    for(unsigned i=0;i<ordered.size();++i)ordered[i].surface=float(
        i<3?Surface::Grass:i<6?Surface::Earth:i<9?Surface::Grass:i<12?Surface::Earth:
        i<15?Surface::Grass:i<18?Surface::Rock:Surface::Grass);
    ordered[19].surface=float(Surface::Earth); // mixed, not eligible
    const auto grass=terrain_spans::outerGrass(ordered);
    assert(grass.prefix.size()==1&&grass.prefix[0].first==0&&grass.prefix[0].count==3);
    assert(grass.suffix.size()==2&&grass.suffix[0].first==12&&grass.suffix[0].count==3&&grass.suffix[1].first==21&&grass.suffix[1].count==3);
    for(unsigned i=0;i<256;++i){
        std::vector<DrawSpan> v;
        for(unsigned j=0;j<8;++j)if((i>>j)&1u)append(v,j*3,3);
        std::vector<DrawSpan> rem,allTerrain,mid,afterPrefix,left,right;
        split(v,terrain_spans::mark(ordered),rem,allTerrain);
        split(allTerrain,grass.prefix,afterPrefix,left);
        split(afterPrefix,grass.suffix,mid,right);
        std::vector<DrawSpan> rejoined;
        for(const auto* run:{&left,&mid,&right})for(auto span:*run)append(rejoined,span.first,span.count);
        assert(rejoined.size()==allTerrain.size());
        for(unsigned j=0;j<allTerrain.size();++j)
            assert(rejoined[j].first==allTerrain[j].first&&rejoined[j].count==allTerrain[j].count);
    }
    ordered.pop_back();assert(terrain_spans::outerGrass(ordered).empty());
    ground.pop_back();assert(terrain_spans::mark(ground).empty());
    std::cout<<"Terrain span validation: complete triangle tags, mixed control, visibility partition and incomplete fallback PASS\n";
    namespace gate=aincrad_render::gate_geometry;
    // Each closed component shares every boundary edge exactly twice.
    using Key=std::array<int,3>;
    const auto key=[](gate::Point p){return Key{int(std::lround(p.x*100000)),int(std::lround(p.y*100000)),int(std::lround(p.z*100000))};};
    const auto closed=[&](const std::vector<gate::Face>& faces,std::size_t start,std::size_t count){
        std::map<std::pair<Key,Key>,unsigned> edges;
        for(std::size_t i=start;i<start+count;i++){
            const auto& f=faces[i];assert(gate::valid(f));
            for(unsigned k=0;k<4;k++){
                auto a=key(f.p[k]),b=key(f.p[(k+1)%4]);
                assert(a!=b);if(a>b)std::swap(a,b);++edges[{a,b}];
            }
        }
        for(const auto& e:edges)assert(e.second==2);
    };
    std::vector<DrawSpan> highMarks;std::size_t offset=0;
    unsigned photoQuads=0;
    for(float x:{-6.f,6.f}){
        const auto shaft=gate::shaft(x);assert(shaft.size()==14);closed(shaft,0,shaft.size());
        unsigned fronts=0,deep=0;float frontArea=0;
        for(const auto& f:shaft){
            if(f.photo){append(highMarks,offset,6);++photoQuads;}
            const bool front=std::all_of(f.p.begin(),f.p.end(),[](auto p){return std::abs(p.z-(gate::gateZ-gate::shaftHalf))<.0001f;});
            if(front){
                assert(f.photo);++fronts;
                const auto n1=gate::cross(f.p[2]-f.p[0],f.p[1]-f.p[0]),n2=gate::cross(f.p[3]-f.p[0],f.p[2]-f.p[0]);
                frontArea+=(std::sqrt(gate::dot(n1,n1))+std::sqrt(gate::dot(n2,n2)))*.5f;
                // The four trapezoid panels all leave the aperture center open.
                assert(std::any_of(f.p.begin(),f.p.end(),[&](auto p){return std::abs(p.x-x)>gate::slitHalf||p.y<gate::slitBottom||p.y>gate::slitTop;}));
            }
            if(std::all_of(f.p.begin(),f.p.end(),[](auto p){return std::abs(p.z-(gate::gateZ-gate::shaftHalf+gate::slitDepth))<.0001f;})){
                assert(!f.photo&&f.material==Surface::Flat);++deep;
            }
            for(auto v:f.p){
                assert(std::abs(v.x-x)<=gate::shaftHalf+.0001f);
                assert(v.y>=gate::shaftBottom&&v.y<=gate::shaftTop);
                assert(std::abs(v.z-gate::gateZ)<=gate::shaftHalf+.0001f);
            }
            offset+=6;
        }
        assert(fronts==4&&deep==1);
        const float expected=2*gate::shaftHalf*(gate::shaftTop-gate::shaftBottom)-2*gate::slitHalf*(gate::slitTop-gate::slitBottom);
        assert(std::abs(frontArea-expected)<.0001f);
    }
    assert(photoQuads==14&&offset==168&&gate::shaftPhotoVertices==84);
    assert(valid(highMarks,offset,gate::shaftPhotoVertices)&&!valid(highMarks,offset));
    std::vector<DrawSpan> base,photo;
    split({{0,offset}},highMarks,base,photo);
    std::size_t exposed=0,rest=0;for(auto v:photo)exposed+=v.count;for(auto v:base)rest+=v.count;
    assert(exposed==84&&rest==84);
    // Chamfered shaft replaces the original sharp corners with
    // diagonal cut stone, retaining the aperture, seven photo
    // panels and the original visual envelope.
    unsigned chamferPhoto=0,chamferQuads=0;
    for(float x:{-6.f,6.f}){
        const auto prior=gate::shaft(x),next=gate::shaft(x,true);
        assert(next.size()==gate::chamferedShaftFaces);closed(next,0,next.size());
        const auto visible=gate::visibleShaft(x,true);
        assert(visible.size()==16&&gate::visibleShaft(x).size()==prior.size());
        unsigned hidden=0;for(const auto& f:next)if(!gate::shaftVisibleFace(f)){
            ++hidden;
            assert(std::all_of(f.p.begin(),f.p.end(),[&](auto p){return p.y==f.p[0].y&&
                (p.y==gate::shaftBottom||p.y==gate::shaftTop)&&std::abs(p.x-x)<=gate::shaftHalf+.0001f&&
                std::abs(p.z-gate::gateZ)<=gate::shaftHalf+.0001f;}));
        }
        assert(hidden==6);
        const auto shoulders=gate::shaftShoulders(x);
        float shoulderArea=0;
        for(const auto& q:shoulders){
            const auto n=gate::cross(q[2]-q[0],q[1]-q[0]);
            assert(n.y<0&&n.x==0&&n.z==0);
            shoulderArea-=n.y*.5f;
            assert(q[0].y==gate::shaftTop&&q[1].y==gate::shaftTop&&q[2].y==gate::shaftTop);
            assert(std::abs(std::abs(q[0].x-x)-gate::shaftHalf)<.0001f&&std::abs(std::abs(q[0].z-gate::gateZ)-gate::shaftHalf)<.0001f);
            // The inner boundary must be the actual bevel's top edge.
            unsigned shared=0;
            const auto edgeMatch=[&](gate::Point a,gate::Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
            for(const auto& f:visible)if(f.outward.x!=0&&f.outward.z!=0){
                for(unsigned j=0;j<4;++j){
                    const auto a=f.p[j],b=f.p[(j+1)%4];
                    shared+=(edgeMatch(a,q[1])&&edgeMatch(b,q[2]))||(edgeMatch(a,q[2])&&edgeMatch(b,q[1]));
                }
            }
            assert(shared==1);
        }
        assert(std::abs(shoulderArea-2.f*gate::shaftChamfer*gate::shaftChamfer)<.0001f);

        unsigned front=0,diag=0;float frontArea=0;
        const auto same=[](const gate::Face& a,const gate::Face& b){
            if(a.photo!=b.photo||a.material!=b.material||a.tint!=b.tint||
               a.outward.x!=b.outward.x||a.outward.y!=b.outward.y||a.outward.z!=b.outward.z)return false;
            for(unsigned j=0;j<4;++j)if(a.p[j].x!=b.p[j].x||a.p[j].y!=b.p[j].y||a.p[j].z!=b.p[j].z)return false;
            return true;
        };
        // Slit recess and its four lining panels remain exactly seated.
        for(unsigned j=1;j<=5;++j)assert(same(prior[prior.size()-j],next[next.size()-j]));
        for(const auto& f:next){
            chamferPhoto+=f.photo;++chamferQuads;
            if(f.photo&&f.outward.z<0){
                ++front;const auto a=gate::cross(f.p[2]-f.p[0],f.p[1]-f.p[0]),b=gate::cross(f.p[3]-f.p[0],f.p[2]-f.p[0]);
                frontArea+=(std::sqrt(gate::dot(a,a))+std::sqrt(gate::dot(b,b)))*.5f;
            }
            if(f.outward.x!=0&&f.outward.z!=0){
                assert(!f.photo&&f.material==Surface::CutStone);++diag;
                const auto a=gate::cross(f.p[2]-f.p[0],f.p[1]-f.p[0]);
                assert(std::abs(std::abs(a.x)-std::abs(a.z))<.00002f&&a.y==0.f);
            }
            for(auto p:f.p){
                assert(std::abs(p.x-x)<=gate::shaftHalf+.0001f&&std::abs(p.z-gate::gateZ)<=gate::shaftHalf+.0001f);
                assert(p.y>=gate::shaftBottom&&p.y<=gate::shaftTop);
            }
        }
        const float expected=2*(gate::shaftHalf-gate::shaftChamfer)*(gate::shaftTop-gate::shaftBottom)
            -2*gate::slitHalf*(gate::slitTop-gate::slitBottom);
        assert(front==4&&diag==4&&std::abs(frontArea-expected)<.0001f);
    }
    assert(chamferPhoto*6==gate::shaftPhotoVertices&&chamferQuads==44);
    std::cout<<"Chamfered tower shafts: closed 44 authoring quads, 12 buried caps omitted, 8 diagonal stone faces and 8 cornice shoulder closures, exact slit and 84 photo vertices PASS\n";
    const auto stones=gate::arch();
    assert(stones.size()==gate::coreFaces+gate::segments*gate::wedgeFaces);
    closed(stones,0,gate::coreFaces);
    for(unsigned i=0;i<gate::segments;i++)closed(stones,gate::coreFaces+i*gate::wedgeFaces,gate::wedgeFaces);
    for(const auto& f:stones)for(auto p:f.p){
        const float r=std::hypot(p.x,p.y-gate::archBase);
        assert(!f.photo&&f.material==Surface::CutStone);
        assert(r>=gate::inner-.001f&&r<=gate::outer+.001f);
        assert(std::abs(p.z-gate::gateZ)<=gate::halfDepth+.001f);
    }
    // The decorative key and profile variation reuse every old face.
    // The independent mortar bed and all non-key wedge webs remain seated
    // at exactly the original positions, with the same open intrados.
    const auto authored=gate::arch(true),repeat=gate::arch(true);
    assert(authored.size()==stones.size()&&repeat.size()==authored.size());
    const auto same=[](gate::Point a,gate::Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    unsigned changed=0,exact=0,raised=0,projected=0;
    closed(authored,0,gate::coreFaces);
    for(unsigned i=0;i<gate::segments;++i)closed(authored,gate::coreFaces+i*gate::wedgeFaces,gate::wedgeFaces);
    for(std::size_t i=0;i<authored.size();++i){
        const auto& f=authored[i];const auto& old=stones[i];const auto& g=repeat[i];
        assert(f.material==old.material&&f.photo==old.photo&&f.tint==g.tint&&same(f.outward,g.outward));
        const bool core=i<gate::coreFaces;
        const auto block=core?0u:unsigned((i-gate::coreFaces)/gate::wedgeFaces);
        const auto faceIndex=core?0u:unsigned((i-gate::coreFaces)%gate::wedgeFaces);
        const bool keyBlock=!core&&block==unsigned(gate::segments/2);
        for(unsigned k=0;k<4;++k){
            const auto p=f.p[k];assert(same(p,g.p[k]));
            const float r=std::hypot(p.x,p.y-gate::archBase);
            assert(r>=gate::inner-.0001f&&r<=(keyBlock?gate::outer+.30f:gate::outer)+.0001f);
            assert(p.y<=gate::archBase+gate::outer+.30f);
            assert(std::abs(p.z-gate::gateZ)<=(keyBlock?gate::halfDepth+.14f:gate::halfDepth)+.0001f);
            if(core){assert(same(p,old.p[k])&&f.tint==old.tint&&same(f.outward,old.outward));++exact;}
            else if(same(p,old.p[k]))++exact;
            else ++changed;
            if(r>gate::outer+.001f){assert(keyBlock);++raised;}
            if(std::abs(p.z-gate::gateZ)>gate::halfDepth+.001f){assert(keyBlock);++projected;}
            if(!core&&!keyBlock&&faceIndex>=2&&(faceIndex-2)%3==1)assert(same(p,old.p[k]));
        }
    }
    assert(changed>250&&exact>400&&raised>0&&projected>0);
    std::cout<<"Sculpted arch: "<<changed<<" shifted corners, "<<exact<<" exact; "<<raised<<" raised and "<<projected
        <<" projected key corners, same mortar/core, closed shells and non-key web PASS\n";
    for(float x:{-6.f,6.f}){
        const auto plinth=gate::plinth(x),cornice=gate::cornice(x),bands=gate::shaftBands(x),battlements=gate::battlements(x);
        assert(plinth.size()==gate::trimBlockFaces&&cornice.size()==gate::trimBlockFaces);
        assert(bands.size()==3*gate::trimBlockFaces&&battlements.size()==4*(gate::merlonFaces+gate::parapetFaces));
        closed(plinth,0,plinth.size());closed(cornice,0,cornice.size());
        for(std::size_t i=0;i<3;++i)closed(bands,i*gate::trimBlockFaces,gate::trimBlockFaces);
        for(std::size_t i=0;i<4;++i)closed(battlements,i*gate::merlonFaces,gate::merlonFaces);
        for(std::size_t i=0;i<4;++i)closed(battlements,4*gate::merlonFaces+i*gate::parapetFaces,gate::parapetFaces);
        const auto bounds=[&](const auto& faces,float halfX,float halfZ,float bottom,float top){
            for(const auto& f:faces)for(const auto& p:f.p){
                assert(!f.photo&&f.material==Surface::CutStone);
                assert(std::abs(p.x-x)<=halfX+.00001f&&std::abs(p.z-gate::gateZ)<=halfZ+.00001f);
                assert(p.y>=bottom-.00001f&&p.y<=top+.00001f);
            }
        };
        bounds(plinth,1.45f,1.55f,0,.55f);bounds(cornice,1.5f,1.5f,8.45f,9.f);
        const auto buried=[](const auto& faces){
            unsigned count=0;for(const auto& f:faces)if(!gate::trimVisibleFace(f)){
                assert(f.photo==false&&f.outward.y<-.99f);
                for(const auto p:f.p)assert(p.y==f.p[0].y);
                ++count;
            }
            return count;
        };
        assert(buried(plinth)==1&&buried(cornice)==1&&buried(bands)==3&&buried(battlements)==16);
        bounds(bands,1.325f,1.325f,1.15f,6.69f);bounds(battlements,1.5f,1.5f,9.f,9.75f);
        const auto join=[&](const auto& faces,float y){
            unsigned matching=0;
            for(const auto& f:faces)for(const auto p:f.p)if(std::abs(p.y-y)<.000001f){
                assert(std::abs(std::abs(p.x-x)-gate::shaftHalf)<.00001f);
                assert(std::abs(std::abs(p.z-gate::gateZ)-gate::shaftHalf)<.00001f);
                ++matching;
            }
            assert(matching>0);
        };
        join(plinth,gate::shaftBottom);join(cornice,gate::shaftTop);
        // Every existing and new band is within its designated height
        // interval; no new shaft obstruction or floating stone.
        for(unsigned i=0;i<3;++i)for(std::size_t j=i*gate::trimBlockFaces;j<(i+1)*gate::trimBlockFaces;++j)
            for(const auto p:bands[j].p){
                constexpr std::array<float,3> y{1.15f,3.8f,6.55f};
                assert(p.y>=y[i]&&p.y<=y[i]+.14f);
            }
    }
    unsigned economyVisible=0,economySloped=0;
    for(float x:{-6.f,6.f}){
        for(const auto& group:{gate::economyPlinth(x),gate::economyCornice(x),gate::economyBands(x),gate::economyMerlons(x)}){
            assert(group.size()%6==0);
            for(std::size_t i=0;i<group.size();i+=6){
                closed(group,i,6);unsigned visible=0,sloped=0;
                for(std::size_t j=i;j<i+6;++j){
                    const auto& f=group[j];
                    assert(!f.photo&&f.material==Surface::CutStone);
                    for(auto p:f.p){
                        assert(std::abs(p.x-x)<=1.55f+.00001f&&std::abs(p.z-gate::gateZ)<=1.55f+.00001f);
                        assert(p.y>=0.f&&p.y<=9.75f);
                    }
                    if(gate::trimVisibleFace(f))++visible;
                    const auto n=gate::cross(f.p[2]-f.p[0],f.p[1]-f.p[0]);
                    const float vertical=std::abs(n.y)/std::sqrt(gate::dot(n,n));
                    if(vertical>.001f&&vertical<.999f)++sloped;
                }
                assert(visible==5&&sloped==4);economyVisible+=2*visible;economySloped+=2*sloped;
            }
        }
    }
    assert(economyVisible==180&&economySloped==144);
    std::cout<<"Economy tower mouldings: "<<economyVisible<<" visible triangles, "<<economySloped<<" sloped; closed shells and original bounds PASS\n";
    // Actual closed five-corner cross sections, left/right mirrored
    // placement, bounded irregular ends, exactly two buried bottom
    // triangles. All 32 original stones stay inside their old plan.
    namespace curb=aincrad_render::curb_geometry;
    std::set<int> heights;
    unsigned facesVisible=0,bevels=0;
    for(unsigned i=0;i<16;i++)for(float x:{-3.72f,3.72f}){
        const float z=-22.f+3.f*float(i),sign=x<0.f?-1.f:1.f;
        const auto seed=i*173u+(x<0.f?1733u:917u);
        const auto mesh=curb::stone(x,z,seed),again=curb::stone(x,z,seed);
        assert(mesh.size()==curb::closedTriangles&&again.size()==mesh.size());
        std::map<std::pair<Key,Key>,std::pair<unsigned,int>> edges;
        unsigned buried=0,beveled=0;float maxY=0.f;
        for(unsigned j=0;j<mesh.size();j++){
            const auto& f=mesh[j];const auto& g=again[j];
            assert(f.color==g.color&&f.buried==g.buried);
            const auto n=flora::cross(f.points[2]-f.points[0],f.points[1]-f.points[0]);
            assert(flora::dot(n,n)>1e-12f&&flora::dot(n,f.outward)>1e-7f);
            const auto u=flora::unit(n);
            if(f.buried){++buried;assert(u.y<-.9999f);}
            else{++facesVisible;if(f.outward.x==-sign&&f.outward.y>0.f){
                assert(u.y>.2f&&u.y<.95f&&u.x*sign<-.2f);++beveled;++bevels;
            }}
            for(unsigned k=0;k<3;k++){
                const auto p=f.points[k],repeat=g.points[k];
                assert(p.x==repeat.x&&p.y==repeat.y&&p.z==repeat.z);
                assert(std::abs(p.x-x)<=curb::halfWidth+.00001f&&std::abs(p.z-z)<=curb::halfLength+.00001f);
                assert(p.y>=0.f&&p.y<=curb::maxHeight+.00001f);maxY=std::max(maxY,p.y);
                if(f.buried)assert(p.y==0.f);
                auto a=key({p.x,p.y,p.z});auto q=f.points[(k+1)%3];auto b=key({q.x,q.y,q.z});
                assert(a!=b);int direction=1;if(a>b){std::swap(a,b);direction=-1;}
                auto& e=edges[{a,b}];++e.first;e.second+=direction;
            }
        }
        for(const auto& edge:edges)assert(edge.second.first==2&&edge.second.second==0);
        assert(buried==2&&beveled==2&&maxY>=.10f);heights.insert(int(maxY*10000.f));
    }
    assert(facesVisible==32*curb::visibleTriangles&&bevels==64&&heights.size()>16);
    std::cout<<"Original beveled curbs: "<<facesVisible<<" visible triangles, "<<bevels<<" bevel triangles, "<<heights.size()<<" seeded heights; closed oriented edges and ground contact PASS\n";
    std::cout<<"Dressed tower plinth, cornice, shaft bands and octagonal merlons: closed component edges, original bounds, shaft joins and non-photo material PASS ("<<2*(5*gate::trimBlockFaces+4*(gate::merlonFaces+gate::parapetFaces))*2<<" triangles)\n";
    std::cout<<"Stone facing 48/84-vertex ranges and visibility partition PASS; closed splayed shafts, recessed mortar and 13 beveled wedges ("<<stones.size()*2<<" faces) PASS\n";
}
