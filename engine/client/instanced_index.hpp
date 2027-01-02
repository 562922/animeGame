#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace aincrad_render::instanced_index {
// Small validated templates use tightly packed binary32 attributes,
// optionally followed by packed colors. Include every attribute bit: tangent handedness,
// normal and UV seam differences must never collapse into one vertex.
template<class V>
using Key=std::array<std::uint32_t,sizeof(V)/sizeof(std::uint32_t)>;
template<class V>
struct Hash {
    std::size_t operator()(const Key<V>& key)const noexcept{
        std::uint64_t h=1469598103934665603ull;
        for(auto x:key){h^=x;h*=1099511628211ull;}
        return std::size_t(h^(h>>32));
    }
};
template<class V>
struct Mesh {
    std::vector<V> vertices;
    std::vector<std::uint16_t> indices;
};
// Bound CPU startup work independently of external asset lengths.
// All current photo templates fit well inside this unsigned-short lane.
inline constexpr std::size_t maximumCorners=4096;
template<class V,std::size_t floatWords=sizeof(V)/sizeof(float)>
inline std::optional<Mesh<V>> pack(const std::vector<V>& expanded){
    static_assert(sizeof(V)==sizeof(Key<V>)&&std::is_trivially_copyable_v<V>);
    static_assert(floatWords<=sizeof(V)/sizeof(float));
    static_assert(sizeof(float)==sizeof(std::uint32_t)&&std::numeric_limits<float>::is_iec559);
    if(expanded.empty()||expanded.size()%3||expanded.size()>maximumCorners)return std::nullopt;
    Mesh<V> mesh;mesh.vertices.reserve(expanded.size());mesh.indices.reserve(expanded.size());
    std::unordered_map<Key<V>,std::uint16_t,Hash<V>> seen;seen.reserve(expanded.size());
    for(const auto& v:expanded){
        Key<V> key{};std::memcpy(key.data(),&v,sizeof(v));
        for(std::size_t i=0;i<floatWords;++i)if((key[i]&0x7f800000u)==0x7f800000u)return std::nullopt;
        auto found=seen.find(key);
        if(found!=seen.end()){mesh.indices.push_back(found->second);continue;}
        const auto index=std::uint16_t(mesh.vertices.size());
        seen.emplace(key,index);mesh.vertices.push_back(v);mesh.indices.push_back(index);
    }
    if(mesh.vertices.size()*sizeof(V)+mesh.indices.size()*sizeof(std::uint16_t)>=expanded.size()*sizeof(V))
        return std::nullopt;
    return mesh;
}
template<class V>
inline bool exact(const std::vector<V>& expanded,const Mesh<V>& mesh) noexcept{
    if(expanded.size()!=mesh.indices.size()||mesh.vertices.empty()||expanded.empty()||expanded.size()%3)return false;
    for(std::size_t i=0;i<expanded.size();++i)
        if(mesh.indices[i]>=mesh.vertices.size()||std::memcmp(&expanded[i],&mesh.vertices[mesh.indices[i]],sizeof(V))!=0)return false;
    return true;
}
} // namespace aincrad_render::instanced_index
