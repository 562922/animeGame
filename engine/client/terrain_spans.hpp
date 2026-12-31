#pragma once
#include "material.hpp"
#include "mesh.hpp"
#include "stone_facing.hpp"

namespace aincrad_render::terrain_spans {
// Only whole immutable Grass/Earth triangles may use the narrow shader.
// Mixed material vertices and incomplete geometry keep the general path.
// Spans refer to existing VBO offsets; no vertex duplication or reordering
// within either partition. The visibility intersection stays authoritative.
inline bool eligible(const Vertex& a,const Vertex& b,const Vertex& c) noexcept{
    return a.surface==b.surface&&a.surface==c.surface&&
        (a.surface==float(Surface::Grass)||a.surface==float(Surface::Earth));
}
inline std::vector<DrawSpan> mark(const std::vector<Vertex>& vertices){
    std::vector<DrawSpan> out;
    if(vertices.size()%3)return out;
    for(std::size_t i=0;i<vertices.size();i+=3)
        if(eligible(vertices[i],vertices[i+1],vertices[i+2]))stone_facing::append(out,i,3);
    return out;
}
} // namespace aincrad_render::terrain_spans
