#include "../client/mesh.hpp"
#include "../client/static_index.hpp"
#include "../client/shadow_index.hpp"
#include "../client/profile_circle.hpp"
#include "../client/shadow_restore.hpp"
#include "../client/shadow_coverage.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
int main(){
    IndexedMesh m;
    assert(!m.valid());
    auto base=m.baseFor(3);m.vertices.resize(3);m.face(base,{0,1,2});
    assert(m.valid()&&m.indices.size()==3);
    bool threw=false;try{m.face(base,{0,3,2});}catch(const std::out_of_range&){threw=true;}
    assert(threw&&m.indices.size()==3);
    auto second=m.baseFor(3);m.vertices.resize(6);m.face(second,{0,1,2});
    assert(m.valid()&&m.indices[3]==3&&m.indices[5]==5);
    m.clear();assert(!m.valid());m.vertices.resize(IndexedMesh::capacity-1);
    const auto last=m.baseFor(1);m.vertices.push_back({});m.face(last,{0,0,0});
    assert(m.indices[0]==65535&&m.valid());
    threw=false;try{(void)m.baseFor(1);}catch(const std::length_error&){threw=true;}
    assert(threw);
    // Bulk face append preserves exact ordering and rebases correctly
    // across arbitrary local batches and the full uint16 boundary.
    IndexedMesh reference,batch;
    const std::vector<std::array<unsigned,3>> faces{{0,2,1},{1,2,3},{3,0,2}};
    for(std::size_t offset:{0u,4u,65532u}){
        reference.vertices.resize(offset+4);batch.vertices.resize(offset+4);
        for(const auto& face:faces)reference.face(offset,face);
        batch.appendFaces(offset,faces);
        assert(reference.indices==batch.indices&&batch.valid());
    }
    assert(batch.indices[batch.indices.size()-3]==65535);
    const auto before=batch.indices;
    for(const auto& bad:std::vector<std::vector<std::array<unsigned,3>>>{{{0,1,4}},{{0,1,2},{0,3,999999}},{{0,1,std::numeric_limits<unsigned>::max()}}}){
        threw=false;try{batch.appendFaces(65532,bad);}catch(const std::out_of_range&){threw=true;}
        assert(threw&&batch.indices==before);
    }
    threw=false;try{batch.appendFaces(65536,faces);}catch(const std::out_of_range&){threw=true;}
    assert(threw&&batch.indices==before);
    batch.appendFaces(999999,{});assert(batch.indices==before);
    std::cout<<"Batch actor indices: exact ordered rebasing, full uint16 range, invalid rollback and empty control PASS\n";
    // Exhaustive small profile masks: active/active, either pole,
    // no active faces, interior poles and duplicate seam. Compare the
    // exact prior face API, including the highest valid index.
    unsigned grids=0;
    IndexedMesh oldProfile,newProfile;
    for(unsigned sectors:{6u,10u,12u})for(unsigned count=2;count<=7;count++)
        for(unsigned mask=0;mask<(1u<<count);mask++){
            std::array<bool,7> active{};
            for(unsigned i=0;i<count;i++)active[i]=bool(mask&(1u<<i));
            const auto stride=sectors+1,span=count*stride;
            for(const auto base:{std::size_t(0),std::size_t(17),IndexedMesh::capacity-span}){
                oldProfile.indices={0,1,2};newProfile.indices=oldProfile.indices;
                oldProfile.vertices.resize(base+span);newProfile.vertices.resize(base+span);
                for(unsigned i=0;i+1<count;i++)for(unsigned j=0;j<sectors;j++){
                    const unsigned a=i*stride+j,b=a+1,d=a+stride,c=d+1;
                    if(active[i])oldProfile.face(base,{a,b,c});
                    if(active[i+1])oldProfile.face(base,{a,c,d});
                }
                newProfile.appendProfileFaces(base,count,sectors,active);
                assert(oldProfile.indices==newProfile.indices&&newProfile.valid());++grids;
            }
        }
    const auto validProfile=newProfile.indices;
    const std::array<bool,7> active{true,true,true,false,true,true,true};
    for(auto args:{std::array<std::size_t,3>{0,0,6},{0,8,6},{0,7,0},{0,7,65536},{65535,7,6},{65536,7,6}}){
        threw=false;try{newProfile.appendProfileFaces(args[0],args[1],args[2],active);}
        catch(const std::invalid_argument&){threw=true;}catch(const std::out_of_range&){threw=true;}
        assert(threw&&newProfile.indices==validProfile);
    }
    std::cout<<"Profile grid batching: "<<grids<<" exact ordered masks/offsets, invalid grid rollback PASS\n";
    // Lossless static compaction uses complete attribute bits, not
    // position equivalence. Exact old draw/range offsets and signed zero.
    Vertex a{1,2,3,0,1,0,.2f,.3f,.4f,1,0,0,1,.85f};
    Vertex b=a,c=a,d=a,e=a;
    b.u=1.f;c.r=.5f;d.nx=-0.f;e.surface=2.f;
    std::vector<Vertex> expanded;
    for(unsigned i=0;i<100;i++)expanded.insert(expanded.end(),{a,b,c,d,a,e});
    const auto compact=static_index::pack(expanded),again=static_index::pack(expanded);
    assert(compact&&again&&compact->vertices.size()==5&&compact->indices.size()==expanded.size());
    assert(static_index::exact(expanded,*compact)&&static_index::exact(expanded,*again)&&compact->indices==again->indices);
    assert(compact->indices[0]==0&&compact->indices[1]==1&&compact->indices[2]==2&&compact->indices[3]==3&&compact->indices[5]==4);
    auto changed=*compact;changed.vertices[0].r=0.f;assert(!static_index::exact(expanded,changed));
    assert(!static_index::pack({})&&!static_index::pack({a,b})&&!static_index::pack({a,b,c}));
    expanded[12].v=std::numeric_limits<float>::quiet_NaN();assert(!static_index::pack(expanded));
    expanded.clear();for(unsigned i=0;i<IndexedMesh::capacity+2;i++){auto v=a;v.x=float(i);expanded.push_back(v);}
    assert(expanded.size()%3==0&&!static_index::pack(expanded));
    // Full uint16 index range including 65,535 remains losslessly valid.
    expanded.pop_back();expanded.pop_back();const auto unique=expanded;
    expanded.insert(expanded.end(),unique.begin(),unique.end());expanded.push_back(a);
    assert(expanded.size()%3==0);
    // 2*65,536+1 is divisible by three; last unique index is max uint16.
    const auto full=static_index::pack(expanded);
    assert(full&&full->vertices.size()==IndexedMesh::capacity&&full->indices[65535]==65535&&static_index::exact(expanded,*full));
    assert(!static_index::packWide(expanded)); // never promote a fitting uint16 mesh
    expanded.clear();
    for(unsigned i=0;i<IndexedMesh::capacity+2;i++){auto v=a;v.x=float(i);expanded.push_back(v);}
    assert(!static_index::packWide(expanded)); // unique-only would enlarge GPU payload
    const auto wideUnique=expanded;
    expanded.insert(expanded.end(),wideUnique.begin(),wideUnique.end());
    // Preserve the original primitive stream, including attributes on
    // either side of the 65,535/65,536 boundary and repeated later ranges.
    bool sawWide=false;
    const auto wide=static_index::packWide(expanded),wideAgain=static_index::packWide(expanded);
    assert(!static_index::pack(expanded)&&wide&&wideAgain&&wide->vertices.size()==65538&&
        wide->indices.size()==expanded.size()&&wide->indices==wideAgain->indices&&static_index::exact(expanded,*wide));
    for(std::size_t i=0;i<expanded.size();++i){
        sawWide=sawWide||wide->indices[i]>65535u;
        assert(wide->indices[i]==i%wideUnique.size());
    }
    assert(sawWide&&wide->indices[65535]==65535&&wide->indices[65536]==65536);
    auto wrong=*wide;wrong.indices[65536]=0;assert(!static_index::exact(expanded,wrong));
    expanded[1].a=std::numeric_limits<float>::infinity();assert(!static_index::packWide(expanded));
    assert(!static_index::packWide({})&&!static_index::packWide({a,b,c}));
    std::cout<<"Exact static compaction: full attribute keys, max uint16, wide boundary, deterministic order and fallback PASS\n";
    // Position-only compaction preserves shadow raster order and all
    // bits, including shared corners with different camera attributes.
    namespace si=shadow_index;
    si::Position p0{0.f,0.f,0.f},p1{1.f,0.f,0.f},p2{0.f,1.f,0.f},p3{-0.f,0.f,0.f};
    std::vector<si::Position> positions;
    for(unsigned i=0;i<100;++i)positions.insert(positions.end(),{p0,p1,p2,p3,p2,p1});
    const auto packedPositions=si::pack(positions),repeatPositions=si::pack(positions);
    assert(packedPositions&&repeatPositions&&packedPositions->positions.size()==4);
    assert(si::exact(positions,*packedPositions)&&packedPositions->indices==repeatPositions->indices);
    assert(packedPositions->indices[0]!=packedPositions->indices[3]);
    assert(packedPositions->bytes()==4*sizeof(si::Position)+positions.size()*sizeof(Index));
    auto damaged=*packedPositions;damaged.indices[3]=0;assert(!si::exact(positions,damaged));
    damaged=*packedPositions;damaged.indices[3]=65535;assert(!si::exact(positions,damaged));
    assert(!si::pack({})&&!si::pack({p0,p1})&&!si::pack({p0,p1,p2}));
    positions[1][0]=std::numeric_limits<float>::quiet_NaN();assert(!si::pack(positions));
    positions[1][0]=std::numeric_limits<float>::infinity();assert(!si::pack(positions));
    positions.clear();
    for(std::size_t i=0;i<IndexedMesh::capacity;++i)positions.push_back({float(i),0.f,0.f});
    const auto uniquePositions=positions;
    positions.insert(positions.end(),uniquePositions.begin(),uniquePositions.end());positions.push_back(p0);
    const auto fullPositions=si::pack(positions);
    assert(fullPositions&&fullPositions->positions.size()==IndexedMesh::capacity&&
           fullPositions->indices[65535]==65535&&si::exact(positions,*fullPositions));
    positions.push_back({65536.f,0.f,0.f});positions.push_back(p1);positions.push_back(p2);
    assert(!si::pack(positions));
    std::cout<<"Exact static caster indexing: 16-bit range, deterministic signed-zero keys, strict fallback PASS\n";
    for(unsigned sectors:{6u,10u,12u}){
        const auto& circle=profileCircle(sectors);
        assert(&circle==&profileCircle(sectors));
        constexpr float pi=3.14159265359f;
        for(unsigned j=0;j<=sectors;j++){
            const auto v=circle[j];
            const float a=2*pi*float(j%sectors)/sectors,co=std::cos(a),si=std::sin(a);
            const float front=std::max(0.f,si),front2=front*front,front5=front2*front2*front;
            const float top=std::max(0.f,-si),bottom=std::max(0.f,si);
            assert(v.cosine==co&&v.sine==si&&v.front5==front5&&v.ridgeShape==front5*front&&
                   v.u==float(j)/sectors&&v.coatFactor==1.f-.30f*top*top-.12f*bottom*bottom);
        }
        assert(circle[0].cosine==circle[sectors].cosine&&circle[0].sine==circle[sectors].sine&&circle[0].u==0.f&&circle[sectors].u==1.f);
    }
    threw=false;try{(void)profileCircle(7);}catch(const std::invalid_argument&){threw=true;}
    assert(threw);
    namespace sr=shadow_restore;
    const auto center=sr::project({{0,0,0}},1024);
    assert(center&&*center==(sr::Rect{508,508,516,516}));
    const auto empty=sr::project({},1024);assert(empty&&empty->empty());
    const auto out=sr::project({{-80,0,80}},1024);assert(out&&out->empty());
    const auto small=sr::project({{0,0,0},{1,2,-3},{-4,1,2}},1024);
    assert(small&&small->pixels()>center->pixels()&&small->pixels()<sr::full(1024).pixels());
    assert(small->x0<=center->x0&&small->x1>=center->x1&&small->y0<=center->y0&&small->y1>=center->y1);
    assert(!sr::project({{std::numeric_limits<float>::quiet_NaN(),0,0}},1024));
    assert(!sr::project({{100000.f,0,0}},1024)&&!sr::project({{0,0,0}},0)&&!sr::project({},8192));
    sr::State state;
    assert(state.choose(1,1024,true)==sr::full(1024));
    state.remember(1,1024,{{0,0,0}});
    assert(state.choose(1,1024,true)==*center);
    assert(state.choose(2,1024,true)==sr::full(1024)&&state.choose(1,512,true)==sr::full(512));
    assert(state.choose(1,1024,false)==sr::full(1024));
    state.remember(1,1024,{});assert(state.choose(1,1024,true).empty());
    state.remember(1,1024,{{100000.f,0,0}});assert(state.choose(1,1024,true)==sr::full(1024));
    state.remember(1,1024,{{0,0,0}});state.invalidate();assert(state.choose(1,1024,true)==sr::full(1024));
    namespace sc=shadow_coverage;
    const auto blank=sc::make({});assert(blank&&sc::occupied(*blank)==0);
    assert(!sc::make({{0,0,0}})&&!sc::make({{0,0,0},{0,1,0},{100000.f,0,0}})&&
           !sc::make({{0,0,0},{0,1,0},{0,0,std::numeric_limits<float>::quiet_NaN()}}));
    const auto off=sc::make({{-100,0,100},{-101,0,100},{-100,1,101}});assert(off&&sc::occupied(*off)==0);
    // Independently project interpolated world positions using the
    // shader's single-precision basis and check every tap neighborhood.
    const float ll=std::sqrt(.42f*.42f+.82f*.82f+.27f*.27f);
    const std::array<float,3> L{-.42f/ll,.82f/ll,-.27f/ll};
    const float rl=std::hypot(L[2],L[0]);
    const std::array<float,3> R{L[2]/rl,0,-L[0]/rl};
    const std::array<float,3> U{L[1]*R[2]-L[2]*R[1],L[2]*R[0]-L[0]*R[2],L[0]*R[1]-L[1]*R[0]};
    unsigned checked=0;
    for(int k=-10;k<=10;k++)for(int j=-10;j<=10;j++){
        const float x=float(k)*6.f,z=float(j)*6.f;
        const std::vector<sc::Position> tri{{x-1,1,z-2},{x+1,4,z-1},{x,2,z+1}};
        const auto mask=sc::make(tri);assert(mask);
        for(float a:{0.f,.13f,.37f,.71f,1.f})for(float b:{0.f,.23f,.49f,1.f})if(a+b<=1.f){
            sc::Position p{};for(unsigned c=0;c<3;c++)p[c]=(1.f-a-b)*tri[0][c]+a*tri[1][c]+b*tri[2][c];
            const auto dot=[&](const auto& axis){return p[0]*axis[0]+p[1]*axis[1]+p[2]*axis[2];};
            const float u=.5f+dot(R)/68.f,v=.5f+dot(U)/68.f;
            // Four texels at minimum map size exceed existing PCF tap,
            // nearest rounding and precision error; guard must cover all.
            for(float du:{-4.f/512.f,0.f,4.f/512.f})for(float dv:{-4.f/512.f,0.f,4.f/512.f}){
                const float q=u+du,w=v+dv;
                if(q<0.f||q>=1.f||w<0.f||w>=1.f)continue;
                const unsigned tile=unsigned(w*sc::size)*sc::size+unsigned(q*sc::size);
                assert((*mask)[tile*4]==255);++checked;
            }
        }
    }
    assert(checked>10000);
    std::cout<<"Conservative static shadow coverage: "<<checked<<" projected/tap neighborhood checks and unknown/empty controls PASS\n";
    std::cout<<"Shadow restore conservative projection, clipping, key/size/toggle and unknown fallback PASS\n";
    std::cout<<"16-bit indexed mesh bounds, profile circle parity and topology tests passed\n";
}
