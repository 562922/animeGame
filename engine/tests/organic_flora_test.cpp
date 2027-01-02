#include "../client/tree_variation.hpp"
#include "../client/backdrop_woodland.hpp"
#include "../client/scenery.hpp"
#include <cassert>
#include <iostream>
#include <map>
#include <tuple>
using namespace aincrad_render;
using namespace aincrad_render::flora;
void check(const std::vector<Face>& mesh,std::size_t budget,bool high){
    assert(!mesh.empty()&&mesh.size()<=budget);
    unsigned bark=0,crown=0,leaves=0;float top=0;
    for(const auto& f:mesh){
        assert(f.smooth);
        const auto n=cross(f.points[1]-f.points[0],f.points[2]-f.points[0]);
        assert(dot(n,n)>1e-10f);
        for(unsigned i=0;i<3;i++){
            const auto p=f.points[i];
            assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            assert(std::abs(p.x)<5&&std::abs(p.z)<5&&p.y>-.20f&&p.y<7.6f);
            assert(std::abs(dot(f.normals[i],f.normals[i])-1.f)<.001f);
            for(float uv:f.uv[i])assert(std::isfinite(uv));
            top=std::max(top,p.y);
        }
        if(f.surface==Surface::Bark){
            assert(f.castsShadow);++bark;
            const auto chart=barkChart(f);assert(chart==64||chart==128||chart==192);
            for(unsigned i=0;i<3;i++){
                const auto p=f.points[i];const auto uv=f.uv[i];
                if(chart==64)assert(uv[0]==p.x&&uv[1]==p.z);
                else if(chart==128)assert(uv[0]==p.z&&uv[1]==p.y);
                else assert(uv[0]==p.x&&uv[1]==p.y);
            }
        }
        else if(f.surface==Surface::Canopy){assert(f.castsShadow);++crown;}
        else{assert(f.surface==Surface::Foliage&&!f.castsShadow);++leaves;}
    }
    assert(bark>0&&crown>0&&top>4.f);
    assert(high?leaves>100:leaves==0);
}
bool sameFace(const Face& a,const Face& b){
    if(a.color!=b.color||a.surface!=b.surface||a.castsShadow!=b.castsShadow||a.smooth!=b.smooth||a.uv!=b.uv)return false;
    for(unsigned k=0;k<3;k++){
        const auto d=a.points[k]-b.points[k],n=a.normals[k]-b.normals[k];
        if(dot(d,d)!=0.f||dot(n,n)!=0.f)return false;
    }
    return true;
}
void checkRoot(std::uint32_t seed){
    const float height=.88f+.25f*random(seed+1),turn=2*pi*random(seed+4),lean=.29f+.32f*random(seed+7);
    const Point dir{std::cos(turn),0,std::sin(turn)};
    const Point bend=dir*(lean*.46f)+Point{0,1.45f*height,0},fork=dir*lean+Point{0,2.86f*height,0};
    std::vector<Face> root,next;
    rootFlare(root,bend,fork,{93,70,46},seed+20);
    smoothTube(next,bend,fork,.23f,.145f,10,{93,70,46},seed+21);
    assert(root.size()==rootFlareFaces&&next.size()==20);
    using Key=std::tuple<int,int,int>;using Edge=std::pair<Key,Key>;
    const auto key=[](Point p){return Key{int(std::lround(p.x*100000)),int(std::lround(p.y*100000)),int(std::lround(p.z*100000))};};
    std::map<Edge,unsigned> edges;
    unsigned connected=0,rootTips=0;
    for(const auto& f:root){
        assert(f.surface==Surface::Bark&&f.smooth&&f.castsShadow);assert(barkChart(f)!=255);
        const auto area=cross(f.points[2]-f.points[0],f.points[1]-f.points[0]);
        assert(dot(area,area)>1e-10f&&dot(area,f.normals[0]+f.normals[1]+f.normals[2])>0.f);
        for(unsigned j=0;j<3;j++){
            const auto p=f.points[j],n=f.normals[j];
            assert(std::isfinite(dot(n,n))&&std::abs(dot(n,n)-1.f)<1e-4f);
            assert(p.y>=-.026f&&p.y<=bend.y+.2f);
            if(p.y<0&&std::hypot(p.x,p.z)>.59f)++rootTips;
            if(p.y>bend.y-.15f){
                bool match=false;
                for(const auto& g:next)for(unsigned k=0;k<3;k++){
                    const auto d=p-g.points[k],dn=n-g.normals[k];
                    match|=dot(d,d)<1e-10f&&dot(dn,dn)<1e-10f;
                }
                assert(match);++connected;
            }
            auto a=key(p),b=key(f.points[(j+1)%3]);if(b<a)std::swap(a,b);++edges[{a,b}];
        }
    }
    unsigned boundary=0;
    for(const auto& e:edges){assert(e.second==1||e.second==2);boundary+=e.second==1;}
    assert(boundary==30&&connected==40&&rootTips>0);
}
// Every connected tube has three rings, two open ends, and a shared
// interior ring. Both incident faces must carry identical vertex normals.
void checkConnected(Point a,Point b,Point c,float ra,float rb,float rc,unsigned sides,std::uint32_t seed){
    std::vector<Face> faces,legacy;
    connectedTube(faces,a,b,c,ra,rb,rc,sides,{93,70,46},seed,seed+1);
    smoothTube(legacy,a,b,ra,rb,int(sides),{93,70,46},seed);
    assert(faces.size()==4*sides&&legacy.size()==2*sides);
    using Key=std::tuple<int,int,int>;using Edge=std::pair<Key,Key>;
    const auto key=[](Point p){return Key{int(std::lround(p.x*100000)),int(std::lround(p.y*100000)),int(std::lround(p.z*100000))};};
    std::map<Edge,unsigned> edges;std::map<Key,Point> vertexNormals;
    for(unsigned i=0;i<faces.size();i++){
        const auto& f=faces[i];const auto area=cross(f.points[2]-f.points[0],f.points[1]-f.points[0]);
        assert(dot(area,area)>1e-10f&&dot(area,f.normals[0]+f.normals[1]+f.normals[2])>0.f);
        assert(f.surface==Surface::Bark&&f.smooth&&f.castsShadow&&barkChart(f)!=255);
        for(unsigned j=0;j<3;j++){
            const auto n=f.normals[j];assert(std::abs(dot(n,n)-1.f)<1e-4f);
            auto k=key(f.points[j]),q=key(f.points[(j+1)%3]);const auto old=vertexNormals.emplace(k,n);
            if(!old.second){const auto d=n-old.first->second;assert(dot(d,d)==0.f);}
            if(q<k)std::swap(q,k);
            ++edges[{k,q}];
            // First ring positions and normals equal the old first tube.
            if(i<2*sides&&(j==0||(i%2==0&&j==1))){
                const auto d=f.points[j]-legacy[i].points[j],dn=n-legacy[i].normals[j];
                assert(dot(d,d)<1e-10f&&dot(dn,dn)<1e-10f);
            }
        }
    }
    unsigned boundary=0;for(const auto& e:edges){assert(e.second==1||e.second==2);boundary+=e.second==1;}
    assert(boundary==2*sides&&vertexNormals.size()==3*sides);
}
void checkBranches(std::uint32_t seed){
    const float height=.88f+.25f*random(seed+1),spread=.84f+.32f*random(seed+2);
    const float turn=2*pi*random(seed+4),lean=.29f+.32f*random(seed+7);
    const Point dir{std::cos(turn),0,std::sin(turn)};
    const Point bend=dir*(lean*.46f)+Point{0,1.45f*height,0},fork=dir*lean+Point{0,2.86f*height,0};
    const Point tip=fork+dir*.20f+Point{0,1.12f*height,0};
    checkConnected(bend,fork,tip,.23f,.145f,.046f,10,seed+21);
    for(unsigned i=0;i<5;i++){
        const auto h=seed+i*197u+311;
        const float a=turn+2*pi*i/5.f+.35f*(random(h+1)-.5f);
        const Point d{std::cos(a),0,std::sin(a)};
        const float reach=(1.40f+.66f*random(h+2))*spread;
        const Point begin=bend+Point{0,(.22f+.18f*i)*height,0};
        const Point elbow=begin+d*(reach*.56f)+Point{0,.88f*height,0};
        const Point end=fork+d*reach+Point{0,(.11f+.82f*random(h+3))*height,0};
        checkConnected(begin,elbow,end,.115f,.079f,.032f,6,h+11);
    }
}
void checkTreeForms(){
    unsigned roots=0,warped=0,faces=0,charts=0,tangentChecks=0;
    std::array<unsigned,3> families{};
    float minRatio=10.f,maxRatio=0.f,maxError=0.f;
    for(unsigned i=0;i<29;++i){
        const auto seed=i<11?100u+i*63u:600u+(i-11)*37u;
        const auto form=treeForm(seed);
        assert(form.family<3);++families[form.family];
        for(const auto detail:{Detail::Distant,Detail::Low,Detail::High})for(bool airy:{false,true}){
            std::vector<Face> cards;
            const auto original=organicBroadleaf(seed,detail,&cards,airy);
            auto mesh=original,shapedCards=cards;shapeTreeFaces(mesh,form);shapeTreeFaces(shapedCards,form);
            const auto verify=[&](const std::vector<Face>& before,const std::vector<Face>& after){
                assert(before.size()==after.size());
                for(unsigned j=0;j<before.size();++j){
                    const auto& a=before[j];const auto& b=after[j];
                    assert(a.color==b.color&&a.castsShadow==b.castsShadow&&a.surface==b.surface&&a.smooth==b.smooth);
                    const auto n=cross(a.points[2]-a.points[0],a.points[1]-a.points[0]);
                    const auto m=cross(b.points[2]-b.points[0],b.points[1]-b.points[0]);
                    assert(dot(n,m)>0.f&&dot(m,m)>1e-12f);
                    const float ratio=std::sqrt(dot(m,m)/dot(n,n));
                    minRatio=std::min(minRatio,ratio);maxRatio=std::max(maxRatio,ratio);
                    const auto chart=barkChart(a);
                    if(a.surface==Surface::Bark){assert(chart!=255&&barkChart(b)==chart);++charts;}
                    else assert(a.uv==b.uv);
                    for(unsigned k=0;k<3;++k){
                        const auto p=a.points[k],q=b.points[k],r=b.normals[k];
                        assert(std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z));
                        assert(std::abs(q.x)<7.f&&std::abs(q.z)<7.f&&q.y>-.21f&&q.y<9.5f);
                        assert(std::abs(dot(r,r)-1.f)<.001f);
                        const auto d=q-p;
                        if(p.y<=formCollar){
                            assert(dot(d,d)==0.f&&a.uv[k]==b.uv[k]);
                            const auto dn=r-a.normals[k];assert(dot(dn,dn)==0.f);++roots;
                        }else{if(dot(d,d)>1e-12f)++warped;}
                    }
                    ++faces;
                }
            };
            verify(original,mesh);verify(cards,shapedCards);
        }
        // Independently finite-difference two tangents of the nonlinear
        // position field; its inverse-transpose normal must remain
        // perpendicular. Check below, across and above the collar ramp.
        for(float y:{0.f,.85f,1.f,1.4f,2.4f,3.05f,4.f,6.f})for(unsigned j=0;j<8;++j){
            const float a=2*pi*float(j)/8.f;
            const Point p{std::cos(a)*1.8f,y,std::sin(a)*1.8f};
            const auto n=unit(Point{std::cos(a),.6f,std::sin(a)});
            const auto t=unit(cross(n,{0,1,0})),b=cross(t,n);
            const auto q=shapeTreeNormal(p,n,form);
            for(auto axis:{t,b}){
                const auto finite=unit(shapeTreePoint(p+axis*.002f,form)-shapeTreePoint(p-axis*.002f,form));
                const float error=std::abs(dot(q,finite));maxError=std::max(maxError,error);++tangentChecks;
                assert(error<.001f);
            }
        }
    }
    for(auto n:families)assert(n>=5);
    assert(roots>1000&&warped>10000&&minRatio>.3f&&maxRatio<3.f);
    std::cout<<"Varied tree forms: "<<families[0]<<"/"<<families[1]<<"/"<<families[2]<<" actual seeded families, "
        <<faces<<" faces, "<<roots<<" exact root corners, "<<warped<<" shaped corners, "<<charts<<" bark charts; area ratio "
        <<minRatio<<".."<<maxRatio<<", "<<tangentChecks<<" tangent checks max error "<<maxError<<" PASS\n";
}
void checkWoodlandPlots(){
    using namespace backdrop_woodland;
    const auto rocks=scenery::placements();
    float minPair=100.f,minClear=100.f,maxRootGap=0.f,maxSink=0.f,minSlope=1.f,minEdge=100.f,maxEdge=0.f;
    unsigned contacts=0,plots=0;
    for(unsigned i=0;i<count;++i){
        const auto old=plot(i),p=plot(i,true);
        const float a=float(i)*6.2831853f/18.f;
        assert(old.x==36.f*std::cos(a)&&old.z==36.f*std::sin(a));
        assert(old.seed==p.seed&&p.seed==600u+i*37u&&old.scale==p.scale);
        assert(std::hypot(old.x-p.x,old.z-p.z)>.1f);
        const float edge=std::max(std::abs(p.x),std::abs(p.z)),slope=landscape::normal(p.x,p.z).y;
        minEdge=std::min(minEdge,edge);maxEdge=std::max(maxEdge,edge);minSlope=std::min(minSlope,slope);
        assert(edge>=28.5f&&edge<=41.f&&slope>=.93f);
        for(unsigned j=0;j<i;++j){
            const auto q=plot(j,true);const float d=std::hypot(p.x-q.x,p.z-q.z);
            minPair=std::min(minPair,d);assert(d>=6.f);
        }
        for(const auto& r:rocks)if(r.kind==scenery::Kind::Boulder){
            const float gap=std::hypot(p.x-r.x,p.z-r.z)-r.scale*1.6f-p.scale*1.5f;
            minClear=std::min(minClear,gap);assert(gap>=.8f);
        }
        const float center=landscape::ground(p.x,p.z),y=foundation(p);
        assert(std::isfinite(y)&&y<=center&&y>=center-.32f);
        assert(y==foundation(p));
        maxSink=std::max(maxSink,center-y);
        for(const auto tier:{Detail::Low,Detail::Distant}){
            const auto mesh=organicBroadleaf(p.seed,tier);
            bool contact=false;
            for(const auto& f:mesh)if(f.surface==Surface::Bark)for(const auto& v:f.points)
                if(v.y<=.03f&&std::hypot(v.x,v.z)<.8f){
                    const float x=p.x+v.x*p.scale,z=p.z+v.z*p.scale;
                    const float gap=y+v.y*p.scale-landscape::ground(x,z);
                    maxRootGap=std::max(maxRootGap,std::abs(gap));contact|=gap>=-.15f;
                    assert(gap<=-.011f&&std::max(std::abs(x),std::abs(z))>24.f);
                    ++contacts;
                }
            assert(contact);
        }
        ++plots;
    }
    assert(plots==18&&contacts>100&&maxRootGap<.57f);
    std::cout<<"Woodland plots: "<<plots<<" anchors, edge range "<<minEdge<<"/"<<maxEdge
        <<"; slope "<<minSlope<<"; minimum separation "<<minPair<<"; conservative boulder gap "<<minClear
        <<"; "<<contacts<<" basal samples no hovering; maximum center sink "<<maxSink<<" m, maximum ground offset "<<maxRootGap<<" m PASS\n";
}
void checkCrownDepth(){
    const CrownRegion low{{0,3,0},{1,1,1}},upper{{0,4,0},{1,1,1}},
        lateral{{3,3,0},{1,1,1}},remote{{0,20,0},{1,1,1}};
    assert(crownSkyLoss(low,upper)>.25f);
    assert(crownSkyLoss(upper,low)==0.f&&crownSkyLoss(low,lateral)==0.f);
    assert(crownSkyLoss(low,remote)<crownSkyLoss(low,upper));
    // Nearby detail must not darken principal crowns. Synthetic lobe and
    // leaf ranges exercise the exact same field used by all three tiers.
    std::vector<Face> plain(4),detailed(4),cards(5);
    for(auto& f:plain)f.color={100,120,80};
    detailed=plain;for(auto& f:cards)f.color={100,120,80};
    auto first=low,second=upper,extra=upper;
    first.major=second.major=true;first.first=0;first.last=1;first.cardFirst=1;first.cardLast=2;
    second.first=1;second.last=2;second.cardFirst=2;second.cardLast=3;
    extra.major=false;extra.first=2;extra.last=3;extra.cardFirst=3;extra.cardLast=4;
    bakeCrownDepth(plain,nullptr,{first,second});
    bakeCrownDepth(detailed,&cards,{first,second,extra});
    assert(plain[0].color==detailed[0].color&&plain[1].color==detailed[1].color);
    assert(detailed[0].color==cards[1].color&&detailed[1].color==cards[2].color);
    assert(detailed[2].color==cards[3].color);
    const Rgb original{100,120,80};
    assert(plain[0].color!=original&&plain[1].color==original);
    assert(cards.front().color==original&&cards.back().color==original&&detailed.back().color==original);
    unsigned crowns=0,cardFaces=0,wood=0,changed=0,maxDelta=0;
    for(unsigned seed: {0u,7u,100u,163u,638u,9999u,0xffffffffu})
    for(auto tier:{Detail::Distant,Detail::Low,Detail::High})for(bool airy:{false,true}){
        std::vector<Face> oldCards,newCards;
        const auto old=organicBroadleaf(seed,tier,&oldCards,airy,true,true,false);
        auto refined=organicBroadleaf(seed,tier,&newCards,airy,true,true,true);
        const auto verify=[&](const std::vector<Face>& a,std::vector<Face>& b,bool cards){
            assert(a.size()==b.size());
            for(unsigned i=0;i<a.size();++i){
                const auto& x=a[i];auto& y=b[i];
                if(x.surface==Surface::Bark){assert(!cards&&sameFace(x,y));++wood;continue;}
                cards?++cardFaces:++crowns;
                if(x.color!=y.color)++changed;
                for(unsigned k=0;k<3;++k){
                    assert(y.color[k]<=x.color[k]);
                    const unsigned delta=unsigned(x.color[k]-y.color[k]);
                    maxDelta=std::max(maxDelta,delta);
                    assert(float(y.color[k])>=float(x.color[k])*.65f-.5f);
                }
                y.color=x.color;assert(sameFace(x,y));
            }
        };
        verify(old,refined,false);verify(oldCards,newCards,true);
    }
    assert(crowns>10000&&cardFaces>5000&&wood>1000&&changed>9000&&maxDelta>=15&&maxDelta<=50);
    std::cout<<"Crown depth: "<<crowns<<" opaque foliage, "<<cardFaces<<" card faces, "<<wood
        <<" exact wood faces, "<<changed<<" pigment changes, max channel "<<maxDelta
        <<"; all positions, normals, UVs, topology, caster flags exact PASS\n";
}
int main(){
    checkCrownDepth();
    checkWoodlandPlots();
    checkTreeForms();
    for(unsigned i=0;i<128;i++){checkRoot(hash(i*19731u));checkBranches(hash(i*19731u));}
    for(unsigned seed:{0u,7u,100u,638u,9999u,0xffffffffu}){
        const auto hi=organicBroadleaf(seed,Detail::High),lo=organicBroadleaf(seed,Detail::Low),far=organicBroadleaf(seed,Detail::Distant);
        checkRoot(seed);checkBranches(seed);
        const auto separate=organicBroadleaf(seed,Detail::High,nullptr,false,true,false);
        assert(separate.size()==hi.size());
        unsigned changed=0;for(unsigned i=0;i<hi.size();i++)if(!sameFace(hi[i],separate[i])){assert(hi[i].surface==Surface::Bark&&separate[i].surface==Surface::Bark);++changed;}
        assert(changed>100&&changed<=160);
        const auto old=organicBroadleaf(seed,Detail::High,nullptr,false,false);
        assert(old.size()==hi.size()+10);
        for(unsigned i=110;i<hi.size();i++)assert(sameFace(hi[i],old[i+10]));
        const auto oldLow=organicBroadleaf(seed,Detail::Low,nullptr,false,false,false);
        const auto oldFar=organicBroadleaf(seed,Detail::Distant,nullptr,false,false,false);
        assert(oldLow.size()==lo.size()&&oldFar.size()==far.size());
        for(unsigned i=0;i<lo.size();i++)assert(sameFace(lo[i],oldLow[i]));
        for(unsigned i=0;i<far.size();i++)assert(sameFace(far[i],oldFar[i]));
        std::vector<Face> cards,oldCards;
        const auto airy=organicBroadleaf(seed,Detail::High,&cards,true);
        const auto airyOld=organicBroadleaf(seed,Detail::High,&oldCards,true,false);
        std::vector<Face> separateCards;const auto airySeparate=organicBroadleaf(seed,Detail::High,&separateCards,true,true,false);
        assert(airySeparate.size()==airy.size()&&separateCards.size()==cards.size());
        for(unsigned i=0;i<airy.size();i++)if(airy[i].surface!=Surface::Bark)assert(sameFace(airy[i],airySeparate[i]));
        for(unsigned i=0;i<cards.size();i++)assert(sameFace(cards[i],separateCards[i]));
        assert(airy.size()+10==airyOld.size()&&cards.size()==oldCards.size());
        for(unsigned i=0;i<cards.size();i++)assert(sameFace(cards[i],oldCards[i]));

        check(hi,organicHighBudget,true);check(lo,organicLowBudget,false);check(far,organicFarBudget,false);
        assert(hi.size()>lo.size()&&lo.size()>far.size());
        const auto again=organicBroadleaf(seed,Detail::High);
        assert(again.size()==hi.size());
        for(std::size_t i=0;i<hi.size();i++){
            assert(hi[i].color==again[i].color&&hi[i].surface==again[i].surface&&hi[i].castsShadow==again[i].castsShadow);
            for(unsigned j=0;j<3;j++){
                const auto a=hi[i].points[j],b=again[i].points[j];
                assert(a.x==b.x&&a.y==b.y&&a.z==b.z);
                assert(hi[i].uv[j]==again[i].uv[j]);
            }
        }
    }
    std::cout<<"Organic tree triangle budgets, connected root flare and branch rings, exact top ring, smooth wood, crown and fringe passed ("
        <<organicBroadleaf(7,Detail::High).size()<<"/"<<organicBroadleaf(7,Detail::Low).size()<<"/"<<organicBroadleaf(7,Detail::Distant).size()<<")\n";
}
