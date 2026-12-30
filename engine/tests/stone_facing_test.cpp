#include "../client/stone_facing.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using namespace aincrad_render::stone_facing;
int main(){
    std::vector<DrawSpan> marks;
    append(marks,12,12);append(marks,24,6);append(marks,42,9);append(marks,84,21);
    assert(valid(marks,120));
    const auto check=[&](const std::vector<DrawSpan>& in){
        std::vector<DrawSpan> base,photo;split(in,marks,base,photo);
        std::array<unsigned,120> want{},have{},wantPhoto{},havePhoto{};
        for(auto s:in)for(std::size_t j=s.first;j<s.first+s.count;j++)want[j]=1;
        for(auto s:marks)for(std::size_t j=s.first;j<s.first+s.count;j++)wantPhoto[j]=want[j];
        for(auto s:base)for(std::size_t j=s.first;j<s.first+s.count;j++)++have[j];
        for(auto s:photo)for(std::size_t j=s.first;j<s.first+s.count;j++){++have[j];++havePhoto[j];}
        assert(have==want&&havePhoto==wantPhoto);
    };
    check({{0,120}});check({{0,9},{18,6},{30,15},{48,18},{90,9},{108,12}});
    check({{12,6},{21,9},{42,9},{84,21}});check({});
    check({{0,12},{30,12},{51,33},{105,15}});
    for(unsigned k=0;k<32;k++){
        std::vector<DrawSpan> v;
        for(unsigned i=0;i<40;i++)if((i*17+k*31)%13<6)append(v,i*3,3);
        check(v);
    }
    auto bad=marks;bad[0].first=1;assert(!valid(bad,120));
    bad=marks;bad[0].count=21;assert(!valid(bad,120));
    bad=marks;bad.back().first=120;assert(!valid(bad,120));
    bad=marks;bad.pop_back();assert(!valid(bad,120));
    std::cout<<"Stone facing exact 48-vertex ranges and visibility partition PASS\n";
}
