#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>
namespace aincrad_render {
struct Vertex {
    float x,y,z,nx,ny,nz,r,g,b,a;
    float u{},v{},surface{},roughness{.85f};
};
using Index=std::uint16_t;
// The GLES2-native unsigned-short index range. Split larger future meshes
// into bounded batches, rather than truncating indices.
struct IndexedMesh {
    static constexpr std::size_t capacity=std::size_t(std::numeric_limits<Index>::max())+1;
    std::vector<Vertex> vertices;
    std::vector<Index> indices;
    void clear(){vertices.clear();indices.clear();}
    std::size_t baseFor(std::size_t count)const{
        if(vertices.size()>capacity||count>capacity-vertices.size())throw std::length_error("Indexed mesh exceeds 16-bit vertex capacity");
        return vertices.size();
    }
    void face(std::size_t base,const std::array<unsigned,3>& local){
        for(auto i:local)if(base>=vertices.size()||i>=vertices.size()-base||base+i>=capacity)
            throw std::out_of_range("Indexed mesh face references missing vertex");
        for(auto i:local)indices.push_back(static_cast<Index>(base+i));
    }
    bool valid()const{
        if(vertices.empty()||indices.empty()||vertices.size()>capacity||indices.size()%3!=0)return false;
        for(auto i:indices)if(std::size_t(i)>=vertices.size())return false;
        return true;
    }
};
} // namespace aincrad_render
