#pragma once
#include "mesh.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <optional>
#include <unordered_map>

namespace aincrad_render::shadow_index {
// The light pass reads position only. Never weld different float bits,
// including signed zeros, and never reorder triangles or change their winding.
using Position=std::array<float,3>;
using Key=std::array<std::uint32_t,3>;
static_assert(sizeof(Position)==sizeof(Key)&&sizeof(float)==sizeof(std::uint32_t));
inline Key key(const Position& p) noexcept {
    Key k{};std::memcpy(k.data(),p.data(),sizeof(k));return k;
}
struct Hash {
    std::size_t operator()(const Key& k)const noexcept {
        std::uint64_t h=1469598103934665603ull;
        for(auto x:k){h^=x;h*=1099511628211ull;}
        return std::size_t(h^(h>>32));
    }
};
struct Mesh {
    std::vector<Position> positions;
    std::vector<Index> indices;
    std::size_t bytes()const noexcept{return positions.size()*sizeof(Position)+indices.size()*sizeof(Index);}
};
inline std::optional<Mesh> pack(const std::vector<Position>& expanded){
    constexpr std::size_t limit=1u<<20;
    if(expanded.empty()||expanded.size()%3||expanded.size()>limit)return std::nullopt;
    Mesh out;
    const auto cap=std::min(expanded.size(),IndexedMesh::capacity);
    out.positions.reserve(cap);out.indices.reserve(expanded.size());
    std::unordered_map<Key,Index,Hash> ids;ids.reserve(cap);
    for(const auto& p:expanded){
        for(float f:p)if(!std::isfinite(f))return std::nullopt;
        const auto k=key(p);
        const auto it=ids.find(k);
        if(it!=ids.end()){out.indices.push_back(it->second);continue;}
        if(out.positions.size()==IndexedMesh::capacity)return std::nullopt;
        const auto i=Index(out.positions.size());
        ids.emplace(k,i);out.positions.push_back(p);out.indices.push_back(i);
    }
    if(out.bytes()>=expanded.size()*sizeof(Position))return std::nullopt;
    return out;
}
inline bool exact(const std::vector<Position>& expanded,const Mesh& packed)noexcept{
    if(expanded.empty()||expanded.size()%3||expanded.size()!=packed.indices.size()||
       packed.positions.empty()||packed.positions.size()>IndexedMesh::capacity)return false;
    for(std::size_t i=0;i<expanded.size();++i){
        const auto j=packed.indices[i];
        if(j>=packed.positions.size()||key(expanded[i])!=key(packed.positions[j]))return false;
    }
    return true;
}
} // namespace aincrad_render::shadow_index
