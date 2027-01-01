#include "../client/dense_grass.hpp"
#include <cassert>
#include <iostream>
using namespace aincrad_render;
using namespace dense_grass;
int main(){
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
    std::cout<<"Fine meadow High: ten distinct leaves, 21 triangles, exact core and low, narrow outer ribbon/tip and wisp bounds PASS\n";
    std::cout<<"Curved high blades: exact 21/4 triangle budget, low mesh/lighting parity, narrow roots, shared anchor/tips and conservative bounds PASS\n";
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
                assert(std::abs(int(interpolatedSky(lo+(hi-lo)*f,float(row)+4.f*g))-int(std::round(expected)))<=1);
            }
        }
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
    std::vector<Point> finePositions;finePositions.reserve(fine.size());for(const auto& v:fine)finePositions.push_back(v.p);
    for(const auto& patch:field.patches){
        for(std::size_t i=patch.first;i<patch.first+patch.high;i++){
            const auto& a=field.instances[i],&b=again.instances[i];
            assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.cs==b.cs&&a.sn==b.sn&&a.width==b.width&&a.height==b.height&&a.r==b.r&&a.g==b.g&&a.b==b.b);
            for(const auto& geometry:{high,curved,finePositions})for(const auto v:geometry){
                const auto p=transformed(a,v);
                assert(p.x-windRadius>=patch.bounds.lo.x-.0001f&&p.x+windRadius<=patch.bounds.hi.x+.0001f);
                assert(p.z-windRadius>=patch.bounds.lo.z-.0001f&&p.z+windRadius<=patch.bounds.hi.z+.0001f);
                assert(p.y>=patch.bounds.lo.y&&p.y<=patch.bounds.hi.y+.0001f);
                assert(std::abs(p.x)-windRadius>=4.05f-.001f&&std::abs(p.x)+windRadius<=24.f);
                assert(std::abs(p.z)+windRadius<=24.f);
            }
        }
    }
    struct Camera{CullPoint eye,right,up,forward;} cam{{0,3,-8},{1,0,0},{0,1,0},{0,0,1}};
    const Frustum fr(cam,960,600);
    Selection on,off;on.initialize(field.instances.size());off.initialize(field.instances.size());
    select(field,fr,cam.eye,600,true,on);select(field,fr,cam.eye,600,false,off);
    for(unsigned i=0;i<2;i++){assert(on.visible[i].size()<=off.visible[i].size());assert(off.visible[i].size()<=field.instances.size());}
    assert(on.previous==off.previous&&on.visible[0].size()+on.visible[1].size()>0);
    const auto c=on.visible[0].capacity();const auto revisions=on.revision;select(field,fr,cam.eye,600,true,on);assert(on.visible[0].capacity()==c&&on.revision==revisions);
    std::cout<<"Dense grass shared silhouette, deterministic patch packing, wind bounds, exact blade-frame silhouette and LOD parity, meadow palette, legacy anchor parity and culling passed ("<<field.instances.size()<<" tufts)\n";
}
