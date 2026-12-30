#pragma once
#include "visibility.hpp"
#include <array>
#include <cstddef>
#include <vector>

namespace aincrad_render::stone_facing {
// Shader material override for the marked vertical shaft triangles.
// Mark spans in the *existing* static mesh. Partition only when the
// optional photo surface is usable, not through duplicate terrain VBOs.
inline constexpr std::size_t shaftVertices=48;
inline void append(std::vector<DrawSpan>& spans,std::size_t first,std::size_t count){
    if(!count)return;
    if(!spans.empty()&&spans.back().first+spans.back().count==first)spans.back().count+=count;
    else spans.push_back({first,count});
}
inline bool valid(const std::vector<DrawSpan>& marked,std::size_t vertices,std::size_t expected=shaftVertices){
    std::size_t previous=0,total=0;
    for(const auto s:marked){
        if(s.first<previous||s.first%3||!s.count||s.count%3||s.first>vertices||s.count>vertices-s.first)return false;
        previous=s.first+s.count;total+=s.count;
    }
    return total==expected;
}
inline void split(const std::vector<DrawSpan>& visible,const std::vector<DrawSpan>& marked,
                  std::vector<DrawSpan>& base,std::vector<DrawSpan>& photo){
    base.clear();photo.clear();
    std::size_t m=0;
    for(const auto v:visible){
        const auto end=v.first+v.count;
        std::size_t cursor=v.first;
        while(m<marked.size()&&marked[m].first+marked[m].count<=cursor)++m;
        std::size_t k=m;
        while(k<marked.size()&&marked[k].first<end){
            const auto a=std::max(cursor,marked[k].first),b=std::min(end,marked[k].first+marked[k].count);
            if(a>cursor)append(base,cursor,a-cursor);
            if(b>a){append(photo,a,b-a);cursor=b;}
            if(marked[k].first+marked[k].count>end)break;
            ++k;
        }
        if(cursor<end)append(base,cursor,end-cursor);
        m=k;
    }
}
} // namespace aincrad_render::stone_facing
