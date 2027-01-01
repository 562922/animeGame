#pragma once
#include "mesh.hpp"
#include <algorithm>
#include <cstring>
#include <optional>
#include <type_traits>
#include <unordered_map>

namespace aincrad_render::static_index {
// Preserve every render attribute bit, including UV seams, material tags,
// corner colors, normals and signed zero. Primitive/range order is unchanged:
// array offsets now address the equally sized stream of indices.
using Key=std::array<std::uint32_t,14>;
static_assert(sizeof(Vertex)==sizeof(Key)&&std::is_trivially_copyable_v<Vertex>);
static_assert(sizeof(float)==sizeof(std::uint32_t)&&std::numeric_limits<float>::is_iec559);
inline Key key(const Vertex& v)noexcept{
    Key result{};std::memcpy(result.data(),&v,sizeof(v));return result;
}
struct Hash{
    std::size_t operator()(const Key& k)const noexcept{
        std::uint64_t h=1469598103934665603ull;
        for(auto x:k){h^=x;h*=1099511628211ull;}
        return std::size_t(h^(h>>32));
    }
};
inline constexpr std::size_t expandedLimit=1u<<20;
// CPU-only wider immutable representation, selected by the renderer only
// with a verified GLES uint-index capability and a real payload saving.
struct WideMesh {
    static constexpr std::size_t capacity=expandedLimit;
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    bool valid()const noexcept{
        if(vertices.empty()||indices.empty()||vertices.size()>capacity||indices.size()%3)return false;
        for(auto i:indices)if(std::size_t(i)>=vertices.size())return false;
        return true;
    }
};
template<class Mesh,class Element>
inline std::optional<Mesh> packImpl(const std::vector<Vertex>& expanded){
    if(expanded.empty()||expanded.size()%3||expanded.size()>expandedLimit)return std::nullopt;
    Mesh out;
    out.vertices.reserve(std::min(expanded.size(),Mesh::capacity));
    out.indices.reserve(expanded.size());
    std::unordered_map<Key,Element,Hash> ids;
    ids.reserve(std::min(expanded.size(),Mesh::capacity));
    for(const auto& v:expanded){
        const auto k=key(v);
        for(auto bits:k)if((bits&0x7f800000u)==0x7f800000u)return std::nullopt;
        const auto it=ids.find(k);
        if(it!=ids.end()){out.indices.push_back(it->second);continue;}
        if(out.vertices.size()==Mesh::capacity)return std::nullopt;
        const auto index=Element(out.vertices.size());
        ids.emplace(k,index);out.vertices.push_back(v);out.indices.push_back(index);
    }
    if(out.vertices.size()*sizeof(Vertex)+out.indices.size()*sizeof(Element)>=
        expanded.size()*sizeof(Vertex))return std::nullopt;
    return out;
}
inline std::optional<IndexedMesh> pack(const std::vector<Vertex>& expanded){
    return packImpl<IndexedMesh,Index>(expanded);
}
inline std::optional<WideMesh> packWide(const std::vector<Vertex>& expanded){
    auto out=packImpl<WideMesh,std::uint32_t>(expanded);
    if(out&&out->vertices.size()<=IndexedMesh::capacity)return std::nullopt;
    return out;
}
template<class Mesh>
inline bool exact(const std::vector<Vertex>& expanded,const Mesh& packed)noexcept{
    if(!packed.valid()||expanded.size()!=packed.indices.size())return false;
    for(std::size_t i=0;i<expanded.size();i++)
        if(std::memcmp(&expanded[i],&packed.vertices[packed.indices[i]],sizeof(Vertex))!=0)return false;
    return true;
}
} // namespace aincrad_render::static_index
