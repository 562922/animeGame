#pragma once
#include "flora.hpp"
#include "leaf_cards.hpp"

namespace aincrad_render::flora {
// Planar UVs are chosen per authored face rather than per interpolated
// fragment normal. Encode the exact chart in the otherwise unused alpha
// of the opaque tree vertex; the SDL/legacy color paths ignore this tag.
// Values 64/128/192 identify XZ/ZY/XY, 255 means not an authored bark chart.
inline std::uint8_t barkChart(const Face& f){
    if(f.surface!=Surface::Bark||!f.smooth)return 255;
    bool xz=true,zy=true,xy=true;
    for(unsigned i=0;i<3;i++){
        const auto p=f.points[i];const auto uv=f.uv[i];
        xz=xz&&(uv[0]==p.x&&uv[1]==p.z);
        zy=zy&&(uv[0]==p.z&&uv[1]==p.y);
        xy=xy&&(uv[0]==p.x&&uv[1]==p.y);
    }
    if(xz)return 64;
    if(zy)return 128;
    if(xy)return 192;
    return 255;
}
// A second original broadleaf kit with smoothly tapered wood, uneven
// branch lengths, nested crown lobes and fine peripheral leaf geometry.
// LODs retain the same principal branch/crown positions and envelope.
inline constexpr std::size_t organicHighBudget=1800,organicLowBudget=480,organicFarBudget=240;

inline void smoothTube(std::vector<Face>& out,Point a,Point b,float ra,float rb,int sides,Rgb color,std::uint32_t seed){
    const auto d=b-a;const float length=std::sqrt(dot(d,d));if(length<.001f)return;
    const Point axis=d*(1.f/length),helper=std::abs(axis.y)<.93f?Point{0,1,0}:Point{0,0,1};
    const Point x=unit(cross(axis,helper)),z=cross(x,axis);
    const float slope=(rb-ra)/length;
    for(int i=0;i<sides;i++){
        const float u=2*pi*i/sides,v=2*pi*(i+1)/sides;
        const Point r=x*std::cos(u)+z*std::sin(u),s=x*std::cos(v)+z*std::sin(v);
        const Point nr=unit(r-axis*slope),ns=unit(s-axis*slope);
        const Point p=a+r*ra,q=a+s*ra,R=b+r*rb,S=b+s*rb;
        const Rgb c=tint(color,.94f+.10f*random(seed+unsigned(i)));
        // Use a local planar UV projection per face pair, consistent with
        // the material's existing dominant-axis relief convention.
        const auto n=unit(nr+ns);
        const auto uv=[&](Point k){
            if(std::abs(n.y)>=std::max(std::abs(n.x),std::abs(n.z)))return std::array<float,2>{k.x,k.z};
            if(std::abs(n.x)>=std::abs(n.z))return std::array<float,2>{k.z,k.y};
            return std::array<float,2>{k.x,k.y};
        };
        out.push_back({{p,q,S},c,Surface::Bark,true,true,{nr,ns,ns},{uv(p),uv(q),uv(S)}});
        out.push_back({{p,S,R},c,Surface::Bark,true,true,{nr,ns,nr},{uv(p),uv(S),uv(R)}});
    }
}

// One three-ring tapered tube replaces two independently oriented
// cylinders at an elbow. Parallel transport keeps the radial frame stable
// even when a segment crosses the legacy helper's vertical threshold.
// Endpoint A uses the original tube frame and slope so the root flare
// joins the upper trunk exactly. The bisector ring and its normals are
// shared by both segments: no overlapping collars or open wedge.
inline void connectedTube(std::vector<Face>& out,Point a,Point b,Point c,
                          float ra,float rb,float rc,unsigned sides,Rgb color,
                          std::uint32_t seedA,std::uint32_t seedB){
    const auto d0=b-a,d1=c-b;
    const float l0=std::sqrt(dot(d0,d0)),l1=std::sqrt(dot(d1,d1));
    if(l0<.001f||l1<.001f||sides<3||sides>10){
        smoothTube(out,a,b,ra,rb,int(sides),color,seedA);
        smoothTube(out,b,c,rb,rc,int(sides),color,seedB);return;
    }
    const Point n0=d0*(1.f/l0),n1=d1*(1.f/l1);
    // A pathological reversal has no well-defined bisector or transport.
    // The authored trunk/branch paths do not use it.
    if(dot(n0,n1)<-.95f){
        smoothTube(out,a,b,ra,rb,int(sides),color,seedA);
        smoothTube(out,b,c,rb,rc,int(sides),color,seedB);return;
    }
    const Point nm=unit(n0+n1);
    const Point helper=std::abs(n0.y)<.93f?Point{0,1,0}:Point{0,0,1};
    const Point x0=unit(cross(n0,helper));
    const auto transport=[](Point x,Point from,Point to){
        const auto v=cross(from,to);
        return unit(x+cross(v,x)+cross(v,cross(v,x))*(1.f/(1.f+dot(from,to))));
    };
    const Point xm=transport(x0,n0,nm),x1=transport(xm,nm,n1);
    const std::array<Point,3> center{a,b,c},axis{n0,nm,n1},x{x0,xm,x1};
    const std::array<float,3> radius{ra,rb,rc},slope{(rb-ra)/l0,(rc-ra)/(l0+l1),(rc-rb)/l1};
    std::array<std::array<Point,10>,3> points{},normals{};
    for(unsigned ring=0;ring<3;ring++){
        const auto z=cross(x[ring],axis[ring]);
        for(unsigned i=0;i<sides;i++){
            const float angle=2*pi*float(i)/sides;
            const Point r=x[ring]*std::cos(angle)+z*std::sin(angle);
            points[ring][i]=center[ring]+r*radius[ring];
            normals[ring][i]=unit(r-axis[ring]*slope[ring]);
        }
    }
    for(unsigned ring=0;ring<2;ring++)for(unsigned i=0;i<sides;i++){
        const unsigned j=(i+1)%sides;
        const auto p=points[ring][i],q=points[ring][j],r=points[ring+1][i],t=points[ring+1][j];
        const auto np=normals[ring][i],nq=normals[ring][j],nr=normals[ring+1][i],nt=normals[ring+1][j];
        const auto n=unit(np+nq+nr+nt);
        const auto uv=[&](Point k){
            if(std::abs(n.y)>=std::max(std::abs(n.x),std::abs(n.z)))return std::array<float,2>{k.x,k.z};
            if(std::abs(n.x)>=std::abs(n.z))return std::array<float,2>{k.z,k.y};
            return std::array<float,2>{k.x,k.y};
        };
        const Rgb tint0=tint(color,.94f+.10f*random((ring?seedB:seedA)+i));
        out.push_back({{p,q,t},tint0,Surface::Bark,true,true,{np,nq,nt},{uv(p),uv(q),uv(t)}});
        out.push_back({{p,t,r},tint0,Surface::Bark,true,true,{np,nt,nr},{uv(p),uv(t),uv(r)}});
    }
}

// A single connected root flare replaces the first trunk cylinder and
// five overlapping tubes. Twenty base/mid samples taper to the exact
// ten-sided next trunk ring, using 70 faces instead of 80. Only near,
// flat-field high trees use this geometry; lower tiers and compact shadow
// proxies retain their original profiles. Roots are visual, not collision.
inline constexpr unsigned rootFlareFaces=70;
inline void rootFlare(std::vector<Face>& out,Point bend,Point fork,Rgb bark,std::uint32_t seed){
    constexpr unsigned count=20,upper=10;
    const auto axis=unit(fork-bend);
    const Point helper=std::abs(axis.y)<.93f?Point{0,1,0}:Point{0,0,1};
    const Point x=unit(cross(axis,helper)),z=cross(x,axis);
    // Horizontal projection of the next trunk frame carries root azimuth
    // through the lean. Top vertices use the actual tilted ring, not an
    // independent approximation that can leave daylight at the join.
    const auto radial=[&](float a){return x*std::cos(a)+z*std::sin(a);};
    std::array<float,5> reach{},rise{};
    for(unsigned i=0;i<reach.size();i++){
        reach[i]=.60f+.19f*random(seed+17u*i+34);
        rise[i]=.105f+.07f*random(seed+29u*i+81);
    }
    std::array<Point,count> foot{},shoulder{},footN{},shoulderN{};
    std::array<Point,upper> top{},topN{};
    for(unsigned i=0;i<count;i++){
        const float a=2*pi*float(i)/count;
        const auto r=radial(a);
        const Point horizontal=unit({r.x,0,r.z});
        const unsigned root=i/4,phase=i%4;
        // Root peak, descending shoulder, inter-root groove, rising
        // shoulder: a continuous lobed buttress, not attached pipes.
        const float lobe=phase==0?1.f:phase==2?0.f:.34f;
        const float reach0=phase==3?reach[(root+1)%5]:reach[root];
        const float rise0=phase==3?rise[(root+1)%5]:rise[root];
        const float bottom=.31f+(reach0-.31f)*lobe;
        const float mid=.275f+.11f*lobe;
        const float midY=.30f-(.30f-rise0)*lobe;
        foot[i]=horizontal*bottom+Point{0,-.025f,0};
        shoulder[i]=bend*(midY/bend.y)+horizontal*mid;
    }
    const float topSlope=(.145f-.23f)/std::sqrt(dot(fork-bend,fork-bend));
    for(unsigned i=0;i<upper;i++){
        const auto r=radial(2*pi*float(i)/upper);
        top[i]=bend+r*.23f;topN[i]=unit(r-axis*topSlope);
    }
    // Area-aware ring tangent and longitudinal derivative. Orient outward
    // using the same convention as the connected upper wood.
    for(unsigned i=0;i<count;i++){
        const unsigned prev=(i+count-1)%count,next=(i+1)%count;
        const auto t= i%2==0?top[i/2]:(top[i/2]+top[(i/2+1)%upper])*.5f;
        footN[i]=unit(cross(shoulder[i]-foot[i],foot[next]-foot[prev]));
        shoulderN[i]=unit(cross(t-foot[i],shoulder[next]-shoulder[prev]));
    }
    const auto add=[&](Point a,Point b,Point c,Point na,Point nb,Point nc,unsigned sector,float tone){
        const auto normal=unit(na+nb+nc);
        const auto uv=[&](Point p){
            if(std::abs(normal.y)>=std::max(std::abs(normal.x),std::abs(normal.z)))return std::array<float,2>{p.x,p.z};
            if(std::abs(normal.x)>=std::abs(normal.z))return std::array<float,2>{p.z,p.y};
            return std::array<float,2>{p.x,p.y};
        };
        const float variation=.95f+.10f*random(seed+sector/2);
        out.push_back({{a,b,c},tint(bark,tone*variation),Surface::Bark,true,true,
            {na,nb,nc},{uv(a),uv(b),uv(c)}});
    };
    for(unsigned i=0;i<count;i++){
        const unsigned j=(i+1)%count;
        add(foot[i],foot[j],shoulder[j],footN[i],footN[j],shoulderN[j],i,.90f);
        add(foot[i],shoulder[j],shoulder[i],footN[i],shoulderN[j],shoulderN[i],i,.94f);
    }
    for(unsigned i=0;i<upper;i++){
        const unsigned j=(i+1)%upper,a=2*i,b=a+1,c=2*j;
        add(shoulder[a],shoulder[b],top[i],shoulderN[a],shoulderN[b],topN[i],a,.98f);
        add(shoulder[b],top[j],top[i],shoulderN[b],topN[j],topN[i],b,1.f);
        add(shoulder[b],shoulder[c],top[j],shoulderN[b],shoulderN[c],topN[j],b,.98f);
    }
}

inline void organicLobe(std::vector<Face>& out,Point center,Point radius,Rgb base,std::uint32_t seed,int sides,int rings){
    const float phase=2*pi*random(seed+3);
    const auto sample=[&](int ring,int i){
        const float az=2*pi*float(i%sides)/sides,el=-pi*.5f+pi*ring/rings;
        const Point sphere{std::cos(el)*std::cos(az),std::sin(el),std::cos(el)*std::sin(az)};
        const float modulation=.08f*std::sin(3*az+phase)*std::cos(el)+.04f*std::cos(5*az-2*el+.7f*phase);
        const float jitter=ring==0||ring==rings?1.f:1.f+modulation+.045f*(random(seed+unsigned(ring*97+i%sides))-.5f);
        return CrownSample{center+Point{sphere.x*radius.x,sphere.y*radius.y,sphere.z*radius.z}*jitter,
            unit({sphere.x/radius.x,sphere.y/radius.y,sphere.z/radius.z}),{float(i)/sides,float(ring)/rings}};
    };
    const auto face=[&](const CrownSample& a,const CrownSample& b,const CrownSample& c,Rgb col){
        out.push_back({{a.p,b.p,c.p},col,Surface::Canopy,true,true,{a.n,b.n,c.n},{a.uv,b.uv,c.uv}});
    };
    for(int ring=0;ring<rings;ring++)for(int i=0;i<sides;i++){
        const auto a=sample(ring,i),b=sample(ring,i+1),c=sample(ring+1,i+1),d=sample(ring+1,i);
        const Rgb color=tint(base,.77f+.31f*float(ring)/rings+.07f*random(seed+unsigned(ring*sides+i)*13u));
        if(ring==0)face(a,c,d,color);
        else if(ring==rings-1)face(a,b,c,color);
        else{face(a,b,c,color);face(a,c,d,color);}
    }
}
// Immutable crown pigment, derived from the authored ellipsoid layout.
// Approximate the diffuse overhead sky blocked by neighbouring crowns.
// Shade a whole lobe and its leaf fringe/cards consistently, without
// per-fragment work or a false baked direct-light shadow.
struct CrownRegion {
    Point center{},radius{};
    std::size_t first{},last{},cardFirst{},cardLast{};
    bool major{};
};
inline float crownSkyLoss(const CrownRegion& a,const CrownRegion& b){
    constexpr float maxLoss=.80f;
    const Point d=b.center-a.center;
    const float horizontal=(d.x*d.x)/((a.radius.x+b.radius.x)*(a.radius.x+b.radius.x))+
        (d.z*d.z)/((a.radius.z+b.radius.z)*(a.radius.z+b.radius.z));
    const float overlap=std::clamp(1.f-.70f*horizontal,0.f,1.f);
    const float elevation=(d.y+.12f*b.radius.y)/(a.radius.y+b.radius.y);
    const float vertical=std::clamp(elevation,0.f,1.f);
    // Distant crowns subtend less of the hemisphere. Neighbouring
    // elevated foliage has more influence than a lateral or lower lobe.
    const float distance=1.f/(1.f+.32f*elevation*elevation);
    return maxLoss*overlap*vertical*distance;
}
inline Rgb crownDepthColor(Rgb c,float loss){
    const float shade=std::clamp(loss,0.f,.48f);
    const std::array<float,3> multipliers{1.f-.72f*shade,1.f-.61f*shade,1.f-.28f*shade};
    for(unsigned k=0;k<3;++k)c[k]=std::uint8_t(std::lround(float(c[k])*multipliers[k]));
    return c;
}
inline void bakeCrownDepth(std::vector<Face>& mesh,std::vector<Face>* cards,
                           const std::vector<CrownRegion>& regions){
    for(std::size_t i=0;i<regions.size();++i){
        const auto& a=regions[i];
        float sky=1.f;
        for(std::size_t j=0;j<regions.size();++j)if(j!=i&&regions[j].major)
            sky*=1.f-crownSkyLoss(a,regions[j]);
        const float loss=std::min(.48f,1.f-sky);
        for(std::size_t k=a.first;k<a.last;++k)mesh[k].color=crownDepthColor(mesh[k].color,loss);
        if(cards)for(std::size_t k=a.cardFirst;k<a.cardLast;++k)
            (*cards)[k].color=crownDepthColor((*cards)[k].color,loss);
    }
}
inline std::vector<Face> organicBroadleaf(std::uint32_t seed,Detail detail,std::vector<Face>* cards=nullptr,bool airy=false,bool naturalRoots=true,bool connectedBranches=true,bool bakedCrownDepth=true){
    const bool high=detail==Detail::High,far=detail==Detail::Distant;
    const bool porous=airy&&cards&&!far;
    std::vector<Face> out;out.reserve(high?organicHighBudget:far?organicFarBudget:organicLowBudget);
    const float height=.88f+.25f*random(seed+1),spread=.84f+.32f*random(seed+2);
    const float turn=2*pi*random(seed+4),lean=.29f+.32f*random(seed+7);
    const Point leanDir{std::cos(turn),0,std::sin(turn)};
    const Point bend=leanDir*(lean*.46f)+Point{0,1.45f*height,0};
    const Point fork=leanDir*lean+Point{0,2.86f*height,0};
    const Point tip=fork+leanDir*.20f+Point{0,1.12f*height,0};
    const Rgb bark=tint({93,70,46},.89f+.18f*random(seed+8));
    const Rgb leaf=tint({71,112,49},.90f+.22f*random(seed+9));
    const int trunkSides=high?10:far?5:6,branchSides=high?6:far?3:4;
    if(high&&naturalRoots)rootFlare(out,bend,fork,bark,seed+20);
    else smoothTube(out,{0,0,0},bend,.33f,.23f,trunkSides,bark,seed+20);
    if(high&&connectedBranches)connectedTube(out,bend,fork,tip,.23f,.145f,.046f,trunkSides,bark,seed+21,seed+22);
    else{smoothTube(out,bend,fork,.23f,.145f,trunkSides,bark,seed+21);
        smoothTube(out,fork,tip,.145f,.046f,trunkSides,bark,seed+22);}
    if(high&&!naturalRoots)for(unsigned i=0;i<5;i++){
        const float a=turn+2*pi*i/5.f+.20f*(random(seed+i+36)-.5f);
        const Point root{.50f*std::cos(a),.012f,.50f*std::sin(a)};
        smoothTube(out,root,bend*.42f,.105f,.18f,6,bark,seed+i*19+45);
    }
    const int sides=high?9:far?5:7,rings=high?4:3;
    std::vector<CrownRegion> regions;if(bakedCrownDepth)regions.reserve(high?18u:far?6u:12u);
    // Only the six principal lobes obstruct sky, since those are shared
    // by all LODs and by solid/airy crowns. Secondary lobes receive the
    // same field but do not darken high tiers merely for having detail.
    const auto startRegion=[&](Point p,Point r,bool major){return CrownRegion{p,r,out.size(),0,cards?cards->size():0,0,major};};
    const auto finishRegion=[&](CrownRegion region){
        if(bakedCrownDepth){region.last=out.size();region.cardLast=cards?cards->size():0;regions.push_back(region);}
    };
    const auto clusterMain=[&](Point p,Point r,Rgb c,std::uint32_t h){
        const auto region=startRegion(p,r,true);
        // The photo-only variant uses a smaller interior scaffold and
        // additional offset leaf sprays in the inner/outer crown shell.
        organicLobe(out,p,porous?r*(high?.62f:.80f):r,c,h,porous&&!high?5:sides,porous&&high?3:rings);
        if(high&&!porous)fringe(out,p,r,c,h+481,9);
        if(cards&&!far)leaf_cards::cluster(*cards,p,r,c,h+991,
            porous?(high?18u:8u):(high?leaf_cards::highSprays:leaf_cards::lowSprays),porous);
        finishRegion(region);
    };
    const auto clusterSmall=[&](Point p,Point r,Rgb c,std::uint32_t h){
        if(far)return;
        const auto region=startRegion(p,r,false);
        organicLobe(out,p,porous?r*(high?.57f:.77f):r,c,h,high?7:porous?5:6,high&&!porous?4:3);
        if(high&&!porous)fringe(out,p,r,c,h+781,5);
        if(cards&&(high||porous))leaf_cards::cluster(*cards,p,r,c,h+971,porous?(high?8u:3u):leaf_cards::smallSprays,porous);
        finishRegion(region);
    };
    // A principal elevated crown; small offset lobes create irregular
    // leaf edges rather than one geometric sphere.
    const Point central=tip+Point{0,.52f*height,0},centralRadius{1.10f*spread,1.04f*height,1.02f*spread};
    clusterMain(central,centralRadius,leaf,seed+113);
    for(unsigned i=0;i<(high?2u:far?0u:1u);i++){
        const float a=turn+pi*(i+.20f),r=.74f*spread;
        const Point p=central+Point{std::cos(a)*r,.35f*height,std::sin(a)*r};
        clusterSmall(p,{.63f*spread,.68f*height,.65f*spread},tint(leaf,1.06f),seed+171+i*67);
    }
    for(unsigned i=0;i<5;i++){
        const auto h=seed+i*197u+311;
        const float a=turn+2*pi*i/5.f+.35f*(random(h+1)-.5f);
        const Point dir{std::cos(a),0,std::sin(a)},side{-dir.z,0,dir.x};
        const float reach=(1.40f+.66f*random(h+2))*spread;
        const Point begin=bend+Point{0,(.22f+.18f*i)*height,0};
        const Point elbow=begin+dir*(reach*.56f)+Point{0,.88f*height,0};
        const Point end=fork+dir*reach+Point{0,(.11f+.82f*random(h+3))*height,0};
        if(high&&connectedBranches)connectedTube(out,begin,elbow,end,.115f,.079f,.032f,branchSides,bark,h+11,h+12);
        else{smoothTube(out,begin,elbow,.115f,.079f,branchSides,bark,h+11);
            smoothTube(out,elbow,end,.079f,.032f,branchSides,bark,h+12);}
        const Rgb c=tint(leaf,.86f+.27f*random(h+4));
        const Point center=end+dir*.10f+Point{0,.30f*height,0};
        const Point radius{(.91f+.22f*random(h+5))*spread,(.78f+.17f*random(h+6))*height,(.92f+.15f*random(h+7))*spread};
        clusterMain(center,radius,c,h+15);
        for(unsigned j=0;j<(high?2u:far?0u:1u);j++){
            const float s=high?(j?1.f:-1.f):0.f;
            const Point lobe=center+side*(s*.61f*spread)+dir*(.34f*spread)+Point{0,(.22f+.21f*random(h+30+j))*height,0};
            if(high)smoothTube(out,end,lobe,.035f,.014f,5,bark,h+30+j);
            clusterSmall(lobe,{(high?.52f+.12f*random(h+82+j):.80f)*spread,.58f*height,(high?.56f:.80f)*spread},tint(c,.96f+.10f*random(h+101+j)),h+60+j*13);
        }
    }
    if(bakedCrownDepth)bakeCrownDepth(out,cards,regions);
    return out;
}
} // namespace aincrad_render::flora
