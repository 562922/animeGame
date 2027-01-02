#pragma once
#include <algorithm>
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
    // One bounded append for a complete local triangle list. The same
    // 16-bit/reference checks as face() apply, with a single resize and
    // contiguous stores rather than 3 push_back calls per triangle.
    void appendFaces(std::size_t base,const std::vector<std::array<unsigned,3>>& faces){
        if(faces.empty())return;
        const auto limit=std::min(vertices.size(),capacity);
        if(base>=limit)throw std::out_of_range("Indexed mesh face references missing vertex");
        const auto available=limit-base,first=indices.size();
        if(faces.size()>(indices.max_size()-first)/3)throw std::length_error("Indexed mesh face count overflow");
        indices.resize(first+faces.size()*3);
        auto* out=indices.data()+first;
        for(const auto& f:faces){
            if(f[0]>=available||f[1]>=available||f[2]>=available){
                indices.resize(first);
                throw std::out_of_range("Indexed mesh face references missing vertex");
            }
            *out++=static_cast<Index>(base+f[0]);
            *out++=static_cast<Index>(base+f[1]);
            *out++=static_cast<Index>(base+f[2]);
        }
    }
    // The actor profile grid has a duplicate seam vertex per ring.
    // Every possible local reference is inside this contiguous grid.
    // Validate the whole domain before allocating/writing, then append
    // the same two ordered faces (or one at a collapsed end).
    template<std::size_t N>
    void appendProfileFaces(std::size_t base,std::size_t count,std::size_t sectors,const std::array<bool,N>& active){
        if(count<2||count>N||sectors==0||sectors>=capacity)
            throw std::invalid_argument("Invalid indexed profile ring grid");
        const std::size_t stride=sectors+1,limit=std::min(vertices.size(),capacity);
        if(base>=limit||count>(limit-base)/stride)
            throw std::out_of_range("Indexed profile grid references missing vertex");
        std::size_t faces=0;
        for(std::size_t i=0;i+1<count;i++)faces+=std::size_t(active[i])+std::size_t(active[i+1]);
        if(faces==0)return;
        const auto first=indices.size();
        if(faces>(indices.max_size()-first)/3/sectors)throw std::length_error("Indexed profile face count overflow");
        indices.resize(first+faces*sectors*3);
        auto* out=indices.data()+first;
        for(std::size_t i=0;i+1<count;i++){
            const auto row=base+i*stride;
            if(active[i]&&active[i+1]){
                for(std::size_t j=0;j<sectors;j++){
                    const auto a=static_cast<Index>(row+j),b=static_cast<Index>(row+j+1),
                        c=static_cast<Index>(row+j+stride+1),d=static_cast<Index>(row+j+stride);
                    *out++=a;*out++=b;*out++=c;*out++=a;*out++=c;*out++=d;
                }
            }else if(active[i]){
                for(std::size_t j=0;j<sectors;j++){
                    *out++=static_cast<Index>(row+j);*out++=static_cast<Index>(row+j+1);
                    *out++=static_cast<Index>(row+j+stride+1);
                }
            }else if(active[i+1]){
                for(std::size_t j=0;j<sectors;j++){
                    *out++=static_cast<Index>(row+j);*out++=static_cast<Index>(row+j+stride+1);
                    *out++=static_cast<Index>(row+j+stride);
                }
            }
        }
    }
    bool valid()const{
        if(vertices.empty()||indices.empty()||vertices.size()>capacity||indices.size()%3!=0)return false;
        for(auto i:indices)if(std::size_t(i)>=vertices.size())return false;
        return true;
    }
};
} // namespace aincrad_render
