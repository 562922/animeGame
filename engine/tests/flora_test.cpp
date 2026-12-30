#include "../client/flora.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace aincrad_render;
using namespace aincrad_render::flora;
bool equal(Point a,Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
void check(const std::vector<Face>& faces){
    float minY=std::numeric_limits<float>::infinity(),maxY=-minY;
    unsigned wood=0,crown=0,fringe=0;
    for(const auto& f:faces){
        for(const auto& p:f.points){
            assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            assert(std::abs(p.x)<5&&std::abs(p.z)<5);
            minY=std::min(minY,p.y);maxY=std::max(maxY,p.y);
        }
        // No degeneracy or disconnected zero-sized primitives.
        const auto n=cross(f.points[1]-f.points[0],f.points[2]-f.points[0]);
        assert(dot(n,n)>1.e-10f);
        if(f.surface==Surface::Bark){
            assert(f.castsShadow&&!f.smooth);++wood;
        }else{
            assert((f.castsShadow?f.surface==Surface::Canopy:f.surface==Surface::Foliage)&&f.smooth);
            if(f.castsShadow)++crown;else ++fringe;
            for(unsigned i=0;i<3;i++){
                assert(std::abs(dot(f.normals[i],f.normals[i])-1)<.001f);
                for(float uv:f.uv[i])assert(uv>=0&&uv<=1);
            }
        }
    }
    assert(minY>-.2f&&minY<.2f&&maxY>4.8f&&maxY<6.f);
    assert(wood>0&&crown>0);
    if(faces.size()>200)assert(fringe>100);else assert(fringe==0);
}
int main(){
    for(unsigned seed:{7u,100u,638u,9999u,0xffffffffu}){
        const auto high=broadleaf(seed,Detail::High),low=broadleaf(seed,Detail::Low),far=broadleaf(seed,Detail::Distant);
        assert(high.size()>low.size()&&low.size()>far.size()&&high.size()<620&&low.size()<150&&far.size()<100);
        check(high);check(low);check(far);
        const auto again=broadleaf(seed,Detail::High),other=broadleaf(seed+1,Detail::High);
        assert(high.size()==again.size()&&high.size()==other.size());
        bool changes=false;
        for(std::size_t i=0;i<high.size();i++){
            assert(high[i].color==again[i].color&&high[i].surface==again[i].surface);
            for(unsigned j=0;j<3;j++){
                assert(equal(high[i].points[j],again[i].points[j]));
                assert(equal(high[i].normals[j],again[i].normals[j])&&high[i].uv[j]==again[i].uv[j]);
                changes=changes||!equal(high[i].points[j],other[i].points[j]);
            }
        }
        assert(changes);
    }
    auto tile=makeCanopyTexture();
    assert(tile==makeCanopyTexture());
    assert(tile.size()==std::size_t(canopyTextureSize)*canopyTextureSize*4);
    auto mm=std::minmax_element(tile.begin(),tile.end());
    assert(*mm.second-*mm.first>120);
    for(float u:{.013f,.39f,.87f})for(float v:{.081f,.52f,.985f})
        assert(std::abs(canopyValue(u,v)-canopyValue(u+1,v-1))<.0001f);
    std::cout<<"Deterministic tree geometry, normal, shadow and detail budgets passed ("<<broadleaf(7,Detail::High).size()<<"/"<<broadleaf(7,Detail::Low).size()<<"/"<<broadleaf(7,Detail::Distant).size()<<" triangles)\n";
}
