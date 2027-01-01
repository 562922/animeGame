#pragma once
#include "flora.hpp"
#include "mesh.hpp"
#include "ground_asset.hpp"
#include "vegetation_lod.hpp"

namespace aincrad_render::leaf_cards {
// A procedural original compound-leaf spray. No source image or runtime
// download. Transparent texels carry a neutral green multiplier to avoid
// dark fringes when sampling the cutout's bilinear edge.
struct Image {int size{};std::vector<std::uint8_t> rgba;};
inline constexpr int textureSize=128,photoSize=256;
inline constexpr std::size_t photoBytes=std::size_t(photoSize)*photoSize*4;
inline constexpr std::array<std::uint8_t,8> photoMagic{'A','I','N','C','L','E','T','1'};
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
inline std::optional<Image> decodePhoto(const std::vector<std::uint8_t>& bytes){
    if(bytes.size()!=photoBytes+12||!std::equal(photoMagic.begin(),photoMagic.end(),bytes.begin()))return std::nullopt;
    const auto expected=std::uint32_t(bytes[8])|(std::uint32_t(bytes[9])<<8)|(std::uint32_t(bytes[10])<<16)|(std::uint32_t(bytes[11])<<24);
    if(groundChecksum(bytes.data()+12,photoBytes)!=expected)return std::nullopt;
    Image out{photoSize,{bytes.begin()+12,bytes.end()}};
    const double c=double(coverage(out))/(photoSize*photoSize);
    if(c<.18||c>.58)return std::nullopt;
    return out;
}
inline std::optional<Image> loadPhoto(const std::string& path){
    std::ifstream f(path,std::ios::binary);if(!f)return std::nullopt;
    std::vector<std::uint8_t> bytes(photoBytes+12);
    if(!f.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))||f.peek()!=std::char_traits<char>::eof()||f.bad())return std::nullopt;
    return decodePhoto(bytes);
}
// Fill only completely transparent RGB from its nearest retained color
// (4-connected multi-source BFS). Prevent pale halos in photo mips.
// Alpha and the alpha-weighted nonzero colors never change.
inline void dilateRgb(Image& image){
    const std::size_t pixels=std::size_t(image.size)*image.size;
    std::vector<unsigned char> seen(pixels);std::vector<std::size_t> queue;queue.reserve(pixels);
    for(std::size_t i=0;i<pixels;i++)if(image.rgba[i*4+3]){seen[i]=1;queue.push_back(i);}
    for(std::size_t head=0;head<queue.size();head++){
        const auto i=queue[head];const auto n=std::size_t(image.size);
        const auto copy=[&](std::size_t j){
            if(seen[j])return;
            seen[j]=1;queue.push_back(j);
            for(unsigned c=0;c<3;c++)image.rgba[j*4+c]=image.rgba[i*4+c];
        };
        if(i%n)copy(i-1);
        if(i%n+1<n)copy(i+1);
        if(i>=n)copy(i-n);
        if(i+n<pixels)copy(i+n);
    }
}
// Recompose the authorized local photo spray into four small rotated
// sprays at the original texture resolution. The shape, color and cutout
// come only from the existing asset; no downloaded or generated texture
// is required. Alpha-weighted filtering/over composition avoids dark
// transparent edges. This makes broadleaf scale finer without changing
// the number, bounds or projected area of the real foliage cards.
inline std::optional<Image> finePhotoSpray(const Image& source){
    if(source.size!=photoSize||source.rgba.size()!=photoBytes)return std::nullopt;
    const float sourceCoverage=float(coverage(source))/float(photoSize*photoSize);
    if(sourceCoverage<.18f||sourceCoverage>.58f)return std::nullopt;
    struct Placed{float x,y,scale,angle;};
    constexpr std::array<Placed,4> sprays{{
        {.282f,.251f,.505f,.52f},{.735f,.300f,.495f,-1.40f},
        {.248f,.742f,.490f,2.17f},{.719f,.716f,.505f,-2.68f}
    }};
    std::array<float,sprays.size()> co{},si{};
    for(unsigned i=0;i<sprays.size();i++){co[i]=std::cos(sprays[i].angle);si[i]=std::sin(sprays[i].angle);}
    const auto sample=[&](float x,float y){
        std::array<float,4> color{};
        const float tx=x*photoSize-.5f,ty=y*photoSize-.5f;
        if(tx<=-1.f||tx>=photoSize||ty<=-1.f||ty>=photoSize)return color;
        const int ix=int(std::floor(tx)),iy=int(std::floor(ty));
        const float fx=tx-ix,fy=ty-iy;
        for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
            const int xx=ix+dx,yy=iy+dy;
            if(xx<0||xx>=photoSize||yy<0||yy>=photoSize)continue;
            const auto i=std::size_t((yy*photoSize+xx)*4);
            const float w=(dx?fx:1.f-fx)*(dy?fy:1.f-fy)*source.rgba[i+3]/255.f;
            for(unsigned c=0;c<3;c++)color[c]+=source.rgba[i+c]*w;
            color[3]+=w;
        }
        return color;
    };
    Image dest{photoSize,std::vector<std::uint8_t>(photoBytes)};
    for(int y=0;y<photoSize;y++)for(int x=0;x<photoSize;x++){
        const float u=(x+.5f)/photoSize,v=(y+.5f)/photoSize;
        std::array<float,4> rgba{};
        for(unsigned j=0;j<sprays.size();j++){
            const auto p=sprays[j];const float dx=(u-p.x)/p.scale,dy=(v-p.y)/p.scale;
            const auto a=sample(.5f+co[j]*dx+si[j]*dy,.5f-si[j]*dx+co[j]*dy);
            for(unsigned c=0;c<4;c++)rgba[c]=a[c]+rgba[c]*(1.f-a[3]);
        }
        const auto i=std::size_t((y*photoSize+x)*4);
        if(rgba[3]>1e-6f)for(unsigned c=0;c<3;c++)
            dest.rgba[i+c]=std::uint8_t(std::clamp(std::round(rgba[c]/rgba[3]),0.f,255.f));
        dest.rgba[i+3]=std::uint8_t(std::clamp(std::round(rgba[3]*255.f),0.f,255.f));
    }
    const auto rawCoverage=float(coverage(dest))/float(photoSize*photoSize);
    if(std::abs(rawCoverage-sourceCoverage)>.06f)return std::nullopt;
    // Match the existing cutout occupancy as closely as possible while
    // retaining the finer silhouette. Clamp the allowed adjustment
    // so a malformed texture never creates solid transparent regions.
    std::array<unsigned,256> hist{};
    for(std::size_t i=3;i<dest.rgba.size();i+=4)++hist[dest.rgba[i]];
    unsigned count=0,threshold=128;float best=1.f;
    for(int t=255;t>=96;t--){
        count+=hist[unsigned(t)];
        if(t>160)continue;
        const float error=std::abs(float(count)/float(photoSize*photoSize)-sourceCoverage);
        if(error<best){best=error;threshold=unsigned(t);}
    }
    if(best>.015f)return std::nullopt;
    for(std::size_t i=3;i<dest.rgba.size();i+=4)
        dest.rgba[i]=std::uint8_t(std::min(255u,(128u*dest.rgba[i]+threshold/2)/threshold));
    dilateRgb(dest);
    return dest;
}
inline std::vector<Image> mipChain(Image source= spray(),bool photographic=false){
    if(source.size<=0||source.size>photoSize||(source.size&(source.size-1))||
        source.rgba.size()!=std::size_t(source.size)*source.size*4)return {};
    std::vector<Image> result{std::move(source)};
    const auto baseCoverage=double(coverage(result.front()))/(result.front().size*result.front().size);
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
        if(photographic)dilateRgb(next);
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
inline void cluster(std::vector<flora::Face>& out,flora::Point center,flora::Point radius,flora::Rgb base,std::uint32_t seed,unsigned count,bool porous=false){
    using namespace flora;
    for(unsigned i=0;i<count;i++){
        const auto h=seed+i*193u;
        const float angle=2*pi*(float(i)+.5f*random(h+1))/count;
        const float y=-.40f+1.28f*random(h+2),r=std::sqrt(1-y*y);
        const Point outward{r*std::cos(angle),y,r*std::sin(angle)};
        const float shell=porous?(i%3==0?.67f+.20f*random(h+3):.88f+.18f*random(h+3)):(.97f+.16f*random(h+3));
        const Point p=center+Point{radius.x*outward.x,radius.y*outward.y,radius.z*outward.z}*shell;
        const Point normal=unit(outward+Point{0,.22f,0});
        const Point u=unit(cross(normal,Point{0,1,0})),v=unit(cross(u,normal));
        const float turn=(random(h+4)-.5f)*1.4f;
        const Point right=u*std::cos(turn)+v*std::sin(turn),up=v*std::cos(turn)-u*std::sin(turn);
        const float extent=(porous?.60f+.27f*random(h+5):.58f+.25f*random(h+5))*std::max({radius.x,radius.y,radius.z});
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
