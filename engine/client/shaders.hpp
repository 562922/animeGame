#pragma once
#include <string>

namespace aincrad_render::shaders {
// Selected before the single client renderer is initialized. All
// material programs share these compile-time linear-light coefficients;
// no extra uniform, sample, variant per frame or lighting calculation.
inline bool contrastDaylight=false;
inline bool linearOpaqueAerial=true;
inline constexpr const char* daylightPreamble(bool contrast)noexcept{
    return contrast?R"GLSL(
#define AIN_SUN vec3(1.10,.96,.72)
#define AIN_SKY vec3(.33,.43,.54)
#define AIN_GROUND vec3(.17,.19,.22)
#define AIN_LEAF_SKY vec3(.43,.53,.58)
#define AIN_LEAF_SUN vec3(1.00,.96,.64)
)GLSL":R"GLSL(
#define AIN_SUN vec3(.94,.85,.64)
#define AIN_SKY vec3(.42,.53,.65)
#define AIN_GROUND vec3(.23,.25,.27)
#define AIN_LEAF_SKY vec3(.54,.65,.67)
#define AIN_LEAF_SUN vec3(.85,.83,.55)
)GLSL";
}
// A single source for the light-space projection used in both the depth and
// lit world programs; their coordinate precision must match.
inline constexpr const char* precision=R"GLSL(
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
)GLSL";
inline constexpr const char* lightVarying=R"GLSL(#ifdef GL_FRAGMENT_PRECISION_HIGH
varying highp vec3 vShadow;
#else
varying mediump vec3 vShadow;
#endif
)GLSL";
inline constexpr const char* lightCoordinates=R"GLSL(vec3 lightCoordinates(vec3 p){
    vec3 L=normalize(vec3(-.42,.82,-.27));
    vec3 R=normalize(cross(vec3(0.0,1.0,0.0),L));
    vec3 U=cross(L,R);
    // Fixed orthographic 68 m footprint around this bounded test field.
    return vec3(.5+dot(p,R)/68.0,.5+dot(p,U)/68.0,.5-dot(p,L)/120.0);
}
)GLSL";
inline std::string worldVertex(){return std::string(R"GLSL(
attribute vec3 aPosition;
attribute vec3 aNormal;
attribute vec4 aColor;
attribute vec4 aMaterial;
uniform mediump vec3 uEye;
uniform mediump vec3 uRight,uUp,uForward;
uniform mediump vec2 uProjection;
varying mediump vec4 vColor;
varying mediump vec3 vNormal,vPosition;
varying mediump float vDepth;
varying mediump vec4 vMaterial;
)GLSL")+lightVarying+lightCoordinates+R"GLSL(void main(){
    vShadow=lightCoordinates(aPosition);
    vColor=aColor;vNormal=aNormal;vPosition=aPosition;vMaterial=aMaterial;
    vec3 d=aPosition-uEye;
    float z=dot(d,uForward);
    const float n=0.42,f=180.0;
    gl_Position=vec4(dot(d,uRight)*uProjection.x,
       dot(d,uUp)*uProjection.y-z*0.04,
       (f+n)/(f-n)*z-2.0*f*n/(f-n),z);
    vDepth=z;
}
)GLSL";}
inline constexpr const char* packedShadowTap=R"GLSL(float shadowTap(vec2 uv,float receiver){
    vec2 encodedDepth=texture2D(uShadowMap,uv).rg;
    float depth=encodedDepth.r+encodedDepth.g/255.0;
    return step(receiver,depth);
}
)GLSL";
inline constexpr const char* weightedShadow=R"GLSL(
#if defined(AINCRAD_BILINEAR_SHADOW) && defined(GL_FRAGMENT_PRECISION_HIGH)
// Compare the four nearest texel centers, then interpolate visibility,
// never encoded depth. Receiver-plane correction follows each actual
// tap. The support is contained in the legacy conservative PCF region.
float weightedShadow(vec2 uv,float receiver,vec2 grad){
    vec2 f=fract(uv/uShadowTexel-.5);
    vec2 a=-f*uShadowTexel;
    vec2 dx=vec2(uShadowTexel.x,0.0),dy=vec2(0.0,uShadowTexel.y);
    float r=receiver+dot(grad,a);
    vec2 dz=grad*uShadowTexel;
    vec2 p=uv+a;
    float low=mix(shadowTap(p,r),shadowTap(p+dx,r+dz.x),f.x);
    float high=mix(shadowTap(p+dy,r+dz.y),shadowTap(p+dx+dy,r+dz.x+dz.y),f.x);
    return mix(low,high,f.y);
}
#endif
)GLSL";
inline constexpr const char* shadowSampling=R"GLSL(float shadowVisibility(vec3 n,vec3 L,float slope){
    if(uShadowQuality==0||slope<.045)return 1.0;
    if(vShadow.z<=0.0||vShadow.z>=1.0||vShadow.x<=0.0||vShadow.x>=1.0||vShadow.y<=0.0||vShadow.y>=1.0)return 1.0;
#if defined(AINCRAD_TERRAIN_REJECT) && defined(GL_FRAGMENT_PRECISION_HIGH)
    // These cells are conservatively empty in the actual static caster
    // projection. Dynamic rectangles bound the *last drawn* casters.
    // If neither can touch any of the four existing taps, all compare
    // equal to full light. The original comparison is otherwise exact.
    if(uTerrainCoverageEnabled!=0){
        bool dynamic=vShadow.x>=uDynamicCoverage.x&&vShadow.x<=uDynamicCoverage.z&&
            vShadow.y>=uDynamicCoverage.y&&vShadow.y<=uDynamicCoverage.w;
        if(!dynamic&&texture2D(uTerrainCoverage,vShadow.xy).r<.5)return 1.0;
    }
#endif
    // Receiver-plane depth gradient corrects comparisons at neighboring
    // light texels on sloped walls and terrain, reducing self-shadow acne.
    vec3 R=normalize(cross(vec3(0.0,1.0,0.0),L));
    vec3 U=cross(L,R);
    vec2 grad=(68.0/120.0)*vec2(dot(n,R),dot(n,U))/max(slope,.10);
    float receiver=vShadow.z-(.00115+.00085*(1.0-slope));
    vec2 o=uShadowTexel*.75;
    float visibility;
    if(uShadowQuality==2){
#if defined(AINCRAD_BILINEAR_SHADOW) && defined(GL_FRAGMENT_PRECISION_HIGH)
        visibility=weightedShadow(vShadow.xy,receiver,grad);
#else
        vec2 a=vec2(-o.x,-o.y),b=vec2(o.x,-o.y),c=vec2(-o.x,o.y),d=o;
        visibility=.25*(shadowTap(vShadow.xy+a,receiver+dot(grad,a))
                       +shadowTap(vShadow.xy+b,receiver+dot(grad,b))
                       +shadowTap(vShadow.xy+c,receiver+dot(grad,c))
                       +shadowTap(vShadow.xy+d,receiver+dot(grad,d)));
#endif
    }else visibility=shadowTap(vShadow.xy,receiver);
    float edge=max(abs(vShadow.x-.5),abs(vShadow.y-.5));
    return mix(visibility,1.0,smoothstep(.45,.50,edge));
}
)GLSL";
// Match every world material and distant impostor to the same sky
// horizon. Tier 2 is a clear near field transitioning to far haze,
// mixing approximately linear light rather than display-space RGB.
inline constexpr const char* aerialPerspective=R"GLSL(vec3 applyAerial(vec3 rgb,float depth,int tier){
    float z=max(depth,0.0);
    if(tier==2){
        float optical=.0065*max(z-3.0,0.0)+.006*max(z-25.0,0.0);
        if(optical<=0.0)return rgb;
        float haze=1.0-exp(-optical);
        const vec3 horizon=vec3(.65,.765,.82);
        return sqrt(mix(rgb*rgb,horizon*horizon,haze));
    }
    float haze=clamp(z*.012,0.0,.85);
    vec3 horizon=vec3(.64,.76,.81);
    if(tier!=0){haze=1.0-exp(-z*.015);horizon=vec3(.65,.765,.82);}
    return mix(rgb,horizon,haze);
}
)GLSL";
// Opaque world, stone and scanned-rock illumination is already linear.
// In clear-aerial mode resolve only after mixing the squared horizon.
// Highp only: preserve the original path on mediump fragment hardware
// and in legacy atmosphere modes, where the mix is in display space.
inline std::string opaqueAerialResolve(){
    return std::string(linearOpaqueAerial?"#define AINCRAD_LINEAR_OPAQUE_AERIAL 1\n":"")+R"GLSL(vec3 resolveOpaque(vec3 light,float depth,int tier){
    vec3 linearLight=max(light,vec3(0.0));
#if defined(AINCRAD_LINEAR_OPAQUE_AERIAL) && defined(GL_FRAGMENT_PRECISION_HIGH)
    if(tier==2){
        float z=max(depth,0.0);
        float optical=.0065*max(z-3.0,0.0)+.006*max(z-25.0,0.0);
        if(optical>0.0){
            const vec3 horizon=vec3(.65,.765,.82);
            linearLight=mix(linearLight,horizon*horizon,1.0-exp(-optical));
        }
        return sqrt(linearLight);
    }
#endif
    return applyAerial(sqrt(linearLight),depth,tier);
}
)GLSL";
}
// Shared original world-space weathering for the photo facing, mouldings
// and procedural fallback. The field is evaluated only on near high-tier
// stone. No UV seam, extra sampler, geometry or baked lighting.
inline constexpr const char* stoneWeather=R"GLSL(
float weatherHash(vec2 p){
    // Keep intermediates small enough for the GLES2 mediump fallback.
    vec2 q=fract(p*vec2(.3183099,.3678794)+vec2(.133,.719));
    return fract(q.x*7.13+q.y*5.17+q.x*q.y*9.71);
}
float weatherNoise(vec2 p){
    vec2 i=floor(p),f=fract(p);
    f=f*f*(3.0-2.0*f);
    return mix(mix(weatherHash(i),weatherHash(i+vec2(1.0,0.0)),f.x),
               mix(weatherHash(i+vec2(0.0,1.0)),weatherHash(i+vec2(1.0)),f.x),f.y);
}
void weatherStone(vec3 p,float depth,inout vec3 color,inout float roughness,inout float occlusion){
    // Gradual rising damp with irregular projected patches rather than
    // straight horizontal bands. At a distance retain the dry material.
    if(p.y>=3.4||depth>=48.0)return;
    float fade=1.0-smoothstep(26.0,48.0,depth);
    float patch=weatherNoise(vec2(p.x+.37*p.z+.12*p.y,p.z-.24*p.x+.68*p.y)*.92);
    float damp=(1.0-smoothstep(.20+patch*.50,1.5+patch*1.85,p.y))*fade;
    // Existing surface luminance supplies fine crevice variation. Moss is
    // matte, moisture darkens the exposed mineral and modestly reduces
    // roughness. Neither alters the geometric normal or shadow receiver.
    float crevice=1.0-smoothstep(.23,.66,dot(color,vec3(.299,.587,.114)));
    float moss=damp*smoothstep(.40,.79,patch*.79+crevice*.29);
    color*=mix(vec3(1.0),vec3(.71,.79,.80),damp*.72);
    color=mix(color,color*vec3(.63,.88,.49),moss*.85);
    roughness=mix(roughness,.56,damp*.34);
    roughness=mix(roughness,.94,moss*.7);
    occlusion*=1.0-.09*moss;
}
)GLSL";
// High crafted alloy lighting: bounded GGX-style direct reflection,
// Schlick color Fresnel and a low-frequency analytic sky/ground lobe.
// The scene has no reflected-environment cubemap or HDR tone mapper yet;
// the direct lobe is capped to remain stable on this LDR GLES pipeline.
inline constexpr const char* forgedMicrofacet=R"GLSL(
float fresnelFifth(float x){float x2=x*x;return x2*x2*x;}
vec3 forgedReflection(vec3 base,vec3 n,vec3 v,vec3 l,float direct,
                     vec3 ambient,float occlusion,float roughness){
    float r=clamp(roughness,.32,.55);
    float nv=clamp(dot(n,v),.025,1.0);
    float nl=max(dot(n,l),0.0);
    // Existing authored tint is approximate linear reflectance, not a
    // measured metal spectrum. Maintain warm bronze and cooler steel.
    vec3 f0=clamp(vec3(.13)+base*.88,vec3(.10),vec3(.86));
    vec3 sum=l+v;
    vec3 h=sum*inversesqrt(max(dot(sum,sum),.0001));
    float nh=clamp(dot(n,h),0.0,1.0),vh=clamp(dot(v,h),0.0,1.0);
    float a=r*r,a2=a*a;
    float denom=1.0+nh*nh*(a2-1.0);
    float distribution=a2/max(3.14159265*denom*denom,.00032);
    // Smith's Schlick-GGX visibility with NdotL cancelled analytically.
    // The direct input already includes the ordinary shadow visibility.
    float k=(r+1.0)*(r+1.0)*.125;
    float geometry=4.0*(nv*(1.0-k)+k)*(nl*(1.0-k)+k);
    vec3 fresnel=f0+(1.0-f0)*fresnelFifth(1.0-vh);
    vec3 hot=fresnel*min(1.30,distribution*direct/max(geometry,.025))*AIN_SUN;
    vec3 reflection=reflect(-v,n);
    float sky=smoothstep(-.40,.72,reflection.y);
    sky=mix(sky,.5,r*r*.65);
    vec3 environment=mix(vec3(.21,.19,.16),vec3(.61,.73,.87),sky);
    vec3 edgeF=f0+(max(vec3(1.0-r*.45),f0)-f0)*fresnelFifth(1.0-nv);
    // Worn alloy still has a small diffuse component; the reflected
    // sky supplies broad cool highlights rather than baked edge bands.
    vec3 diffuse=base*.18*(1.0-edgeF)*(ambient*occlusion+direct*AIN_SUN);
    return diffuse+edgeF*environment*occlusion+hot;
}
)GLSL";
enum class MaterialPass {Unified,Environment,Actors,Terrain};
// Both variants come from the same lighting and material math, avoiding
// copy/pasted equations. Ordinary landscape pixels do not dispatch any
// crafted actor materials; actors never evaluate meadow/rock/terrain paths.
inline std::string worldFragment(bool fullMeadowSampling=false,MaterialPass pass=MaterialPass::Unified,bool naturalMeadow=true,bool photoBark=false,bool weather=false,bool metal=false,bool forgeDetail=false,bool hammeredForge=false,bool pebbledLeather=false,bool hillDetail=false,bool terrainReject=false,bool fastMeadowFrame=false,bool scenicMineral=false,bool naturalHillGrain=true,bool contrast=contrastDaylight,bool grassOnly=false){
    const char* specialization=pass==MaterialPass::Terrain?"#define AINCRAD_ENVIRONMENT_ONLY 1\n#define AINCRAD_TERRAIN_ONLY 1\n":
        pass==MaterialPass::Environment?"#define AINCRAD_ENVIRONMENT_ONLY 1\n":
        pass==MaterialPass::Actors?"#define AINCRAD_ACTORS_ONLY 1\n":"";
    return std::string(fullMeadowSampling?"#define AINCRAD_FULL_MEADOW 1\n":"")+specialization+(grassOnly&&pass==MaterialPass::Terrain?"#define AINCRAD_GRASS_TERRAIN 1\n":"")+(fastMeadowFrame&&pass==MaterialPass::Terrain?"#define AINCRAD_FAST_MEADOW_FRAME 1\n":"")+(terrainReject&&pass==MaterialPass::Terrain?"#define AINCRAD_TERRAIN_REJECT 1\n":"")+(photoBark?"#define AINCRAD_PHOTO_BARK 1\n":"")+(naturalMeadow?"#define AINCRAD_NATURAL_MEADOW 1\n":"")+(hillDetail&&pass!=MaterialPass::Actors?"#define AINCRAD_HILL_DETAIL 1\n":"")+(hillDetail&&naturalHillGrain&&pass!=MaterialPass::Actors?"#define AINCRAD_HILL_GRAIN 1\n":"")+(scenicMineral&&pass!=MaterialPass::Actors?"#define AINCRAD_SCENIC_MINERAL 1\n":"")+precision+daylightPreamble(contrast)+R"GLSL(uniform sampler2D uMaterials,uShadowMap;
uniform mediump int uDetail,uShadowQuality,uAtmosphere;
#if defined(AINCRAD_TERRAIN_REJECT) && defined(GL_FRAGMENT_PRECISION_HIGH)
uniform sampler2D uTerrainCoverage;
uniform mediump int uTerrainCoverageEnabled;
uniform highp vec4 uDynamicCoverage;
#endif
#ifndef AINCRAD_ACTORS_ONLY
uniform sampler2D uGroundRelief,uWallRelief,uCanopy,uPhotoDiffuse,uPhotoDetail,uMeadowDiffuse;
uniform mediump int uPhotoGround,uPhotoMeadow;
#ifdef AINCRAD_PHOTO_BARK
uniform mediump int uBarkTier;
#endif
#endif
uniform mediump vec2 uShadowTexel;
uniform mediump vec3 uEye;
varying mediump vec4 vColor;
varying mediump vec3 vNormal,vPosition;
varying mediump float vDepth;
varying mediump vec4 vMaterial;
#ifdef GL_FRAGMENT_PRECISION_HIGH
varying highp vec3 vShadow;
#else
varying mediump vec3 vShadow;
#endif
)GLSL"+packedShadowTap+weightedShadow+shadowSampling+R"GLSL(#ifndef AINCRAD_ACTORS_ONLY
// World-planar UVs are authored from the dominant geometric normal axis.
// Project the sampled height gradient onto the actual surface plane.
// No derivative extension, extra vertex attributes or tangent seams required.
vec3 reliefNormal(vec3 n,float material){
#ifdef AINCRAD_TERRAIN_ONLY
    vec4 encodedSlope=texture2D(uGroundRelief,vMaterial.xy);
    vec2 slope=material<1.5?encodedSlope.rg:encodedSlope.ba;
#else
    vec4 encodedSlope;
    if(material<2.5)encodedSlope=texture2D(uGroundRelief,vMaterial.xy);
    else encodedSlope=texture2D(uWallRelief,vMaterial.xy);
    vec2 slope=(material<1.5||(material>=2.5&&material<3.5))?encodedSlope.rg:encodedSlope.ba;
#endif
    slope=(slope*255.0-128.0)/127.0;
    vec3 a=abs(n),gradient;
    if(a.y>=max(a.x,a.z))gradient=vec3(slope.x,0.0,slope.y);
    else if(a.x>=a.z)gradient=vec3(0.0,slope.y,slope.x);
    else gradient=vec3(slope,0.0);
    gradient-=n*dot(n,gradient);
    return normalize(n-gradient);
}
#endif
)GLSL"+aerialPerspective+opaqueAerialResolve()+(weather&&pass!=MaterialPass::Actors&&pass!=MaterialPass::Terrain?std::string(stoneWeather)+"#define AINCRAD_STONE_WEATHER 1\n":"")+(metal&&pass!=MaterialPass::Environment&&pass!=MaterialPass::Terrain?std::string(forgedMicrofacet)+"#define AINCRAD_MICROFACET_METAL 1\n":"")+(metal&&forgeDetail&&pass!=MaterialPass::Environment&&pass!=MaterialPass::Terrain?"#define AINCRAD_FORGE_DETAIL 1\n":"")+(metal&&forgeDetail&&hammeredForge&&pass!=MaterialPass::Environment&&pass!=MaterialPass::Terrain?"#define AINCRAD_HAMMERED_FORGE 1\n":"")+(pebbledLeather&&pass!=MaterialPass::Environment&&pass!=MaterialPass::Terrain?"#define AINCRAD_PEBBLED_LEATHER 1\n":"")+R"GLSL(void main(){
    vec3 n=normalize(vNormal),L=normalize(vec3(-0.42,0.82,-0.27));
    vec3 viewDir=normalize(uEye-vPosition);
    float sun=max(dot(n,L),0.0);
    float visibility=shadowVisibility(n,L,sun);
    float direct=sun*visibility;
    #ifdef AINCRAD_GRASS_TERRAIN
    // The CPU lane admits only whole triangles with all three tags
    // equal to Grass. Specialize the existing material expressions,
    // not their lighting, texture coordinates, or normal math.
    const float material=1.0;
#else
    float material=vMaterial.z;
#endif
#ifndef AINCRAD_ENVIRONMENT_ONLY
    // Human skin is tagged separately from ivory/other legacy Skin.
    // Use exactly the legacy UV/color/roughness treatment at every tier.
    bool humanSkin=material>17.5&&material<18.5;
    bool humanEye=material>18.5&&material<19.5;
    if(humanSkin||humanEye)material=9.0;
    // The imported, vertex-colored eye mesh has its own wet dielectric
    // response. Far and lower-quality eyes keep the exact Skin mapping.
    float eyeBlend=humanEye&&uDetail==2?1.0-smoothstep(3.5,9.0,max(vDepth,0.0)):0.0;
#endif
    float roughness=clamp(vMaterial.w,0.18,1.0),occlusion=1.0;
#ifndef AINCRAD_ENVIRONMENT_ONLY
    bool woven=material>14.5&&material<15.5;
    bool forged=material>15.5&&material<16.5;
    bool tanned=material>16.5&&material<17.5;
#ifdef AINCRAD_FORGE_DETAIL
    vec3 alloyNormal=n;
    float alloyDirect=direct;
#endif
#endif
#ifndef AINCRAD_ACTORS_ONLY
    // Only world-planar ground, masonry and bark use this path. Spherical
    // actor UVs and foliage need their own tangent/normal authoring later.
#ifdef AINCRAD_TERRAIN_ONLY
    // Selected only for validated whole Grass/Earth triangles. Compile
    // away the unrelated wall/bark/rock/canopy material paths.
    bool rich=uDetail>=2;
    bool grassSurface=material<1.5;
    bool photo=uPhotoGround>0&&!grassSurface&&n.y>.95;
#else
    bool rich=uDetail>=2&&material>.5&&material<4.5;
    bool photo=uPhotoGround>0&&material>1.5&&material<2.5&&n.y>.95;
    bool grassSurface=material>.5&&material<1.5;
    bool rock=material>11.5&&material<12.5;
    bool cutStone=material>13.5&&material<14.5;
#endif
    bool relief=rich&&uDetail==2;
    // Earth alpha is a compacted-gravel tag only on the authored High
    // lane. The old alpha=1 path, other surfaces and lower presets stay
    // untouched; the photo normal/albedo still use the original UV.
    bool wornRoad=photo&&uDetail==2&&vColor.a<.90;
    float compactness=wornRoad?clamp((216.0-vColor.a*255.0)/112.0,0.0,1.0):0.0;
    // The CC0 ground tile spans 3 metres. Use the actual ground coordinates
    // rather than the procedural UV frequency of the legacy grayscale map.
    bool meadow=uPhotoMeadow>0&&grassSurface&&n.y>.15;
    vec2 meadowUv=vPosition.xz/2.1;
    float meadowWeight=1.0-smoothstep(14.0,36.0,max(vDepth,0.0));
    vec2 photoUv=vPosition.xz/3.0;
#ifdef AINCRAD_SCENIC_MINERAL
    // Reuse the already loaded CC0 gravel/stone maps only on exposed
    // scenic hills. High-detail playable meadow, ordinary roads, lower
    // tiers and missing-photo paths keep their original material.
    float mineralWeight=0.0;
    vec3 mineralGeometry=n;
    vec2 mineralUv=vec2(.80*vPosition.x-.60*vPosition.z,.60*vPosition.x+.80*vPosition.z)/5.0;
    if(uDetail==2&&uPhotoGround==2&&uPhotoMeadow==2&&meadow){
        float fringe=smoothstep(24.0,34.0,max(abs(vPosition.x),abs(vPosition.z)));
        float grade=smoothstep(.006,.14,1.0-n.y);
        float upland=smoothstep(1.5,12.0,vPosition.y);
        float exposed=clamp(grade*(.58+.42*upland)+.18*upland,0.0,.88);
        mineralWeight=fringe*exposed*mix(.45,1.0,1.0-meadowWeight)*(1.0-smoothstep(75.0,140.0,max(vDepth,0.0)));
    }
#endif

#ifdef AINCRAD_NATURAL_MEADOW
    // Only the playable, flat high-detail verge samples road gravel.
    // Existing texture units and mipmaps are reused. Fade the shoulder
    // before the scenic boundary and the existing meadow distance limit.
    float verge=0.0,roadOcclusion=1.0;
    if(uPhotoGround==2&&uPhotoMeadow==2&&grassSurface&&n.y>.95&&
        abs(vPosition.x)>=3.599&&abs(vPosition.x)<5.3&&abs(vPosition.z)<24.0&&meadowWeight>0.0){
        float edgeNoise=texture2D(uMaterials,vPosition.xz*.24).g;
        float width=1.1+.55*edgeNoise;
        verge=(1.0-smoothstep(3.6,3.6+width,abs(vPosition.x)))*
            smoothstep(0.0,1.2,24.0-abs(vPosition.z))*meadowWeight;
    }
#endif
#ifdef AINCRAD_PHOTO_BARK
    // The tree draw temporarily owns the same two photo texture units.
    // Per-face chart tags match the authored planar UVs even where smooth
    // normals cross a dominant-axis boundary. One metre source tile.
    float barkWeight=0.0;
    vec2 barkUv=vMaterial.xy/.80;
    if(uBarkTier>0&&material>3.5&&material<4.5&&vColor.a<.9)
        barkWeight=1.0-smoothstep(12.0,30.0,max(vDepth,0.0));
    if(barkWeight>0.0&&uBarkTier==2){
        vec4 map=texture2D(uPhotoDetail,barkUv);
        vec2 xy=(map.rg*255.0-128.0)/127.0*.82;
        vec3 axisU=vColor.a<.38?vec3(1,0,0):vColor.a<.64?vec3(0,0,1):vec3(1,0,0);
        vec3 axisV=vColor.a<.38?vec3(0,0,1):vec3(0,1,0);
        vec3 t=axisU-n*dot(n,axisU);
        vec3 photoNormal=n;
        if(dot(t,t)>.02){
            vec3 T=normalize(t),B=normalize(cross(n,T));
            if(dot(B,axisV)<0.0)B=-B;
            photoNormal=normalize(T*xy.x+B*xy.y+n*sqrt(max(.02,1.0-dot(xy,xy))));
        }
        if(barkWeight<1.0&&relief)n=reliefNormal(n,material);
        n=normalize(mix(n,photoNormal,barkWeight));
        roughness=mix(roughness,clamp(map.b,.18,1.0),barkWeight);
        occlusion=mix(occlusion,mix(.60,1.0,map.a),barkWeight);
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }else
#endif
    if(photo&&uPhotoGround==2){
        vec4 d=texture2D(uPhotoDetail,photoUv);
        // Stored normal XY uses explicit neutral 128. Reconstruct the
        // positive tangent Z component after filtering the signed values.
        vec2 xy=(d.rg*255.0-128.0)/127.0*.76;
        if(wornRoad)xy*=mix(1.0,.53,compactness);
        n=normalize(vec3(xy.x,sqrt(max(0.02,1.0-dot(xy,xy))),xy.y));
        roughness=clamp(d.b,0.18,1.0);
        occlusion=mix(.60,1.0,d.a);
        if(wornRoad){roughness=mix(roughness,.80,compactness*.45);occlusion=mix(occlusion,1.0,compactness*.28);}
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }else if(meadow&&uPhotoMeadow==2){
        // Grass normal XY shares the RG channels of the ground relief
        // sampler. Earth continues to read its original BA slopes.
#ifndef AINCRAD_FULL_MEADOW
        // At exactly zero weight the relief sample and tangent basis have
        // no influence. Keep the same final normalization and sun gate.
        // The fade is already C1-continuous, so the branch boundary has
        // no hard material discontinuity.
        if(meadowWeight<=0.0)n=normalize(n);
        else
#endif
        {
        vec2 xy=(texture2D(uGroundRelief,meadowUv).rg*255.0-128.0)/127.0*.66*meadowWeight;
        // The meadow UVs are world X/Z. Construct a stable tangent frame
        // projected onto the geometric normal for gently sloped terrain.
#if defined(AINCRAD_FAST_MEADOW_FRAME) && defined(GL_FRAGMENT_PRECISION_HIGH)
        // The meadow branch already guarantees n.y>.15. For unit n,
        // the projected X axis and X cross n share length sqrt(ny²+nz²).
        // Reuse one reciprocal square root rather than normalizing two
        // basis vectors. On a flat surface this already evaluates to the
        // original X/Z axes without an extra data-dependent branch.
        float zNormal=sqrt(max(.02,1.0-dot(xy,xy)));
        float yz2=dot(n.yz,n.yz);
        vec3 tangent=vec3(yz2,-n.x*n.y,-n.x*n.z),bitangent=vec3(0.0,-n.z,n.y);
        n=normalize((tangent*xy.x+bitangent*xy.y)*inversesqrt(yz2)+n*zNormal);
#else
        vec3 T=normalize(vec3(1.0,0.0,0.0)-n*n.x),B=normalize(cross(T,n));
        n=normalize(T*xy.x+B*xy.y+n*sqrt(max(.02,1.0-dot(xy,xy))));
#endif
#ifdef AINCRAD_NATURAL_MEADOW
        if(verge>0.0){
            vec4 d=texture2D(uPhotoDetail,photoUv);
            vec2 roadXY=(d.rg*255.0-128.0)/127.0*.76;
            vec3 roadNormal=vec3(roadXY.x,sqrt(max(.02,1.0-dot(roadXY,roadXY))),roadXY.y);
            n=normalize(mix(n,roadNormal,verge));
            roughness=mix(roughness,clamp(d.b,.18,1.0),verge);
            roadOcclusion=mix(.60,1.0,d.a);
        }
#endif
        }
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }
#ifndef AINCRAD_TERRAIN_ONLY
    else if(cutStone&&uDetail==2){
        // The original packed Earth slope is a seam-free granular field.
        // Use less amplitude for worked stone than for loose gravel.
        n=normalize(mix(n,reliefNormal(n,2.0),.52));
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }else if(rock&&uDetail==2){
        n=reliefNormal(n,2.0);
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }
#endif
    else if(relief&&!photo&&!meadow&&!(uPhotoMeadow==2&&grassSurface)){
        n=reliefNormal(n,material);
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }
#ifdef AINCRAD_SCENIC_MINERAL
    if(mineralWeight>0.0){
        vec4 map=texture2D(uPhotoDetail,mineralUv);
        vec2 r=(map.rg*255.0-128.0)/127.0*.84;
        // The rotated world-planar material frame is converted back to
        // the X/Z tangent axes before projection to the sloped surface.
        vec2 xy=vec2(.80*r.x+.60*r.y,-.60*r.x+.80*r.y);
        vec3 T=normalize(vec3(1.0,0.0,0.0)-mineralGeometry*mineralGeometry.x),B=normalize(cross(T,mineralGeometry));
        vec3 photoNormal=normalize(T*xy.x+B*xy.y+mineralGeometry*sqrt(max(.02,1.0-dot(xy,xy))));
        n=normalize(mix(n,photoNormal,mineralWeight));
        roughness=mix(roughness,clamp(map.b,.18,1.0),mineralWeight);
        occlusion=mix(occlusion,mix(.60,1.0,map.a),mineralWeight);
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }
#endif
    #endif
    float hemi=0.5+0.5*n.y;
    vec3 surface=vColor.rgb;
#ifndef AINCRAD_ACTORS_ONLY
    if(photo){
        surface=texture2D(uPhotoDiffuse,photoUv).rgb;
        if(wornRoad)surface*=clamp(vColor.rgb*255.0/vec3(160.0,142.0,105.0),vec3(.70),vec3(1.27));
    }
    else if(meadow){
        // Always retain the original broad-scale variation. A full
        // meadow sample at a zero fade weight cannot contribute albedo
        // or occlusion, and would waste a mip lookup on every hill pixel.
#ifdef AINCRAD_HILL_DETAIL
        // Replace (not add to) the existing broad packed lookup. The
        // scenic boundary fades to a rotated, finer world-space field;
        // the near photo, playable field and lower tiers retain their
        // original sampling. R/G describe broken grass and exposed soil.
        float hill=0.0;
        vec2 broadUv=vPosition.xz*.018;
        if(uDetail==2&&uPhotoMeadow==2){
            hill=smoothstep(24.0,38.0,max(abs(vPosition.x),abs(vPosition.z)));
            vec2 fineUv=vec2(.80*broadUv.x-.60*broadUv.y,.60*broadUv.x+.80*broadUv.y)*3.4;
            broadUv=mix(broadUv,fineUv,hill);
        }
        vec4 broadMap=texture2D(uMaterials,broadUv);
        float patch=smoothstep(.61,.82,broadMap.r);
#else
        float patch=smoothstep(.61,.82,texture2D(uMaterials,vPosition.xz*.018).r);
#endif
        vec3 broadColor=vColor.rgb*mix(vec3(.82,.90,.83),vec3(1.02,1.02,.98),patch);
#ifdef AINCRAD_HILL_DETAIL
        if(hill>0.0){
#ifdef AINCRAD_HILL_GRAIN
            // The packed grass/gravel channels have a narrow midrange.
            // Contrast the actual midrange rather than washing it out:
            // warm exposed straw/soil and cool healthy turf. Same one
            // sampler and arithmetic as the prior high hill palette.
            float cover=smoothstep(.685,.795,.68*broadMap.r+.32*broadMap.g);
            vec3 weathered=vColor.rgb*mix(vec3(.79,.65,.54),vec3(1.10,1.12,.98),cover);
#else
            float cover=smoothstep(.61,.82,.55*broadMap.r+.45*broadMap.g);
            vec3 weathered=vColor.rgb*mix(vec3(.67,.75,.66),vec3(1.04,1.03,.91),cover);
#endif
            broadColor=mix(broadColor,weathered,hill);
        }
#endif
#ifndef AINCRAD_FULL_MEADOW
        if(meadowWeight<=0.0)surface=broadColor;
        else
#endif
        {
            vec4 ground=texture2D(uMeadowDiffuse,meadowUv);
            vec3 closeColor=ground.rgb*mix(vec3(.64,.72,.59),vec3(.83,.89,.76),patch);
#ifdef AINCRAD_NATURAL_MEADOW
            // Authored vertex color now describes local moisture and
            // woodland litter; preserve the close photo's fine detail.
            if(uPhotoMeadow==2&&max(abs(vPosition.x),abs(vPosition.z))<=24.0){
                vec3 tint=clamp(vColor.rgb/vec3(94.0,126.0,65.0)*255.0,vec3(.72),vec3(1.28));
                closeColor*=tint;
            }
#endif
            surface=mix(broadColor,closeColor,meadowWeight);
            if(uPhotoMeadow==2){
#ifdef AINCRAD_SCENIC_MINERAL
                occlusion*=mix(1.0,mix(.66,1.0,ground.a),meadowWeight);
#else
                occlusion=mix(1.0,mix(.66,1.0,ground.a),meadowWeight);
#endif
            }
        }
#ifdef AINCRAD_SCENIC_MINERAL
        if(mineralWeight>0.0){
            vec3 rock=texture2D(uPhotoDiffuse,mineralUv).rgb;
            // Let the weathered vertex palette retain its regional hue
            // and large-scale strata while introducing real mineral detail.
            rock*=clamp(vColor.rgb/vec3(.45,.46,.38),vec3(.72),vec3(1.28));
            surface=mix(surface,rock,mineralWeight);
        }
#endif
#ifdef AINCRAD_NATURAL_MEADOW
        if(verge>0.0){
            surface=mix(surface,texture2D(uPhotoDiffuse,photoUv).rgb,verge);
            occlusion=mix(occlusion,roadOcclusion,verge);
        }
#endif
    }
#ifndef AINCRAD_TERRAIN_ONLY
    else if(rock&&uDetail!=0){
        vec4 noise=texture2D(uMaterials,vMaterial.xy);
        float grain=texture2D(uMaterials,vMaterial.xy*3.4).g;
        float lichen=smoothstep(.66,.84,noise.r)*smoothstep(.16,.75,n.y);
        surface*=clamp(.77+.30*noise.g+.27*grain,.72,1.12);
        surface=mix(surface,surface*vec3(.78,.98,.76),lichen*.45);
    }
#endif
#else
    if(false){}
#endif
#ifndef AINCRAD_ENVIRONMENT_ONLY
    else if(woven&&uDetail!=0){
        // Orthogonal short yarns sampled from the existing mipmapped
        // directional channel. Integer profile repeats avoid a hard seam.
        vec4 warp=texture2D(uMaterials,vMaterial.xy*vec2(2.0,1.0));
        vec4 weft=texture2D(uMaterials,vMaterial.yx*vec2(2.0,1.0));
        float yarn=smoothstep(.46,.81,.5*(warp.a+weft.a));
        surface*=mix(vec3(.72,.74,.76),vec3(1.22,1.18,1.13),yarn);
        surface*=.90+.13*warp.g;
    }else if(forged&&uDetail!=0){
#ifdef AINCRAD_HAMMERED_FORGE
        vec3 cleanAlloy=surface;
#endif
        // Irregular forging/oxidation and fine scratches. The actual
        // plate silhouettes carry the edge highlights, not painted seams.
        vec4 grain=texture2D(uMaterials,vMaterial.xy*vec2(2.0,.5));
        float patina=smoothstep(.56,.83,grain.g);
        surface*=mix(vec3(.84,.86,.87),vec3(1.10,1.09,1.06),patina);
        surface*=.95+.08*grain.a;
        roughness=mix(.32,.51,1.0-patina);
#ifdef AINCRAD_FORGE_DETAIL
        if(uDetail==2&&vDepth<16.0&&abs(n.y)<.9999){
            // Bounded stochastic micro-normal approximation, not a height
            // reconstruction. Reuse independent directional grain channels;
            // their measured tile means center the signed offsets as mipmaps
            // converge. Vertical/circumferential axes rotate with actor yaw.
            // Keep both axes unnormalized to fade smoothly at the poles,
            // without a tangent seam or unstable division near vertical n.
            vec2 slope=clamp((grain.ra-vec2(.7912,.7003))*vec2(1.65,1.05),vec2(-.18),vec2(.18));
            vec3 tangent=cross(vec3(0.0,1.0,0.0),n);
            vec3 bitangent=cross(n,tangent);
            float fade=1.0-smoothstep(7.0,16.0,max(vDepth,0.0));
#ifdef AINCRAD_HAMMERED_FORGE
            // The legacy R/A channels contain directional grass/bark
            // grain and made broad vertical streaks. The original
            // isotropic G channel is a periodic broad/fine height-like
            // field. Sample its local finite differences at one texel
            // on each orthogonal UV axis for shallow hammered relief.
            // Integer U repeat preserves the existing duplicated seam.
            vec2 hammerUv=vMaterial.xy*vec2(2.0,1.0)+vec2(.173,.311);
            float h0=texture2D(uMaterials,hammerUv).g;
            float hx=texture2D(uMaterials,hammerUv+vec2(.00390625,0.0)).g;
            float hy=texture2D(uMaterials,hammerUv+vec2(0.0,.00390625)).g;
            vec2 hammeredSlope=clamp((vec2(hx,hy)-h0)*4.2,vec2(-.105),vec2(.105));
            float polar=1.0-smoothstep(.90,.9999,abs(n.y));
            slope=mix(slope,hammeredSlope,polar);
            // Tighter, low-contrast mottles and a more even satin
            // roughness preserve the base color of both steel and brass.
            // Far and polar surfaces return to exactly the old path.
            float stain=smoothstep(.68,.84,h0);
            float blend=fade*polar;
            vec3 hammeredColor=cleanAlloy*mix(vec3(.90,.92,.94),vec3(1.07,1.05,1.03),stain);
            surface=mix(surface,hammeredColor,blend);
            roughness=mix(roughness,mix(.47,.37,stain),blend);
#endif
            alloyNormal=normalize(n+fade*(tangent*slope.x+bitangent*slope.y));
            // The shadow lookup and geometric sun gate stay unchanged.
            // Relief can redistribute the direct lobe only on lit faces.
            alloyDirect=mix(direct,max(dot(alloyNormal,L),0.0)*visibility,smoothstep(0.0,.14,sun));
        }
#endif
    }else if(tanned&&uDetail!=0){
        vec4 grain=texture2D(uMaterials,vMaterial.xy*vec2(1.5,1.0));
        float crease=smoothstep(.44,.85,.64*grain.g+.36*grain.a);
        surface*=mix(vec3(.65,.68,.71),vec3(1.22,1.17,1.10),crease);
        roughness=mix(.71,.88,1.0-crease);
#ifdef AINCRAD_PEBBLED_LEATHER
        if(uDetail==2&&vDepth<13.0&&abs(n.y)<.9999){
            // The old bark/gravel blend reads as wood-like streaks.
            // Two scales of the existing isotropic periodic G field
            // give low-contrast dye and a pebbled roughness response. The
            // second scale uses the existing mip chain; no new sampler.
            vec2 uv=vMaterial.xy*vec2(1.0,2.0)+vec2(.417,.193);
            float h0=texture2D(uMaterials,uv).g;
            float pebble=smoothstep(.64,.82,h0);
            float dye=smoothstep(.60,.86,grain.g);
            float blend=(1.0-smoothstep(5.0,13.0,max(vDepth,0.0)))*
                (1.0-smoothstep(.86,.9999,abs(n.y)));
            vec3 tinted=vColor.rgb*mix(vec3(.90,.88,.86),vec3(1.09,1.07,1.04),dye)*
                mix(.86,1.04,pebble);
            surface=mix(surface,tinted,blend);
            roughness=mix(roughness,mix(.84,.70,pebble),blend);
            // A single extra lookup is sufficient at gameplay scale.
            // Leave geometric normals, diffuse and shadow lookup exact.
        }
#endif
    }
#endif
#if !defined(AINCRAD_ACTORS_ONLY) && !defined(AINCRAD_TERRAIN_ONLY)
    else if(cutStone&&uDetail!=0){
        // Individual dressed blocks already have real joints and bevels.
        // Granular packed noise adds color without another brick course.
        vec4 grain=texture2D(uMaterials,vMaterial.xy);
        float mottling=smoothstep(.57,.86,grain.g);
        surface*=mix(vec3(.79,.80,.81),vec3(1.16,1.13,1.09),mottling);
        if(uDetail==2)surface*=.86+.18*texture2D(uMaterials,vMaterial.xy*3.1).g;
    }
#endif
#ifndef AINCRAD_ENVIRONMENT_ONLY
    else if(material>12.5&&material<13.5){
        // Directional hair grain: the shared periodic texture contains
        // long narrow bark ridges and separate blade noise. Stretch these
        // along the local profile axis, with fine variation in one lookup.
        // Integer circumferential repeats keep the profile seam tileable.
        if(uDetail!=0){
            vec4 hair=texture2D(uMaterials,vMaterial.xy*vec2(2.0,1.0));
            // Grass-channel blade noise contributes broken short fibers,
            // with only a little of the longer ridge signal. This avoids
            // long wood-like streaks on the muzzle and shoulder.
            float strand=smoothstep(.62,.87,.78*hair.r+.22*hair.a);
            surface*=mix(vec3(.76,.73,.70),vec3(1.30,1.23,1.14),strand);
            surface*=.88+.17*hair.g;
        }
        // Soft, broad glancing response rather than a polished leather spot.
        occlusion=.95;
    }
#endif
#if !defined(AINCRAD_ACTORS_ONLY) && !defined(AINCRAD_TERRAIN_ONLY)
    else if(uPhotoMeadow>0&&material>10.5&&material<11.5){
        // Match the original geometry blades to the earthy mossy base.
        surface*=vec3(.83,.87,.80);
    }
    else if(uDetail!=0&&material>9.5&&material<10.5){
        vec3 leaf=texture2D(uCanopy,vMaterial.xy).rgb;
        surface*=mix(vec3(.59,.64,.63),vec3(1.24,1.18,1.04),leaf);
    }
#endif
#ifdef AINCRAD_PHOTO_BARK
    else if(barkWeight>=1.0){
        // The ordinary packed-noise color can be skipped at full weight.
        surface=texture2D(uPhotoDiffuse,barkUv).rgb*
            clamp(vColor.rgb/vec3(93.0,70.0,46.0)*255.0,vec3(.78),vec3(1.2));
    }
#endif
#ifdef AINCRAD_TERRAIN_ONLY
    else if(uDetail!=0){
        vec4 tiles=texture2D(uMaterials,vMaterial.xy);
        float value=grassSurface?tiles.r:tiles.g;
        float strength=grassSurface?1.50:1.30;
        surface*=clamp(1.0+(value-.68)*strength,.45,1.30);
        if(rich){
            if(grassSurface)surface=mix(surface,surface*vec3(1.07,1.0,.91),smoothstep(.66,.85,value));
            else surface*=mix(vec3(.94,.96,.99),vec3(1.035,1.01,.96),smoothstep(.56,.85,value));
        }
    }
#else
    else if(uDetail!=0&&material>0.5&&material<9.5){
        vec4 tiles=texture2D(uMaterials,vMaterial.xy);
        float value=tiles.r;float strength=1.15;
        if(material<1.5){value=tiles.r;strength=1.50;}
        else if(material<2.5){value=tiles.g;strength=1.30;}
        else if(material<3.5){value=tiles.b;strength=1.50;}
        else if(material<4.5){value=tiles.a;strength=1.3;}
        else if(material<5.5){value=tiles.r;strength=1.15;}
        else if(material<6.5){value=tiles.a;strength=.45;}
        else if(material<7.5){value=tiles.g;strength=.65;}
        else if(material<8.5){value=tiles.g;strength=.25;}
        else{value=tiles.r;strength=.12;}
        surface*=clamp(1.0+(value-.68)*strength,.45,1.30);
        #ifndef AINCRAD_ACTORS_ONLY
        if(rich){
            // Warm gravel, cool deep masonry joints and less saturated grass
            // in dry patches. Vary modestly rather than baking in lighting.
            if(material<1.5)surface=mix(surface,surface*vec3(1.07,1.0,.91),smoothstep(.66,.85,value));
            else if(material<2.5)surface*=mix(vec3(.94,.96,.99),vec3(1.035,1.01,.96),smoothstep(.56,.85,value));
            else if(material<3.5)surface*=mix(vec3(.82,.85,.89),vec3(1.05,1.02,.96),smoothstep(.38,.83,value));
            else surface*=mix(vec3(.84,.90,.94),vec3(1.10,1.02,.88),smoothstep(.43,.81,value));
        }
        #endif
    }
#endif
#ifdef AINCRAD_PHOTO_BARK
    if(barkWeight>0.0&&barkWeight<1.0){
        vec3 photoColor=texture2D(uPhotoDiffuse,barkUv).rgb*
            clamp(vColor.rgb/vec3(93.0,70.0,46.0)*255.0,vec3(.78),vec3(1.2));
        surface=mix(surface,photoColor,barkWeight);
    }
#endif
#if defined(AINCRAD_STONE_WEATHER) && !defined(AINCRAD_ACTORS_ONLY)
    if(uDetail==2&&(cutStone||(material>2.5&&material<3.5)))
        weatherStone(vPosition,vDepth,surface,roughness,occlusion);
#endif
#ifndef AINCRAD_ENVIRONMENT_ONLY
    if(eyeBlend>0.0){
        // Preserve dark pupil and authored iris, modestly neutralize
        // and brighten the light sclera only. No texture fetch.
        float sclera=smoothstep(.38,.67,surface.r);
        float iris=smoothstep(.12,.22,surface.r)*(1.0-smoothstep(.33,.47,surface.r));
        // The baked brown iris is distinguishable from the near-black
        // pupil by its vertex pigmentation; lift only this range so the
        // natural ring remains legible, without changing geometry.
        surface*=mix(vec3(1.0),vec3(1.42,1.35,1.26),eyeBlend*iris);
        surface*=mix(vec3(1.0),vec3(1.07,1.10,1.13),eyeBlend*sclera);
    }
#endif
#ifndef AINCRAD_ACTORS_ONLY
    // Static scenic and meadow Grass carry sky visibility in vertex alpha.
    // It is opaque in every pass, and alpha=1 preserves open ground,
    // lower tiers and legacy static backdrop. The direct lobe and
    // shadow-map lookup remain untouched; no added texture or geometry.
    if(uDetail==2&&grassSurface)occlusion*=vColor.a;
#endif
    vec3 base=surface*surface; // approximate linear conversion
    vec3 ambient=mix(AIN_GROUND,AIN_SKY,hemi);
#if defined(AINCRAD_MICROFACET_METAL) && !defined(AINCRAD_ENVIRONMENT_ONLY)
    // Preserve every other material and lower-preset lighting exactly.
    if(forged&&uDetail==2){
#ifdef AINCRAD_FORGE_DETAIL
        vec3 reflected=forgedReflection(base,alloyNormal,viewDir,L,alloyDirect,ambient,occlusion,roughness);
#else
        vec3 reflected=forgedReflection(base,n,viewDir,L,direct,ambient,occlusion,roughness);
#endif
        gl_FragColor=vec4(resolveOpaque(reflected,vDepth,uAtmosphere),1.0);
        return;
    }
#endif
    vec3 lit=base*(ambient*occlusion+direct*AIN_SUN);
#ifdef AINCRAD_TERRAIN_ONLY
    float spec=max(dot(n,normalize(L+viewDir)),0.0);
#else
    float spec=(material>10.5&&material<11.5)?0.0:max(dot(n,normalize(L+viewDir)),0.0);
#endif
    spec*=spec;spec*=spec;
    float wide=spec;spec*=spec;spec*=spec;
    spec=mix(spec,wide,roughness)*direct*mix(.23,.025,roughness);
    #ifndef AINCRAD_ENVIRONMENT_ONLY
    if(humanSkin&&uDetail==2){
        // Bounded skin-specific diffuse wrap and warm bounce. This is a
        // single-layer approximation, not a screen-space scattering pass.
        // Warm terminator redistribution is limited by the existing
        // geometric sun gate and shadow-map visibility; it cannot light
        // an unlit backface or bypass an occluder. The independent
        // low-frequency bounce softens shadowed complexion consistently.
        float wrap=max(0.0,(dot(n,L)+.22)/1.22);
        float scatter=max(0.0,wrap-sun)*visibility*smoothstep(.015,.12,sun);
        lit+=base*(scatter*vec3(.90,.46,.27)+
                    vec3(.115,.090,.075)*(1.0-hemi*.35));
        // Restrained dielectric grazing response, not metallic colored
        // reflection or a waxy white highlight. No additional samples.
        float edge=1.0-max(dot(n,viewDir),0.0);
        spec=spec*.66+.025*edge*edge*direct;
    }
    if(eyeBlend>0.0){
        // Restrained corneal sheen: a tight neutral sun highlight is
        // gated by existing shadow visibility, plus a small cool sky
        // reflection from the reflected viewing direction. Leave
        // geometric normals, color of the iris, and diffuse gate intact.
        float nV=max(dot(n,viewDir),0.0),edge=1.0-nV;
        float edge2=edge*edge;
        vec3 reflection=reflect(-viewDir,n);
        float sky=smoothstep(.12,.82,reflection.y)*(.006+.012*edge2*edge2);
        // A small neutral reflected upper-sky patch gives the iris
        // a localized catchlight even when the sun is behind the face.
        // It lives in world light space, not on the camera or texture,
        // and is sharply bounded to avoid a glowing eye in shade.
        float skySpot=max(dot(reflection,vec3(-.35,.90,.25)),0.0);
        skySpot*=skySpot;skySpot*=skySpot;skySpot*=skySpot;skySpot*=skySpot;
        sky+=.043*skySpot*mix(.35,1.0,visibility);
        float highlight=max(dot(n,normalize(L+viewDir)),0.0);
        highlight*=highlight;highlight*=highlight;highlight*=highlight;
        highlight*=highlight;highlight*=highlight; // 32
        lit+=eyeBlend*smoothstep(0.0,.14,nV)*(sky*vec3(.78,.89,1.0)+.22*direct*highlight*vec3(1.0,.96,.89));
        spec*=1.0-.72*eyeBlend;
    }
    if(forged){
        // Restrained broad sky reflection on the worn metal; no chrome-like
        // white blobs. Keep the ordinary light/shadow visibility intact.
        float grazing=1.0-max(dot(n,viewDir),0.0);
        lit+=base*vec3(.08,.11,.14)*grazing*grazing*hemi;
        spec*=.78;
    }
    if(material>12.5&&material<13.5){
        float grazing=1.0-max(dot(n,viewDir),0.0);
        spec*=.18;
        lit+=base*vec3(.17,.13,.09)*(grazing*grazing)*direct;
    }
    #endif
    lit+=spec*vec3(1.0,0.92,0.78);
    gl_FragColor=vec4(resolveOpaque(lit,vDepth,uAtmosphere),1.0);
})GLSL";}
// Photo facing on continuous vertical tower shafts. Uses the same
// packed light visibility and scene projection as ordinary opaque world.
inline std::string stoneFragment(bool weather=false){return std::string(precision)+daylightPreamble(contrastDaylight)+R"GLSL(
uniform sampler2D uStoneColor,uStoneDetail,uShadowMap;
uniform mediump int uStoneTier,uShadowQuality,uAtmosphere;
uniform mediump vec2 uShadowTexel;
uniform mediump vec3 uEye;
varying mediump vec4 vColor;
varying mediump vec3 vNormal,vPosition;
varying mediump float vDepth;
)GLSL"+lightVarying+packedShadowTap+weightedShadow+shadowSampling+aerialPerspective+opaqueAerialResolve()+(weather?std::string(stoneWeather)+"#define AINCRAD_STONE_WEATHER 1\n":"")+R"GLSL(void main(){
    vec3 n=normalize(vNormal),L=normalize(vec3(-.42,.82,-.27));
    float sun=max(dot(n,L),0.0),visibility=shadowVisibility(n,L,sun);
    float direct=sun*visibility,roughness=.82,occlusion=1.0;
    // Wall normals are perpendicular to X or Z, with world-positive
    // U and Y-up V matching the source GL normal-map convention.
    bool xFace=abs(n.x)>abs(n.z);
    vec2 uv=(xFace?vPosition.zy:vPosition.xy)*.5; // one 2 m tile
    if(uStoneTier==2){
        vec4 detail=texture2D(uStoneDetail,uv);
        vec2 xy=(detail.rg*255.0-128.0)/127.0*.84;
        vec3 T=xFace?vec3(0.0,0.0,1.0):vec3(1.0,0.0,0.0);
        vec3 B=vec3(0.0,1.0,0.0);
        n=normalize(T*xy.x+B*xy.y+n*sqrt(max(.02,1.0-dot(xy,xy))));
        roughness=clamp(detail.b,.18,1.0);occlusion=mix(.62,1.0,detail.a);
        direct=max(dot(n,L),0.0)*visibility*smoothstep(0.0,.16,sun);
    }
    // Actual albedo, lightly cooled to pair with the original stone trim.
    // Retain only a small amount of the existing authored face tint.
    vec3 tint=mix(vec3(1.0),clamp(vColor.rgb/vec3(.60,.60,.557),vec3(.70),vec3(1.0)),.38);
    vec3 surface=texture2D(uStoneColor,uv).rgb*vec3(.90,.94,1.00)*tint;
#ifdef AINCRAD_STONE_WEATHER
    if(uStoneTier==2)weatherStone(vPosition,vDepth,surface,roughness,occlusion);
#endif
    float hemi=.5+.5*n.y;
    vec3 ambient=mix(AIN_GROUND,AIN_SKY,hemi);
    vec3 lit=surface*surface*(ambient*occlusion+direct*AIN_SUN);
    vec3 viewDir=normalize(uEye-vPosition);
    float spec=max(dot(n,normalize(L+viewDir)),0.0);
    spec*=spec;spec*=spec;
    float wide=spec;spec*=spec;spec*=spec;
    spec=mix(spec,wide,roughness)*direct*mix(.23,.025,roughness);
    lit+=spec*vec3(1.0,.92,.78);
    gl_FragColor=vec4(resolveOpaque(lit,vDepth,uAtmosphere),1.0);
})GLSL";}
// Compact instanced opaque foliage. Only the shared tuft geometry is
// per-vertex; the four standard attributes carry local position, origin,
// rotation/size and normalized per-instance color. No material sampling.
inline std::string grassVertex(bool lighting=false,bool sky=false,bool pigment=false){return std::string(lighting?"#define AINCRAD_BLADE_LIGHT 1\n":"")+(sky?"#define AINCRAD_GRASS_SKY 1\n":"")+(pigment?"#define AINCRAD_BLADE_PIGMENT 1\n":"")+daylightPreamble(contrastDaylight)+R"GLSL(attribute vec3 aPosition;
attribute vec3 aNormal;
attribute vec4 aColor;
attribute vec4 aMaterial;
#ifdef AINCRAD_BLADE_PIGMENT
attribute vec2 aRotation; // blade-local pigment UV
varying mediump vec2 vBladeUv;
#endif
#ifdef AINCRAD_BLADE_LIGHT
attribute vec4 aInstance; // authored local normal + stable blade tint
varying mediump vec3 vBladeSun;
#endif
uniform mediump vec3 uEye,uRight,uUp,uForward;
uniform mediump vec2 uProjection;
uniform mediump float uWind;
uniform mediump int uPhotoMeadow;
#ifdef AINCRAD_GRASS_SKY
uniform mediump int uGrassSky;
varying mediump vec4 vGrass;
#define GRASS_RGB vGrass.rgb
#else
varying mediump vec3 vGrass;
#define GRASS_RGB vGrass
#endif
varying mediump float vDepth;
)GLSL"+lightVarying+lightCoordinates+R"GLSL(void main(){
    vec2 local=aPosition.xz*aColor.z;
    vec2 rotated=vec2(aColor.x*local.x+aColor.y*local.y,-aColor.y*local.x+aColor.x*local.y);
    float bend=aPosition.y*aPosition.y;
    float wave=uWind+aNormal.x*.43+aNormal.z*.31;
    vec2 wind=vec2(.042*sin(wave),.022*cos(wave))*bend;
    vec3 p=aNormal+vec3(rotated.x+wind.x,aPosition.y*aColor.w,rotated.y+wind.y);
    vShadow=lightCoordinates(p);
#ifdef AINCRAD_BLADE_PIGMENT
    vBladeUv=aRotation;
#endif
#ifdef AINCRAD_GRASS_SKY
    vGrass.a=uGrassSky!=0?aMaterial.a:1.0;
#endif
    GRASS_RGB=aMaterial.rgb*mix(.60,1.13,clamp(aPosition.y,0.0,1.0));
    if(uPhotoMeadow>0)GRASS_RGB*=vec3(.83,.87,.80);
#ifdef AINCRAD_BLADE_LIGHT
    // Inverse scale and yaw transform the blade normal. The y derivative
    // of the same quadratic wind shear tilts the normal with the tip.
    // All directional/transmitted light is evaluated once per vertex;
    // no new per-instance data, texture fetch or per-fragment normal.
    // Multiply the inverse-transpose by the common positive
    // width*height factor before normalizing: no size reciprocals.
    vec2 nr=vec2(aColor.x*aInstance.x+aColor.y*aInstance.z,-aColor.y*aInstance.x+aColor.x*aInstance.z);
    vec2 slope=vec2(.084*sin(wave),.044*cos(wave))*aPosition.y;
    vec3 N=normalize(vec3(nr.x*aColor.w,aInstance.y*aColor.z-dot(nr,slope),nr.y*aColor.w));
    const vec3 L=normalize(vec3(-.42,.82,-.27));
    float incidence=abs(dot(N,L)); // two sided blades, no normal-sign popping
    float direct=mix(.48,1.00,incidence);
    float transmit=.20*(1.0-incidence);
    vBladeSun=direct*AIN_SUN+transmit*vec3(.32,.55,.12);
    float tip=smoothstep(.48,.95,aPosition.y);
    GRASS_RGB*=aInstance.w*mix(vec3(.98,1.00,.98),vec3(1.06,1.02,.86),tip);
#endif
    vec3 d=p-uEye;float z=dot(d,uForward);
    const float n=.42,f=180.0;
    gl_Position=vec4(dot(d,uRight)*uProjection.x,dot(d,uUp)*uProjection.y-z*.04,
        (f+n)/(f-n)*z-2.0*f*n/(f-n),z);
    vDepth=z;
})GLSL";}
inline std::string grassFragment(bool lighting=false,bool sky=false,bool pigment=false,bool linearAerial=true){return std::string(lighting?"#define AINCRAD_BLADE_LIGHT 1\n":"")+(sky?"#define AINCRAD_GRASS_SKY 1\n":"")+(pigment?"#define AINCRAD_BLADE_PIGMENT 1\n":"")+(linearAerial&&!pigment?"#define AINCRAD_LINEAR_GRASS_AERIAL 1\n":"")+precision+daylightPreamble(contrastDaylight)+R"GLSL(uniform sampler2D uShadowMap;
#ifdef AINCRAD_BLADE_PIGMENT
uniform sampler2D uBladePigment;
varying mediump vec2 vBladeUv;
#endif
uniform mediump int uShadowQuality,uAtmosphere;
uniform mediump vec2 uShadowTexel;
#ifdef AINCRAD_GRASS_SKY
varying mediump vec4 vGrass;
#define GRASS_RGB vGrass.rgb
#define GRASS_AMBIENT (AIN_SKY*vGrass.a)
#else
varying mediump vec3 vGrass;
#define GRASS_RGB vGrass
#define GRASS_AMBIENT AIN_SKY
#endif
varying mediump float vDepth;
#ifdef AINCRAD_BLADE_LIGHT
varying mediump vec3 vBladeSun;
#endif
)GLSL"+lightVarying+packedShadowTap+weightedShadow+R"GLSL(float tap(vec2 p,float receiver){
    vec2 d=texture2D(uShadowMap,p).rg;
    return step(receiver,d.r+d.g/255.0);
}
float visibility(vec3 L){
    if(uShadowQuality==0||vShadow.z<=0.0||vShadow.z>=1.0||vShadow.x<=0.0||vShadow.x>=1.0||vShadow.y<=0.0||vShadow.y>=1.0)return 1.0;
    vec3 R=normalize(cross(vec3(0.0,1.0,0.0),L));
    vec3 U=cross(L,R);vec2 grad=(68.0/120.0)*vec2(R.y,U.y)/max(L.y,.1);
    float receiver=vShadow.z-(.00115+.00085*(1.0-L.y));
    vec2 o=uShadowTexel*.75;
    float v;
    if(uShadowQuality==2){
#if defined(AINCRAD_BILINEAR_SHADOW) && defined(GL_FRAGMENT_PRECISION_HIGH)
        v=weightedShadow(vShadow.xy,receiver,grad);
#else
        vec2 a=vec2(-o.x,-o.y),b=vec2(o.x,-o.y),c=vec2(-o.x,o.y),d=o;
        v=.25*(tap(vShadow.xy+a,receiver+dot(grad,a))+tap(vShadow.xy+b,receiver+dot(grad,b))+
            tap(vShadow.xy+c,receiver+dot(grad,c))+tap(vShadow.xy+d,receiver+dot(grad,d)));
#endif
    }else v=tap(vShadow.xy,receiver);
    return mix(v,1.0,smoothstep(.45,.50,max(abs(vShadow.x-.5),abs(vShadow.y-.5))));
}
)GLSL"+aerialPerspective+R"GLSL(void main(){
    vec3 L=normalize(vec3(-.42,.82,-.27));
    vec3 base=GRASS_RGB*GRASS_RGB;
#ifdef AINCRAD_BLADE_LIGHT
    // Interpolated directional leaf response; preserve the existing
    // shadow lookup and root-to-tip pigment.
    vec3 linearLight=max(base*(GRASS_AMBIENT+visibility(L)*vBladeSun),vec3(0.0));
#else
    float direct=L.y*visibility(L);
    // Leaf roots and tips have original tonal variation; a softly
    // upward diffuse normal avoids metallic specular and extra samplers.
    vec3 linearLight=max(base*(GRASS_AMBIENT+direct*AIN_SUN),vec3(0.0));
#endif
#if defined(AINCRAD_LINEAR_GRASS_AERIAL) && defined(GL_FRAGMENT_PRECISION_HIGH)
    // In clear-aerial mode the existing grass light is already linear.
    // Applying sqrt and immediately squaring it again before mixing
    // with the squared horizon has no visual purpose. Keep exact
    // optical density and horizon, resolve once after that mix.
    // Optional photo-pigment and mediump fallback stay on the reference.
    if(uAtmosphere==2){
        float z=max(vDepth,0.0);
        float optical=.0065*max(z-3.0,0.0)+.006*max(z-25.0,0.0);
        if(optical>0.0){
            const vec3 horizon=vec3(.65,.765,.82);
            linearLight=mix(linearLight,horizon*horizon,1.0-exp(-optical));
        }
        gl_FragColor=vec4(sqrt(linearLight),1.0);
        return;
    }
#endif
    vec3 srgb=sqrt(linearLight);
#ifdef AINCRAD_BLADE_PIGMENT
    // Relative source pigment: 128 is neutral, no alpha test, normal
    // or geometry change. Preserve instance palette and lighting.
    float weight=1.0-smoothstep(12.0,24.0,max(vDepth,0.0));
    if(weight>0.0){
        vec3 pigment=texture2D(uBladePigment,vBladeUv).rgb*(255.0/128.0);
        srgb*=mix(vec3(1.0),pigment,.82*weight);
    }
#endif
    gl_FragColor=vec4(applyAerial(srgb,vDepth,uAtmosphere),1.0);
})GLSL";}
// Alpha testing is deliberately isolated from the opaque world and grass.
inline std::string leafFragment(){return std::string(precision)+daylightPreamble(contrastDaylight)+R"GLSL(
uniform sampler2D uLeaves,uShadowMap;
uniform mediump int uShadowQuality,uAtmosphere,uPhotoLeaf;
varying mediump vec4 vColor,vMaterial;
varying mediump vec3 vNormal;
varying mediump float vDepth;
)GLSL"+lightVarying+aerialPerspective+R"GLSL(void main(){
    vec4 leaf=texture2D(uLeaves,vMaterial.xy);
    if(leaf.a<.5)discard;
    vec3 L=normalize(vec3(-.42,.82,-.27));
    vec3 N=normalize(vNormal+vec3(0.0,.45,0.0));
    float diffuse=max(dot(N,L),0.0);
    float transmission=.20*max(-dot(N,L),0.0);
    float shadow=1.0;
    if(uShadowQuality!=0&&vShadow.z>0.0&&vShadow.z<1.0&&vShadow.x>0.0&&vShadow.x<1.0&&vShadow.y>0.0&&vShadow.y<1.0){
        vec2 d=texture2D(uShadowMap,vShadow.xy).rg;
        shadow=mix(.45,1.0,step(vShadow.z-.002,d.r+d.g/255.0));
        shadow=mix(shadow,1.0,smoothstep(.45,.50,max(abs(vShadow.x-.5),abs(vShadow.y-.5))));
    }
    // Photo RGB is actual foliage albedo; the old RGB texture is a
    // relative multiplier. Keep their color spaces independent.
    vec3 base=uPhotoLeaf!=0?leaf.rgb*clamp(vColor.rgb/vec3(.30,.43,.20),vec3(0.0),vec3(1.25))*.91:vColor.rgb*leaf.rgb;
    vec3 rgb=base*sqrt(AIN_LEAF_SKY+shadow*(diffuse+transmission)*AIN_LEAF_SUN);
    gl_FragColor=vec4(applyAerial(rgb,vDepth,uAtmosphere),1.0);
})GLSL";}
// Shared foliage fragment with a compact instanced fern vertex layout.
// No alpha discard or extra sampler in the opaque world program.
inline std::string fernVertex(){return std::string(R"GLSL(
attribute vec3 aPosition,aNormal;
attribute vec2 aMaterial,aRotation;
attribute vec4 aInstance;
uniform mediump vec3 uEye,uRight,uUp,uForward;
uniform mediump vec2 uProjection;
varying mediump vec4 vColor,vMaterial;
varying mediump vec3 vNormal;
varying mediump float vDepth;
)GLSL")+lightVarying+lightCoordinates+R"GLSL(
vec3 rotateY(vec3 p){return vec3(aRotation.x*p.x+aRotation.y*p.z,p.y,-aRotation.y*p.x+aRotation.x*p.z);}
void main(){
    vec3 p=aInstance.xyz+rotateY(aPosition)*aInstance.w;
    vShadow=lightCoordinates(p);
    vNormal=rotateY(aNormal);
    vColor=vec4(.30,.43,.20,1.0);vMaterial=vec4(aMaterial,0.0,1.0);
    vec3 d=p-uEye;
    float z=dot(d,uForward);
    const float n=.42,f=180.0;
    gl_Position=vec4(dot(d,uRight)*uProjection.x,
       dot(d,uUp)*uProjection.y-z*.04,
       (f+n)/(f-n)*z-2.0*f*n/(f-n),z);
    vDepth=z;
}
)GLSL";}
// Lightweight opaque material for noncasting distant woodland. Keeps
// ordinary world depth/fog and uses the existing bark/canopy samplers.
inline std::string forestVertex(){return R"GLSL(
attribute vec3 aPosition,aNormal;
attribute vec4 aColor,aInstance;
attribute vec2 aMaterial,aRotation;
uniform mediump vec3 uEye,uRight,uUp,uForward;
uniform mediump vec2 uProjection;
varying mediump vec4 vColor;
varying mediump vec2 vUv;
varying mediump vec3 vNormal;
varying mediump float vDepth;
vec3 rotateY(vec3 p){return vec3(aRotation.x*p.x+aRotation.y*p.z,p.y,-aRotation.y*p.x+aRotation.x*p.z);}
void main(){
    vec3 p=aInstance.xyz+rotateY(aPosition)*aInstance.w;
    vNormal=rotateY(aNormal);vColor=aColor;vUv=aMaterial;
    vec3 d=p-uEye;
    float z=dot(d,uForward);
    const float n=.42,f=180.0;
    gl_Position=vec4(dot(d,uRight)*uProjection.x,
       dot(d,uUp)*uProjection.y-z*.04,
       (f+n)/(f-n)*z-2.0*f*n/(f-n),z);
    vDepth=z;
}
)GLSL";}
inline std::string forestFragment(){return std::string(precision)+daylightPreamble(contrastDaylight)+R"GLSL(
uniform sampler2D uMaterials,uCanopy;
uniform mediump int uAtmosphere;
varying mediump vec4 vColor;
varying mediump vec2 vUv;
varying mediump vec3 vNormal;
varying mediump float vDepth;
)GLSL"+aerialPerspective+R"GLSL(void main(){
    vec3 n=normalize(vNormal),L=normalize(vec3(-.42,.82,-.27));
    vec3 surface=vColor.rgb;
    if(vColor.a>.5){
        vec3 leaf=texture2D(uCanopy,vUv).rgb;
        surface*=mix(vec3(.59,.64,.63),vec3(1.24,1.18,1.04),leaf);
    }else{
        float bark=texture2D(uMaterials,vUv).a;
        surface*=clamp(1.0+(bark-.68)*1.3,.45,1.30);
    }
    float hemi=.5+.5*n.y,sun=max(dot(n,L),0.0);
    vec3 ambient=mix(AIN_GROUND,AIN_SKY,hemi);
    vec3 rgb=surface*sqrt(ambient+sun*AIN_SUN);
    gl_FragColor=vec4(applyAerial(rgb,vDepth,uAtmosphere),1.0);
}
)GLSL";}
// Ultra-distant view-dependent impostors retain original diffuse and local
// normal fields separately. Alpha-weighted textures prevent dark mip seams.
inline std::string forestImpostorVertex(){return R"GLSL(
attribute vec2 aPosition,aMaterial,aRotation;
attribute vec4 aInstance;
uniform mediump vec3 uEye,uRight,uUp,uForward;
uniform mediump vec2 uProjection;
uniform mediump float uVariant,uTileResolution;
varying mediump vec2 vUv,vRotation;
varying mediump float vDepth;
void main(){
    vec2 toward=uEye.xz-aInstance.xz;
    vec2 dir=toward/max(length(toward),.001);
    vec2 local=vec2(dot(dir,vec2(aRotation.x,-aRotation.y)),
                    dot(dir,vec2(aRotation.y,aRotation.x)));
    float z=abs(local.y)<.0001?(local.y<0.0?-.0001:.0001):local.y;
    float octant=mod(floor(atan(local.x,z)*1.273239545+.5)+8.0,8.0);
    float tile=uVariant*8.0+octant;
    vec2 tileXY=vec2(mod(tile,4.0),floor(tile/4.0));
    vUv=(tileXY*uTileResolution+vec2(.5)+aMaterial*(uTileResolution-1.0))/(4.0*uTileResolution);
    vec3 right=vec3(-dir.y,0.0,dir.x);
    vec3 p=aInstance.xyz+(right*aPosition.x+vec3(0.0,aPosition.y,0.0))*aInstance.w;
    vRotation=aRotation;
    vec3 d=p-uEye;
    float depth=dot(d,uForward);
    const float n=.42,f=180.0;
    gl_Position=vec4(dot(d,uRight)*uProjection.x,dot(d,uUp)*uProjection.y-depth*.04,
        (f+n)/(f-n)*depth-2.0*f*n/(f-n),depth);
    vDepth=depth;
}
)GLSL";}
inline std::string forestImpostorFragment(bool scaledNormal=false){return std::string(precision)+daylightPreamble(contrastDaylight)+(scaledNormal?"#define AINCRAD_SCALED_IMPOSTOR_NORMAL 1\n":"")+R"GLSL(
uniform sampler2D uAtlasColor,uAtlasNormal;
uniform mediump int uAtmosphere;
varying mediump vec2 vUv,vRotation;
varying mediump float vDepth;
)GLSL"+aerialPerspective+R"GLSL(void main(){
    vec4 a=texture2D(uAtlasColor,vUv);
    if(a.a<.40)discard;
    vec4 b=texture2D(uAtlasNormal,vUv);
#if defined(AINCRAD_SCALED_IMPOSTOR_NORMAL) && defined(GL_FRAGMENT_PRECISION_HIGH)
    // Normalization cancels the positive coverage divisor. Scale the
    // stabilizing bias by the same amount, retaining the decoded direction.
    float coverage=max(b.a,.001);
    vec3 local=b.rgb*2.0-vec3(coverage);
    float bias=.0001*coverage;
#else
    vec3 local=b.rgb/max(b.a,.001)*2.0-1.0;
    float bias=.0001;
#endif
    vec3 n=normalize(vec3(vRotation.x*local.x+vRotation.y*local.z,
        local.y,-vRotation.y*local.x+vRotation.x*local.z)+vec3(0.0,bias,0.0));
    vec3 L=normalize(vec3(-.42,.82,-.27));
    float hemi=.5+.5*n.y,sun=max(dot(n,L),0.0);
    vec3 ambient=mix(AIN_GROUND,AIN_SKY,hemi);
    vec3 rgb=(a.rgb/a.a)*sqrt(ambient+sun*AIN_SUN);
    gl_FragColor=vec4(applyAerial(rgb,vDepth,uAtmosphere),1.0);
}
)GLSL";}
// A separate instanced photo-rock pipeline. Two material samplers and the
// existing shadow sampler, never sampled by the ordinary world shader.
inline std::string scannedRockVertex(bool varied=false){return std::string(varied?"#define AINCRAD_VARIED_ROCKS 1\n":"")+R"GLSL(
attribute vec3 aPosition,aNormal;
attribute vec4 aColor,aInstance;
attribute vec2 aMaterial,aRotation;
uniform mediump vec3 uEye,uRight,uUp,uForward;
uniform mediump vec2 uProjection;
varying mediump vec3 vNormal,vTangent,vPoint;
varying mediump vec2 vUv;
varying mediump float vHand,vDepth;
)GLSL"+lightVarying+lightCoordinates+R"GLSL(
vec3 rotateY(vec3 p){return vec3(aRotation.x*p.x+aRotation.y*p.z,p.y,-aRotation.y*p.x+aRotation.x*p.z);}
void main(){
#ifdef AINCRAD_VARIED_ROCKS
    // Positive diagonal local deformation. The cofactor gives a normal
    // proportional to the inverse transpose without vertex division.
    // Fragment normalization/Gram-Schmidt already reconstruct the basis.
    vec3 shape=vec3(1.0+.20*aRotation.x,.91+.25*aRotation.y,1.0-.20*aRotation.x);
    vec3 p=aInstance.xyz+rotateY(aPosition*shape)*aInstance.w;
    vNormal=rotateY(aNormal*shape.yzx*shape.zxy);vTangent=rotateY(aColor.xyz*shape);
#else
    vec3 p=aInstance.xyz+rotateY(aPosition)*aInstance.w;
    vNormal=rotateY(aNormal);vTangent=rotateY(aColor.xyz);
#endif
    vHand=aColor.w;vUv=aMaterial;
    vPoint=p;vShadow=lightCoordinates(p);
    vec3 d=p-uEye;float z=dot(d,uForward);const float n=.42,f=180.0;
    gl_Position=vec4(dot(d,uRight)*uProjection.x,dot(d,uUp)*uProjection.y-z*.04,
        (f+n)/(f-n)*z-2.0*f*n/(f-n),z);
    vDepth=z;
})GLSL";}
inline std::string scannedRockFragment(){return std::string(precision)+daylightPreamble(contrastDaylight)+R"GLSL(
uniform sampler2D uRockColor,uRockDetail,uShadowMap;
uniform mediump int uShadowQuality,uRelief,uAtmosphere;
uniform mediump vec3 uEye;
uniform mediump vec2 uShadowTexel;
varying mediump vec3 vNormal,vTangent,vPoint;
varying mediump vec2 vUv;
varying mediump float vHand,vDepth;
)GLSL"+lightVarying+packedShadowTap+weightedShadow+R"GLSL(float tap(vec2 uv,float receiver){
    vec2 d=texture2D(uShadowMap,uv).rg;return step(receiver,d.r+d.g/255.0);
}
)GLSL"+aerialPerspective+opaqueAerialResolve()+R"GLSL(void main(){
    vec3 N=normalize(vNormal),L=normalize(vec3(-.42,.82,-.27));
    float slope=max(dot(N,L),0.0),visibility=1.0;
    if(uShadowQuality!=0&&slope>.045&&vShadow.z>0.0&&vShadow.z<1.0&&vShadow.x>0.0&&vShadow.x<1.0&&vShadow.y>0.0&&vShadow.y<1.0){
        float receiver=vShadow.z-(.0012+.0015*(1.0-slope));
#if defined(AINCRAD_BILINEAR_SHADOW) && defined(GL_FRAGMENT_PRECISION_HIGH)
        if(uShadowQuality==2)visibility=weightedShadow(vShadow.xy,receiver,vec2(0.0));
        else
#endif
        {
            vec2 o=uShadowTexel*.7;
            visibility=.25*(tap(vShadow.xy+o,receiver)+tap(vShadow.xy-o,receiver)+
                tap(vShadow.xy+vec2(o.x,-o.y),receiver)+tap(vShadow.xy+vec2(-o.x,o.y),receiver));
        }
        visibility=mix(visibility,1.0,smoothstep(.45,.50,max(abs(vShadow.x-.5),abs(vShadow.y-.5))));
    }
    vec4 base=texture2D(uRockColor,vUv);
    float rough=.91,occlusion=mix(.58,1.0,base.a);
    if(uRelief!=0){
        vec4 detail=texture2D(uRockDetail,vUv);
        vec2 xy=(detail.rg*255.0-128.0)/127.0*.74;
        vec3 T=normalize(vTangent-N*dot(N,vTangent));
        vec3 B=cross(N,T)*(vHand<0.0?-1.0:1.0);
        N=normalize(T*xy.x+B*xy.y+N*sqrt(max(.02,1.0-dot(xy,xy))));
        rough=clamp(detail.b,.35,1.0);
    }
    float direct=max(dot(N,L),0.0)*visibility*smoothstep(0.0,.16,slope);
    vec3 ambient=mix(AIN_GROUND,AIN_SKY,.5+.5*N.y);
    vec3 lit=base.rgb*base.rgb*(ambient*occlusion+direct*AIN_SUN);
    float spec=max(dot(N,normalize(L+normalize(uEye-vPoint))),0.0);spec*=spec;spec*=spec;
    lit+=spec*direct*mix(.055,.017,rough)*vec3(1.0,.92,.78);
    gl_FragColor=vec4(resolveOpaque(lit,vDepth,uAtmosphere),1.0);
})GLSL";}
inline std::string shadowVertex(){return std::string(R"GLSL(attribute vec3 aPosition;
)GLSL")+lightVarying+lightCoordinates+R"GLSL(void main(){vShadow=lightCoordinates(aPosition);gl_Position=vec4(vShadow*2.0-1.0,1.0);}
)GLSL";}
inline std::string shadowFragment(){return std::string(precision)+lightVarying+R"GLSL(void main(){
    float d=clamp(vShadow.z,0.0,.99998)*255.0;
    gl_FragColor=vec4(floor(d)/255.0,fract(d),0.0,1.0);
}
)GLSL";}
inline constexpr const char* fullscreenVertex=R"GLSL(attribute vec2 aPosition;
varying mediump vec2 vUv;
void main(){vUv=aPosition*.5+.5;gl_Position=vec4(aPosition,0.0,1.0);}
)GLSL";
// Far-depth background: after opaque rendering, only uncovered pixels
// pass LEQUAL. The blit shader keeps its independent ordinary screen quad.
inline constexpr const char* skyVertex=R"GLSL(attribute vec2 aPosition;
varying mediump vec2 vUv;
void main(){vUv=aPosition*.5+.5;gl_Position=vec4(aPosition,1.0,1.0);}
)GLSL";
inline std::string skyFragment(){return std::string(precision)+R"GLSL(uniform mediump vec3 uRight,uUp,uForward;
uniform mediump vec2 uProjection;
uniform mediump int uSkyQuality;
uniform sampler2D uClouds;
varying mediump vec2 vUv;
void main(){
    vec2 q=(vUv*2.0-1.0+vec2(0.0,.04))/uProjection;
    vec3 ray=normalize(uForward+q.x*uRight+q.y*uUp);
    vec3 sunDir=normalize(vec3(-.42,.82,-.27));
    float mu=max(dot(ray,sunDir),0.0),alt=max(ray.y,0.0);
    if(uSkyQuality==0){
        vec3 sky=mix(vec3(.69,.78,.82),vec3(.18,.39,.66),smoothstep(0.0,.75,alt));
        float glow=mu;
        glow*=glow;glow*=glow;glow*=glow;
        gl_FragColor=vec4(sky+glow*vec3(.17,.12,.06),1.0);
        return;
    }
    // Analytic haze/zenith gradient and a bounded sun aureole. The sun
    // uses the actual light direction from the world and shadow shaders.
    vec3 sky=mix(vec3(.65,.765,.82),vec3(.20,.43,.72),1.0-exp(-alt*3.1));
    float glow=mu*mu;glow*=glow;glow*=glow;
    sky+=glow*vec3(.13,.095,.055);
#ifdef GL_FRAGMENT_PRECISION_HIGH
    float sunDisk=smoothstep(.9997,.99991,mu);
#else
    // Keep distinct smoothstep thresholds on mediump-only GLES2 devices.
    float sunDisk=smoothstep(.997,.999,mu);
#endif
    if(uSkyQuality>=4&&ray.y>.015){
        // Two layers, two texture fetches, all billow and directional
        // optical-depth work baked into the periodic cloud field.
        vec2 uv=ray.xz*(.155/(alt+.065))+vec2(.37,.19);
        vec4 cloud=texture2D(uClouds,uv);
        float fade=smoothstep(.015,.16,alt);
        float cover=cloud.r*fade;
        vec2 highUv=ray.xz*(.057/(alt+.10))+vec2(.13,.57);
        float wisps=texture2D(uClouds,highUv).b*.40*fade;
        // Approximate linear radiance compositing. Shaded cloud columns
        // retain cool skylight, sun-exposed boundaries are warmer and a
        // mild forward-scattering lobe illuminates thin edges.
        vec3 cirrus=vec3(.86,.90,.95);
        sky=sqrt(mix(sky*sky,cirrus*cirrus,wisps));
        float exposed=cloud.g;
        float rim=(1.0-cloud.a)*glow;
        vec3 cloudColor=mix(vec3(.51,.58,.68),vec3(1.0,.975,.925),exposed);
        cloudColor+=rim*vec3(.055,.038,.016);
        cloudColor=mix(vec3(.65,.765,.82),cloudColor,smoothstep(.025,.32,alt));
        sky=sqrt(mix(sky*sky,cloudColor*cloudColor,cover));
        sunDisk*=1.0-cover;
    }else if(uSkyQuality>=2&&ray.y>.015){
        // World-direction projected cloud sheet, with horizon fade to avoid
        // grazing-angle sampling artifacts. No per-pixel noise loops.
        vec2 uv=ray.xz*(.13/(alt+.065))+vec2(.37,.19);
        vec3 cloud=texture2D(uClouds,uv).rgb;
        float density=.82*cloud.r+.18*cloud.g;
        float fade=smoothstep(.015,.12,alt);
        float cover=smoothstep(.47,.62,density)*fade;
        vec3 cloudColor=mix(vec3(.62,.69,.78),vec3(.98,.96,.91),
            smoothstep(.46,.76,cloud.r+.045*cloud.g));
        if(uSkyQuality==3){
            // A second independent thin, higher layer, behind cumulus.
            vec2 highUv=ray.xz*(.055/(alt+.10))+vec2(.13,.57);
            float cirrus=texture2D(uClouds,highUv).b;
            float wisps=smoothstep(.57,.78,cirrus)*.32*fade;
            sky=mix(sky,vec3(.86,.90,.94),wisps);
        }
        sky=mix(sky,cloudColor,cover);
        sunDisk*=1.0-cover;
    }
    sky=mix(sky,vec3(1.0,.98,.91),sunDisk);
    gl_FragColor=vec4(sky,1.0);
}
)GLSL";}
inline std::string blitFragment(){return std::string(precision)+R"GLSL(uniform sampler2D uScene;
varying mediump vec2 vUv;
void main(){gl_FragColor=texture2D(uScene,vUv);}
)GLSL";}
// Resolve only coherent staircase corners. Straight edges, flat color and
// alternating fine detail retain the original sample. Five reads, no history.
inline std::string edgeResolveFragment(){return std::string(precision)+R"GLSL(uniform sampler2D uScene;
uniform vec2 uTexel,uOutputTexel;
float brightness(vec3 c){return dot(c,vec3(.25,.65,.10));}
void main(){
    vec2 uv=gl_FragCoord.xy*uOutputTexel;
    vec4 center=texture2D(uScene,uv);
    // Clamped border taps are not real neighboring samples.
    if(uv.x<uTexel.x||uv.y<uTexel.y||uv.x>1.0-uTexel.x||uv.y>1.0-uTexel.y){
        gl_FragColor=center;return;
    }
    vec3 e=texture2D(uScene,uv+vec2(uTexel.x,0.0)).rgb;
    vec3 w=texture2D(uScene,uv-vec2(uTexel.x,0.0)).rgb;
    vec3 n=texture2D(uScene,uv+vec2(0.0,uTexel.y)).rgb;
    vec3 s=texture2D(uScene,uv-vec2(0.0,uTexel.y)).rgb;
    float m=brightness(center.rgb);
    vec2 dx=vec2(brightness(e),brightness(w))-m;
    vec2 dy=vec2(brightness(n),brightness(s))-m;
    bool east=abs(dx.x)>abs(dx.y),north=abs(dy.x)>abs(dy.y);
    float x=east?dx.x:dx.y,y=north?dy.x:dy.y;
    float weak=max(abs(east?dx.y:dx.x),abs(north?dy.y:dy.x));
    float strong=min(abs(x),abs(y));
    // A diagonal step has two adjacent similar samples on its far side,
    // but the two opposing neighbors remain close to the center color.
    float edge=step(0.0,x*y)*smoothstep(.055,.16,strong);
    edge*=1.0-smoothstep(.25,.70,weak/max(strong,.001));
    edge*=1.0-smoothstep(.35,.85,abs(x-y)/max(strong,.001));
    vec3 across=.5*((east?e:w)+(north?n:s));
    gl_FragColor=vec4(mix(center.rgb,across,.1875*edge),center.a);
}
)GLSL";}
inline constexpr const char* uiVertex=R"GLSL(attribute vec2 aPosition;
attribute vec4 aColor;
varying mediump vec4 vColor;
void main(){vColor=aColor;gl_Position=vec4(aPosition,0.0,1.0);}
)GLSL";
inline std::string uiFragment(){return std::string(precision)+R"GLSL(varying mediump vec4 vColor;
void main(){gl_FragColor=vColor;}
)GLSL";}
} // namespace aincrad_render::shaders
