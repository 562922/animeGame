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
int main(){
    for(unsigned i=0;i<128;i++)checkRoot(hash(i*19731u));
    for(unsigned seed:{0u,7u,100u,638u,9999u,0xffffffffu}){
        const auto hi=organicBroadleaf(seed,Detail::High),lo=organicBroadleaf(seed,Detail::Low),far=organicBroadleaf(seed,Detail::Distant);
        checkRoot(seed);
        const auto old=organicBroadleaf(seed,Detail::High,nullptr,false,false);
        assert(old.size()==hi.size()+10);
        for(unsigned i=110;i<hi.size();i++)assert(sameFace(hi[i],old[i+10]));
        const auto oldLow=organicBroadleaf(seed,Detail::Low,nullptr,false,false);
        const auto oldFar=organicBroadleaf(seed,Detail::Distant,nullptr,false,false);
        assert(oldLow.size()==lo.size()&&oldFar.size()==far.size());
        for(unsigned i=0;i<lo.size();i++)assert(sameFace(lo[i],oldLow[i]));
        for(unsigned i=0;i<far.size();i++)assert(sameFace(far[i],oldFar[i]));
        std::vector<Face> cards,oldCards;
        const auto airy=organicBroadleaf(seed,Detail::High,&cards,true);
        const auto airyOld=organicBroadleaf(seed,Detail::High,&oldCards,true,false);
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
    std::cout<<"Organic tree triangle budgets, connected root flare, exact top ring, smooth wood, crown and fringe passed ("
        <<organicBroadleaf(7,Detail::High).size()<<"/"<<organicBroadleaf(7,Detail::Low).size()<<"/"<<organicBroadleaf(7,Detail::Distant).size()<<")\n";
}
