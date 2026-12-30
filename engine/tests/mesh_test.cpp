#include "../client/mesh.hpp"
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
    std::cout<<"16-bit indexed mesh bounds and topology tests passed\n";
}
