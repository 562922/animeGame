#include "../client/stone_facing.hpp"
#include "../client/gate_geometry.hpp"
#include <map>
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
    namespace gate=aincrad_render::gate_geometry;
    // Each closed component shares every boundary edge exactly twice.
    using Key=std::array<int,3>;
    const auto key=[](gate::Point p){return Key{int(std::lround(p.x*100000)),int(std::lround(p.y*100000)),int(std::lround(p.z*100000))};};
    const auto closed=[&](const std::vector<gate::Face>& faces,std::size_t start,std::size_t count){
        std::map<std::pair<Key,Key>,unsigned> edges;
        for(std::size_t i=start;i<start+count;i++){
            const auto& f=faces[i];assert(gate::valid(f));
            for(unsigned k=0;k<4;k++){
                auto a=key(f.p[k]),b=key(f.p[(k+1)%4]);
                assert(a!=b);if(a>b)std::swap(a,b);++edges[{a,b}];
            }
        }
        for(const auto& e:edges)assert(e.second==2);
    };
    std::vector<DrawSpan> highMarks;std::size_t offset=0;
    unsigned photoQuads=0;
    for(float x:{-6.f,6.f}){
        const auto shaft=gate::shaft(x);assert(shaft.size()==14);closed(shaft,0,shaft.size());
        unsigned fronts=0,deep=0;float frontArea=0;
        for(const auto& f:shaft){
            if(f.photo){append(highMarks,offset,6);++photoQuads;}
            const bool front=std::all_of(f.p.begin(),f.p.end(),[](auto p){return std::abs(p.z-(gate::gateZ-gate::shaftHalf))<.0001f;});
            if(front){
                assert(f.photo);++fronts;
                const auto n1=gate::cross(f.p[2]-f.p[0],f.p[1]-f.p[0]),n2=gate::cross(f.p[3]-f.p[0],f.p[2]-f.p[0]);
                frontArea+=(std::sqrt(gate::dot(n1,n1))+std::sqrt(gate::dot(n2,n2)))*.5f;
                // The four trapezoid panels all leave the aperture center open.
                assert(std::any_of(f.p.begin(),f.p.end(),[&](auto p){return std::abs(p.x-x)>gate::slitHalf||p.y<gate::slitBottom||p.y>gate::slitTop;}));
            }
            if(std::all_of(f.p.begin(),f.p.end(),[](auto p){return std::abs(p.z-(gate::gateZ-gate::shaftHalf+gate::slitDepth))<.0001f;})){
                assert(!f.photo&&f.material==Surface::Flat);++deep;
            }
            for(auto v:f.p){
                assert(std::abs(v.x-x)<=gate::shaftHalf+.0001f);
                assert(v.y>=gate::shaftBottom&&v.y<=gate::shaftTop);
                assert(std::abs(v.z-gate::gateZ)<=gate::shaftHalf+.0001f);
            }
            offset+=6;
        }
        assert(fronts==4&&deep==1);
        const float expected=2*gate::shaftHalf*(gate::shaftTop-gate::shaftBottom)-2*gate::slitHalf*(gate::slitTop-gate::slitBottom);
        assert(std::abs(frontArea-expected)<.0001f);
    }
    assert(photoQuads==14&&offset==168&&gate::shaftPhotoVertices==84);
    assert(valid(highMarks,offset,gate::shaftPhotoVertices)&&!valid(highMarks,offset));
    std::vector<DrawSpan> base,photo;
    split({{0,offset}},highMarks,base,photo);
    std::size_t exposed=0,rest=0;for(auto v:photo)exposed+=v.count;for(auto v:base)rest+=v.count;
    assert(exposed==84&&rest==84);
    const auto stones=gate::arch();
    assert(stones.size()==gate::coreFaces+gate::segments*gate::wedgeFaces);
    closed(stones,0,gate::coreFaces);
    for(unsigned i=0;i<gate::segments;i++)closed(stones,gate::coreFaces+i*gate::wedgeFaces,gate::wedgeFaces);
    for(const auto& f:stones)for(auto p:f.p){
        const float r=std::hypot(p.x,p.y-gate::archBase);
        assert(!f.photo&&f.material==Surface::CutStone);
        assert(r>=gate::inner-.001f&&r<=gate::outer+.001f);
        assert(std::abs(p.z-gate::gateZ)<=gate::halfDepth+.001f);
    }
    std::cout<<"Stone facing 48/84-vertex ranges and visibility partition PASS; closed splayed shafts, recessed mortar and 13 beveled wedges ("<<stones.size()*2<<" faces) PASS\n";
}
