#include "../client/mesh.hpp"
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
