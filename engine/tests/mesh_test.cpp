#include "../client/mesh.hpp"
#include "../client/profile_circle.hpp"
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
    std::cout<<"16-bit indexed mesh bounds, profile circle parity and topology tests passed\n";
}
