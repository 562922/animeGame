#include "../client/dense_grass.hpp"
#include "../client/grass_pigment.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace aincrad_render;
using namespace dense_grass;
int main(int argc,char** argv){
    const auto high=tuft(true,false),low=tuft(false,false);
    assert(high.size()==highBlades*9&&low.size()==lowBlades*3);
    for(const auto& list:{high,low})for(std::size_t i=0;i<list.size();i+=3){
        const auto area=flora::cross(list[i+1]-list[i],list[i+2]-list[i]);
        assert(flora::dot(area,area)>1e-10f);
        for(std::size_t k=i;k<i+3;k++){
            const auto v=list[k];assert(v.y>=0&&v.y<=1&&std::hypot(v.x,v.z)<=localRadius);
        }
    }
    for(unsigned i=0;i<lowBlades;i++){
        const auto equal=[](Point a,Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
        assert(equal(low[i*3],high[i*9])&&equal(low[i*3+1],high[i*9+1])&&equal(low[i*3+2],high[i*9+8]));
    }
    const auto highLit=litTuft(true,false),lowLit=litTuft(false,false);
    const auto equal=[](Point a,Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
    assert(highLit.size()==high.size()&&lowLit.size()==low.size());
    for(unsigned tier=0;tier<2;tier++){
        const auto& lit=tier?highLit:lowLit;const auto& positions=tier?high:low;
        for(unsigned i=0;i<lit.size();i++){
            assert(equal(lit[i].p,positions[i]));
            assert(std::isfinite(flora::dot(lit[i].n,lit[i].n))&&std::abs(flora::dot(lit[i].n,lit[i].n)-1)<1e-5f);
            assert(lit[i].tint>=.91f&&lit[i].tint<=1.09f);
        }
    }
    for(unsigned i=0;i<highBlades;i++){
        const auto k=i*9;const auto side=flora::unit(high[k+1]-high[k]);
        for(unsigned j=0;j<9;j++)assert(std::abs(flora::dot(side,highLit[k+j].n))<1e-5f);
        assert(equal(highLit[k].n,highLit[k+1].n)&&equal(highLit[k+2].n,highLit[k+5].n)&&equal(highLit[k+5].n,highLit[k+7].n));
        assert(flora::dot(highLit[k].n,highLit[k+8].n)<.999f);
        if(i<lowBlades){
            assert(equal(lowLit[i*3].n,highLit[k].n)&&equal(lowLit[i*3+1].n,highLit[k+1].n)&&equal(lowLit[i*3+2].n,highLit[k+8].n));
            assert(lowLit[i*3].tint==highLit[k].tint&&lowLit[i*3+2].tint==highLit[k+8].tint);
        }
    }
    const auto curved=tuft(true,true),curvedAgain=tuft(true,true),curvedLow=tuft(false,true);
    const auto curvedLit=litTuft(true,true),curvedLowLit=litTuft(false,true);
    assert(curved.size()==high.size()&&curvedLow.size()==low.size()&&curvedLit.size()==highLit.size());
    for(std::size_t i=0;i<low.size();++i){
        assert(equal(curvedLow[i],low[i])&&equal(curvedLowLit[i].p,lowLit[i].p)&&
               equal(curvedLowLit[i].n,lowLit[i].n)&&curvedLowLit[i].tint==lowLit[i].tint);
    }
    for(std::size_t i=0;i<curved.size();i+=3){
        const auto area=flora::cross(curved[i+1]-curved[i],curved[i+2]-curved[i]);
        assert(flora::dot(area,area)>1e-10f);
        for(unsigned j=0;j<3;++j){
            const auto p=curved[i+j];const auto& v=curvedLit[i+j];
            assert(equal(p,curvedAgain[i+j])&&equal(p,v.p));
            assert(p.y>=0&&p.y<=1&&std::hypot(p.x,p.z)<=localRadius);
            assert(std::abs(flora::dot(v.n,v.n)-1.f)<1e-5f);
        }
    }
    for(unsigned i=0;i<highBlades;++i){
        const auto k=i*9;
        const auto center=[](Point a,Point b){return (a+b)*.5f;};
        const Point difference=center(curved[k],curved[k+1])-center(high[k],high[k+1]);
        assert(flora::dot(difference,difference)<1e-12f);
        const auto sqWidth=[](Point a,Point b){return flora::dot(a-b,a-b);};
        assert(sqWidth(curved[k],curved[k+1])<sqWidth(high[k],high[k+1]));
        assert(sqWidth(curved[k+2],curved[k+5])>sqWidth(curved[k],curved[k+1]));
        const auto side=flora::unit(curved[k+1]-curved[k]);
        for(unsigned j=0;j<9;++j)assert(std::abs(flora::dot(side,curvedLit[k+j].n))<1e-5f);
        assert(equal(curvedLit[k+2].n,curvedLit[k+5].n)&&equal(curvedLit[k+5].n,curvedLit[k+7].n));
        if(i<lowBlades)assert(equal(curved[k+8],high[k+8]));
        else assert(curved[k+8].y<high[k+8].y&&
            std::hypot(curved[k+8].x,curved[k+8].z)>std::hypot(high[k+8].x,high[k+8].z));
    }
    const auto fine=fineLitTuft(true,true,true),fineAgain=fineLitTuft(true,true,true),
        fineLow=fineLitTuft(false,true,true),fineOff=fineLitTuft(true,true,false),fineLegacy=fineLitTuft(true,false,true);
    const auto exact=[](const BladeVertex& a,const BladeVertex& b){
        return a.p.x==b.p.x&&a.p.y==b.p.y&&a.p.z==b.p.z&&a.n.x==b.n.x&&a.n.y==b.n.y&&a.n.z==b.n.z&&a.tint==b.tint;
    };
    assert(fine.size()==curvedLit.size()&&fine.size()==63&&fineLeaves==10&&fineLow.size()==curvedLowLit.size());
    for(unsigned i=0;i<fine.size();i++){
        assert(exact(fine[i],fineAgain[i])&&exact(fineOff[i],curvedLit[i])&&exact(fineLegacy[i],highLit[i]));
        if(i<lowBlades*9)assert(exact(fine[i],curvedLit[i]));
        const auto& v=fine[i];assert(v.p.y>=0.f&&v.p.y<=1.f&&std::hypot(v.p.x,v.p.z)<=localRadius);
        assert(std::abs(flora::dot(v.n,v.n)-1.f)<1e-5f&&v.tint>=.87f&&v.tint<=1.12f);
    }
    for(unsigned i=0;i<fineLow.size();i++)assert(exact(fineLow[i],curvedLowLit[i]));
    for(unsigned j=0;j<fineRibbons;j++){
        const auto old=(lowBlades+j)*9,newOffset=lowBlades*9+j*6;
        const Point center=(fine[newOffset+1].p+fine[newOffset+2].p)*.5f;
        const Point oldCenter=(curvedLit[old+2].p+curvedLit[old+5].p)*.5f;
        assert(flora::dot(center-oldCenter,center-oldCenter)<1e-12f);
        assert(equal(fine[newOffset+5].p,curvedLit[old+8].p));
        assert(std::hypot(fine[newOffset+1].p.x-fine[newOffset+2].p.x,fine[newOffset+1].p.z-fine[newOffset+2].p.z)<
            .8f*std::hypot(curvedLit[old+2].p.x-curvedLit[old+5].p.x,curvedLit[old+2].p.z-curvedLit[old+5].p.z));
        assert(exact(fine[newOffset+1],fine[newOffset+4])&&exact(fine[newOffset+2],fine[newOffset+3]));
    }
    for(unsigned j=0;j<fineWisps;j++){
        const auto k=lowBlades*9+fineRibbons*6+j*3;
        assert(fine[k].p.y==0.f&&fine[k+1].p.y==0.f&&fine[k+2].p.y>.72f);
        const auto width=fine[k+1].p-fine[k].p;
        assert(flora::dot(width,width)<=.0541f*.0541f);
        assert(equal(fine[k].n,fine[k+1].n)&&equal(fine[k].n,fine[k+2].n));
    }
    for(unsigned i=0;i<fine.size();i+=3){
        const auto area=flora::cross(fine[i+1].p-fine[i].p,fine[i+2].p-fine[i].p);
        assert(flora::dot(area,area)>1e-10f);
    }
    const auto spread=spreadLitTuft(true,true,true,true),spreadRepeat=spreadLitTuft(true,true,true,true);
    const auto spreadOff=spreadLitTuft(true,true,true,false),spreadLow=spreadLitTuft(false,true,true,true);
    const auto spreadLegacy=spreadLitTuft(true,false,true,true),spreadCurved=spreadLitTuft(true,true,false,true);
    assert(spreadLeaves==13&&spread.size()==fine.size()&&spread.size()==63);
    for(unsigned i=0;i<spread.size();i++){
        assert(exact(spread[i],spreadRepeat[i])&&exact(spreadOff[i],fine[i])&&exact(spreadLegacy[i],highLit[i])&&exact(spreadCurved[i],curvedLit[i]));
        if(i<lowBlades*9u)assert(exact(spread[i],fine[i]));
        const auto& v=spread[i];assert(v.p.y>=0.f&&v.p.y<=1.f&&std::hypot(v.p.x,v.p.z)<=localRadius);
        assert(std::abs(flora::dot(v.n,v.n)-1.f)<1e-5f&&v.tint>=.85f&&v.tint<=1.12f);
    }
    for(unsigned i=0;i<spreadLow.size();i++)assert(exact(spreadLow[i],fineLow[i]));
    for(unsigned i=lowBlades*9u;i<spread.size();i+=3u){
        const auto a=spread[i],b=spread[i+1],c=spread[i+2];
        const auto n=flora::cross(b.p-a.p,c.p-a.p);
        assert(a.p.y==0.f&&b.p.y==0.f&&c.p.y>.22f&&flora::dot(n,n)>1e-10f);
        assert(flora::dot(flora::unit(n),a.n)>.999f&&equal(a.n,b.n)&&equal(b.n,c.n));
    }
    const auto rootMean=[](const auto& mesh){
        double sum=0;unsigned roots=0;
        for(const auto& v:mesh)if(v.p.y==0.f){sum+=std::hypot(v.p.x,v.p.z);++roots;}
        return sum/roots;
    };
    assert(rootMean(spread)>rootMean(fine)*1.55);
    // Rasterize the union of projected triangles (not their sum) in
    // twelve oblique views. The spread design should fill the lower
    // canopy while preserving comparable whole-tuft coverage.
    const auto coverage=[](const auto& mesh,float az,float el){
        const float s=std::sin(az),c=std::cos(az),ce=std::cos(el),se=std::sin(el);
        struct P{float x,y;};const auto project=[&](Point p){return P{p.x*c-p.z*s,p.y*ce-(p.x*s+p.z*c)*se};};
        std::vector<P> vertices;for(const auto& v:mesh)vertices.push_back(project(v.p));
        const auto side=[](P a,P b,P c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
        unsigned covered=0,basal=0;constexpr unsigned N=192;
        for(unsigned y=0;y<N;y++)for(unsigned x=0;x<N;x++){
            const P p{(float(x)+.5f)/N*1.5f-.75f,(float(y)+.5f)/N*1.5f-.75f};
            for(unsigned j=0;j<vertices.size();j+=3){
                const auto a=side(vertices[j],vertices[j+1],p),b=side(vertices[j+1],vertices[j+2],p),d=side(vertices[j+2],vertices[j],p);
                if((a>=0&&b>=0&&d>=0)||(a<=0&&b<=0&&d<=0)){++covered;basal+=p.y<.25f;break;}
            }
        }
        return std::pair<unsigned,unsigned>{covered,basal};
    };
    unsigned oldOccupied=0,oldNearGround=0,newOccupied=0,newNearGround=0;
    for(float el:{.2f,.65f,1.1f})for(float az:{0.f,.75f,1.5f,2.3f}){
        const auto a=coverage(fine,az,el),b=coverage(spread,az,el);
        assert(b.first*100>a.first*80&&b.first*100<a.first*125);
        oldOccupied+=a.first;oldNearGround+=a.second;newOccupied+=b.first;newNearGround+=b.second;
    }
    assert(newOccupied*100>oldOccupied*93&&newNearGround*100>oldNearGround*125);
    std::cout<<"Spread High meadow: 13 leaves/21 triangles, root radius "<<rootMean(fine)<<" -> "<<rootMean(spread)
        <<"; projected union "<<oldOccupied<<"/"<<newOccupied<<"; basal "<<oldNearGround<<"/"<<newNearGround
        <<"; core, low and opt-out exact PASS\n";
    std::cout<<"Fine meadow High: ten distinct leaves, 21 triangles, exact core and low, narrow outer ribbon/tip and wisp bounds PASS\n";
    std::cout<<"Curved high blades: exact 21/4 triangle budget, low mesh/lighting parity, narrow roots, shared anchor/tips and conservative bounds PASS\n";
    // Pigment UV stream is independent from the old static geometry.
    // Validate every supported shape path and every shared corner in
    // each individual blade (not across independent blades).
    unsigned uvVertices=0,sharedUVs=0;
    for(bool detail:{false,true})for(bool curve:{false,true})for(bool fineMode:{false,true})for(bool spreadMode:{false,true}){
        const auto mesh=spreadLitTuft(detail,curve,fineMode,spreadMode);
        const auto uv=bladeUVs(detail,curve,fineMode,spreadMode);
        assert(uv.size()==mesh.size());
        std::vector<unsigned> strides;
        if(!detail)strides.assign(lowBlades,3);
        else if(!curve||!fineMode)strides.assign(highBlades,9);
        else {
            strides.assign(lowBlades,9);
            if(spreadMode)strides.insert(strides.end(),9,3);
            else {strides.insert(strides.end(),fineRibbons,6);strides.insert(strides.end(),fineWisps,3);}
        }
        unsigned offset=0;
        for(const auto stride:strides){
            bool root=false,tip=false;
            for(unsigned i=offset;i<offset+stride;i++){
                const auto q=uv[i];assert(std::isfinite(q[0])&&std::isfinite(q[1])&&q[0]>=0&&q[0]<=1&&q[1]>=0&&q[1]<=1);
                root|=q[1]==0.f;tip|=q[1]==1.f;
                if(mesh[i].p.y==0.f)assert(q[1]==0.f);
                for(unsigned j=offset;j<i;j++)if(equal(mesh[i].p,mesh[j].p)){assert(q==uv[j]);++sharedUVs;}
                ++uvVertices;
            }
            for(unsigned i=offset;i<offset+stride;i+=3){
                const auto a=uv[i],b=uv[i+1],c=uv[i+2];
                assert(std::abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))>1e-5f);
            }
            assert(root&&tip);offset+=stride;
        }
        assert(offset==mesh.size());
    }
    assert(uvVertices>500&&sharedUVs>100);
    unsigned packedCases=0,lowArray=0;
    for(bool detail:{false,true})for(bool curve:{false,true})for(bool fineMode:{false,true})for(bool spreadMode:{false,true}){
        const auto expanded=spreadLitTuft(detail,curve,fineMode,spreadMode);
        const auto compact=indexedTuft(expanded);
        if(detail){
            assert(compact&&exactTuft(expanded,*compact)&&compact->vertices.size()<expanded.size());
            auto bad=*compact;bad.indices[0]=std::uint16_t(bad.vertices.size());
            assert(!exactTuft(expanded,bad));
            ++packedCases;
        }else{assert(!compact);++lowArray;}
    }
    auto invalid=highLit;invalid[0].n.x=std::numeric_limits<float>::quiet_NaN();assert(!indexedTuft(invalid));
    invalid=highLit;invalid.pop_back();assert(!indexedTuft(invalid));
    // Signed zero and distinct tint are different complete attributes,
    // even when positions are identical.
    auto altered=fine;altered[3].p.y=-0.f;altered[4].tint+=.001f;
    const auto originalPacked=indexedTuft(fine),alteredPacked=indexedTuft(altered);
    assert(originalPacked&&alteredPacked&&exactTuft(altered,*alteredPacked)&&alteredPacked->vertices.size()>originalPacked->vertices.size());
    std::cout<<"Indexed tuft: "<<packedCases<<" exact High templates, "<<lowArray<<" no-saving Low controls; malformed/signed-zero/tint controls PASS\n";
    std::vector<std::uint8_t> pigmentRaw(grass_pigment::rgbBytes+12,128);
    std::copy(grass_pigment::magic.begin(),grass_pigment::magic.end(),pigmentRaw.begin());
    const auto rehash=[&](){
        const auto checksum=groundChecksum(pigmentRaw.data()+12,grass_pigment::rgbBytes);
        for(unsigned i=0;i<4;i++)pigmentRaw[8+i]=std::uint8_t(checksum>>(8*i));
    };
    rehash();assert(grass_pigment::decode(pigmentRaw));
    pigmentRaw.back()=0;assert(!grass_pigment::decode(pigmentRaw));rehash();assert(!grass_pigment::decode(pigmentRaw));
    pigmentRaw.back()=128;rehash();pigmentRaw[0]^=1;assert(!grass_pigment::decode(pigmentRaw));
    pigmentRaw[0]^=1;pigmentRaw.pop_back();assert(!grass_pigment::decode(pigmentRaw));
    assert(!grass_pigment::load("nonexistent-grass-pigment.pigment"));
    if(argc>1){
        const auto real=grass_pigment::load(argv[1]);assert(real&&real->rgb.size()==grass_pigment::rgbBytes);
        const auto range=std::minmax_element(real->rgb.begin(),real->rgb.end());
        assert(*range.second-*range.first>60);
        unsigned longitudinal=0,across=0;
        for(unsigned y=1;y<grass_pigment::height;y++)for(unsigned x=0;x<grass_pigment::width;x++){
            const auto j=(y*grass_pigment::width+x)*3u;
            longitudinal+=std::abs(int(real->rgb[j])-int(real->rgb[j-grass_pigment::width*3u]))>3;
            if(x>0)across+=std::abs(int(real->rgb[j])-int(real->rgb[j-3]))>3;
        }
        assert(longitudinal>100&&across>100);
        // Baked approximation changes only the existing scalar tint;
        // area-weighted ratio stays at one within every blade group.
        grass_pigment::Asset neutral{std::vector<std::uint8_t>(grass_pigment::rgbBytes,128)};
        assert(grass_pigment::scalarAt(neutral,0,0)==1.f&&grass_pigment::scalarAt(neutral,.51f,.73f)==1.f&&
            grass_pigment::scalarAt(neutral,1,1)==1.f);
        assert(grass_pigment::scalarAt(*real,-1.f,2.f)==grass_pigment::scalarAt(*real,0.f,1.f));
        unsigned tintChanged=0,tintUnchangedLow=0,sharedBaked=0,groups=0;
        float lowest=1.f,highest=1.f;double maxAverageError=0;
        for(bool detail:{false,true})for(bool curve:{false,true})for(bool fineMode:{false,true})for(bool spreadMode:{false,true}){
            const auto mesh=spreadLitTuft(detail,curve,fineMode,spreadMode);
            const auto baked=bakedPigmentTuft(detail,curve,fineMode,spreadMode,&*real);
            const auto bakedAgain=bakedPigmentTuft(detail,curve,fineMode,spreadMode,&*real);
            const auto neutralMesh=bakedPigmentTuft(detail,curve,fineMode,spreadMode,&neutral);
            const auto packedBaked=indexedTuft(baked);
            if(detail)assert(packedBaked&&exactTuft(baked,*packedBaked));
            else assert(!packedBaked);
            const auto missing=bakedPigmentTuft(detail,curve,fineMode,spreadMode,nullptr);
            assert(mesh.size()==baked.size()&&mesh.size()==neutralMesh.size()&&mesh.size()==missing.size());
            for(unsigned i=0;i<mesh.size();i++){
                assert(exact(mesh[i],neutralMesh[i])&&exact(mesh[i],missing[i])&&exact(baked[i],bakedAgain[i]));
                assert(equal(mesh[i].p,baked[i].p)&&equal(mesh[i].n,baked[i].n));
                if(!detail){assert(exact(mesh[i],baked[i]));++tintUnchangedLow;}
                else{
                    tintChanged+=mesh[i].tint!=baked[i].tint;
                    const float r=baked[i].tint/mesh[i].tint;
                    assert(std::isfinite(r)&&r>.74f&&r<1.39f);
                    lowest=std::min(lowest,r);highest=std::max(highest,r);
                }
            }
            if(!detail)continue;
            std::vector<unsigned> strides;
            if(!curve||!fineMode)strides.assign(highBlades,9);
            else{
                strides.assign(lowBlades,9);
                if(spreadMode)strides.insert(strides.end(),9,3);
                else{strides.insert(strides.end(),fineRibbons,6);strides.insert(strides.end(),fineWisps,3);}
            }
            unsigned start=0;
            for(unsigned stride:strides){
                double integral=0,areaSum=0;
                for(unsigned k=start;k<start+stride;k+=3){
                    const auto n=flora::cross(mesh[k+1].p-mesh[k].p,mesh[k+2].p-mesh[k].p);
                    const double area=std::sqrt(double(flora::dot(n,n)));
                    integral+=area*(double(baked[k].tint/mesh[k].tint)+baked[k+1].tint/mesh[k+1].tint+
                        baked[k+2].tint/mesh[k+2].tint)/3.;
                    areaSum+=area;
                }
                const double error=std::abs(integral/areaSum-1.);
                maxAverageError=std::max(maxAverageError,error);assert(error<1e-6);++groups;
                for(unsigned i=start;i<start+stride;i++)for(unsigned j=start;j<i;j++)if(equal(mesh[i].p,mesh[j].p)){
                    assert(baked[i].tint==baked[j].tint);++sharedBaked;
                }
                start+=stride;
            }
            assert(start==mesh.size());
        }
        assert(tintChanged>350&&tintUnchangedLow==96&&groups>60&&sharedBaked==256&&lowest<.96f&&highest>1.06f);
        std::cout<<"Baked pigment: "<<tintChanged<<" relit vertices, "<<groups<<" normalized blades, "
            <<sharedBaked<<" shared corners, mean error "<<maxAverageError<<", multipliers "<<lowest<<"/"<<highest
            <<"; neutral/missing/Low exact PASS\n";
        std::cout<<"Grass pigment asset: "<<longitudinal<<" longitudinal and "<<across<<" transverse red variations; bounded RGB, no alpha PASS\n";
    }
    std::cout<<"Grass independent pigment UV: "<<uvVertices<<" vertices, "<<sharedUVs<<" identical shared corners, all 16 shape paths PASS\n";
    // Shader uses the same inverse-transpose as a scaled/rotated/sheared
    // surface, multiplied by width*height to avoid reciprocals.
    for(const auto& v:highLit)for(float w:{.2f,.48f})for(float h:{.12f,.5f})for(float a:{0.f,.9f,2.1f}){
        const float c=std::cos(a),s=std::sin(a),dx=.084f*std::sin(a)*v.p.y,dz=.044f*std::cos(a)*v.p.y;
        const Point r{c*v.n.x+s*v.n.z,v.n.y,-s*v.n.x+c*v.n.z};
        const Point reference=flora::unit({r.x/w,r.y/h-(r.x*dx+r.z*dz)/(w*h),r.z/w});
        const Point scaled=flora::unit({r.x*h,r.y*w-r.x*dx-r.z*dz,r.z*h});
        const Point delta=reference-scaled;assert(flora::dot(delta,delta)<1e-11f);
    }
    const auto field=makeField(),again=makeField(),occluded=makeField(true,true),uncolored=makeField(false,true);assert(validField(field)&&validField(again));
    const auto legacy=makeField(false);
    const auto coarseOccluded=makeField(true,true,false,false);
    assert(validField(legacy)&&legacy.instances.size()==field.instances.size());
    unsigned changed=0,vergeShortened=0;
    for(std::size_t i=0;i<field.instances.size();i++){
        const auto& a=field.instances[i];const auto& b=legacy.instances[i];
        assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.cs==b.cs&&a.sn==b.sn);
        assert(a.width<=b.width&&a.width>=b.width*.70f&&a.height>=b.height*.35f&&a.height<=b.height*1.08f);
        changed+=a.r!=b.r||a.g!=b.g||a.b!=b.b;
        if(std::abs(a.x)<4.8f&&std::abs(a.z)<20.f&&a.height<b.height)++vergeShortened;
    }
    assert(changed>field.instances.size()/2&&vergeShortened>80);
    for(std::size_t i=0;i<field.patches.size();i++){
        const auto& a=field.patches[i];const auto& b=legacy.patches[i];
        assert(a.first==b.first&&a.low==b.low&&a.high==b.high);
    }
    using namespace meadow_palette;
    unsigned roadChanged=0,roadWorn=0,minCompact=255,maxCompact=0;
    float roadArea=0.f;
    for(unsigned i=0;i+1<roadColumns.size();++i){
        const float a=roadColumns[i],b=roadColumns[i+1];assert(b>a);
        roadArea+=(b-a)*48.f;
    }
    assert(std::abs(roadArea-7.2f*48.f)<.001f);
    for(float x:roadColumns)for(int z=-24;z<=24;z+=4){
        const auto a=road(x,float(z)),b=road(x,float(z));
        assert(a.rgb==b.rgb&&a.compact==b.compact&&a.compact>=104&&a.compact<=216);
        if(std::abs(x)==3.6f||std::abs(z)==24)assert(a.rgb==roadBase&&a.compact==216);
        for(unsigned c=0;c<3;c++)assert(float(a.rgb[c])/roadBase[c]>=.70f&&float(a.rgb[c])/roadBase[c]<=1.27f);
        roadChanged+=a.rgb!=roadBase;roadWorn+=a.compact<170;
        minCompact=std::min(minCompact,unsigned(a.compact));maxCompact=std::max(maxCompact,unsigned(a.compact));
    }
    assert(roadChanged>50&&roadWorn>15&&minCompact<140&&maxCompact==216);
    std::cout<<"Original road wear: "<<roadChanged<<" changed vertices, "<<roadWorn<<" compacted, alpha "<<minCompact<<"-"<<maxCompact<<"\n";
    assert(validField(occluded)&&validField(uncolored)&&occluded.instances.size()==field.instances.size());
    unsigned skyChanges=0,minSky=255;double skySum=0;
    for(unsigned i=0;i<field.instances.size();++i){
        const auto& a=field.instances[i];auto b=occluded.instances[i];
        assert(b.a==interpolatedSky(b.x,b.z)&&b.a>=104&&uncolored.instances[i].a==255);
        skyChanges+=b.a<255;minSky=std::min(minSky,unsigned(b.a));skySum+=b.a;
        b.a=255;
        assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.cs==b.cs&&a.sn==b.sn&&a.width==b.width&&a.height==b.height&&a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a);
    }
    assert(skyChanges>field.instances.size()/6&&minSky<180);
    for(unsigned i=0;i<field.patches.size();++i){
        const auto& a=field.patches[i];const auto& b=occluded.patches[i];
        assert(a.first==b.first&&a.low==b.low&&a.high==b.high&&
               a.bounds.lo.x==b.bounds.lo.x&&a.bounds.lo.y==b.bounds.lo.y&&a.bounds.lo.z==b.bounds.lo.z&&
               a.bounds.hi.x==b.bounds.hi.x&&a.bounds.hi.y==b.bounds.hi.y&&a.bounds.hi.z==b.bounds.hi.z);
    }
    for(float sign:{-1.f,1.f})for(float x:columns)for(int z=-24;z<=24;z+=4)
        assert(interpolatedSky(sign*x,float(z))==sky(sign*x,float(z)));
    // Independent barycentric check on both sides of the actual (a,c)
    // mesh diagonal, including mirrored west columns and exact seams.
    for(float sign:{-1.f,1.f})for(unsigned i=0;i+1<columns.size();++i)
        for(int row=-24;row<24;row+=4){
            const float lo=std::min(sign*columns[i],sign*columns[i+1]),hi=std::max(sign*columns[i],sign*columns[i+1]);
            for(float f:{.15f,.43f,.81f})for(float g:{.11f,.43f,.87f}){
                const float a=sky(lo,float(row)),b=sky(hi,float(row)),c=sky(hi,float(row+4)),d=sky(lo,float(row+4));
                const float expected=f>=g?a+(b-a)*f+(c-b)*g:a+(c-d)*f+(d-a)*g;
                assert(std::abs(int(interpolatedSky(lo+(hi-lo)*f,float(row)+4.f*g,false))-int(std::round(expected)))<=1);
            }
        }
    // Eleven independent refined cells exactly match the shared coarse
    // boundary and cover their full old area. Compare every actual
    // triangle centroid and the instance stream, not just anchor samples.
    unsigned changedRoots=0,affectedTufts=0,exactTufts=0,rootSkyReduction=0;
    for(unsigned k=0;k<contactCells().size();k++){
        const auto& cell=contactCells()[k];const auto root=tree(k);
        assert(contactCell(cell.x0,cell.z0)==&cell);
        assert(cell.samples[8].p.x==root.x&&cell.samples[8].p.z==root.z);
        assert(contactSky(cell,root.x,root.z)==sky(root.x,root.z));
        const auto coarse=interpolatedSky(root.x,root.z,false);
        assert(coarse>cell.samples[8].sky);
        rootSkyReduction+=coarse-cell.samples[8].sky;
        changedRoots+=cell.samples[8].rgb!=ground(root.x,root.z);
        for(unsigned j=0;j<4;j++){
            const auto& a=cell.samples[j];
            assert(a.rgb==ground(a.p.x,a.p.z)&&a.sky==sky(a.p.x,a.p.z));
        }
        float area=0.f;
        for(const auto& f:contactFaces){
            const auto& a=cell.samples[f[0]];const auto& b=cell.samples[f[1]];const auto& c=cell.samples[f[2]];
            const float doubleArea=cross2(a.p,b.p,c.p);
            assert(doubleArea>0.f);
            area+=.5f*doubleArea;
            const float x=(a.p.x+b.p.x+c.p.x)/3.f,z=(a.p.z+b.p.z+c.p.z)/3.f;
            const auto expected=std::round((float(a.sky)+b.sky+c.sky)/3.f);
            assert(std::abs(int(interpolatedSky(x,z))-int(expected))<=1);
        }
        assert(std::abs(area-(cell.x1-cell.x0)*(cell.z1-cell.z0))<1e-4f);
        for(float t:{0.f,.13f,.31f,.66f,.89f,1.f}){
            for(const auto p:std::array<ContactPoint,4>{{
                    {landscape::mix(cell.x0,cell.x1,t),cell.z0},{cell.x1,landscape::mix(cell.z0,cell.z1,t)},
                    {landscape::mix(cell.x0,cell.x1,t),cell.z1},{cell.x0,landscape::mix(cell.z0,cell.z1,t)}}})
                assert(std::abs(int(contactSky(cell,p.x,p.z))-int(interpolatedSky(p.x,p.z,false)))<=1);
        }
    }
    assert(changedRoots==11&&rootSkyReduction>100);
    for(unsigned i=0;i<occluded.instances.size();i++){
        const auto& a=occluded.instances[i];const auto& b=coarseOccluded.instances[i];
        assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.width==b.width&&a.height==b.height&&a.r==b.r&&a.g==b.g&&a.b==b.b&&a.cs==b.cs&&a.sn==b.sn);
        const auto inside=std::find_if(contactCells().begin(),contactCells().end(),[&](const auto& cell){
            return a.x>cell.x0&&a.x<cell.x1&&a.z>cell.z0&&a.z<cell.z1;});
        if(inside==contactCells().end()){assert(a.a==b.a);++exactTufts;}
        else affectedTufts+=a.a!=b.a;
    }
    assert(affectedTufts>100&&exactTufts>9000);
    std::cout<<"Root contact: 11 local cells, root sky reduction sum "<<rootSkyReduction
        <<"; "<<affectedTufts<<" changed tuft alphas, "<<exactTufts<<" exact outside; triangle/edge parity PASS\n";
    for(float sign:{-1.f,1.f})for(float x:columns)for(float z:{-20.31f,-6.4f,3.1f,18.7f})
        assert(std::abs(int(interpolatedSky(sign*x-.0001f,z))-int(interpolatedSky(sign*x+.0001f,z)))<=1);
    for(int a=-24;a<=24;a++)assert(sky(3.6f,float(a))==255&&sky(-3.6f,float(a))==255&&
        sky(24.f,float(a))==255&&sky(-24.f,float(a))==255&&sky(float(a),24.f)==255&&sky(float(a),-24.f)==255);
    std::cout<<"Woodland sky factor: "<<skyChanges<<" changed of "<<field.instances.size()<<", minimum "<<minSky<<", mean "<<skySum/field.instances.size()<<"\n";
    for(int a=-24;a<=24;a++){
        assert(ground(float(a),24.f)==base&&ground(float(a),-24.f)==base);
        assert(ground(24.f,float(a))==base&&ground(-24.f,float(a))==base);
    }
    for(unsigned i=0;i<11;i++){
        const auto a=tree(i);assert(woodland(a.x,a.z)>.9f);
    }
    assert(verge(3.6f,0)==1.f&&verge(-3.6f,0)==1.f&&verge(6.f,0)==0.f);
    const auto moist=ground(8.f,8.f);assert(moist==ground(8.f,8.f));
    float area=0.f;for(unsigned i=0;i+1<columns.size();i++)area+=2.f*(columns[i+1]-columns[i])*48.f;
    assert(std::abs(area-(48.f-7.2f)*48.f)<.001f);

    assert(field.instances.size()==again.instances.size()&&field.instances.size()>patchCount*maxLow*2);
    std::vector<Point> finePositions,spreadPositions;finePositions.reserve(fine.size());for(const auto& v:fine)finePositions.push_back(v.p);
    spreadPositions.reserve(spread.size());for(const auto& v:spread)spreadPositions.push_back(v.p);
    for(const auto& patch:field.patches){
        for(std::size_t i=patch.first;i<patch.first+patch.high;i++){
            const auto& a=field.instances[i],&b=again.instances[i];
            assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.cs==b.cs&&a.sn==b.sn&&a.width==b.width&&a.height==b.height&&a.r==b.r&&a.g==b.g&&a.b==b.b);
            for(const auto& geometry:{high,curved,finePositions,spreadPositions})for(const auto v:geometry){
                const auto p=transformed(a,v);
                assert(p.x-windRadius>=patch.bounds.lo.x-.0001f&&p.x+windRadius<=patch.bounds.hi.x+.0001f);
                assert(p.z-windRadius>=patch.bounds.lo.z-.0001f&&p.z+windRadius<=patch.bounds.hi.z+.0001f);
                assert(p.y>=patch.bounds.lo.y&&p.y<=patch.bounds.hi.y+.0001f);
                assert(std::abs(p.x)-windRadius>=4.05f-.001f&&std::abs(p.x)+windRadius<=24.f);
                assert(std::abs(p.z)+windRadius<=24.f);
            }
        }
    }
    const auto seamless=makeField(true,true,true),seamlessAgain=makeField(true,true,true),
        legacySeamless=makeField(false,true,true),coarseSeamless=makeField(true,true,true,false);
    assert(validField(seamless)&&validField(seamlessAgain)&&validField(legacySeamless)&&validField(coarseSeamless));
    assert(seamless.instances.size()==occluded.instances.size());
    unsigned legacySeamRoots=0,newSeamRoots=0,shifted=0,seamContactChanged=0;
    const auto onSeam=[](const Instance& i){
        float distance=100.f;
        for(int k=1;k<6;++k)distance=std::min(distance,std::abs(std::abs(i.x)-(4.05f+3.2f*k)));
        for(int k=1;k<12;++k)distance=std::min(distance,std::abs(i.z-(-23.6f+3.92f*k)));
        return distance<.20f;
    };
    for(unsigned k=0;k<seamless.patches.size();++k){
        const auto& p=seamless.patches[k];const auto& old=occluded.patches[k];
        assert(p.first==old.first&&p.low==old.low&&p.high==old.high);
        const auto samePoint=[](CullPoint a,CullPoint b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
        assert(samePoint(p.lodBounds.lo,old.bounds.lo)&&samePoint(p.lodBounds.hi,old.bounds.hi));
        for(std::size_t i=p.first;i<p.first+p.high;++i){
            const auto& a=seamless.instances[i],&b=seamlessAgain.instances[i],&c=occluded.instances[i];
            const auto& legacy=legacySeamless.instances[i],&uncoloredOriginal=uncolored.instances[i];
            const auto sameInstance=[](const Instance& x,const Instance& y){
                return x.x==y.x&&x.y==y.y&&x.z==y.z&&x.cs==y.cs&&x.sn==y.sn&&x.width==y.width&&x.height==y.height&&
                    x.r==y.r&&x.g==y.g&&x.b==y.b&&x.a==y.a;
            };
            assert(sameInstance(a,b)&&sameInstance(legacy,uncoloredOriginal));
            auto coarse=coarseSeamless.instances[i];
            assert(coarse.a==interpolatedSky(a.x,a.z,false));
            seamContactChanged+=coarse.a!=a.a;
            coarse.a=a.a;assert(sameInstance(a,coarse));
            assert(a.cs==c.cs&&a.sn==c.sn&&a.y==c.y&&a.a==interpolatedSky(a.x,a.z));
            legacySeamRoots+=onSeam(c);newSeamRoots+=onSeam(a);
            shifted+=a.x!=c.x||a.z!=c.z;
            for(const auto& geometry:{high,curved,finePositions,spreadPositions})for(const auto v:geometry){
                const auto q=transformed(a,v);
                assert(q.x-windRadius>=p.bounds.lo.x-.0001f&&q.x+windRadius<=p.bounds.hi.x+.0001f);
                assert(q.z-windRadius>=p.bounds.lo.z-.0001f&&q.z+windRadius<=p.bounds.hi.z+.0001f);
                assert(q.y>=p.bounds.lo.y&&q.y<=p.bounds.hi.y+.0001f);
                assert(std::abs(q.x)-windRadius>=4.05f-.001f&&std::abs(q.x)+windRadius<=24.f);
                assert(std::abs(q.z)+windRadius<=24.f);
            }
        }
    }
    assert(seamContactChanged>100);
    std::cout<<"Seamless root contact: "<<seamContactChanged<<" alpha-only changes; exact anchors, dimensions and colors PASS\n";
    assert(legacySeamRoots==0&&newSeamRoots>seamless.instances.size()/10&&shifted==seamless.instances.size());
    std::cout<<"Seamless High meadow: "<<shifted<<" relocated roots, interior seam strip roots "<<legacySeamRoots<<" -> "<<newSeamRoots
        <<"; same anchor count/order/tier prefixes, safe boundary and conservative bounds PASS\n";
    struct Camera{CullPoint eye,right,up,forward;} cam{{0,3,-8},{1,0,0},{0,1,0},{0,0,1}};
    const Frustum fr(cam,960,600);
    Selection on,off;on.initialize(field.instances.size());off.initialize(field.instances.size());
    select(field,fr,cam.eye,600,true,on);select(field,fr,cam.eye,600,false,off);
    for(unsigned i=0;i<2;i++){assert(on.visible[i].size()<=off.visible[i].size());assert(off.visible[i].size()<=field.instances.size());}
    assert(on.previous==off.previous&&on.visible[0].size()+on.visible[1].size()>0);
    auto radial=seamless;unsigned tighter=0;
    for(auto& p:radial.patches){
        Bounds bound;
        for(std::size_t i=p.first;i<p.first+p.high;++i){
            const auto& a=radial.instances[i];
            const float r=localRadius*a.width+windRadius;
            bound.include({a.x-r,a.y,a.z-r});bound.include({a.x+r,a.y+a.height,a.z+r});
        }
        assert(p.bounds.lo.x>=bound.lo.x-.001f&&p.bounds.lo.z>=bound.lo.z-.001f&&
               p.bounds.hi.x<=bound.hi.x+.001f&&p.bounds.hi.z<=bound.hi.z+.001f);
        tighter+=p.bounds.hi.x-p.bounds.lo.x<bound.hi.x-bound.lo.x;
        p.bounds=bound;
    }
    assert(tighter>100);
    std::uint64_t tightSum=0,radialSum=0;
    Selection originalRoute,newRoute,oldCull,newCull,radialCull;
    for(float z:{-21.f,-11.f,-1.f,9.f,19.f})for(float x:{-13.f,0.f,13.f})for(int h:{480,600,1080}){
        const Camera view{{x,3.f,z},{1,0,0},{0,1,0},{0,0,1}};
        const Frustum frustum(view,960,h);
        select(occluded,frustum,view.eye,h,false,originalRoute);
        select(seamless,frustum,view.eye,h,false,newRoute);
        select(occluded,frustum,view.eye,h,true,oldCull);
        select(seamless,frustum,view.eye,h,true,newCull);
        select(radial,frustum,view.eye,h,true,radialCull);
        assert(originalRoute.previous==newRoute.previous&&oldCull.previous==newCull.previous);
        for(unsigned tier=0;tier<2;++tier){
            assert(originalRoute.visible[tier].size()==newRoute.visible[tier].size());
            assert(originalRoute.selected[tier].size()==newRoute.selected[tier].size());
            for(unsigned i=0;i<originalRoute.selected[tier].size();++i)
                assert(originalRoute.selected[tier][i].first==newRoute.selected[tier][i].first&&
                       originalRoute.selected[tier][i].count==newRoute.selected[tier][i].count);
            assert(oldCull.visible[tier].size()<=originalRoute.visible[tier].size());
            assert(newCull.visible[tier].size()<=newRoute.visible[tier].size());
            assert(newCull.visible[tier].size()<=radialCull.visible[tier].size());
            tightSum+=newCull.visible[tier].size();radialSum+=radialCull.visible[tier].size();
        }
    }
    std::cout<<"Seamless meadow LOD: 45 camera/preset combinations, exact nominal tiers/prefixes; "<<tighter<<" tighter patch boxes, radial/tight visible anchor sum "<<radialSum<<"/"<<tightSum<<" PASS\n";
    const auto scenic=makeField(true,true,true,true,true),scenicRepeat=makeField(true,true,true,true,true);
    assert(validField(scenic)&&validField(scenicRepeat));
    assert(scenic.patches.size()>patchCount+20&&scenic.patches.size()<=patchCount+scenicPatchLimit);
    const auto count=scenic.instances.size()-seamless.instances.size();
    assert(count>250&&count<=scenicPatchLimit*maxLow);
    assert(std::memcmp(scenic.instances.data(),seamless.instances.data(),seamless.instances.size()*sizeof(Instance))==0);
    assert(scenic.instances.size()==scenicRepeat.instances.size()&&
        std::memcmp(scenic.instances.data(),scenicRepeat.instances.data(),scenic.instances.size()*sizeof(Instance))==0);
    const auto eqBounds=[](const Bounds& a,const Bounds& b){
        return a.lo.x==b.lo.x&&a.lo.y==b.lo.y&&a.lo.z==b.lo.z&&a.hi.x==b.hi.x&&a.hi.y==b.hi.y&&a.hi.z==b.hi.z;
    };
    unsigned roots=0,tipVisible=0;
    for(std::size_t k=0;k<scenic.patches.size();++k){
        const auto& p=scenic.patches[k];const auto& q=scenicRepeat.patches[k];
        assert(p.first==q.first&&p.low==q.low&&p.high==q.high&&eqBounds(p.bounds,q.bounds)&&eqBounds(p.lodBounds,q.lodBounds));
        if(k<patchCount){const auto& old=seamless.patches[k];assert(!p.scenic&&eqBounds(p.bounds,old.bounds)&&eqBounds(p.lodBounds,old.lodBounds));continue;}
        assert(p.scenic&&p.low==p.high);
        for(std::size_t j=p.first;j<p.first+p.high;++j){
            const auto& i=scenic.instances[j];
            assert(std::max(std::abs(i.x),std::abs(i.z))>=26.f&&std::abs(i.x)>=5.5f);
            for(const auto vertex:low){
                const auto w=transformed(i,vertex);
                const auto g=landscape::ground(w.x,w.z);
                assert(std::max(std::abs(w.x),std::abs(w.z))-windRadius>24.f);
                assert(w.x-windRadius>=p.bounds.lo.x-.001f&&w.x+windRadius<=p.bounds.hi.x+.001f);
                assert(w.z-windRadius>=p.bounds.lo.z-.001f&&w.z+windRadius<=p.bounds.hi.z+.001f);
                assert(w.y>=p.bounds.lo.y&&w.y<=p.bounds.hi.y+.001f);
                if(vertex.y==0.f){assert(w.y<g);++roots;}else tipVisible+=w.y>g+.06f;
            }
        }
    }
    assert(roots==count*lowBlades*2&&tipVisible>count*lowBlades*9/10);
    Selection baseline,extended;
    unsigned seen=0;
    for(float z:{-17.f,0.f,17.f})for(float x:{-12.f,0.f,12.f})for(int h:{480,600,1080}){
        const Camera view{{x,3.f,z},{1,0,0},{0,1,0},{0,0,1}};
        const Frustum frustum(view,960,h);
        select(seamless,frustum,view.eye,h,true,baseline);
        select(scenic,frustum,view.eye,h,true,extended);
        assert(std::equal(baseline.previous.begin(),baseline.previous.end(),extended.previous.begin()));
        assert(extended.visible[1].size()==baseline.visible[1].size());
        assert(extended.visible[0].size()>=baseline.visible[0].size());
        for(unsigned t=0;t<2;t++)if(!baseline.visible[t].empty())
            assert(std::memcmp(baseline.visible[t].data(),extended.visible[t].data(),baseline.visible[t].size()*sizeof(Instance))==0);
        for(std::size_t k=patchCount;k<extended.previous.size();++k)assert(extended.previous[k]!=VegetationTier::High);
        seen+=extended.visible[0].size()-baseline.visible[0].size();
        const auto rev=extended.revision;select(scenic,frustum,view.eye,h,true,extended);assert(extended.revision==rev);
    }
    assert(seen>0);
    std::cout<<"Scenic tussocks: "<<scenic.patches.size()-patchCount<<" pockets, "<<count<<" anchors; "<<roots<<" buried roots, "<<tipVisible<<" visible tips, exact playable prefix, 27 camera/tier/cache checks PASS\n";
    const auto c=on.visible[0].capacity();const auto revisions=on.revision;select(field,fr,cam.eye,600,true,on);assert(on.visible[0].capacity()==c&&on.revision==revisions);
    std::cout<<"Dense grass shared silhouette, deterministic patch packing, wind bounds, exact blade-frame silhouette and LOD parity, meadow palette, legacy anchor parity and culling passed ("<<field.instances.size()<<" tufts)\n";
}
