#include "../client/human_hair.hpp"
#include <cassert>
#include <iostream>
#include <string_view>
#ifdef NDEBUG
#error "The human-head asset checks require assertions in every build configuration"
#endif
using namespace aincrad_render;
namespace hh=aincrad_render::human_head;
int main(int argc,char** argv){
    if(argc!=2&&(argc!=3||std::string_view(argv[2])!="--compact")){
        std::cerr<<"Usage: cardinal-human-head-asset-tests <asset> [--compact]\n";return 2;
    }
    const bool compact=argc==3;
    const auto a=hh::load(argv[1]);
    if(!a){std::cerr<<"Unable to load valid head asset: "<<argv[1]<<"\n";return 1;}
    assert(a->parts[0].vertices.size()==(compact?412u:913u)&&a->parts[0].indices.size()/3==(compact?800u:1799u));
    assert(a->parts[1].vertices.size()==(compact?132u:224u)&&a->parts[1].indices.size()/3==(compact?200u:359u));
    assert(a->parts[2].vertices.size()==(compact?150u:370u)&&a->parts[2].indices.size()/3==(compact?200u:576u));
    {
        using namespace hh::hair_detail;
        const auto& original=a->parts[1];
        const auto changed=hh::layeredHair(original),again=hh::layeredHair(original);
        assert(changed&&again&&changed->indices==original.indices&&changed->vertices.size()==original.vertices.size());
        const auto distance=edgeDistance(original);
        unsigned boundary=0,moved=0,pigment=0,normals=0,radialSamples=0;
        float maxLift=0.f;
        for(unsigned i=0;i<original.vertices.size();++i){
            const auto& o=original.vertices[i];const auto& v=changed->vertices[i];const auto& repeat=again->vertices[i];
            assert(v.p==repeat.p&&v.n==repeat.n&&v.uv==repeat.uv&&v.rgba==repeat.rgba);
            assert(v.uv==o.uv&&v.rgba[3]==o.rgba[3]&&hh::validVertex(v));
            if(distance[i]==0){
                ++boundary;assert(v.p==o.p&&v.n==o.n&&v.rgba==o.rgba);
            }
            moved+=v.p!=o.p;pigment+=v.rgba!=o.rgba;normals+=v.n!=o.n;
            const float lift=std::sqrt(dot(sub(v.p,o.p),sub(v.p,o.p)));maxLift=std::max(maxLift,lift);
            assert(lift<=.01801f&&dot(sub(v.p,o.p),sub(o.p,crownCenter))>=-1e-7f);
            for(unsigned k=0;k<3;++k)assert(v.rgba[k]>=std::lround(.84f*o.rgba[k])&&v.rgba[k]<=std::lround(1.47f*o.rgba[k]));
        }
        // Sample every actual triangle, not only the vertices, to verify
        // that the continuous surface does not move inward toward skin.
        for(std::size_t i=0;i<original.indices.size();i+=3){
            const auto a0=original.indices[i],b0=original.indices[i+1],c0=original.indices[i+2];
            assert(hh::validTriangle(changed->vertices[a0],changed->vertices[b0],changed->vertices[c0]));
            for(unsigned u=0;u<=4;++u)for(unsigned v=0;v<=4-u;++v){
                const float s=float(u)/4.f,t=float(v)/4.f,q=1.f-s-t;
                const auto sample=[&](const hh::Part& p){return add(add(mul(p.vertices[a0].p,s),mul(p.vertices[b0].p,t)),mul(p.vertices[c0].p,q));};
                const auto p=sample(original),r=sample(*changed);
                assert(dot(sub(r,p),sub(p,crownCenter))>=-1e-7f);
                ++radialSamples;
            }
        }
        assert(boundary>10&&moved>40&&pigment>40&&normals>=moved&&maxLift>.012f);
        auto bad=original;bad.indices[0]=65535;assert(!hh::layeredHair(bad));
        bad=original;bad.vertices[0].p[0]=std::numeric_limits<float>::quiet_NaN();assert(!hh::layeredHair(bad));
        std::cout<<"Layered scalp: "<<moved<<" outward vertices, "<<pigment<<" pigments, "<<normals<<" normals, "
            <<boundary<<" exact boundary vertices, "<<radialSamples<<" radial samples; max lift "<<maxLift<<" m PASS\n";
    }
    // Project the actual local skin and eye triangles into a fine
    // frontal orthographic depth grid. The aperture test checks both
    // visible eyeballs rather than guessing from helper bounds; a
    // skin triangle must occlude any eye sample behind it. This
    // intentionally measures open-eye geometry, not shader colors.
    constexpr int width=560,height=228;
    constexpr double x0=-.07,y0=1.695,step=.00025;
    const auto depth=[](const hh::Part& part){
        std::vector<double> out(std::size_t(width)*height,-std::numeric_limits<double>::infinity());
        for(std::size_t i=0;i<part.indices.size();i+=3){
            std::array<double,3> x{},y{},z{};
            for(unsigned k=0;k<3;k++){
                const auto& v=part.vertices[part.indices[i+k]];
                x[k]=(v.p[0]-x0)/step;y[k]=(v.p[1]-y0)/step;z[k]=v.p[2];
            }
            const int xmin=std::max(0,int(std::floor(*std::min_element(x.begin(),x.end())))),
                xmax=std::min(width-1,int(std::ceil(*std::max_element(x.begin(),x.end())))),
                ymin=std::max(0,int(std::floor(*std::min_element(y.begin(),y.end())))),
                ymax=std::min(height-1,int(std::ceil(*std::max_element(y.begin(),y.end()))));
            const double d=(x[1]-x[0])*(y[2]-y[0])-(x[2]-x[0])*(y[1]-y[0]);
            if(std::abs(d)<1e-9)continue;
            for(int py=ymin;py<=ymax;py++)for(int px=xmin;px<=xmax;px++){
                const double u=((px+.5-x[0])*(y[2]-y[0])-(py+.5-y[0])*(x[2]-x[0]))/d,
                    v=((x[1]-x[0])*(py+.5-y[0])-(y[1]-y[0])*(px+.5-x[0]))/d;
                if(u<0||v<0||u+v>1)continue;
                const double zz=z[0]+u*(z[1]-z[0])+v*(z[2]-z[0]);
                auto& sample=out[std::size_t(py)*width+std::size_t(px)];
                sample=std::max(sample,zz);
            }
        }
        return out;
    };
    const auto skinDepth=depth(a->parts[0]),eyeDepth=depth(a->parts[2]);
    std::array<unsigned,2> visible{};
    for(unsigned side=0;side<2;side++){
        int minx=width,maxx=-1,miny=height,maxy=-1;
        for(int y=0;y<height;y++)for(int x=int(side)*width/2;x<int(side+1)*width/2;x++){
            const auto i=std::size_t(y)*width+std::size_t(x);
            if(!std::isfinite(eyeDepth[i])||eyeDepth[i]<=skinDepth[i]+1e-5)continue;
            ++visible[side];
            minx=std::min(minx,x);maxx=std::max(maxx,x);miny=std::min(miny,y);maxy=std::max(maxy,y);
        }
        const int dx=maxx-minx+1,dy=maxy-miny+1;
        // Preserve a balanced, visible, narrower aperture in both LOD
        // tiers. The earlier round-eyed geometry had areas over 7,200
        // samples and heights 75–85; the new shape must avoid both
        // that wide-open look and accidentally hiding the eyes.
        assert(visible[side]>=5600&&visible[side]<=6600);
        assert(dx>=121&&dx<=130&&dy>=61&&dy<=71);
        std::cout<<"Eye "<<side<<" frontal aperture "<<visible[side]<<" samples, "<<dx<<" x "<<dy<<" grid cells\n";
    }
    assert(std::abs(int(visible[0])-int(visible[1]))<250);
    std::ifstream in(argv[1],std::ios::binary|std::ios::ate);
    if(!in){std::cerr<<"Unable to open head asset for corruption tests\n";return 1;}
    const auto size=in.tellg();
    if(size<12||size>std::streamoff(hh::maxBytes)){
        std::cerr<<"Head asset size out of bounds\n";return 1;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))){
        std::cerr<<"Unable to read complete head asset\n";return 1;
    }
    const auto set32=[](auto& b,std::size_t offset,std::uint32_t x){
        for(unsigned j=0;j<4;j++)b[offset+j]=std::uint8_t(x>>(8*j));
    };
    const auto sign=[&](auto& b){set32(b,4,groundChecksum(b.data()+8,b.size()-8));};
    auto bad=bytes;bad[0]='Z';assert(!hh::decode(bad));
    bad=bytes;bad.back()^=1;assert(!hh::decode(bad));
    bad=bytes;bad.pop_back();sign(bad);assert(!hh::decode(bad));
    bad=bytes;bad.push_back(0);sign(bad);assert(!hh::decode(bad));
    bad=bytes;set32(bad,8,4);sign(bad);assert(!hh::decode(bad));
    bad=bytes;set32(bad,12,1);sign(bad);assert(!hh::decode(bad)); // wrong part order
    bad=bytes;set32(bad,16,0xffffffffu);sign(bad);assert(!hh::decode(bad)); // bounded count
    bad=bytes;set32(bad,24,0x7f800000u);sign(bad);assert(!hh::decode(bad)); // inf position
    bad=bytes;set32(bad,24,0x3f800000u);sign(bad);assert(!hh::decode(bad)); // out of envelope
    bad=bytes;set32(bad,24+12,0x7fc00000u);sign(bad);assert(!hh::decode(bad)); // NaN normal
    bad=bytes;bad[24+35]=0;sign(bad);assert(!hh::decode(bad)); // transparent vertex
    const auto offset=24+a->parts[0].vertices.size()*hh::vertexBytes;
    bad=bytes;bad[offset]=255;bad[offset+1]=255;sign(bad);assert(!hh::decode(bad));
    bad=bytes;bad[offset+2]=bad[offset];bad[offset+3]=bad[offset+1];sign(bad);assert(!hh::decode(bad));
    assert(!hh::load("/nonexistent/invalid-head.human"));
    std::cout<<"CC0 head asset: 3 bounded parts, exact expected counts, corruption/geometry/index/size checks PASS\n";
}
