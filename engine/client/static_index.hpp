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
// array offsets now address the equally sized stream of uint16 indices.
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
inline std::optional<IndexedMesh> pack(const std::vector<Vertex>& expanded){
    if(expanded.empty()||expanded.size()%3||expanded.size()>expandedLimit)return std::nullopt;
    IndexedMesh out;
    out.vertices.reserve(std::min(expanded.size(),IndexedMesh::capacity));
    out.indices.reserve(expanded.size());
    std::unordered_map<Key,Index,Hash> ids;
    ids.reserve(std::min(expanded.size(),IndexedMesh::capacity));
    for(const auto& v:expanded){
        const auto k=key(v);
        for(auto bits:k)if((bits&0x7f800000u)==0x7f800000u)return std::nullopt;
        const auto it=ids.find(k);
        if(it!=ids.end()){out.indices.push_back(it->second);continue;}
        if(out.vertices.size()==IndexedMesh::capacity)return std::nullopt;
        const auto index=Index(out.vertices.size());
        ids.emplace(k,index);out.vertices.push_back(v);out.indices.push_back(index);
    }
    if(out.vertices.size()*sizeof(Vertex)+out.indices.size()*sizeof(Index)>=
        expanded.size()*sizeof(Vertex))return std::nullopt;
    return out;
}
inline bool exact(const std::vector<Vertex>& expanded,const IndexedMesh& packed)noexcept{
    if(!packed.valid()||expanded.size()!=packed.indices.size())return false;
    for(std::size_t i=0;i<expanded.size();i++)
        if(std::memcmp(&expanded[i],&packed.vertices[packed.indices[i]],sizeof(Vertex))!=0)return false;
    return true;
}
} // namespace aincrad_render::static_index
