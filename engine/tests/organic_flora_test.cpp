#include "../client/organic_flora.hpp"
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
int main(){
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
