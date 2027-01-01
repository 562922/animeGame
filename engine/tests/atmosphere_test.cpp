#include "../client/atmosphere.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace aincrad_render;
int main(){
    const auto a=makeCloudTexture(),b=makeCloudTexture();
    assert(a==b&&a.size()==std::size_t(cloudTextureSize)*cloudTextureSize*4);
    std::array<int,3> lo{255,255,255},hi{};
    std::array<unsigned,3> land{};
    for(std::size_t i=0;i<a.size();i+=4){
        for(unsigned c=0;c<3;c++){
            lo[c]=std::min(lo[c],int(a[i+c]));hi[c]=std::max(hi[c],int(a[i+c]));
            if(a[i+c]>145)++land[c];
        }
        assert(a[i+3]==255);
    }
    for(unsigned c=0;c<3;c++){
        assert(hi[c]-lo[c]>80);
        assert(land[c]>1000&&land[c]<a.size()/8);
    }
    for(int y=0;y<19;y++)for(int x=0;x<19;x++){
        const float u=(x+.21f)/19,v=(y+.61f)/19;
        const auto q=cloudFields(u,v),r=cloudFields(u+1,v-1);
        for(unsigned c=0;c<3;c++)assert(std::abs(q[c]-r[c])<.0001f&&q[c]>=0&&q[c]<=1);
    }
    const auto cloud=makeVolumeCloudTexture(),again=makeVolumeCloudTexture();
    const std::size_t count=std::size_t(volumeCloudSize)*volumeCloudSize;
    assert(cloud==again&&cloud.size()==count*4);
    unsigned clear=0,billows=0,lit=0,shade=0,cirrus=0;
    for(std::size_t i=0;i<count;++i){
        const auto t=cloud[4*i+3]/255.f;
        assert(std::abs(int(cloud[4*i])-int(std::lround(cloudOpticalCoverage(t)*255.f)))<=3);
        clear+=cloud[4*i]<10;billows+=cloud[4*i]>235;
        lit+=cloud[4*i+1]>220;shade+=cloud[4*i+1]<75;cirrus+=cloud[4*i+2]>127;
    }
    assert(clear>count/5&&clear<count/2&&billows>count/10&&billows<count/2);
    assert(lit>count/10&&shade>count/20&&cirrus>count/50&&cirrus<count/4);
    for(int y=0;y<17;++y)for(int x=0;x<17;++x){
        const float u=(x+.21f)/17,v=(y+.61f)/17;
        const auto q=cloudColumn(u,v),r=cloudColumn(u+1,v-1);
        for(unsigned c=0;c<2;++c)assert(std::abs(q[c]-r[c])<.0001f&&q[c]>=0&&q[c]<=1);
    }
    // Verify the stored directional transmission against the periodic
    // neighboring optical columns at interior and wrapped edge texels.
    constexpr int s=volumeCloudSize;
    constexpr std::array<int,5> dx{{-2,-5,-10,-18,-28}},dy{{-1,-3,-6,-12,-18}};
    constexpr std::array<float,5> weights{{.29f,.25f,.20f,.16f,.10f}};
    const auto thickness=[&](int x,int y){return cloud[(std::size_t((y+s)%s)*s+(x+s)%s)*4+3]/255.f;};
    unsigned directional=0;
    for(int y=0;y<s;y+=11)for(int x=0;x<s;x+=13){
        float optical=.18f*thickness(x,y),reverse=optical;
        for(unsigned i=0;i<dx.size();++i){
            optical+=weights[i]*thickness(x+dx[i],y+dy[i])*.82f;
            reverse+=weights[i]*thickness(x-dx[i],y-dy[i])*.82f;
        }
        const int expected=int(std::lround(cloudSunTransmittance(optical)*255.f));
        assert(std::abs(int(cloud[(std::size_t(y)*s+x)*4+1])-expected)<=2);
        directional+=std::abs(expected-int(std::lround(cloudSunTransmittance(reverse)*255.f)))>8;
    }
    assert(directional>100);
    std::cout<<"Baked cloud coverage/shading/cirrus: "<<clear<<"/"<<billows<<"/"<<shade<<"/"<<cirrus
        <<"; directionally distinct samples="<<directional<<"\n";
    // The sculpted high-tier texture keeps both lower weather tiers and
    // the cirrus channel verbatim. Its opacity and sun-depth channels
    // must stay coupled to the same higher-contrast optical columns.
    const auto sculpted=makeVolumeCloudTexture(true);
    assert(sculpted==makeVolumeCloudTexture(true)&&sculpted.size()==cloud.size());
    unsigned empty=0,opaque=0,changed=0,changedSun=0,litLobes=0,maxOpticalError=0;
    for(int y=0;y<s;++y)for(int x=0;x<s;++x){
        const auto i=(std::size_t(y)*s+x)*4;
        assert(sculpted[i+2]==cloud[i+2]);
        const float t=sculpted[i+3]/255.f;
        assert(std::abs(int(sculpted[i])-int(std::lround(cloudOpticalCoverage(t)*255.f)))<=3);
        empty+=sculpted[i]<10;opaque+=sculpted[i]>235;
        changed+=sculpted[i]!=cloud[i];changedSun+=sculpted[i+1]!=cloud[i+1];
        const auto column=[&](int a,int b){return sculpted[(std::size_t((b+s)%s)*s+(a+s)%s)*4+3]/255.f;};
        float optical=.18f*t;
        for(unsigned k=0;k<dx.size();++k)optical+=weights[k]*column(x+dx[k],y+dy[k])*.82f;
        const float upSun=.62f*column(x-2,y-1)+.38f*column(x-5,y-3);
        const auto priorSun=int(std::lround(cloudSunTransmittance(optical)*255.f));
        optical*=1.f-.46f*cloudSmooth(0.f,.13f,t-upSun);
        const auto expected=int(std::lround(cloudSunTransmittance(optical)*255.f));
        maxOpticalError=std::max(maxOpticalError,unsigned(std::abs(int(sculpted[i+1])-expected)));
        litLobes+=expected-priorSun>10;
        if(x==0||y==0){
            const auto opposite=(std::size_t(x==0?y:s-1)*s+(x==0?s-1:x))*4;
            assert(std::abs(int(sculpted[i+3])-int(sculpted[opposite+3]))<25);
        }
    }
    assert(empty>clear&&opaque>billows&&litLobes>count/50&&maxOpticalError<=4);
    assert(changed>count/2&&changedSun>count/2&&empty<count/2&&opaque<count/2);
    for(int y=0;y<33;++y)for(int x=0;x<31;++x){
        const float u=(x+.13f)/31,v=(y+.37f)/33;
        const auto a=cloudColumn(u,v,true),b=cloudColumn(u+1.f,v-1.f,true);
        for(unsigned c=0;c<2;++c)assert(a[c]>=0.f&&a[c]<=1.f&&std::abs(a[c]-b[c])<.0001f);
    }
    std::cout<<"Sculpted cloud coverage clear/opaque "<<empty<<"/"<<opaque
        <<"; changed opacity/sun "<<changed<<"/"<<changedSun<<"; lit lobes "<<litLobes<<"; quantized optical error "<<maxOpticalError<<"; identical cirrus and periodic optical field PASS\n";
    // No near fog in the clear tier, monotonic movement toward the
    // common sky horizon, and restrained dark-surface haze.
    const std::array<float,3> dark{.08f,.18f,.10f},bright{.93f,.86f,.72f},horizon{.65f,.765f,.82f};
    for(const auto color:{dark,bright}){
        for(float z:{-1.f,0.f,1.f,3.f})assert(aerialColor(color,z,2)==color);
        auto prior=color;
        for(unsigned z=4;z<=180;z++){
            const auto current=aerialColor(color,float(z),2);
            for(unsigned c=0;c<3;c++){
                assert(std::isfinite(current[c])&&current[c]>=std::min(color[c],horizon[c])-.00001f&&current[c]<=std::max(color[c],horizon[c])+.00001f);
                assert(std::abs(current[c]-horizon[c])<=std::abs(prior[c]-horizon[c])+.00001f);
            }
            prior=current;
        }
    }
    for(float z:{5.f,10.f,20.f})for(unsigned c=0;c<3;c++)
        assert(aerialColor(dark,z,2)[c]<aerialColor(dark,z,1)[c]);
    const auto remote=aerialColor(dark,180.f,2);
    for(unsigned c=0;c<3;c++)assert(std::abs(remote[c]-horizon[c])<.06f);
    std::cout<<"Deterministic, periodic cloud fields and bounded aerial response passed\n";
}
