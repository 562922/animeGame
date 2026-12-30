#pragma once
#include "flora.hpp"
#include "mesh.hpp"
#include "vegetation_lod.hpp"

namespace aincrad_render::leaf_cards {
// A procedural original compound-leaf spray. No source image or runtime
// download. Transparent texels carry a neutral green multiplier to avoid
// dark fringes when sampling the cutout's bilinear edge.
struct Image {int size{};std::vector<std::uint8_t> rgba;};
inline constexpr int textureSize=128;
inline constexpr unsigned highSprays=9,lowSprays=4,smallSprays=4;
inline Image spray(){
    using flora::random;
    Image image{textureSize,std::vector<std::uint8_t>(textureSize*textureSize*4)};
    struct Leaf{float x,y,dx,dy,len,width,light;};
    std::vector<Leaf> leaves;
    // Radiating irregular twig pairs, with pointed elliptical blades.
    for(unsigned branch=0;branch<7;branch++){
        const float a=flora::pi*(.13f+.27f*branch),dx=std::cos(a),dy=std::sin(a);
        for(unsigned i=0;i<5;i++){
            const unsigned seed=91+branch*173+i*71;
            const float distance=.12f+.075f*i;
            const float angle=a+(i%2?1.f:-1.f)*(.55f+.42f*random(seed));
            leaves.push_back({.5f+dx*distance,.5f+dy*distance,std::cos(angle),std::sin(angle),
                .105f+.052f*random(seed+1),.060f+.025f*random(seed+2),.66f+.31f*random(seed+3)});
        }
    }
    for(int y=0;y<textureSize;y++)for(int x=0;x<textureSize;x++){
        const float px=(x+.5f)/textureSize,py=(y+.5f)/textureSize;
        float alpha=0,light=.84f;
        for(const auto& l:leaves){
            const float sx=px-l.x,sy=py-l.y;
            const float along=(sx*l.dx+sy*l.dy)/l.len;
            const float across=(-sx*l.dy+sy*l.dx)/l.width;
            // Pointed ends with taper and fine tooth modulation.
            const float center=2*along-1;
            const float width=std::max(0.f,1-std::abs(center))*(.89f+.10f*std::cos(34*along));
            const float inside=std::min({along*5.f,(1-along)*5.f,width-std::abs(across)});
            const float opacity=std::clamp(.5f+inside*4.7f,0.f,1.f);
            if(opacity>alpha){
                alpha=opacity;
                const float vein=.15f*std::exp(-std::abs(across)*12.f);
                const float side=.10f*(across+.5f);
                const float minor=.045f*std::cos(38.f*along+7*std::abs(across));
                light=std::clamp(l.light+vein+side+minor,.35f,1.15f);
            }
        }
        const auto at=std::size_t(y*textureSize+x)*4;
        image.rgba[at]=std::uint8_t(std::min(255.f,light*255.f));
        image.rgba[at+1]=std::uint8_t(std::min(255.f,light*262.f));
        image.rgba[at+2]=std::uint8_t(std::min(255.f,light*223.f));
        image.rgba[at+3]=std::uint8_t(alpha*255.f);
    }
    return image;
}
inline std::size_t coverage(const Image& image){
    std::size_t count=0;for(std::size_t i=3;i<image.rgba.size();i+=4)if(image.rgba[i]>=128)++count;
    return count;
}
inline std::vector<Image> mipChain(){
    std::vector<Image> result{spray()};
    const auto baseCoverage=double(coverage(result.front()))/(textureSize*textureSize);
    // Downsample an unadjusted alpha chain so mip correction never compounds.
    Image raw=result.front();
    while(raw.size>1){
        const auto& prev=raw;Image next{prev.size/2,std::vector<std::uint8_t>(std::size_t(prev.size/2)*(prev.size/2)*4)};
        for(int y=0;y<next.size;y++)for(int x=0;x<next.size;x++){
            unsigned totalAlpha=0,weighted[3]{};
            for(int j=0;j<2;j++)for(int i=0;i<2;i++){
                const auto offset=std::size_t((2*y+j)*prev.size+2*x+i)*4;
                const unsigned a=prev.rgba[offset+3];totalAlpha+=a;
                for(unsigned k=0;k<3;k++)weighted[k]+=a*prev.rgba[offset+k];
            }
            const auto at=std::size_t(y*next.size+x)*4;
            for(unsigned k=0;k<3;k++)next.rgba[at+k]=std::uint8_t(totalAlpha?weighted[k]/totalAlpha:214);
            next.rgba[at+3]=std::uint8_t((totalAlpha+2)/4);
        }
        raw=next;
        // Find the alpha scale whose thresholded coverage most closely
        // matches the source. Keep very tiny mips unamplified: these cards
        // are removed before that projected size and should not turn solid.
        if(next.size>=4){
            std::array<unsigned,256> hist{};
            for(std::size_t i=3;i<next.rgba.size();i+=4)++hist[next.rgba[i]];
            unsigned count=0,threshold=128;double best=std::numeric_limits<double>::infinity();
            for(int t=255;t>=16;t--){
                count+=hist[std::size_t(t)];
                const double error=std::abs(double(count)/(next.size*next.size)-baseCoverage);
                if(error<best){best=error;threshold=unsigned(t);}
            }
            for(std::size_t i=3;i<next.rgba.size();i+=4)
                next.rgba[i]=std::uint8_t(std::min(255u,(128u*next.rgba[i]+threshold/2)/threshold));
        }
        result.push_back(std::move(next));
    }
    return result;
}
// Tangential sprays over a crown lobe. Their outward normal is adjusted
// upward in the shader for diffuse foliage rather than planar plastic.
inline void cluster(std::vector<flora::Face>& out,flora::Point center,flora::Point radius,flora::Rgb base,std::uint32_t seed,unsigned count){
    using namespace flora;
    for(unsigned i=0;i<count;i++){
        const auto h=seed+i*193u;
        const float angle=2*pi*(float(i)+.5f*random(h+1))/count;
        const float y=-.40f+1.28f*random(h+2),r=std::sqrt(1-y*y);
        const Point outward{r*std::cos(angle),y,r*std::sin(angle)};
        const Point p=center+Point{radius.x*outward.x,radius.y*outward.y,radius.z*outward.z}*(.97f+.16f*random(h+3));
        const Point normal=unit(outward+Point{0,.22f,0});
        const Point u=unit(cross(normal,Point{0,1,0})),v=unit(cross(u,normal));
        const float turn=(random(h+4)-.5f)*1.4f;
        const Point right=u*std::cos(turn)+v*std::sin(turn),up=v*std::cos(turn)-u*std::sin(turn);
        const float extent=(.58f+.25f*random(h+5))*std::max({radius.x,radius.y,radius.z});
        const auto a=p-right*extent-up*extent,b=p+right*extent-up*extent,c=p+right*extent+up*extent,d=p-right*extent+up*extent;
        const auto color=tint(base,1.01f+.23f*random(h+6));
        out.push_back({{a,b,c},color,Surface::Foliage,false,true,{normal,normal,normal},{{{0,0},{1,0},{1,1}}}});
        out.push_back({{a,c,d},color,Surface::Foliage,false,true,{normal,normal,normal},{{{0,0},{1,1},{0,1}}}});
    }
}
struct Object {Bounds bounds;std::array<DrawSpan,3> levels{};};
inline bool valid(const std::vector<Object>& objects,std::size_t size){
    std::size_t next=0;
    for(const auto& o:objects){
        bool any=false;
        for(const auto s:o.levels){
            if(s.first!=next||s.count>size-next||s.count%6)return false;
            next+=s.count;any|=s.count!=0;
        }
        if(any&&!o.bounds.valid())return false;
    }
    return next==size;
}
inline void spans(const std::vector<Object>& objects,const VegetationSelection& selection,const Frustum& frustum,bool culling,std::vector<DrawSpan>& out){
    out.clear();
    if(objects.size()>selection.tiers.size())return;
    for(std::size_t i=0;i<objects.size();i++){
        const auto& o=objects[i];const auto s=o.levels[tierIndex(selection.tiers[i])];
        if(!s.count||(culling&&!frustum.visible(o.bounds)))continue;
        if(!out.empty()&&out.back().first+out.back().count==s.first)out.back().count+=s.count;
        else out.push_back(s);
    }
}
} // namespace aincrad_render::leaf_cards
