#pragma once
#include <SDL.h>
#include "material.hpp"
#include "ground_asset.hpp"
#include "terrain_filter.hpp"
#include "flora.hpp"
#include "atmosphere.hpp"
#include "mesh.hpp"
#include "static_index.hpp"
#include "instanced_index.hpp"
#include "shadow_index.hpp"
#include "visibility.hpp"
#include "vegetation_lod.hpp"
#include "dense_grass.hpp"
#include "grass_pigment.hpp"
#include "leaf_cards.hpp"
#include "scanned_rock.hpp"
#include "photo_fern.hpp"
#include "distant_forest.hpp"
#include "forest_impostor.hpp"
#include "stone_facing.hpp"
#include "terrain_spans.hpp"
#include "shadow_restore.hpp"
#include "shadow_coverage.hpp"
#include "shaders.hpp"
#include "gpu_timer.hpp"
#include "transient_depth.hpp"
#ifndef SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#endif
#include <SDL_opengles2.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <limits>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Portable GLES2 subset; loaded through SDL, no platform GL linker dependency.
// The owner must keep its SDL GL context current until this object is destroyed.
namespace aincrad_render {
#define AINCRAD_GL_FUNCTIONS(X) \
 X(PFNGLGETSTRINGPROC,GetString) X(PFNGLGETERRORPROC,GetError) X(PFNGLGETINTEGERVPROC,GetIntegerv) \
 X(PFNGLCLEARCOLORPROC,ClearColor) X(PFNGLCLEARPROC,Clear) X(PFNGLVIEWPORTPROC,Viewport) \
 X(PFNGLENABLEPROC,Enable) X(PFNGLDISABLEPROC,Disable) X(PFNGLBLENDFUNCPROC,BlendFunc) \
 X(PFNGLDEPTHMASKPROC,DepthMask) X(PFNGLDEPTHFUNCPROC,DepthFunc) \
 X(PFNGLCREATESHADERPROC,CreateShader) X(PFNGLSHADERSOURCEPROC,ShaderSource) X(PFNGLCOMPILESHADERPROC,CompileShader) \
 X(PFNGLGETSHADERIVPROC,GetShaderiv) X(PFNGLGETSHADERINFOLOGPROC,GetShaderInfoLog) X(PFNGLDELETESHADERPROC,DeleteShader) \
 X(PFNGLCREATEPROGRAMPROC,CreateProgram) X(PFNGLATTACHSHADERPROC,AttachShader) X(PFNGLBINDATTRIBLOCATIONPROC,BindAttribLocation) \
 X(PFNGLLINKPROGRAMPROC,LinkProgram) X(PFNGLGETPROGRAMIVPROC,GetProgramiv) X(PFNGLGETPROGRAMINFOLOGPROC,GetProgramInfoLog) \
 X(PFNGLDELETEPROGRAMPROC,DeleteProgram) X(PFNGLUSEPROGRAMPROC,UseProgram) X(PFNGLGETUNIFORMLOCATIONPROC,GetUniformLocation) \
 X(PFNGLUNIFORM1IPROC,Uniform1i) X(PFNGLUNIFORM1FPROC,Uniform1f) X(PFNGLUNIFORM2FPROC,Uniform2f) X(PFNGLUNIFORM3FPROC,Uniform3f) X(PFNGLUNIFORM4FPROC,Uniform4f) \
 X(PFNGLGENBUFFERSPROC,GenBuffers) X(PFNGLDELETEBUFFERSPROC,DeleteBuffers) X(PFNGLBINDBUFFERPROC,BindBuffer) \
 X(PFNGLBUFFERDATAPROC,BufferData) X(PFNGLENABLEVERTEXATTRIBARRAYPROC,EnableVertexAttribArray) X(PFNGLDISABLEVERTEXATTRIBARRAYPROC,DisableVertexAttribArray) \
 X(PFNGLVERTEXATTRIBPOINTERPROC,VertexAttribPointer) X(PFNGLDRAWARRAYSPROC,DrawArrays) X(PFNGLDRAWELEMENTSPROC,DrawElements) \
 X(PFNGLGENTEXTURESPROC,GenTextures) X(PFNGLDELETETEXTURESPROC,DeleteTextures) X(PFNGLBINDTEXTUREPROC,BindTexture) \
 X(PFNGLGENERATEMIPMAPPROC,GenerateMipmap) X(PFNGLTEXIMAGE2DPROC,TexImage2D) X(PFNGLTEXPARAMETERIPROC,TexParameteri) X(PFNGLACTIVETEXTUREPROC,ActiveTexture) \
 X(PFNGLGENFRAMEBUFFERSPROC,GenFramebuffers) X(PFNGLDELETEFRAMEBUFFERSPROC,DeleteFramebuffers) \
 X(PFNGLBINDFRAMEBUFFERPROC,BindFramebuffer) X(PFNGLFRAMEBUFFERTEXTURE2DPROC,FramebufferTexture2D) \
 X(PFNGLCHECKFRAMEBUFFERSTATUSPROC,CheckFramebufferStatus) X(PFNGLGENRENDERBUFFERSPROC,GenRenderbuffers) \
 X(PFNGLDELETERENDERBUFFERSPROC,DeleteRenderbuffers) X(PFNGLBINDRENDERBUFFERPROC,BindRenderbuffer) \
 X(PFNGLRENDERBUFFERSTORAGEPROC,RenderbufferStorage) X(PFNGLFRAMEBUFFERRENDERBUFFERPROC,FramebufferRenderbuffer) \
 X(PFNGLREADPIXELSPROC,ReadPixels) X(PFNGLFINISHPROC,Finish)
struct Gl {
#define MEMBER(type,name) type name{};
    AINCRAD_GL_FUNCTIONS(MEMBER)
#undef MEMBER
    PFNGLMULTIDRAWARRAYSEXTPROC MultiDrawArrays{};
    PFNGLMULTIDRAWELEMENTSEXTPROC MultiDrawElements{};
    using DrawInstancedProc=void (GL_APIENTRYP)(GLenum,GLint,GLsizei,GLsizei);
    using DrawElementsInstancedProc=void (GL_APIENTRYP)(GLenum,GLsizei,GLenum,const void*,GLsizei);
    using DivisorProc=void (GL_APIENTRYP)(GLuint,GLuint);
    DrawInstancedProc DrawInstanced{};DrawElementsInstancedProc DrawElementsInstanced{};DivisorProc Divisor{};
    using BlitFramebufferProc=void (GL_APIENTRYP)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum);
    BlitFramebufferProc BlitFramebuffer{};
    TransientDepth transientDepth;
    bool wideElements{};
    const char* instancePath{"unavailable"};
    void load(){
#define LOAD(type,name) name=reinterpret_cast<type>(SDL_GL_GetProcAddress("gl" #name));if(!name)throw std::runtime_error("Missing GL function " #name);
        AINCRAD_GL_FUNCTIONS(LOAD)
#undef LOAD
        // Optional extension: a non-null proc alone does not imply that
        // the current GLES context supports it.
        const auto* version=GetString(GL_VERSION);
        const auto* v=version?reinterpret_cast<const char*>(version):"";
        const bool core=std::strncmp(v,"OpenGL ES ",10)==0&&v[10]>='3'&&v[10]<='9';
        wideElements=core||SDL_GL_ExtensionSupported("GL_OES_element_index_uint");
        // Only GLES3 core has the color + depth framebuffer copy contract
        // used below. Do not infer extension support from a non-null proc.
        transientDepth.load(core,SDL_GL_ExtensionSupported("GL_EXT_discard_framebuffer"),SDL_GL_GetProcAddress);
        if(core)BlitFramebuffer=reinterpret_cast<BlitFramebufferProc>(SDL_GL_GetProcAddress("glBlitFramebuffer"));
        const auto instancing=[&](const char* draw,const char* elements,const char* divisor,const char* path){
            const auto d=reinterpret_cast<DrawInstancedProc>(SDL_GL_GetProcAddress(draw));
            const auto a=reinterpret_cast<DivisorProc>(SDL_GL_GetProcAddress(divisor));
            if(d&&a){DrawInstanced=d;DrawElementsInstanced=reinterpret_cast<DrawElementsInstancedProc>(SDL_GL_GetProcAddress(elements));
                Divisor=a;instancePath=path;return true;}
            return false;
        };
        if(!(core&&instancing("glDrawArraysInstanced","glDrawElementsInstanced","glVertexAttribDivisor","GLES3 core"))){
            if(!(SDL_GL_ExtensionSupported("GL_EXT_instanced_arrays")&&instancing("glDrawArraysInstancedEXT","glDrawElementsInstancedEXT","glVertexAttribDivisorEXT","EXT"))&&
                SDL_GL_ExtensionSupported("GL_ANGLE_instanced_arrays"))
                instancing("glDrawArraysInstancedANGLE","glDrawElementsInstancedANGLE","glVertexAttribDivisorANGLE","ANGLE");
        }
        if(SDL_GL_ExtensionSupported("GL_EXT_multi_draw_arrays")){
            MultiDrawArrays=reinterpret_cast<PFNGLMULTIDRAWARRAYSEXTPROC>(SDL_GL_GetProcAddress("glMultiDrawArraysEXT"));
            MultiDrawElements=reinterpret_cast<PFNGLMULTIDRAWELEMENTSEXTPROC>(SDL_GL_GetProcAddress("glMultiDrawElementsEXT"));
        }
    }
};
#undef AINCRAD_GL_FUNCTIONS

class Gpu {
    Gl gl;
    GpuTimer timer;
    GLuint program{},shadowProgram{},skyProgram{},blitProgram{},edgeResolveProgram{},uiProgram{},quad{},treeMesh{},staticMeshes[2]{},shadowMeshes[2]{},stream{},indexStream{},ui{},framebuffer{},color{},depth{},materialTexture{},defaultFramebuffer{};
    GLuint shadowFramebuffer{},shadowTexture{},shadowDepth{},reliefTextures[2]{},canopyTexture{},cloudTexture{},volumeCloudTexture{},photoTextures[2]{},meadowTextures[2]{};
    int shadowSize{},activeShadow{},activePhoto{},activeMeadow{},activeSky{};
    bool volumeCloudReady{},volumeCloudRequested{true};
    GLuint staticShadowFramebuffer{},staticShadowColor{},staticShadowDepth{};
    int staticShadowSize{};
    unsigned staticShadowKey{};
    bool staticShadowValid{},staticShadowFailed{},staticShadowRequested{true},partialShadowRequested{};
    shadow_restore::State liveShadowRestore;
    unsigned staticShadowBakes{},staticShadowCopies{},staticShadowFullDraws{},staticShadowPartialCopies{},staticShadowEmptyRestores{};
    std::uint64_t staticShadowVertices{},staticShadowCopiedPixels{};
    // GLES3 enums are not included by the portable SDL GLES2 headers.
    static constexpr GLenum readFramebuffer=0x8CA8,drawFramebuffer=0x8CA9,rgba8=0x8058;
    GLuint rockProgram{},rockTemplates[3]{},rockStreams[3]{},rockTextures[2]{},rockStatic{},rockCasters{};
    GLsizei rockCounts[3]{},rockUnique[3]{},rockStaticCount{},rockCasterCount{};
    GLuint rockElements[3]{};
    bool rockTemplateIndexRequested{true};
    std::size_t rockIndexedDraws{},rockTemplateInputs{},rockTemplateBefore{},rockTemplateAfter{};
    std::vector<SpatialRange> rockStaticRanges;
    std::vector<scanned_rock::Placement> rockPlacements;
    scanned_rock::Selection rockSelection;
    std::array<std::vector<scanned_rock::Instance>,3> rockUploaded;
    struct RockUniforms{GLint eye,right,up,forward,projection,shadow,shadowTexel,relief,atmosphere;} rockU{};
    bool rockReady{},activeRock{},rockVaried{};
    std::size_t rockInstances{},rockTriangles{},rockDraws{},rockBytes{};
    GLuint leafProgram{},leafMesh{},leafTexture{},airyTreeMesh{},airyLeafMesh{};
    std::vector<VegetationObject> airyTrees;
    std::vector<leaf_cards::Object> airyLeafRanges;
    VegetationSelection coverOnlySelection;
    bool airyReady{},activeAiry{};
    std::vector<leaf_cards::Object> leafRanges;
    struct LeafUniforms{GLint eye,right,up,forward,projection,shadow,atmosphere;} leafU{};
    GLuint fernProgram{},fernTemplates[4]{},fernStreams[4]{},fernTexture{},fernStatic{};
    GLsizei fernCounts[4]{},fernUnique[4]{},fernStaticCount{};
    GLuint fernElements[4]{};
    bool fernTemplateIndexRequested{true};
    std::size_t fernIndexedDraws{},fernTemplateInputs{},fernTemplateBefore{},fernTemplateAfter{};
    std::vector<SpatialRange> fernStaticRanges;
    std::vector<photo_fern::Placement> fernPlacements;
    photo_fern::Selection fernSelection;
    std::array<std::vector<photo_fern::Instance>,4> fernUploaded;
    LeafUniforms fernU{};
    bool fernReady{};
    std::size_t fernInstances{},fernTriangles{},fernDraws{},fernBytes{};
    GLuint forestProgram{},forestTemplates[distant_forest::templateCount]{},forestStreams[distant_forest::templateCount]{};
    GLsizei forestCounts[distant_forest::templateCount]{},forestUnique[distant_forest::templateCount]{},forestRichMidCount{},forestBroadMidCount{},forestRichMidUnique{},forestBroadMidUnique{};
    GLuint forestElements[distant_forest::templateCount]{},forestIndexedSource[distant_forest::templateCount]{},
        forestRichMidElements{},forestBroadMidElements{},forestRichMidSource{},forestBroadMidSource{};
    bool forestTemplateIndexRequested{true},forestCardIndexRequested{};
    std::size_t forestTemplateBefore{},forestTemplateAfter{},forestImpostorBefore{},forestImpostorAfter{},forestIndexedDraws{},forestTemplateInputs{};
    GLuint forestRichMid{},forestBroadMid{};
    struct ForestUniforms{GLint eye,right,up,forward,projection,atmosphere;} forestU{};
    std::vector<distant_forest::Placement> forestPlacements;
    distant_forest::Selection forestSelection;
    std::array<std::vector<distant_forest::Instance>,distant_forest::templateCount> forestUploaded;
    bool forestReady{},fullForestLod{},forestImpostorReady{},naturalForestAtlas{},wideForestRequested{},forestHighAtlasReady{};
    GLuint forestImpostorProgram{},forestImpostorTextures[2]{},forestHighImpostorTextures[2]{},forestImpostorQuads[2]{},forestImpostorElements[2]{};
    GLsizei forestImpostorCounts[2]{},forestImpostorUnique[2]{};
    std::array<forest_impostor::Extent,2> forestImpostorExtent{};
    ForestUniforms forestImpostorU{};
    GLint forestVariant{},forestTileResolution{};
    std::array<float,2> forestImpostorRadius{};
    std::size_t forestImpostors{};
    std::size_t forestInstances{},forestTriangles{},forestDraws{},forestBytes{};
    std::size_t leafVertices{},leafDraws{};
    bool leafReady{},leafPhotoReady{},fineLeafReady{},fineLeafRequested{};
    GLuint grassProgram{},grassTufts[2]{},grassStream[2]{},grassPigmentProgram{},grassPigmentTexture{},grassPigmentUv{};
    std::array<GLsizei,2> grassVertices{},grassUnique{};
    GLuint grassIndexedTufts[2]{},grassElements[2]{},grassIndexedSource[2]{};
    bool grassIndexRequested{true};
    std::size_t grassIndexedDraws{},grassTemplateInputs{};
    std::array<std::uint64_t,2> uploadedGrassRevision{UINT64_MAX,UINT64_MAX};
    struct GrassUniforms{GLint eye,right,up,forward,projection,wind,shadowQuality,shadowTexel,atmosphere,meadow,sky;} grassU{},grassPigmentU{};
    dense_grass::Field grassField;
    dense_grass::Selection grassSelection;
    bool grassReady{},activeDense{},grassLighting{},curvedGrass{true},woodlandSky{},rootContact{true},fineGrass{},seamlessGrass{},spreadGrass{},scenicGrass{},grassPigmentReady{},grassBakedReady{};
    std::size_t grassDraws{},grassInstances{},grassTriangles{},grassBytes{},grassUploads{},grassReuses{};
    GLuint stoneProgram{},stoneTextures[2]{};
    struct StoneUniforms{GLint eye,right,up,forward,projection,tier,shadow,shadowTexel,atmosphere;} stoneU{};
    std::array<std::vector<DrawSpan>,4> stoneMarked;
    std::vector<DrawSpan> stoneBase,stoneVisible;
    bool stoneReady{};int activeStone{};
    GLuint barkProgram{},barkTextures[2]{};
    bool barkReady{};int activeBark{};GLint barkTier{},barkMeadow{};

    std::size_t stoneVertices{},stoneDraws{};
    bool photoReady{},meadowReady{},fullMeadowSampling{},naturalMeadow{},stoneWeathering{},metalLighting{},forgeGrain{},hammeredForge{},pebbledLeather{},hillDetail{},scenicMineral{};
    bool shadowUnavailable{},softwareDriver{},highShadowRequested{},highShadowAvailable{};
    GLsizei staticCounts[2]{},shadowCounts[2]{};
    // Low, high and optional scanned-rock caster streams. Their draw count
    // continues to mean submitted triangle corners, not unique vertices.
    std::array<GLuint,3> casterElements{};
    std::array<std::size_t,3> casterOriginalBytes{},casterStoredBytes{};
    bool indexedCasterRequested{true},indexedCasterAutomatic{true};
    enum ImmutableSlot : unsigned { treeSlot=4, airyTreeSlot, leafSlot, airyLeafSlot, immutableSlots };
    std::array<GLuint,immutableSlots> staticElements{};
    std::array<bool,immutableSlots> staticWide{};
    std::array<std::size_t,immutableSlots> staticPackedVertices{},staticExpandedBytes{},staticStoredBytes{};
    bool staticIndexRequested{},foliageIndexRequested{},wideFoliageRequested{};unsigned activeStaticVariant{};
    std::vector<SpatialRange> spatialRanges[2];std::array<std::vector<RangeGroup>,4> staticGroups;std::vector<DrawSpan> visible;
    std::vector<VegetationObject> trees;VegetationSelection vegetation;
    std::size_t submittedStatic{},totalStatic{},drawsStatic{},submittedActors{},drawsActors{};
    std::size_t staticApiDraws{},actorApiDraws{};
    static constexpr std::size_t maxBatch=256;
    std::array<GLint,maxBatch> batchFirst{};
    std::array<GLsizei,maxBatch> batchCount{};
    std::array<const void*,maxBatch> batchOffsets{};
    GLint eye{},right{},up{},forward{},projection{},materials{},detail{},shadowSampler{},shadowQuality{},shadowTexel{},atmosphereEnabled{},photoMode{},meadowMode{};
    GLuint actorProgram{},terrainProgram{},grassTerrainProgram{};
    bool grassTerrainRequested{};
    std::array<terrain_spans::GrassRuns,4> grassTerrainMarked;
    std::vector<DrawSpan> mixedTerrainVisible,grassPrefixVisible,grassSuffixVisible,terrainRemainder;
    GLint grassTerrainPhoto{-1},grassTerrainMeadow{-1};
    std::array<std::vector<DrawSpan>,4> terrainMarked;
    std::vector<DrawSpan> terrainBase,terrainVisible;
    GLint terrainPhoto{},terrainMeadow{},terrainCoverageEnabled{-1},terrainDynamicCoverage{-1};
    std::array<GLuint,2> terrainCoverage{};
    bool terrainRejectRequested{},fastMeadowFrameRequested{},bilinearShadowRequested{};
    std::size_t terrainVertices{},terrainDraws{};
    struct ActorUniforms{GLint eye,right,up,forward,projection,detail,shadowQuality,shadowTexel,atmosphere;} actorU{},barkU{},terrainU{},grassTerrainU{};
    ActorUniforms actorOrUnified()const{
        return actorProgram?actorU:ActorUniforms{eye,right,up,forward,projection,detail,shadowQuality,shadowTexel,atmosphereEnabled};
    }
    ActorUniforms actorLocations(GLuint p){
        const auto loc=[&](const char* name){return gl.GetUniformLocation(p,name);};
        gl.UseProgram(p);gl.Uniform1i(loc("uMaterials"),1);gl.Uniform1i(loc("uShadowMap"),2);
        return {loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),
            loc("uDetail"),loc("uShadowQuality"),loc("uShadowTexel"),loc("uAtmosphere")};
    }
    template<class Camera>
    void setActorView(const ActorUniforms& u,const Camera& cam,int tier,int shadow,int atmosphere,float aspect){
        gl.Uniform3f(u.eye,cam.eye.x,cam.eye.y,cam.eye.z);
        gl.Uniform3f(u.right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(u.up,cam.up.x,cam.up.y,cam.up.z);
        gl.Uniform3f(u.forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(u.projection,aspect,1.72f);
        gl.Uniform1i(u.detail,tier);gl.Uniform1i(u.shadowQuality,shadow);
        gl.Uniform2f(u.shadowTexel,1.f/std::max(1,shadowSize),1.f/std::max(1,shadowSize));
        gl.Uniform1i(u.atmosphere,atmosphere);
    }

    GLint skyRight{},skyUp{},skyForward{},skyProjection{},skyQuality{};
    unsigned activeAttributes{};
    int screenW{},screenH{},targetW{},targetH{};
    bool scaleApplied{},edgeResolveActive{};
    GLint edgeTexel{},edgeOutputTexel{};
    struct UiVertex{float x,y;Uint8 r,g,b,a;};
    static_assert(sizeof(UiVertex)==12,"Expected compact 12-byte overlay vertex");
    std::vector<UiVertex> overlay;
    using CasterPosition=std::array<float,3>;
    static_assert(sizeof(CasterPosition)==3*sizeof(float));
    std::vector<CasterPosition> cachedCasterPositions,packedCasterPositions;
    std::vector<Index> uploadedIndices,cachedCasterIndices,packedCasterIndices;
    GLuint packedCasterVertex{},packedCasterElement{};
    bool packedCasterRequested{true},packedCasterFailed{};
    struct CasterTraffic {
        std::uint64_t packedRefreshes{},sharedRefreshes{},packedBytes{},sharedBytes{},packedIndexUploads{},packedIndexReuses{};
    } casterTraffic;
    unsigned indexUploads{},indexReuses{};
    std::size_t frameVertices{},frameIndices{};
    bool cacheValid{};
    unsigned cachedTier{},shadowUpdates{},shadowReuses{};
    GLuint shader(GLenum type,const char* source){
        GLuint s=gl.CreateShader(type);
        gl.ShaderSource(s,1,&source,nullptr);gl.CompileShader(s);
        GLint ok{};gl.GetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if(!ok){char log[2048]{};gl.GetShaderInfoLog(s,sizeof log,nullptr,log);gl.DeleteShader(s);throw std::runtime_error(log);}
        return s;
    }
    GLuint link(const std::string& vertex,const std::string& fragment){
        GLuint vs=shader(GL_VERTEX_SHADER,vertex.c_str()),fs{};
        try{
            const auto source=bilinearShadowRequested?"#define AINCRAD_BILINEAR_SHADOW 1\n"+fragment:fragment;
            fs=shader(GL_FRAGMENT_SHADER,source.c_str());
        }catch(...){gl.DeleteShader(vs);throw;}
        GLuint p=gl.CreateProgram();gl.AttachShader(p,vs);gl.AttachShader(p,fs);
        gl.BindAttribLocation(p,0,"aPosition");gl.BindAttribLocation(p,1,"aNormal");
        gl.BindAttribLocation(p,2,"aColor");gl.BindAttribLocation(p,3,"aMaterial");
        gl.BindAttribLocation(p,4,"aInstance");gl.BindAttribLocation(p,5,"aRotation");
        gl.LinkProgram(p);gl.DeleteShader(vs);gl.DeleteShader(fs);
        GLint ok{};gl.GetProgramiv(p,GL_LINK_STATUS,&ok);
        if(!ok){char log[2048]{};gl.GetProgramInfoLog(p,sizeof log,nullptr,log);gl.DeleteProgram(p);throw std::runtime_error(log);}
        return p;
    }
    void attributes(unsigned mask){
        for(unsigned i=0;i<6;i++){
            const unsigned bit=1u<<i;
            if((activeAttributes&bit)!=(mask&bit)){
                if(mask&bit)gl.EnableVertexAttribArray(i);else gl.DisableVertexAttribArray(i);
            }
        }
        activeAttributes=mask;
    }
    void bind(GLuint b){
        attributes(15);gl.BindBuffer(GL_ARRAY_BUFFER,b);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        gl.VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,nx)));
        gl.VertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,r)));
        gl.VertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,u)));
    }
    void bindPosition(GLuint b,int dimensions,GLsizei stride){
        attributes(1);gl.BindBuffer(GL_ARRAY_BUFFER,b);
        gl.VertexAttribPointer(0,dimensions,GL_FLOAT,GL_FALSE,stride,nullptr);
    }
    void upload(GLuint b,const std::vector<Vertex>& v,GLenum usage){
        bind(b);gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(v.size()*sizeof(Vertex)),v.data(),usage);
    }
    void uploadTopology(const std::vector<Index>& indices){
        if(indices.empty())return;
        gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
        if(uploadedIndices==indices){++indexReuses;return;}
        gl.BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(indices.size()*sizeof(Index)),indices.data(),GL_STREAM_DRAW);
        uploadedIndices=indices;++indexUploads;
    }
    void drawDynamic(std::size_t vertexCount,const std::vector<Index>& indices){
        if(indices.empty())gl.DrawArrays(GL_TRIANGLES,0,GLsizei(vertexCount));
        else{
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
            gl.DrawElements(GL_TRIANGLES,GLsizei(indices.size()),GL_UNSIGNED_SHORT,nullptr);
        }
    }
    void releasePackedCaster(){
        if(gl.DeleteBuffers){gl.DeleteBuffers(1,&packedCasterVertex);gl.DeleteBuffers(1,&packedCasterElement);}
        packedCasterVertex=packedCasterElement=0;packedCasterIndices.clear();packedCasterPositions.clear();
    }
    bool packedCasterFallback(const char* stage){
        releasePackedCaster();packedCasterFailed=true;
        std::cerr<<"Optional packed actor caster fallback: "<<stage<<"\n";
        // Clear only errors from this optional operation before using
        // the already-tested shared actor stream.
        for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;++i){}
        return false;
    }
    bool packedCasterReady(){
        if(!packedCasterRequested||packedCasterFailed)return false;
        if(packedCasterVertex&&packedCasterElement)return true;
        gl.GenBuffers(1,&packedCasterVertex);gl.GenBuffers(1,&packedCasterElement);
        if(!packedCasterVertex||!packedCasterElement||gl.GetError()!=GL_NO_ERROR)
            return packedCasterFallback("allocation");
        return true;
    }
    static void packPositions(std::vector<CasterPosition>& out,const std::vector<Vertex>& vertices){
        out.resize(vertices.size());
        for(std::size_t i=0;i<vertices.size();++i)out[i]={vertices[i].x,vertices[i].y,vertices[i].z};
    }
    // The shadow shader consumes only position. Give an alternate caster
    // its own 12-byte VBO and an independent immutable-until-changed EBO.
    // The camera's 56-byte stream and topology cache are untouched.
    bool drawPackedCaster(const std::vector<Vertex>& vertices,const std::vector<Index>& indices){
        if(!packedCasterReady())return false;
        packPositions(packedCasterPositions,vertices);
        bindPosition(packedCasterVertex,3,sizeof(CasterPosition));
        const auto bytes=packedCasterPositions.size()*sizeof(CasterPosition);
        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),packedCasterPositions.data(),GL_STREAM_DRAW);
        const bool indexed=!indices.empty();
        const bool uploadIndices=indexed&&packedCasterIndices!=indices;
        if(indexed){
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,packedCasterElement);
            if(uploadIndices)gl.BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(indices.size()*sizeof(Index)),indices.data(),GL_STREAM_DRAW);
        }
        if(gl.GetError()!=GL_NO_ERROR)return packedCasterFallback("upload");
        if(indexed)gl.DrawElements(GL_TRIANGLES,GLsizei(indices.size()),GL_UNSIGNED_SHORT,nullptr);
        else gl.DrawArrays(GL_TRIANGLES,0,GLsizei(vertices.size()));
        if(gl.GetError()!=GL_NO_ERROR)return packedCasterFallback("draw");
        if(uploadIndices){packedCasterIndices=indices;++casterTraffic.packedIndexUploads;}
        else if(indexed)++casterTraffic.packedIndexReuses;
        ++casterTraffic.packedRefreshes;casterTraffic.packedBytes+=bytes;
        return true;
    }
    // Input ranges already validated and ordered by the visibility pass.
    // Preserve primitive order exactly; merge only driver submissions, not
    // disjoint geometry. Bounded batches use fixed scratch, no allocation.
    std::size_t drawSpans(const std::vector<DrawSpan>& spans,bool indexed,bool multi,GLuint elements=0,bool wide=false){
        if(indexed&&wide&&!gl.wideElements)throw std::logic_error("Wide index draw on unsupported context");
        const auto elementBytes=wide?sizeof(std::uint32_t):sizeof(Index);
        const GLenum elementType=wide?GL_UNSIGNED_INT:GL_UNSIGNED_SHORT;
        const bool batch=multi&&(indexed?gl.MultiDrawElements!=nullptr:gl.MultiDrawArrays!=nullptr);
        if(indexed)gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,elements?elements:indexStream);
        std::size_t calls=0;
        for(std::size_t first=0;first<spans.size();){
            const std::size_t count=batch?std::min(maxBatch,spans.size()-first):1;
            for(std::size_t j=0;j<count;j++){
                const auto& span=spans[first+j];
                if(!span.count||span.count>std::size_t(std::numeric_limits<GLsizei>::max())||
                    (!indexed&&span.first>std::size_t(std::numeric_limits<GLint>::max()))||
                    (indexed&&span.first>std::numeric_limits<std::uintptr_t>::max()/elementBytes))
                    throw std::length_error("Draw span exceeds GLES addressable range");
                batchCount[j]=GLsizei(span.count);
                if(indexed)batchOffsets[j]=reinterpret_cast<const void*>(std::uintptr_t(span.first*elementBytes));
                else batchFirst[j]=GLint(span.first);
            }
            if(count==1){
                if(indexed)gl.DrawElements(GL_TRIANGLES,batchCount[0],elementType,batchOffsets[0]);
                else gl.DrawArrays(GL_TRIANGLES,batchFirst[0],batchCount[0]);
            }else if(indexed)gl.MultiDrawElements(GL_TRIANGLES,batchCount.data(),elementType,batchOffsets.data(),GLsizei(count));
            else gl.MultiDrawArrays(GL_TRIANGLES,batchFirst.data(),batchCount.data(),GLsizei(count));
            first+=count;++calls;
        }
        return calls;
    }
    void releaseStaticElements(unsigned variant){
        if(staticElements[variant]&&gl.DeleteBuffers)gl.DeleteBuffers(1,&staticElements[variant]);
        staticElements[variant]=0;staticWide[variant]=false;staticPackedVertices[variant]=staticExpandedBytes[variant]=staticStoredBytes[variant]=0;
    }
    void uploadStaticScene(GLuint b,unsigned variant,const std::vector<Vertex>& expanded){
        releaseStaticElements(variant);
        // Never clear a preceding required buffer error as though it
        // came from this optional compaction operation.
        if(!b||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Static scene buffer prerequisite failed");
        staticPackedVertices[variant]=expanded.size();
        staticStoredBytes[variant]=staticExpandedBytes[variant]=expanded.size()*sizeof(Vertex);
        // Do not lose array multi-draw batching on a driver without its
        // indexed equivalent. On non-multi drivers both paths use one
        // command per span; range ordering remains identical.
        if((variant<treeSlot?staticIndexRequested:foliageIndexRequested)&&(!gl.MultiDrawArrays||gl.MultiDrawElements)){
            try{
                const auto install=[&](const auto& packed,bool wide){
                    if(!static_index::exact(expanded,packed))return false;
                    const auto indexBytes=packed.indices.size()*sizeof(packed.indices[0]);
                    gl.GenBuffers(1,&staticElements[variant]);
                    if(!staticElements[variant])return false;
                    upload(b,packed.vertices,GL_STATIC_DRAW);
                    gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,staticElements[variant]);
                    gl.BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(indexBytes),packed.indices.data(),GL_STATIC_DRAW);
                    if(gl.GetError()!=GL_NO_ERROR)return false;
                    staticWide[variant]=wide;
                    staticPackedVertices[variant]=packed.vertices.size();
                    staticStoredBytes[variant]=packed.vertices.size()*sizeof(Vertex)+indexBytes;
                    std::cout<<(variant<treeSlot?"Static scene ":"Foliage ")<<(variant<treeSlot?variant:variant-treeSlot)
                        <<(wide?" indexed32 ":" indexed ")<<expanded.size()<<" -> "<<packed.vertices.size()
                        <<" unique; "<<staticExpandedBytes[variant]<<" -> "<<staticStoredBytes[variant]<<" bytes\n";
                    return true;
                };
                // Keep short indices for every stream that fits. The
                // otherwise expanded normal/cover buffer may use a
                // wider EBO on GLES3 or OES_element_index_uint.
                if(const auto packed=static_index::pack(expanded)){
                    if(install(*packed,false))return;
                }else if(variant==treeSlot&&wideFoliageRequested&&gl.wideElements){
                    if(const auto packed=static_index::packWide(expanded))
                        if(install(*packed,true))return;
                }
            }catch(const std::exception& e){
                std::cerr<<"Optional indexed static mesh fallback: "<<e.what()<<"\n";
            }
            if(staticElements[variant])gl.DeleteBuffers(1,&staticElements[variant]);
            staticElements[variant]=0;staticWide[variant]=false;
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        // Re-upload the immutable original if optional allocation failed.
        upload(b,expanded,GL_STATIC_DRAW);
    }
    // Independent fixtures deliberately remain expanded; they must not
    // replace any of the live immutable caster buffers.
    void uploadExpandedCasters(GLuint b,const std::vector<Vertex>& v){
        std::vector<shadow_index::Position> p;p.reserve(v.size());
        for(const auto& x:v)p.push_back({x.x,x.y,x.z});
        gl.BindBuffer(GL_ARRAY_BUFFER,b);
        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(p.size()*sizeof(p[0])),p.data(),GL_STATIC_DRAW);
    }
    void releaseCasterElements(unsigned slot){
        if(casterElements[slot]&&gl.DeleteBuffers)gl.DeleteBuffers(1,&casterElements[slot]);
        casterElements[slot]=0;casterOriginalBytes[slot]=casterStoredBytes[slot]=0;
    }
    void uploadCasters(GLuint b,const std::vector<Vertex>& v,unsigned slot){
        releaseCasterElements(slot);
        if(!b||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Static caster buffer prerequisite failed");
        std::vector<shadow_index::Position> p;p.reserve(v.size());
        for(const auto& x:v)p.push_back({x.x,x.y,x.z});
        casterOriginalBytes[slot]=casterStoredBytes[slot]=p.size()*sizeof(p[0]);
        if(indexedCasterRequested)try{
            const auto packed=shadow_index::pack(p);
            if(packed&&shadow_index::exact(p,*packed)){
                gl.GenBuffers(1,&casterElements[slot]);
                if(casterElements[slot]){
                    gl.BindBuffer(GL_ARRAY_BUFFER,b);
                    gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(packed->positions.size()*sizeof(p[0])),packed->positions.data(),GL_STATIC_DRAW);
                    gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,casterElements[slot]);
                    gl.BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(packed->indices.size()*sizeof(Index)),packed->indices.data(),GL_STATIC_DRAW);
                    if(gl.GetError()==GL_NO_ERROR){
                        casterStoredBytes[slot]=packed->bytes();
                        std::cout<<"Static caster "<<slot<<" indexed "<<p.size()<<" -> "<<packed->positions.size()
                            <<" unique; "<<casterOriginalBytes[slot]<<" -> "<<casterStoredBytes[slot]<<" bytes\n";
                        return;
                    }
                }
            }
        }catch(const std::exception& e){std::cerr<<"Optional indexed static caster fallback: "<<e.what()<<"\n";}
        if(casterElements[slot]){
            gl.DeleteBuffers(1,&casterElements[slot]);casterElements[slot]=0;
        }
        for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        gl.BindBuffer(GL_ARRAY_BUFFER,b);
        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(p.size()*sizeof(p[0])),p.data(),GL_STATIC_DRAW);
    }
    void drawStaticCasters(GLuint mesh,GLsizei count,GLuint elements=0){
        bindPosition(mesh,3,sizeof(shadow_index::Position));
        if(elements){
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,elements);
            gl.DrawElements(GL_TRIANGLES,count,GL_UNSIGNED_SHORT,nullptr);
        }else gl.DrawArrays(GL_TRIANGLES,0,count);
    }
    template<class V,std::size_t floatWords=sizeof(V)/sizeof(float)>
    void uploadInstancedTemplate(GLuint vertex,GLuint& elements,GLsizei& count,GLsizei& unique,
                             const std::vector<V>& expanded,bool requested,std::size_t& before,std::size_t& after){
        if(!vertex||expanded.empty()||gl.GetError()!=GL_NO_ERROR)
            throw std::runtime_error("Photo template preceding allocation failed");
        count=unique=GLsizei(expanded.size());const auto bytes=expanded.size()*sizeof(V);before+=bytes;
        if(requested&&gl.DrawElementsInstanced){
            try{
                const auto mesh=instanced_index::pack<V,floatWords>(expanded);
                if(mesh&&instanced_index::exact(expanded,*mesh)){
                    gl.GenBuffers(1,&elements);
                    if(elements){
                        gl.BindBuffer(GL_ARRAY_BUFFER,vertex);
                        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(mesh->vertices.size()*sizeof(V)),mesh->vertices.data(),GL_STATIC_DRAW);
                        gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,elements);
                        gl.BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(mesh->indices.size()*sizeof(std::uint16_t)),mesh->indices.data(),GL_STATIC_DRAW);
                    }
                    if(elements&&gl.GetError()==GL_NO_ERROR){
                        unique=GLsizei(mesh->vertices.size());
                        after+=mesh->vertices.size()*sizeof(V)+mesh->indices.size()*sizeof(std::uint16_t);
                        gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
                        return;
                    }
                }
            }catch(const std::exception& e){
                std::cerr<<"Optional photo template indexing fallback: "<<e.what()<<"\n";
            }
            if(elements)gl.DeleteBuffers(1,&elements);
            elements=0;gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;++i){}
        }
        gl.BindBuffer(GL_ARRAY_BUFFER,vertex);gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),expanded.data(),GL_STATIC_DRAW);
        if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Expanded photo template upload failed");
        after+=bytes;
    }
    void releaseRocks(){
        releaseStaticElements(2);releaseCasterElements(2);
        if(gl.DeleteBuffers){gl.DeleteBuffers(3,rockTemplates);gl.DeleteBuffers(3,rockElements);gl.DeleteBuffers(3,rockStreams);gl.DeleteBuffers(1,&rockStatic);gl.DeleteBuffers(1,&rockCasters);}
        if(gl.DeleteTextures)gl.DeleteTextures(2,rockTextures);
        if(rockProgram&&gl.DeleteProgram)gl.DeleteProgram(rockProgram);
        rockProgram=rockTemplates[0]=rockTemplates[1]=rockTemplates[2]=rockStreams[0]=rockStreams[1]=rockStreams[2]=rockTextures[0]=rockTextures[1]=rockStatic=rockCasters=0;
        for(unsigned i=0;i<3;++i)rockElements[i]=0;
        rockTemplateBefore=rockTemplateAfter=0;
        rockReady=activeRock=false;rockStaticRanges.clear();rockPlacements.clear();rockSelection={};
        for(auto& v:rockUploaded)v.clear();
    }
    void rockBatch(unsigned tier,const std::vector<scanned_rock::Instance>& list,GLuint arrayReference=0){
        using R=scanned_rock::Vertex;using I=scanned_rock::Instance;
        if(list.empty())return;
        attributes(63);
        const bool indexed=!arrayReference&&rockElements[tier];
        gl.BindBuffer(GL_ARRAY_BUFFER,arrayReference?arrayReference:rockTemplates[tier]);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(R),nullptr);
        gl.VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(R),reinterpret_cast<void*>(offsetof(R,nx)));
        gl.VertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(R),reinterpret_cast<void*>(offsetof(R,tx)));
        gl.VertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,sizeof(R),reinterpret_cast<void*>(offsetof(R,u)));
        gl.BindBuffer(GL_ARRAY_BUFFER,rockStreams[tier]);
        const auto& prior=rockUploaded[tier];
        if(prior.size()!=list.size()||std::memcmp(prior.data(),list.data(),list.size()*sizeof(I))!=0){
            gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(list.size()*sizeof(I)),list.data(),GL_STREAM_DRAW);
            rockUploaded[tier]=list;rockBytes+=list.size()*sizeof(I);
        }
        gl.VertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(I),nullptr);
        gl.VertexAttribPointer(5,2,GL_FLOAT,GL_FALSE,sizeof(I),reinterpret_cast<void*>(offsetof(I,cosine)));
        gl.Divisor(4,1);gl.Divisor(5,1);
        if(indexed){
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,rockElements[tier]);
            gl.DrawElementsInstanced(GL_TRIANGLES,rockCounts[tier],GL_UNSIGNED_SHORT,nullptr,GLsizei(list.size()));
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
        }else gl.DrawInstanced(GL_TRIANGLES,0,rockCounts[tier],GLsizei(list.size()));
        rockIndexedDraws+=indexed;rockTemplateInputs+=list.size()*std::size_t(indexed?rockUnique[tier]:rockCounts[tier]);
        gl.Divisor(4,0);gl.Divisor(5,0);attributes(15);
        rockInstances+=list.size();rockTriangles+=list.size()*std::size_t(rockCounts[tier])/3;++rockDraws;
    }
    template<class Camera>
    void drawRocks(const Camera& cam,const Frustum& frustum,int sceneHeight,bool culling,bool lod,bool relief,int atmosphere){
        scanned_rock::select(rockPlacements,frustum,cullPoint(cam.eye),sceneHeight,culling,lod,rockSelection);
        gl.UseProgram(rockProgram);
        gl.Uniform3f(rockU.eye,cam.eye.x,cam.eye.y,cam.eye.z);gl.Uniform3f(rockU.right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(rockU.up,cam.up.x,cam.up.y,cam.up.z);gl.Uniform3f(rockU.forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(rockU.projection,1.72f*screenH/screenW,1.72f);
        gl.Uniform1i(rockU.shadow,activeShadow);gl.Uniform2f(rockU.shadowTexel,1.f/std::max(1,shadowSize),1.f/std::max(1,shadowSize));
        gl.Uniform1i(rockU.relief,relief?1:0);gl.Uniform1i(rockU.atmosphere,atmosphere);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,rockTextures[1]);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,rockTextures[0]);
        for(unsigned i=0;i<3;i++)rockBatch(i,rockSelection.visible[i]);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,activePhoto?photoTextures[1]:0);gl.UseProgram(program);
    }
    void releaseFerns(){
        releaseStaticElements(3);
        if(gl.DeleteBuffers){gl.DeleteBuffers(4,fernTemplates);gl.DeleteBuffers(4,fernElements);gl.DeleteBuffers(4,fernStreams);gl.DeleteBuffers(1,&fernStatic);}
        if(fernTexture&&gl.DeleteTextures)gl.DeleteTextures(1,&fernTexture);
        if(fernProgram&&gl.DeleteProgram)gl.DeleteProgram(fernProgram);
        for(unsigned i=0;i<4;i++){fernTemplates[i]=fernElements[i]=fernStreams[i]=0;fernUploaded[i].clear();}
        fernTexture=fernProgram=fernStatic=0;fernReady=false;fernTemplateBefore=fernTemplateAfter=0;
        fernPlacements.clear();fernStaticRanges.clear();fernSelection={};
    }
    void fernBatch(unsigned tier,const std::vector<photo_fern::Instance>& list,GLuint arrayReference=0){
        using V=photo_fern::Vertex;using I=photo_fern::Instance;
        if(list.empty())return;
        attributes(59); // positions, normals, UV, instance, rotation
        const bool indexed=!arrayReference&&fernElements[tier];
        gl.BindBuffer(GL_ARRAY_BUFFER,arrayReference?arrayReference:fernTemplates[tier]);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(V),nullptr);
        gl.VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<void*>(offsetof(V,nx)));
        gl.VertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<void*>(offsetof(V,u)));
        gl.BindBuffer(GL_ARRAY_BUFFER,fernStreams[tier]);
        auto& prior=fernUploaded[tier];
        if(prior.size()!=list.size()||std::memcmp(prior.data(),list.data(),list.size()*sizeof(I))!=0){
            gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(list.size()*sizeof(I)),list.data(),GL_STREAM_DRAW);
            prior=list;fernBytes+=list.size()*sizeof(I);
        }
        gl.VertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(I),nullptr);
        gl.VertexAttribPointer(5,2,GL_FLOAT,GL_FALSE,sizeof(I),reinterpret_cast<void*>(offsetof(I,cosine)));
        gl.Divisor(4,1);gl.Divisor(5,1);
        if(indexed){
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,fernElements[tier]);
            gl.DrawElementsInstanced(GL_TRIANGLES,fernCounts[tier],GL_UNSIGNED_SHORT,nullptr,GLsizei(list.size()));
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
        }else gl.DrawInstanced(GL_TRIANGLES,0,fernCounts[tier],GLsizei(list.size()));
        fernIndexedDraws+=indexed;fernTemplateInputs+=list.size()*std::size_t(indexed?fernUnique[tier]:fernCounts[tier]);
        gl.Divisor(4,0);gl.Divisor(5,0);attributes(15);
        fernInstances+=list.size();fernTriangles+=list.size()*std::size_t(fernCounts[tier])/3;++fernDraws;
    }
    template<class Camera>
    void drawFerns(const Camera& cam,const Frustum& frustum,int sceneHeight,bool culling,bool lod,int atmosphere){
        photo_fern::select(fernPlacements,frustum,cullPoint(cam.eye),sceneHeight,culling,lod,fernSelection);
        gl.UseProgram(fernProgram);
        gl.Uniform3f(fernU.eye,cam.eye.x,cam.eye.y,cam.eye.z);gl.Uniform3f(fernU.right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(fernU.up,cam.up.x,cam.up.y,cam.up.z);gl.Uniform3f(fernU.forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(fernU.projection,1.72f*screenH/screenW,1.72f);
        gl.Uniform1i(fernU.shadow,activeShadow);gl.Uniform1i(fernU.atmosphere,atmosphere);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,fernTexture);
        for(unsigned tier=0;tier<4;tier++){
            const auto& list=fernSelection.visible[tier];if(list.empty())continue;
            fernBatch(tier,list);
        }
        gl.BindTexture(GL_TEXTURE_2D,activePhoto?photoTextures[1]:0);gl.UseProgram(program);
    }
    void releaseBark(){
        if(gl.DeleteTextures)gl.DeleteTextures(2,barkTextures);
        if(barkProgram&&gl.DeleteProgram)gl.DeleteProgram(barkProgram);
        barkProgram=barkTextures[0]=barkTextures[1]=0;barkReady=false;activeBark=0;
    }
    void restoreBarkBindings(){
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,activePhoto?photoTextures[1]:0);
        gl.UseProgram(program);
    }
    void releaseStone(){
        if(gl.DeleteTextures)gl.DeleteTextures(2,stoneTextures);
        if(stoneProgram&&gl.DeleteProgram)gl.DeleteProgram(stoneProgram);
        stoneProgram=stoneTextures[0]=stoneTextures[1]=0;stoneReady=false;activeStone=0;
        for(auto& v:stoneMarked)v.clear();
        stoneBase.clear();stoneVisible.clear();
    }
    template<class Camera>
    std::size_t drawStone(const Camera& cam,const std::vector<DrawSpan>& spans,int tier,bool multi,int atmosphere,GLuint elements=0){
        if(spans.empty())return 0;
        gl.UseProgram(stoneProgram);
        gl.Uniform3f(stoneU.eye,cam.eye.x,cam.eye.y,cam.eye.z);gl.Uniform3f(stoneU.right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(stoneU.up,cam.up.x,cam.up.y,cam.up.z);gl.Uniform3f(stoneU.forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(stoneU.projection,1.72f*screenH/screenW,1.72f);
        gl.Uniform1i(stoneU.tier,tier);gl.Uniform1i(stoneU.shadow,activeShadow);
        gl.Uniform2f(stoneU.shadowTexel,1.f/std::max(1,shadowSize),1.f/std::max(1,shadowSize));
        gl.Uniform1i(stoneU.atmosphere,atmosphere);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,stoneTextures[0]);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,stoneTextures[1]);
        for(const auto s:spans)stoneVertices+=s.count;
        const auto draws=drawSpans(spans,elements!=0,multi,elements);stoneDraws+=draws;
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,activePhoto?photoTextures[1]:0);
        gl.UseProgram(program);return draws;
    }
    void releaseTerrain(){
        if(terrainProgram&&gl.DeleteProgram)gl.DeleteProgram(terrainProgram);
        terrainProgram=0;terrainVertices=terrainDraws=0;
        if(grassTerrainProgram&&gl.DeleteProgram)gl.DeleteProgram(grassTerrainProgram);
        grassTerrainProgram=0;
        for(auto& v:grassTerrainMarked)v={};
        mixedTerrainVisible.clear();grassPrefixVisible.clear();grassSuffixVisible.clear();terrainRemainder.clear();
        if(gl.DeleteTextures)gl.DeleteTextures(2,terrainCoverage.data());
        terrainCoverage={};terrainCoverageEnabled=terrainDynamicCoverage=-1;
        for(auto& v:terrainMarked)v.clear();
        terrainBase.clear();terrainVisible.clear();
    }
    void initTerrainCoverage(unsigned variant,const std::vector<Vertex>& casters){
        if(!terrainProgram||terrainCoverageEnabled<0||variant>=terrainCoverage.size())return;
        std::vector<shadow_coverage::Position> positions;
        packPositions(positions,casters);
        const auto mask=shadow_coverage::make(positions);
        if(!mask)return;
        GLuint texture{};gl.GenTextures(1,&texture);
        gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,texture);
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,shadow_coverage::size,shadow_coverage::size,0,GL_RGBA,GL_UNSIGNED_BYTE,mask->data());
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);gl.ActiveTexture(GL_TEXTURE0);
        if(!texture||gl.GetError()!=GL_NO_ERROR){
            if(texture)gl.DeleteTextures(1,&texture);
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
            return;
        }
        terrainCoverage[variant]=texture;
        std::cout<<"Terrain shadow occupancy "<<variant<<": "<<shadow_coverage::occupied(*mask)<<"/"
            <<shadow_coverage::size*shadow_coverage::size<<" marked cells\n";
    }
    void initTerrain(const std::vector<Vertex>& high,const std::vector<Vertex>& highCast){
        // Keep unified reference/fallback exactly as before. The
        // narrow shader is an optional additional specialization.
        if(!actorProgram)return;
        try{
            terrainMarked[1]=terrain_spans::mark(high);
            if(grassTerrainRequested&&!terrainRejectRequested)grassTerrainMarked[1]=terrain_spans::outerGrass(high);
            if(terrainMarked[1].empty())return;
            try{
                terrainProgram=link(shaders::worldVertex(),
                    shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Terrain,naturalMeadow,false,false,false,false,false,false,hillDetail,terrainRejectRequested,fastMeadowFrameRequested,scenicMineral));
            }catch(const std::exception& e){
                if(!terrainRejectRequested&&!fastMeadowFrameRequested)throw;
                std::cerr<<"Optional terrain optimization fallback: "<<e.what()<<"\n";
                for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
                terrainProgram=link(shaders::worldVertex(),
                    shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Terrain,naturalMeadow,false,false,false,false,false,false,hillDetail,false,false,scenicMineral));
            }
            terrainU=actorLocations(terrainProgram);
            const auto loc=[&](const char* n){return gl.GetUniformLocation(terrainProgram,n);};
            terrainPhoto=loc("uPhotoGround");terrainMeadow=loc("uPhotoMeadow");
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uMeadowDiffuse"),6);
            gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
            gl.Uniform1i(terrainPhoto,0);gl.Uniform1i(terrainMeadow,0);
            terrainCoverageEnabled=loc("uTerrainCoverageEnabled");terrainDynamicCoverage=loc("uDynamicCoverage");
            gl.Uniform1i(loc("uTerrainCoverage"),4);gl.Uniform1i(terrainCoverageEnabled,0);
            initTerrainCoverage(0,highCast);
            terrainBase.reserve(256);terrainVisible.reserve(256);
            if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Terrain shader setup failed");
            // Keep the mixed program for Earth/Grass middle and as a complete
            // fallback. Shadow occupancy has its own tested path.
            if(grassTerrainRequested&&!terrainRejectRequested&&!grassTerrainMarked[1].empty()){
                try{
                    grassTerrainProgram=link(shaders::worldVertex(),shaders::worldFragment(
                        fullMeadowSampling,shaders::MaterialPass::Terrain,naturalMeadow,false,false,false,false,false,false,
                        hillDetail,false,fastMeadowFrameRequested,scenicMineral,true,shaders::contrastDaylight,true));
                    grassTerrainU=actorLocations(grassTerrainProgram);
                    const auto grassLoc=[&](const char* n){return gl.GetUniformLocation(grassTerrainProgram,n);};
                    grassTerrainPhoto=grassLoc("uPhotoGround");grassTerrainMeadow=grassLoc("uPhotoMeadow");
                    gl.Uniform1i(grassLoc("uGroundRelief"),3);gl.Uniform1i(grassLoc("uMeadowDiffuse"),6);
                    gl.Uniform1i(grassLoc("uPhotoDiffuse"),7);gl.Uniform1i(grassLoc("uPhotoDetail"),0);
                    gl.Uniform1i(grassTerrainPhoto,0);gl.Uniform1i(grassTerrainMeadow,0);
                    mixedTerrainVisible.reserve(256);grassPrefixVisible.reserve(256);grassSuffixVisible.reserve(256);terrainRemainder.reserve(256);
                    if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Grass terrain lane setup failed");
                    const auto count=[](const std::vector<DrawSpan>& spans){
                        std::size_t n=0;for(auto s:spans)n+=s.count;return n;
                    };
                    std::cout<<"Grass terrain immutable prefix/suffix corners="<<count(grassTerrainMarked[1].prefix)
                        <<"/"<<count(grassTerrainMarked[1].suffix)<<" of "<<count(terrainMarked[1])<<"\n";
                }catch(const std::exception& e){
                    std::cerr<<"Optional grass terrain lane fallback: "<<e.what()<<"\n";
                    if(grassTerrainProgram)gl.DeleteProgram(grassTerrainProgram);
                    grassTerrainProgram=0;
                    for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
                }
            }
        }catch(const std::exception& e){
            std::cerr<<"Optional terrain specialization fallback: "<<e.what()<<"\n";
            gl.UseProgram(program);releaseTerrain();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.UseProgram(program);
    }
    template<class Camera>
    std::size_t drawStaticBase(const Camera& cam,const std::vector<DrawSpan>& spans,unsigned variant,
                               bool detailed,bool multi,int tier,int atmosphere){
        const auto elements=staticElements[variant];
        if(!terrainProgram||!detailed||terrainMarked[variant].empty())
            return drawSpans(spans,elements!=0,multi,elements);
        stone_facing::split(spans,terrainMarked[variant],terrainBase,terrainVisible);
        if(terrainVisible.empty())return drawSpans(spans,elements!=0,multi,elements);
        if(grassTerrainProgram&&!grassTerrainMarked[variant].empty()){
            const auto& marks=grassTerrainMarked[variant];
            stone_facing::split(terrainVisible,marks.prefix,terrainRemainder,grassPrefixVisible);
            stone_facing::split(terrainRemainder,marks.suffix,mixedTerrainVisible,grassSuffixVisible);
            if(!grassPrefixVisible.empty()||!grassSuffixVisible.empty()){
                // The two outer pure-grass runs bracket the unchanged
                // mixed middle. Preserve the old submission order.
                const float aspect=1.72f*screenH/screenW;
                for(const auto span:terrainVisible)terrainVertices+=span.count;
                const auto draw=[&](const std::vector<DrawSpan>& batch,bool grass){
                    if(batch.empty())return std::size_t(0);
                    gl.UseProgram(grass?grassTerrainProgram:terrainProgram);
                    setActorView(grass?grassTerrainU:terrainU,cam,tier,activeShadow,atmosphere,aspect);
                    gl.Uniform1i(grass?grassTerrainPhoto:terrainPhoto,activePhoto);
                    gl.Uniform1i(grass?grassTerrainMeadow:terrainMeadow,activeMeadow);
                    return drawSpans(batch,elements!=0,multi,elements);
                };
                terrainDraws=draw(grassPrefixVisible,true);
                terrainDraws+=draw(mixedTerrainVisible,false);
                terrainDraws+=draw(grassSuffixVisible,true);
                gl.UseProgram(program);
                drawsStatic=drawsStatic-spans.size()+terrainBase.size()+mixedTerrainVisible.size()+grassPrefixVisible.size()+grassSuffixVisible.size();
                return terrainDraws+drawSpans(terrainBase,elements!=0,multi,elements);
            }
        }
        // Reuse the bound static VBO and existing material texture units.
        // Only fully eligible Grass/Earth ranges enter this shader.
        gl.UseProgram(terrainProgram);
        setActorView(terrainU,cam,tier,activeShadow,atmosphere,1.72f*screenH/screenW);
        gl.Uniform1i(terrainPhoto,activePhoto);gl.Uniform1i(terrainMeadow,activeMeadow);
        for(const auto span:terrainVisible)terrainVertices+=span.count;
        // Reuse last-rendered caster provenance, not the current
        // sub-texel actor pose. A missing/mismatched rect disables
        // rejection for the entire terrain draw, preserving correctness.
        const unsigned casterKey=activeRock?3u:1u;
        const auto tex=terrainCoverage[activeRock?1:0];
        std::optional<shadow_restore::Rect> rect;
        if(tex&&activeShadow==2&&shadowSize>=shadow_coverage::minimumShadow&&cacheValid&&cachedTier==casterKey){
            if(liveShadowRestore.previous&&liveShadowRestore.key==casterKey&&liveShadowRestore.size==shadowSize)
                rect=liveShadowRestore.previous;
            else rect=shadow_restore::project(cachedCasterPositions,shadowSize);
        }
        if(rect){
            const float inv=1.f/float(shadowSize);
            gl.Uniform4f(terrainDynamicCoverage,rect->x0*inv,rect->y0*inv,rect->x1*inv,rect->y1*inv);
            gl.Uniform1i(terrainCoverageEnabled,1);
            gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,tex);gl.ActiveTexture(GL_TEXTURE0);
        }else if(terrainCoverageEnabled>=0)gl.Uniform1i(terrainCoverageEnabled,0);
        terrainDraws=drawSpans(terrainVisible,elements!=0,multi,elements);
        if(rect){
            gl.Uniform1i(terrainCoverageEnabled,0);
            gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);gl.ActiveTexture(GL_TEXTURE0);
        }
        gl.UseProgram(program);
        drawsStatic=drawsStatic-spans.size()+terrainBase.size()+terrainVisible.size();
        return terrainDraws+drawSpans(terrainBase,elements!=0,multi,elements);
    }
    void releaseForestImpostors(){
        if(gl.DeleteBuffers){gl.DeleteBuffers(2,forestImpostorQuads);gl.DeleteBuffers(2,forestImpostorElements);}
        if(gl.DeleteTextures){gl.DeleteTextures(2,forestImpostorTextures);gl.DeleteTextures(2,forestHighImpostorTextures);}
        if(forestImpostorProgram&&gl.DeleteProgram)gl.DeleteProgram(forestImpostorProgram);
        for(unsigned i=0;i<2;i++)forestImpostorQuads[i]=forestImpostorElements[i]=forestImpostorTextures[i]=forestHighImpostorTextures[i]=0;
        forestImpostorProgram=0;forestImpostorBefore=forestImpostorAfter=0;forestImpostorReady=false;naturalForestAtlas=false;forestHighAtlasReady=false;
    }
    void initHighForestAtlas(const distant_forest::Templates& t){
        // The 64px pair remains allocated for lower presets and any
        // failed High allocation. Both modes use the same quad/draw,
        // two texture units, local normals and directional indexing.
        try{
            GLint maximum{};gl.GetIntegerv(GL_MAX_TEXTURE_SIZE,&maximum);
            if(maximum<forest_impostor::highAtlasSize)throw std::runtime_error("High forest atlas exceeds texture capacity");
            const auto atlas=forest_impostor::makeAtlas(t,true,true);
            if(!forest_impostor::validAtlas(atlas))throw std::runtime_error("Invalid high forest atlas");
            gl.GenTextures(2,forestHighImpostorTextures);
            for(unsigned i=0;i<2;i++){
                gl.ActiveTexture(GL_TEXTURE1+(i?4:0));gl.BindTexture(GL_TEXTURE_2D,forestHighImpostorTextures[i]);
                gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,atlas.size(),atlas.size(),0,GL_RGBA,GL_UNSIGNED_BYTE,atlas.rgba[i].data());
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
                gl.GenerateMipmap(GL_TEXTURE_2D);
                // Through the aligned 4x4 atlas (one texel/view),
                // mip footprints are wholly inside individual tiles.
                // On ES2 a complete mip chain is mandatory; replace
                // the final cross-tile 2x2/1x1 levels with transparent
                // texels so subpixel trees fade rather than mix views.
                constexpr std::array<std::uint8_t,16> transparent{};
                gl.TexImage2D(GL_TEXTURE_2D,8,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,transparent.data());
                gl.TexImage2D(GL_TEXTURE_2D,9,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,transparent.data());
                if(!forestHighImpostorTextures[i]||gl.GetError()!=GL_NO_ERROR)
                    throw std::runtime_error("High forest texture allocation failed");
            }
            forestHighAtlasReady=true;
            std::cout<<"High forest atlas: 16 natural 128px color/normal views; independent mip tail\n";
        }catch(const std::exception& e){
            std::cerr<<"Optional High forest atlas fallback: "<<e.what()<<"\n";
            gl.DeleteTextures(2,forestHighImpostorTextures);
            forestHighImpostorTextures[0]=forestHighImpostorTextures[1]=0;forestHighAtlasReady=false;
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
    }
    void initForestImpostors(const distant_forest::Templates& t,bool natural,bool high,bool scaledNormal){
        try{
            auto atlas=forest_impostor::makeAtlas(t,natural);
            if(natural&&!forest_impostor::validAtlas(atlas)){
                std::cerr<<"Natural forest atlas invalid; retaining original views\n";atlas=forest_impostor::makeAtlas(t);natural=false;
            }
            if(!forest_impostor::validAtlas(atlas))throw std::runtime_error("Invalid forest impostor atlas");
            forestImpostorProgram=link(shaders::forestImpostorVertex(),shaders::forestImpostorFragment(scaledNormal));
            gl.UseProgram(forestImpostorProgram);
            const auto loc=[&](const char* name){return gl.GetUniformLocation(forestImpostorProgram,name);};
            forestImpostorU={loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),loc("uAtmosphere")};
            forestVariant=loc("uVariant");forestTileResolution=loc("uTileResolution");gl.Uniform1f(forestTileResolution,64.f);gl.Uniform1i(loc("uAtlasColor"),1);gl.Uniform1i(loc("uAtlasNormal"),5);
            gl.GenTextures(2,forestImpostorTextures);gl.GenBuffers(2,forestImpostorQuads);
            for(unsigned i=0;i<2;i++){
                gl.ActiveTexture(GL_TEXTURE1+(i?4:0));gl.BindTexture(GL_TEXTURE_2D,forestImpostorTextures[i]);
                gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,forest_impostor::atlasSize,forest_impostor::atlasSize,
                    0,GL_RGBA,GL_UNSIGNED_BYTE,atlas.rgba[i].data());
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
                gl.GenerateMipmap(GL_TEXTURE_2D);
                const auto quad=forest_impostor::quad(atlas.extent[i]);forestImpostorRadius[i]=atlas.extent[i].halfWidth;
                forestImpostorExtent[i]=atlas.extent[i];
                const std::vector<forest_impostor::QuadVertex> vertices(quad.begin(),quad.end());
                uploadInstancedTemplate(forestImpostorQuads[i],forestImpostorElements[i],forestImpostorCounts[i],
                    forestImpostorUnique[i],vertices,forestCardIndexRequested,forestImpostorBefore,forestImpostorAfter);
                if(forestImpostorElements[i])std::cout<<"Forest impostor quad "<<i<<" indexed 6 -> "<<forestImpostorUnique[i]<<" unique\n";
                if(!forestImpostorTextures[i]||!forestImpostorQuads[i])throw std::runtime_error("Forest impostor allocation failed");
            }
            if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Forest impostor GPU initialization failed");
            forestImpostorReady=true;naturalForestAtlas=natural;std::cout<<"Distant forest ultra impostors: 16 "<<(natural?"natural foliage":"original")<<" color/normal views\n";
            if(high&&natural)initHighForestAtlas(t);
        }catch(const std::exception& e){
            std::cerr<<"Optional forest impostor fallback: "<<e.what()<<"\n";releaseForestImpostors();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
        gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);
        gl.ActiveTexture(GL_TEXTURE0);gl.UseProgram(program);
    }
    void releaseForest(){
        releaseForestImpostors();
        if(gl.DeleteBuffers){gl.DeleteBuffers(distant_forest::templateCount,forestTemplates);gl.DeleteBuffers(distant_forest::templateCount,forestElements);gl.DeleteBuffers(distant_forest::templateCount,forestStreams);gl.DeleteBuffers(1,&forestRichMid);gl.DeleteBuffers(1,&forestRichMidElements);gl.DeleteBuffers(1,&forestBroadMid);gl.DeleteBuffers(1,&forestBroadMidElements);}
        if(forestProgram&&gl.DeleteProgram)gl.DeleteProgram(forestProgram);
        for(unsigned i=0;i<distant_forest::templateCount;i++){forestTemplates[i]=forestElements[i]=forestIndexedSource[i]=forestStreams[i]=0;forestUploaded[i].clear();}
        forestProgram=forestRichMid=forestBroadMid=forestRichMidElements=forestBroadMidElements=forestRichMidSource=forestBroadMidSource=0;
        forestTemplateBefore=forestTemplateAfter=0;forestRichMidCount=forestBroadMidCount=0;forestReady=false;forestPlacements.clear();forestSelection={};
    }
    void forestMeshBatch(unsigned tier,const std::vector<distant_forest::Instance>& list,GLuint vertex,GLuint elements,GLsizei count,GLsizei unique){
        using V=distant_forest::Vertex;using I=distant_forest::Instance;
        if(list.empty())return;
        attributes(63);gl.BindBuffer(GL_ARRAY_BUFFER,vertex);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(V),nullptr);
        gl.VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<void*>(offsetof(V,nx)));
        gl.VertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(V),reinterpret_cast<void*>(offsetof(V,r)));
        gl.VertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<void*>(offsetof(V,u)));
        gl.BindBuffer(GL_ARRAY_BUFFER,forestStreams[tier]);
        auto& prior=forestUploaded[tier];
        if(prior.size()!=list.size()||std::memcmp(prior.data(),list.data(),list.size()*sizeof(I))!=0){
            gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(list.size()*sizeof(I)),list.data(),GL_STREAM_DRAW);
            prior=list;forestBytes+=list.size()*sizeof(I);
        }
        gl.VertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(I),nullptr);
        gl.VertexAttribPointer(5,2,GL_FLOAT,GL_FALSE,sizeof(I),reinterpret_cast<void*>(offsetof(I,cosine)));
        gl.Divisor(4,1);gl.Divisor(5,1);
        if(elements){
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,elements);
            gl.DrawElementsInstanced(GL_TRIANGLES,count,GL_UNSIGNED_SHORT,nullptr,GLsizei(list.size()));
        }else gl.DrawInstanced(GL_TRIANGLES,0,count,GLsizei(list.size()));
        forestIndexedDraws+=elements!=0;forestTemplateInputs+=list.size()*std::size_t(elements?unique:count);
        gl.Divisor(4,0);gl.Divisor(5,0);attributes(15);
        forestInstances+=list.size();forestTriangles+=list.size()*std::size_t(count)/3;++forestDraws;
    }
    void forestCardBatch(unsigned variant,const std::vector<distant_forest::Instance>& list,GLuint reference=0){
        using Q=forest_impostor::QuadVertex;using I=distant_forest::Instance;
        if(list.empty())return;
        const unsigned tier=variant*3;
        gl.Uniform1f(forestVariant,float(variant));
        attributes(57); // position, UV, instance, rotation only
        const bool indexed=!reference&&forestImpostorElements[variant];
        gl.BindBuffer(GL_ARRAY_BUFFER,reference?reference:forestImpostorQuads[variant]);
        gl.VertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(Q),nullptr);
        gl.VertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,sizeof(Q),reinterpret_cast<void*>(offsetof(Q,u)));
        gl.BindBuffer(GL_ARRAY_BUFFER,forestStreams[tier]);
        auto& prior=forestUploaded[tier];
        if(prior.size()!=list.size()||std::memcmp(prior.data(),list.data(),list.size()*sizeof(I))!=0){
            gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(list.size()*sizeof(I)),list.data(),GL_STREAM_DRAW);
            prior=list;forestBytes+=list.size()*sizeof(I);
        }
        gl.VertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(I),nullptr);
        gl.VertexAttribPointer(5,2,GL_FLOAT,GL_FALSE,sizeof(I),reinterpret_cast<void*>(offsetof(I,cosine)));
        gl.Divisor(4,1);gl.Divisor(5,1);
        if(indexed){
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,forestImpostorElements[variant]);
            gl.DrawElementsInstanced(GL_TRIANGLES,forestImpostorCounts[variant],GL_UNSIGNED_SHORT,nullptr,GLsizei(list.size()));
        }else gl.DrawInstanced(GL_TRIANGLES,0,6,GLsizei(list.size()));
        forestIndexedDraws+=indexed;forestTemplateInputs+=list.size()*std::size_t(indexed?forestImpostorUnique[variant]:6);
        gl.Divisor(4,0);gl.Divisor(5,0);attributes(15);
        forestInstances+=list.size();forestImpostors+=list.size();forestTriangles+=list.size()*2;++forestDraws;
    }
    template<class Camera>
    void drawForest(const Camera& cam,const Frustum& f,int sceneHeight,bool culling,bool lod,bool detailed,int atmosphere){
        const auto indexedBefore=forestIndexedDraws;
        const bool highCards=detailed&&forestHighAtlasReady;
        distant_forest::select(forestPlacements,f,cullPoint(cam.eye),sceneHeight,culling,lod,detailed,forestSelection,fullForestLod,forestImpostorReady?&forestImpostorRadius:nullptr,wideForestRequested&&naturalForestAtlas,highCards);
        gl.UseProgram(forestProgram);
        gl.Uniform3f(forestU.eye,cam.eye.x,cam.eye.y,cam.eye.z);gl.Uniform3f(forestU.right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(forestU.up,cam.up.x,cam.up.y,cam.up.z);gl.Uniform3f(forestU.forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(forestU.projection,1.72f*screenH/screenW,1.72f);
        gl.Uniform1i(forestU.atmosphere,atmosphere);
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
        gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);
        gl.ActiveTexture(GL_TEXTURE0);
        for(unsigned tier=0;tier<distant_forest::templateCount;tier++){
            const auto& list=forestSelection.visible[tier];if(list.empty()||(forestImpostorReady&&tier%3==0))continue;
            const bool richMid=tier==4&&detailed&&forestRichMid;
            const bool broadMid=tier==1&&detailed&&forestBroadMid;
            const GLsizei count=richMid?forestRichMidCount:broadMid?forestBroadMidCount:forestCounts[tier];
            const GLuint vertex=richMid?forestRichMid:broadMid?forestBroadMid:forestTemplates[tier];
            const GLuint source=richMid?forestRichMidSource:broadMid?forestBroadMidSource:forestIndexedSource[tier];
            const GLuint elements=vertex==source?(richMid?forestRichMidElements:broadMid?forestBroadMidElements:forestElements[tier]):0;
            const GLsizei unique=richMid?forestRichMidUnique:broadMid?forestBroadMidUnique:forestUnique[tier];
            forestMeshBatch(tier,list,vertex,elements,count,unique);
        }
        if(forestImpostorReady&&(!forestSelection.visible[0].empty()||!forestSelection.visible[3].empty())){
            gl.UseProgram(forestImpostorProgram);
            const auto& u=forestImpostorU;
            gl.Uniform3f(u.eye,cam.eye.x,cam.eye.y,cam.eye.z);gl.Uniform3f(u.right,cam.right.x,cam.right.y,cam.right.z);
            gl.Uniform3f(u.up,cam.up.x,cam.up.y,cam.up.z);gl.Uniform3f(u.forward,cam.forward.x,cam.forward.y,cam.forward.z);
            gl.Uniform2f(u.projection,1.72f*screenH/screenW,1.72f);gl.Uniform1i(u.atmosphere,atmosphere);
            gl.Uniform1f(forestTileResolution,highCards?128.f:64.f);
            const auto* atlas=highCards?forestHighImpostorTextures:forestImpostorTextures;
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,atlas[0]);
            gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,atlas[1]);
            gl.ActiveTexture(GL_TEXTURE0);
            for(unsigned variant=0;variant<2;variant++){
                const unsigned tier=variant*3;const auto& list=forestSelection.visible[tier];if(list.empty())continue;
                forestCardBatch(variant,list);
            }
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);gl.ActiveTexture(GL_TEXTURE0);
        }
        if(forestIndexedDraws!=indexedBefore)gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
        gl.UseProgram(program);
    }
    void releaseAiry(){
        releaseStaticElements(airyTreeSlot);releaseStaticElements(airyLeafSlot);
        if(airyTreeMesh&&gl.DeleteBuffers)gl.DeleteBuffers(1,&airyTreeMesh);
        if(airyLeafMesh&&gl.DeleteBuffers)gl.DeleteBuffers(1,&airyLeafMesh);
        airyTreeMesh=airyLeafMesh=0;airyReady=activeAiry=false;
        airyTrees.clear();airyLeafRanges.clear();coverOnlySelection.reset();
    }
    void releaseLeaves(){
        releaseAiry();releaseStaticElements(leafSlot);
        if(leafMesh&&gl.DeleteBuffers)gl.DeleteBuffers(1,&leafMesh);
        if(leafTexture&&gl.DeleteTextures)gl.DeleteTextures(1,&leafTexture);
        if(leafProgram&&gl.DeleteProgram)gl.DeleteProgram(leafProgram);
        leafProgram=leafMesh=leafTexture=0;leafReady=leafPhotoReady=fineLeafReady=false;leafRanges.clear();
    }
    void initLeaves(const std::vector<Vertex>& mesh,const std::vector<leaf_cards::Object>& ranges,const leaf_cards::Image* photo){
        if(mesh.empty())return;
        try{
            if(ranges.size()>trees.size()||!leaf_cards::valid(ranges,mesh.size()))throw std::runtime_error("Invalid leaf card ranges");
            leafRanges=ranges;leafProgram=link(shaders::worldVertex(),shaders::leafFragment());
            gl.UseProgram(leafProgram);
            const auto loc=[&](const char* name){return gl.GetUniformLocation(leafProgram,name);};
            leafU={loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),loc("uShadowQuality"),loc("uAtmosphere")};
            gl.Uniform1i(loc("uLeaves"),0);gl.Uniform1i(loc("uShadowMap"),2);
            const auto uploadMips=[&](const std::vector<leaf_cards::Image>& mips){
                if(mips.empty())return false;
                gl.GenTextures(1,&leafTexture);gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,leafTexture);
                for(std::size_t i=0;i<mips.size();i++){
                    const auto& image=mips[i];
                    gl.TexImage2D(GL_TEXTURE_2D,GLint(i),GL_RGBA,image.size,image.size,0,GL_RGBA,GL_UNSIGNED_BYTE,image.rgba.data());
                }
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
                const bool ok=leafTexture&&gl.GetError()==GL_NO_ERROR;
                if(!ok){
                    gl.DeleteTextures(1,&leafTexture);leafTexture=0;
                    for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
                }
                return ok;
            };
            if(photo&&fineLeafRequested){
                if(const auto fine=leaf_cards::finePhotoSpray(*photo))
                    fineLeafReady=uploadMips(leaf_cards::mipChain(*fine,true));
            }
            leafPhotoReady=fineLeafReady||(photo&&uploadMips(leaf_cards::mipChain(*photo,true)));
            if(!leafPhotoReady&&!uploadMips(leaf_cards::mipChain()))throw std::runtime_error("Leaf texture initialization failed");
            gl.Uniform1i(loc("uPhotoLeaf"),leafPhotoReady?1:0);
            gl.GenBuffers(1,&leafMesh);uploadStaticScene(leafMesh,leafSlot,mesh);
            if(!leafMesh||!leafTexture||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Leaf cutout initialization failed");
            leafReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional leaf card fallback: "<<e.what()<<"\n";releaseLeaves();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);gl.UseProgram(program);
    }
    template<class Camera>
    void drawLeaves(const Camera& cam,const Frustum& frustum,bool culling,bool multi,int atmosphere){
        leaf_cards::spans(activeAiry?airyLeafRanges:leafRanges,vegetation,frustum,culling,visible);
        if(visible.empty())return;
        gl.UseProgram(leafProgram);
        gl.Uniform3f(leafU.eye,cam.eye.x,cam.eye.y,cam.eye.z);
        gl.Uniform3f(leafU.right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(leafU.up,cam.up.x,cam.up.y,cam.up.z);
        gl.Uniform3f(leafU.forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(leafU.projection,1.72f*screenH/screenW,1.72f);
        gl.Uniform1i(leafU.shadow,activeShadow);gl.Uniform1i(leafU.atmosphere,atmosphere);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,leafTexture);
        bind(activeAiry?airyLeafMesh:leafMesh);for(const auto s:visible)leafVertices+=s.count;
        const auto elements=staticElements[activeAiry?airyLeafSlot:leafSlot];
        leafDraws=drawSpans(visible,elements!=0,multi,elements);
        gl.BindTexture(GL_TEXTURE_2D,activePhoto?photoTextures[1]:0);gl.UseProgram(program);
    }
    void releaseGrassPigment(){
        if(grassPigmentUv&&gl.DeleteBuffers)gl.DeleteBuffers(1,&grassPigmentUv);
        if(grassPigmentTexture&&gl.DeleteTextures)gl.DeleteTextures(1,&grassPigmentTexture);
        if(grassPigmentProgram&&gl.DeleteProgram)gl.DeleteProgram(grassPigmentProgram);
        grassPigmentUv=grassPigmentTexture=grassPigmentProgram=0;grassPigmentReady=false;
    }
    void releaseDense(){
        releaseGrassPigment();
        if(gl.DeleteBuffers){
            gl.DeleteBuffers(2,grassTufts);gl.DeleteBuffers(2,grassStream);
            gl.DeleteBuffers(2,grassIndexedTufts);gl.DeleteBuffers(2,grassElements);
        }
        for(unsigned i=0;i<2;++i)grassIndexedTufts[i]=grassElements[i]=grassIndexedSource[i]=0;
        grassUnique={};
        if(grassProgram&&gl.DeleteProgram)gl.DeleteProgram(grassProgram);
        grassTufts[0]=grassTufts[1]=grassStream[0]=grassStream[1]=grassProgram=0;grassReady=activeDense=grassBakedReady=false;
        grassField={};grassSelection={};uploadedGrassRevision={UINT64_MAX,UINT64_MAX};
    }
    void initDense(const grass_pigment::Asset* baked=nullptr){
        if(!gl.DrawInstanced||!gl.Divisor)return;
        try{
            grassField=dense_grass::makeField(naturalMeadow,woodlandSky,seamlessGrass,rootContact,scenicGrass);
            if(!dense_grass::validField(grassField))throw std::runtime_error("Invalid dense grass field");
            grassSelection.initialize(grassField.instances.size(),grassField.patches.size());
            const auto buildGrass=[&]{
                try{
                    grassProgram=link(shaders::grassVertex(grassLighting,woodlandSky),shaders::grassFragment(grassLighting,woodlandSky));
                }catch(const std::exception& e){
                    if(!grassLighting)throw;
                    std::cerr<<"Optional blade light fallback: "<<e.what()<<"\n";grassLighting=false;
                    for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
                    grassProgram=link(shaders::grassVertex(false,woodlandSky),shaders::grassFragment(false,woodlandSky));
                }
            };
            const bool requestedLighting=grassLighting;
            try{buildGrass();}
            catch(const std::exception& e){
                if(!woodlandSky)throw;
                // Preserve dense geometry even if this optional shader
                // is rejected. The original RGB-only path ignores alpha.
                std::cerr<<"Optional woodland sky fallback: "<<e.what()<<"\n";
                woodlandSky=false;grassLighting=requestedLighting;
                for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
                buildGrass();
            }
            gl.UseProgram(grassProgram);
            const auto location=[&](const char* name){return gl.GetUniformLocation(grassProgram,name);};
            grassU={location("uEye"),location("uRight"),location("uUp"),location("uForward"),location("uProjection"),
                location("uWind"),location("uShadowQuality"),location("uShadowTexel"),location("uAtmosphere"),location("uPhotoMeadow"),location("uGrassSky")};
            gl.Uniform1i(location("uShadowMap"),2);
            gl.GenBuffers(2,grassTufts);gl.GenBuffers(2,grassStream);
            for(unsigned i=0;i<2;i++){
                const auto mesh=dense_grass::bakedPigmentTuft(i==1,curvedGrass,fineGrass,spreadGrass,grassLighting?baked:nullptr);
                grassVertices[i]=GLsizei(mesh.size());
                gl.BindBuffer(GL_ARRAY_BUFFER,grassTufts[i]);
                gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(mesh.size()*sizeof(mesh[0])),mesh.data(),GL_STATIC_DRAW);
            }
            if(!grassTufts[0]||!grassTufts[1]||!grassStream[0]||!grassStream[1]||gl.GetError()!=GL_NO_ERROR)
                throw std::runtime_error("Dense grass buffer initialization failed");
            // Keep the tiny original expanded VBO for optional sampled
            // pigment UVs and alternate diagnostic templates. Use an
            // exact compact companion only when elements instancing is
            // advertised by this same instancing path.
            if(grassIndexRequested&&gl.DrawElementsInstanced){
                for(unsigned i=0;i<2;++i){
                    const auto expanded=dense_grass::bakedPigmentTuft(i==1,curvedGrass,fineGrass,spreadGrass,grassLighting?baked:nullptr);
                    const auto mesh=dense_grass::indexedTuft(expanded);
                    if(!mesh||!dense_grass::exactTuft(expanded,*mesh))continue;
                    gl.GenBuffers(1,&grassIndexedTufts[i]);gl.GenBuffers(1,&grassElements[i]);
                    if(grassIndexedTufts[i]&&grassElements[i]){
                        gl.BindBuffer(GL_ARRAY_BUFFER,grassIndexedTufts[i]);
                        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(mesh->vertices.size()*sizeof(mesh->vertices[0])),mesh->vertices.data(),GL_STATIC_DRAW);
                        gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,grassElements[i]);
                        gl.BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(mesh->indices.size()*sizeof(mesh->indices[0])),mesh->indices.data(),GL_STATIC_DRAW);
                    }
                    if(!grassIndexedTufts[i]||!grassElements[i]||gl.GetError()!=GL_NO_ERROR){
                        gl.DeleteBuffers(1,&grassIndexedTufts[i]);gl.DeleteBuffers(1,&grassElements[i]);
                        grassIndexedTufts[i]=grassElements[i]=0;
                        for(unsigned k=0;k<8&&gl.GetError()!=GL_NO_ERROR;++k){}
                        continue;
                    }
                    grassIndexedSource[i]=grassTufts[i];grassUnique[i]=GLsizei(mesh->vertices.size());
                    std::cout<<"Dense grass template "<<i<<" indexed "<<expanded.size()<<" -> "<<grassUnique[i]<<" unique corners\n";
                }
                gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
            }
            grassReady=true;grassBakedReady=grassLighting&&baked&&baked->rgb.size()==grass_pigment::rgbBytes;
        }catch(const std::exception& e){
            std::cerr<<"Dense grass optional fallback: "<<e.what()<<"\n";releaseDense();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.UseProgram(program);
    }
    void initGrassPigment(const grass_pigment::Asset& asset){
        if(!grassReady||asset.rgb.size()!=grass_pigment::rgbBytes)return;
        try{
            const auto uv=dense_grass::bladeUVs(true,curvedGrass,fineGrass,spreadGrass);
            if(uv.size()!=std::size_t(grassVertices[1]))throw std::runtime_error("Grass pigment UV layout mismatch");
            grassPigmentProgram=link(shaders::grassVertex(grassLighting,woodlandSky,true),
                shaders::grassFragment(grassLighting,woodlandSky,true));
            gl.UseProgram(grassPigmentProgram);
            const auto loc=[&](const char* n){return gl.GetUniformLocation(grassPigmentProgram,n);};
            grassPigmentU={loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),
                loc("uWind"),loc("uShadowQuality"),loc("uShadowTexel"),loc("uAtmosphere"),loc("uPhotoMeadow"),loc("uGrassSky")};
            gl.Uniform1i(loc("uShadowMap"),2);gl.Uniform1i(loc("uBladePigment"),1);
            gl.GenTextures(1,&grassPigmentTexture);gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,grassPigmentTexture);
            gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGB,grass_pigment::width,grass_pigment::height,0,GL_RGB,GL_UNSIGNED_BYTE,asset.rgb.data());
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            gl.GenerateMipmap(GL_TEXTURE_2D);
            gl.GenBuffers(1,&grassPigmentUv);gl.BindBuffer(GL_ARRAY_BUFFER,grassPigmentUv);
            gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(uv.size()*sizeof(uv[0])),uv.data(),GL_STATIC_DRAW);
            if(!grassPigmentTexture||!grassPigmentUv||gl.GetError()!=GL_NO_ERROR)
                throw std::runtime_error("Grass pigment texture/UV upload failed");
            grassPigmentReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional grass pigment fallback: "<<e.what()<<"\n";releaseGrassPigment();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.UseProgram(program);
    }
    bool grassBatch(unsigned tier,const std::vector<dense_grass::Instance>& instances,bool upload,bool lighting,bool pigment=false,bool forceArray=false){
        if(instances.empty())return false;
        const bool indexed=!forceArray&&!pigment&&grassElements[tier]&&grassIndexedSource[tier]==grassTufts[tier];
        using dense_grass::Instance;using dense_grass::BladeVertex;
        attributes((lighting?31:15)|(pigment?32:0));gl.BindBuffer(GL_ARRAY_BUFFER,indexed?grassIndexedTufts[tier]:grassTufts[tier]);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(BladeVertex),nullptr);
        gl.Divisor(0,0);
        if(lighting){
            gl.VertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(BladeVertex),reinterpret_cast<void*>(offsetof(BladeVertex,n)));
            gl.Divisor(4,0);
        }
        if(pigment){
            gl.BindBuffer(GL_ARRAY_BUFFER,grassPigmentUv);
            gl.VertexAttribPointer(5,2,GL_FLOAT,GL_FALSE,sizeof(dense_grass::BladeUV),nullptr);
            gl.Divisor(5,0);
        }
        gl.BindBuffer(GL_ARRAY_BUFFER,grassStream[tier]);
        if(upload)gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(instances.size()*sizeof(Instance)),instances.data(),GL_STREAM_DRAW);
        gl.VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Instance),nullptr);
        gl.VertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Instance),reinterpret_cast<void*>(offsetof(Instance,cs)));
        gl.VertexAttribPointer(3,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Instance),reinterpret_cast<void*>(offsetof(Instance,r)));
        for(unsigned i=1;i<4;i++)gl.Divisor(i,1);
        if(indexed){
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,grassElements[tier]);
            gl.DrawElementsInstanced(GL_TRIANGLES,grassVertices[tier],GL_UNSIGNED_SHORT,nullptr,GLsizei(instances.size()));
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
        }else gl.DrawInstanced(GL_TRIANGLES,0,grassVertices[tier],GLsizei(instances.size()));
        // Divisors are vertex-array state, not program state. Restore them
        // even when the following draw uses a different shader/layout.
        for(unsigned i=1;i<4;i++)gl.Divisor(i,0);
        return indexed;
    }
    template<class Camera>
    void drawDense(const Camera& cam,const Frustum& frustum,int sceneHeight,bool culling,float wind,int atmosphere,bool cache,bool sky){
        dense_grass::select(grassField,frustum,cullPoint(cam.eye),sceneHeight,culling,grassSelection);
        const auto configure=[&](GLuint programId,const GrassUniforms& u){
            gl.UseProgram(programId);
            gl.Uniform3f(u.eye,cam.eye.x,cam.eye.y,cam.eye.z);
            gl.Uniform3f(u.right,cam.right.x,cam.right.y,cam.right.z);
            gl.Uniform3f(u.up,cam.up.x,cam.up.y,cam.up.z);
            gl.Uniform3f(u.forward,cam.forward.x,cam.forward.y,cam.forward.z);
            gl.Uniform2f(u.projection,1.72f*screenH/screenW,1.72f);
            gl.Uniform1f(u.wind,wind);gl.Uniform1i(u.shadowQuality,activeShadow);
            gl.Uniform2f(u.shadowTexel,1.f/std::max(1,shadowSize),1.f/std::max(1,shadowSize));
            gl.Uniform1i(u.atmosphere,atmosphere);gl.Uniform1i(u.meadow,activeMeadow);gl.Uniform1i(u.sky,woodlandSky&&sky);
        };
        configure(grassProgram,grassU);
        bool usedPigment=false;
        for(unsigned i=0;i<2;i++){
            const auto& list=grassSelection.visible[i];
            if(list.empty())continue;
            const bool pigment=i==1&&grassPigmentReady;
            if(pigment){
                configure(grassPigmentProgram,grassPigmentU);
                gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,grassPigmentTexture);gl.ActiveTexture(GL_TEXTURE0);
                usedPigment=true;
            }
            const bool upload=!cache||uploadedGrassRevision[i]!=grassSelection.revision[i];
            const bool indexed=grassBatch(i,list,upload,grassLighting,pigment);
            grassIndexedDraws+=indexed;grassTemplateInputs+=list.size()*std::size_t(indexed?grassUnique[i]:grassVertices[i]);
            if(upload){uploadedGrassRevision[i]=grassSelection.revision[i];grassBytes+=list.size()*sizeof(dense_grass::Instance);++grassUploads;}else ++grassReuses;
            ++grassDraws;grassInstances+=list.size();grassTriangles+=list.size()*std::size_t(grassVertices[i])/3;
        }
        if(usedPigment){
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);gl.ActiveTexture(GL_TEXTURE0);
            gl.UseProgram(grassProgram);attributes(grassLighting?31:15);
        }
    }
    void fullscreen(GLuint p){
        gl.UseProgram(p);bindPosition(quad,2,2*sizeof(float));gl.DrawArrays(GL_TRIANGLES,0,6);
    }
    void resolveColor(bool edge,int sourceW,int sourceH,int outputW,int outputH){
        const GLuint p=edge?edgeResolveProgram:blitProgram;
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,color);
        if(edge){
            gl.UseProgram(p);gl.Uniform2f(edgeTexel,1.f/sourceW,1.f/sourceH);
            gl.Uniform2f(edgeOutputTexel,1.f/outputW,1.f/outputH);
        }
        fullscreen(p);gl.BindTexture(GL_TEXTURE_2D,0);
    }
    bool scaledTarget(int w,int h){
        if(w==targetW&&h==targetH&&framebuffer)return true;
        if(!framebuffer){gl.GenFramebuffers(1,&framebuffer);gl.GenTextures(1,&color);gl.GenRenderbuffers(1,&depth);}
        gl.BindTexture(GL_TEXTURE_2D,color);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        gl.BindRenderbuffer(GL_RENDERBUFFER,depth);
        gl.RenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,w,h);
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        gl.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
        bool ok=gl.CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.BindTexture(GL_TEXTURE_2D,0);
        targetW=ok?w:0;targetH=ok?h:0;return ok;
    }
    bool shadowTarget(int size,bool optionalHigh=false){
        if(shadowUnavailable)return false;
        if(size==shadowSize&&shadowFramebuffer)return true;
        if(!shadowFramebuffer){
            gl.GenFramebuffers(1,&shadowFramebuffer);gl.GenTextures(1,&shadowTexture);
            gl.GenRenderbuffers(1,&shadowDepth);
        }
        gl.ActiveTexture(GL_TEXTURE2);gl.BindTexture(GL_TEXTURE_2D,shadowTexture);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        gl.BindRenderbuffer(GL_RENDERBUFFER,shadowDepth);
        gl.RenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,size,size);
        gl.BindFramebuffer(GL_FRAMEBUFFER,shadowFramebuffer);
        gl.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,shadowTexture,0);
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,shadowDepth);
        const bool complete=gl.CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.BindTexture(GL_TEXTURE_2D,0);gl.ActiveTexture(GL_TEXTURE0);
        const bool noError=gl.GetError()==GL_NO_ERROR;
        if(!complete||!noError){
            shadowSize=0;cacheValid=false;releaseStaticShadow();
            if(optionalHigh){
                // A failed optional upgrade must not disable the known lower
                // quality path. Free the partial target before retrying it.
                gl.DeleteFramebuffers(1,&shadowFramebuffer);gl.DeleteTextures(1,&shadowTexture);
                gl.DeleteRenderbuffers(1,&shadowDepth);
                shadowFramebuffer=shadowTexture=shadowDepth=0;
                for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
                highShadowAvailable=false;
                std::cerr<<"2048 shadow target unavailable; retrying standard resolution\n";
            }else{
                shadowUnavailable=true;
                std::cerr<<"Shadow target unavailable; direct and ambient lighting remain active\n";
            }
            return false;
        }
        shadowSize=size;cacheValid=false;liveShadowRestore.invalidate();return true;
    }
    bool worldShadowTarget(bool detailed){
        // Keep the 512/1024 default and constrained tier unchanged.
        if(detailed&&highShadowAvailable&&shadowTarget(2048,true))return true;
        return shadowTarget(detailed?1024:512);
    }
    void releaseStaticShadow(){
        if(gl.DeleteFramebuffers)gl.DeleteFramebuffers(1,&staticShadowFramebuffer);
        if(gl.DeleteRenderbuffers){gl.DeleteRenderbuffers(1,&staticShadowColor);gl.DeleteRenderbuffers(1,&staticShadowDepth);}
        staticShadowFramebuffer=staticShadowColor=staticShadowDepth=0;
        staticShadowSize=0;staticShadowValid=false;liveShadowRestore.invalidate();
    }
    bool staticShadowFallback(const char* reason){
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        releaseStaticShadow();staticShadowFailed=true;
        for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        std::cerr<<"Static shadow cache unavailable ("<<reason<<"); rendering full caster pass\n";
        return false;
    }
    bool staticShadowTarget(){
        if(!staticShadowRequested||!gl.BlitFramebuffer||staticShadowFailed)return false;
        if(staticShadowFramebuffer&&staticShadowSize==shadowSize)return true;
        // One retained layer, identically sized and formatted to the
        // live shadow target. No sampled texture or extra shader lookup.
        if(!staticShadowFramebuffer){
            gl.GenFramebuffers(1,&staticShadowFramebuffer);
            gl.GenRenderbuffers(1,&staticShadowColor);gl.GenRenderbuffers(1,&staticShadowDepth);
        }
        gl.BindRenderbuffer(GL_RENDERBUFFER,staticShadowColor);
        gl.RenderbufferStorage(GL_RENDERBUFFER,rgba8,shadowSize,shadowSize);
        gl.BindRenderbuffer(GL_RENDERBUFFER,staticShadowDepth);
        gl.RenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,shadowSize,shadowSize);
        gl.BindFramebuffer(GL_FRAMEBUFFER,staticShadowFramebuffer);
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,staticShadowColor);
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,staticShadowDepth);
        const bool complete=staticShadowFramebuffer&&staticShadowColor&&staticShadowDepth&&
            gl.CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        if(!complete||gl.GetError()!=GL_NO_ERROR)return staticShadowFallback("allocation");
        staticShadowSize=shadowSize;staticShadowValid=false;liveShadowRestore.invalidate();return true;
    }
    bool sameCasters(unsigned tier,const std::vector<Vertex>& dynamic,const std::vector<Index>& indices={})const{
        if(!cacheValid||tier!=cachedTier||dynamic.size()!=cachedCasterPositions.size()||indices!=cachedCasterIndices)return false;
        // Reuse only while every caster vertex remains within one fifth of
        // a light-space texel in world distance from the LAST rendered map.
        // This is a bounded sub-texel tolerance, not a fixed update-rate lag.
        const float epsilon=68.f/float(shadowSize)*.2f,limit=epsilon*epsilon;
        for(std::size_t i=0;i<dynamic.size();i++){
            const auto& v=dynamic[i];const auto& p=cachedCasterPositions[i];
            const float dx=v.x-p[0],dy=v.y-p[1],dz=v.z-p[2];
            if(dx*dx+dy*dy+dz*dz>limit)return false;
        }
        return true;
    }
    void cacheCasterKey(unsigned tier,const std::vector<Index>& indices){
        cachedTier=tier;cachedCasterIndices=indices;cacheValid=true;
    }
    void cacheCasters(unsigned tier,const std::vector<Vertex>& dynamic,const std::vector<Index>& indices={}){
        packPositions(cachedCasterPositions,dynamic);cacheCasterKey(tier,indices);
    }
    void beginShadow(GLuint target=0,bool clear=true){
        // Any direct shadow target mutation invalidates retained-region
        // provenance. Only a successful static seed plus its following
        // actor draw may record a new dirty bound.
        liveShadowRestore.invalidate();
        // The color target cannot be sampled while it is attached for writing.
        gl.ActiveTexture(GL_TEXTURE2);gl.BindTexture(GL_TEXTURE_2D,0);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,target?target:shadowFramebuffer);gl.Viewport(0,0,shadowSize,shadowSize);
        gl.Disable(GL_BLEND);gl.Disable(GL_DITHER);gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.ClearColor(1,1,1,1);if(clear)gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        gl.UseProgram(shadowProgram);
    }
    // Keep packed color AND the D16 depth attachment. Copying color
    // alone would let a farther dynamic caster overwrite static shadows.
    bool seedStaticShadow(unsigned key,GLuint mesh,GLsizei count,GLuint elements=0){
        if(!staticShadowTarget())return false;
        if(!staticShadowValid||staticShadowKey!=key){
            beginShadow(staticShadowFramebuffer);
            drawStaticCasters(mesh,count,elements);
            if(gl.GetError()!=GL_NO_ERROR)return staticShadowFallback("rasterization");
            staticShadowKey=key;staticShadowValid=true;++staticShadowBakes;
            staticShadowVertices+=std::uint64_t(count);
        }
        const auto rect=liveShadowRestore.choose(key,shadowSize,partialShadowRequested);
        beginShadow(shadowFramebuffer,false);
        if(rect.empty()){
            // The previous actor geometry touched no shadow texels.
            // The live target is already an exact static image.
            ++staticShadowEmptyRestores;return true;
        }
        gl.BindFramebuffer(readFramebuffer,staticShadowFramebuffer);
        gl.BindFramebuffer(drawFramebuffer,shadowFramebuffer);
        gl.BlitFramebuffer(rect.x0,rect.y0,rect.x1,rect.y1,rect.x0,rect.y0,rect.x1,rect.y1,
            GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT,GL_NEAREST);
        // Restore both draw/read binding before the dynamic raster pass.
        gl.BindFramebuffer(GL_FRAMEBUFFER,shadowFramebuffer);
        if(gl.GetError()!=GL_NO_ERROR)return staticShadowFallback("color/depth copy");
        ++staticShadowCopies;staticShadowCopiedPixels+=rect.pixels();
        if(!(rect==shadow_restore::full(shadowSize)))++staticShadowPartialCopies;
        return true;
    }
    void endShadow(){
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Enable(GL_DITHER);
        gl.ClearColor(12/255.f,25/255.f,40/255.f,1);
        gl.ActiveTexture(GL_TEXTURE2);gl.BindTexture(GL_TEXTURE_2D,shadowTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.UseProgram(program);gl.Uniform2f(shadowTexel,1.f/shadowSize,1.f/shadowSize);
    }
    UiVertex screenVertex(SDL_FPoint p,SDL_Color c)const{
        return {2*p.x/screenW-1,1-2*p.y/screenH,c.r,c.g,c.b,c.a};
    }
    void triangle(SDL_FPoint a,SDL_FPoint b,SDL_FPoint c,SDL_Color colorValue){
        overlay.push_back(screenVertex(a,colorValue));overlay.push_back(screenVertex(b,colorValue));overlay.push_back(screenVertex(c,colorValue));
    }
public:
    // Apply a bounded, opt-in sampler-state improvement only to loaded
    // repeat ground textures. The packed meadow relief and its original
    // procedural counterpart must share filtering to keep Earth BA exact.
    // No asset, mip size, shader, drawing
    // or texture binding changes persist. A failed setting restores 1x
    // filtering and retains the already validated material uploads.
    terrain_filter::Result configureTerrainFilter(unsigned request){
        terrain_filter::Result result;result.requested=request;
        if(!terrain_filter::valid(request))return result;
        result.supported=SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic")==SDL_TRUE;
        if(!result.supported)return result;
        const auto getFloat=reinterpret_cast<PFNGLGETFLOATVPROC>(SDL_GL_GetProcAddress("glGetFloatv"));
        const auto setFloat=reinterpret_cast<PFNGLTEXPARAMETERFPROC>(SDL_GL_GetProcAddress("glTexParameterf"));
        const auto getTexture=reinterpret_cast<PFNGLGETTEXPARAMETERFVPROC>(SDL_GL_GetProcAddress("glGetTexParameterfv"));
        if(!getFloat||!setFloat||!getTexture){result.supported=false;return result;}
        getFloat(terrain_filter::maxTextureAnisotropy,&result.available);
        const GLenum error=gl.GetError();
        if(error!=GL_NO_ERROR||!std::isfinite(result.available)||result.available<1.f){
            result.supported=false;result.available=1;return result;
        }
        // A live transition to 1x must really restore the same five
        // samplers. It is not simply a request to skip configuration.
        const float target=terrain_filter::select(request,true,result.available);
        GLint active=0,binding=0;
        gl.GetIntegerv(GL_ACTIVE_TEXTURE,&active);gl.GetIntegerv(GL_TEXTURE_BINDING_2D,&binding);
        if(gl.GetError()!=GL_NO_ERROR||active<GL_TEXTURE0){
            result.verified=false;return result;
        }
        const std::array<GLuint,5> candidates{photoReady?photoTextures[0]:0u,photoReady?photoTextures[1]:0u,
            meadowReady?meadowTextures[0]:0u,meadowReady?meadowTextures[1]:0u,reliefTextures[0]};
        bool ok=true;
        for(GLuint id:candidates)if(id){
            gl.BindTexture(GL_TEXTURE_2D,id);setFloat(GL_TEXTURE_2D,terrain_filter::textureMaxAnisotropy,target);
            GLfloat confirmed=0.f;getTexture(GL_TEXTURE_2D,terrain_filter::textureMaxAnisotropy,&confirmed);
            if(gl.GetError()!=GL_NO_ERROR||!std::isfinite(confirmed)||std::abs(confirmed-target)>.001f){ok=false;break;}
            ++result.textures;
        }
        if(ok&&result.textures)result.applied=target;
        else{
            for(GLuint id:candidates)if(id){
                gl.BindTexture(GL_TEXTURE_2D,id);setFloat(GL_TEXTURE_2D,terrain_filter::textureMaxAnisotropy,1.f);
                GLfloat restored=0.f;getTexture(GL_TEXTURE_2D,terrain_filter::textureMaxAnisotropy,&restored);
                if(gl.GetError()!=GL_NO_ERROR||!std::isfinite(restored)||std::abs(restored-1.f)>.001f)result.verified=false;
            }
            result.textures=0;
        }
        gl.ActiveTexture(GLenum(active));gl.BindTexture(GL_TEXTURE_2D,GLuint(binding));
        GLint activeAfter=0,bindingAfter=0;
        gl.GetIntegerv(GL_ACTIVE_TEXTURE,&activeAfter);gl.GetIntegerv(GL_TEXTURE_BINDING_2D,&bindingAfter);
        if(gl.GetError()!=GL_NO_ERROR||activeAfter!=active||bindingAfter!=binding)result.verified=false;
        return result;
    }
    Gpu()=default;
    void useIndexedForestTemplates(bool meshes,bool cards){forestTemplateIndexRequested=meshes;forestCardIndexRequested=cards;}
    void useIndexedPhotoTemplates(bool rocks,bool ferns){rockTemplateIndexRequested=rocks;fernTemplateIndexRequested=ferns;}
    void useIndexedGrassTemplate(bool enabled){grassIndexRequested=enabled;}
    void useGrassTerrainLane(bool enabled){grassTerrainRequested=enabled;}
    Gpu(const Gpu&)=delete;Gpu& operator=(const Gpu&)=delete;
    ~Gpu(){release();}
    void release(){
        timer.release();releaseTerrain();releaseDense();releaseLeaves();releaseRocks();releaseFerns();releaseForest();releaseStone();releaseBark();releaseStaticShadow();releasePackedCaster();
        releaseStaticElements(0);releaseStaticElements(1);releaseStaticElements(treeSlot);
        releaseCasterElements(0);releaseCasterElements(1);
        if(gl.DeleteBuffers){gl.DeleteBuffers(1,&treeMesh);gl.DeleteBuffers(2,staticMeshes);gl.DeleteBuffers(2,shadowMeshes);gl.DeleteBuffers(1,&stream);gl.DeleteBuffers(1,&indexStream);gl.DeleteBuffers(1,&ui);gl.DeleteBuffers(1,&quad);}
        if(gl.DeleteFramebuffers){gl.DeleteFramebuffers(1,&framebuffer);gl.DeleteFramebuffers(1,&shadowFramebuffer);}
        if(gl.DeleteTextures){gl.DeleteTextures(1,&color);gl.DeleteTextures(1,&materialTexture);gl.DeleteTextures(1,&shadowTexture);gl.DeleteTextures(2,reliefTextures);gl.DeleteTextures(1,&canopyTexture);gl.DeleteTextures(1,&cloudTexture);gl.DeleteTextures(1,&volumeCloudTexture);gl.DeleteTextures(2,photoTextures);gl.DeleteTextures(2,meadowTextures);}
        if(gl.DeleteRenderbuffers){gl.DeleteRenderbuffers(1,&depth);gl.DeleteRenderbuffers(1,&shadowDepth);}
        if(gl.DeleteProgram)for(GLuint p:{program,actorProgram,shadowProgram,skyProgram,blitProgram,edgeResolveProgram,uiProgram})if(p)gl.DeleteProgram(p);
        packedCasterFailed=false;casterTraffic={};uploadedIndices.clear();cachedCasterIndices.clear();cachedCasterPositions.clear();
        program=actorProgram=shadowProgram=skyProgram=blitProgram=edgeResolveProgram=uiProgram=stream=indexStream=ui=quad=treeMesh=framebuffer=color=depth=materialTexture=staticMeshes[0]=staticMeshes[1]=0;
        shadowFramebuffer=shadowTexture=shadowDepth=shadowMeshes[0]=shadowMeshes[1]=reliefTextures[0]=reliefTextures[1]=canopyTexture=cloudTexture=volumeCloudTexture=0;volumeCloudReady=false;activeSky=0;shadowSize=0;cacheValid=false;photoTextures[0]=photoTextures[1]=0;photoReady=false;activePhoto=0;meadowTextures[0]=meadowTextures[1]=0;meadowReady=false;activeMeadow=0;
    }
    void init(const std::vector<Vertex>& low,const std::vector<Vertex>& high,
              const std::vector<Vertex>& lowCast,const std::vector<Vertex>& highCast,
              const std::vector<SpatialRange>& lowRanges,const std::vector<SpatialRange>& highRanges,
              const std::vector<Vertex>& treeVertices,const std::vector<VegetationObject>& treeRanges,const GroundAsset* photoAsset=nullptr,const GroundAsset* meadowAsset=nullptr,const std::vector<Vertex>& leafMeshVertices={},const std::vector<leaf_cards::Object>& leafObjects={},const leaf_cards::Image* photoLeaves=nullptr,bool fullMeadow=false,bool splitMaterials=true,bool meadowPalette=true,bool bladeLighting=true,bool curvedTufts=true,bool weatherStone=false,bool microfacetMetal=false,bool forgeDetail=false,bool terrainSpecialization=false,bool hammered=true,bool pebbled=true,bool scenicDetail=false,bool woodlandSkyRequested=false,bool fineGrassRequested=false,bool terrainShadowReject=false,bool fastMeadowFrame=false,bool seamlessGrassRequested=false,bool rootContactRequested=true,bool bilinearShadow=false,bool fineLeaf=false,bool staticIndex=false,bool foliageIndex=false,bool scenicMineralRequested=false,bool wideFoliageIndex=false,bool spreadGrassRequested=false,const grass_pigment::Asset* grassPigment=nullptr,bool bakedGrassPigment=false,bool sculptedClouds=false,bool scenicGrassRequested=false,bool veinedCanopy=true){
        if(!completeVegetation(treeRanges,treeVertices.size()))throw std::runtime_error("Invalid vegetation ranges");
        trees=treeRanges;vegetation.reset();
        if(!completeRanges(lowRanges,low.size())||!completeRanges(highRanges,high.size()))throw std::runtime_error("Invalid static spatial ranges");
        spatialRanges[0]=lowRanges;spatialRanges[1]=highRanges;staticGroups[0]=makeRangeGroups(lowRanges);staticGroups[1]=makeRangeGroups(highRanges);visible.reserve(std::max(lowRanges.size(),highRanges.size()));
        gl.load();
        // On devices that rasterize the entire map each refresh, the
        // indexed path remains an explicit memory-saving opt-in.
        if(indexedCasterAutomatic&&!gl.BlitFramebuffer)indexedCasterRequested=false;
        GLint currentFramebuffer{};gl.GetIntegerv(GL_FRAMEBUFFER_BINDING,&currentFramebuffer);
        defaultFramebuffer=GLuint(currentFramebuffer);
        const auto* driver=gl.GetString(GL_RENDERER);
        const std::string name=driver?reinterpret_cast<const char*>(driver):"unknown";
        softwareDriver=name.find("llvmpipe")!=std::string::npos||name.find("softpipe")!=std::string::npos||
            name.find("SwiftShader")!=std::string::npos||name.find("Software Rasterizer")!=std::string::npos;
        scenicGrass=scenicGrassRequested;fullMeadowSampling=fullMeadow;naturalMeadow=meadowPalette;grassLighting=bladeLighting;curvedGrass=curvedTufts;stoneWeathering=weatherStone;metalLighting=microfacetMetal;forgeGrain=forgeDetail;hammeredForge=hammered;pebbledLeather=pebbled;hillDetail=scenicDetail;scenicMineral=scenicMineralRequested;woodlandSky=woodlandSkyRequested;rootContact=rootContactRequested;fineGrass=fineGrassRequested&&curvedGrass;spreadGrass=spreadGrassRequested&&fineGrass;seamlessGrass=seamlessGrassRequested&&naturalMeadow;terrainRejectRequested=terrainShadowReject;fastMeadowFrameRequested=fastMeadowFrame;bilinearShadowRequested=bilinearShadow;fineLeafRequested=fineLeaf;staticIndexRequested=staticIndex;foliageIndexRequested=foliageIndex;wideFoliageRequested=wideFoliageIndex;
        if(splitMaterials){
            try{
                actorProgram=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Actors,naturalMeadow,false,false,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail));
                actorU=actorLocations(actorProgram);
                program=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Environment,naturalMeadow,false,stoneWeathering,false,false,false,false,hillDetail,false,false,scenicMineral));
            }catch(const std::exception& e){
                std::cerr<<"Optional material specialization fallback: "<<e.what()<<"\n";
                gl.UseProgram(0);
                if(actorProgram)gl.DeleteProgram(actorProgram);
                if(program)gl.DeleteProgram(program);
                actorProgram=program=0;
                for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
            }
        }
        if(!program)program=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Unified,naturalMeadow,false,stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail,false,false,scenicMineral));
        shadowProgram=link(shaders::shadowVertex(),shaders::shadowFragment());
        skyProgram=link(shaders::skyVertex,shaders::skyFragment());
        blitProgram=link(shaders::fullscreenVertex,shaders::blitFragment());
        uiProgram=link(shaders::uiVertex,shaders::uiFragment());
        gl.UseProgram(program);eye=gl.GetUniformLocation(program,"uEye");
        right=gl.GetUniformLocation(program,"uRight");up=gl.GetUniformLocation(program,"uUp");forward=gl.GetUniformLocation(program,"uForward");
        projection=gl.GetUniformLocation(program,"uProjection");
        detail=gl.GetUniformLocation(program,"uDetail");materials=gl.GetUniformLocation(program,"uMaterials");
        shadowSampler=gl.GetUniformLocation(program,"uShadowMap");shadowQuality=gl.GetUniformLocation(program,"uShadowQuality");
        shadowTexel=gl.GetUniformLocation(program,"uShadowTexel");
        atmosphereEnabled=gl.GetUniformLocation(program,"uAtmosphere");gl.Uniform1i(atmosphereEnabled,0);
        gl.Uniform1i(materials,1);gl.Uniform1i(shadowSampler,2);gl.Uniform1i(shadowQuality,0);
        gl.Uniform1i(gl.GetUniformLocation(program,"uGroundRelief"),3);
        gl.Uniform1i(gl.GetUniformLocation(program,"uWallRelief"),4);
        gl.Uniform1i(gl.GetUniformLocation(program,"uCanopy"),5);
        photoMode=gl.GetUniformLocation(program,"uPhotoGround");gl.Uniform1i(photoMode,0);
        gl.Uniform1i(gl.GetUniformLocation(program,"uPhotoDiffuse"),7);
        gl.Uniform1i(gl.GetUniformLocation(program,"uPhotoDetail"),0);
        meadowMode=gl.GetUniformLocation(program,"uPhotoMeadow");gl.Uniform1i(meadowMode,0);
        gl.Uniform1i(gl.GetUniformLocation(program,"uMeadowDiffuse"),6);
        skyRight=gl.GetUniformLocation(skyProgram,"uRight");skyUp=gl.GetUniformLocation(skyProgram,"uUp");
        skyForward=gl.GetUniformLocation(skyProgram,"uForward");skyProjection=gl.GetUniformLocation(skyProgram,"uProjection");
        skyQuality=gl.GetUniformLocation(skyProgram,"uSkyQuality");
        gl.UseProgram(skyProgram);gl.Uniform1i(gl.GetUniformLocation(skyProgram,"uClouds"),6);gl.Uniform1i(skyQuality,0);
        gl.UseProgram(blitProgram);gl.Uniform1i(gl.GetUniformLocation(blitProgram,"uScene"),0);gl.UseProgram(program);
        gl.ActiveTexture(GL_TEXTURE1);gl.GenTextures(1,&materialTexture);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
        const auto tile=makeMaterialTexture();
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,materialTextureSize,materialTextureSize,0,GL_RGBA,GL_UNSIGNED_BYTE,tile.data());
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        gl.GenerateMipmap(GL_TEXTURE_2D);
        const auto relief=makeReliefTextures(makeMaterialHeights());
        gl.GenTextures(2,reliefTextures);
        for(unsigned i=0;i<2;i++){
            gl.ActiveTexture(GL_TEXTURE3+i);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[i]);
            gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,materialTextureSize,materialTextureSize,0,GL_RGBA,GL_UNSIGNED_BYTE,relief[i].data());
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
            gl.GenerateMipmap(GL_TEXTURE_2D);
        }
        gl.ActiveTexture(GL_TEXTURE5);gl.GenTextures(1,&canopyTexture);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);
        const auto canopy=flora::makeCanopyTexture(veinedCanopy);
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,flora::canopyTextureSize,flora::canopyTextureSize,0,GL_RGBA,GL_UNSIGNED_BYTE,canopy.data());
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        gl.GenerateMipmap(GL_TEXTURE_2D);
        gl.ActiveTexture(GL_TEXTURE6);gl.GenTextures(1,&cloudTexture);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);
        const auto clouds=makeCloudTexture();
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,cloudTextureSize,cloudTextureSize,0,GL_RGBA,GL_UNSIGNED_BYTE,clouds.data());
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        gl.GenerateMipmap(GL_TEXTURE_2D);
        if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("GL procedural texture initialization failed");
        // Optional original high-quality cloud volume texture. The lower
        // tiers and reference use their unchanged 256px weather field.
        try{
            const auto volumeCloud=makeVolumeCloudTexture(sculptedClouds);
            gl.GenTextures(1,&volumeCloudTexture);gl.BindTexture(GL_TEXTURE_2D,volumeCloudTexture);
            gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,volumeCloudSize,volumeCloudSize,0,GL_RGBA,GL_UNSIGNED_BYTE,volumeCloud.data());
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
            gl.GenerateMipmap(GL_TEXTURE_2D);
            if(!volumeCloudTexture||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("texture upload");
            volumeCloudReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional volume cloud fallback: "<<e.what()<<"\n";
            if(volumeCloudTexture)gl.DeleteTextures(1,&volumeCloudTexture);
            volumeCloudTexture=0;volumeCloudReady=false;
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;++i){}
        }
        gl.BindTexture(GL_TEXTURE_2D,cloudTexture);
        if(photoAsset&&photoAsset->diffuse.size()==photoGroundPixels*3&&photoAsset->detail.size()==photoGroundPixels*4){
            gl.GenTextures(2,photoTextures);
            for(unsigned i=0;i<2;i++){
                gl.ActiveTexture(i?GL_TEXTURE0:GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoTextures[i]);
                const auto format=i?GL_RGBA:GL_RGB;
                const auto& data=i?photoAsset->detail:photoAsset->diffuse;
                gl.TexImage2D(GL_TEXTURE_2D,0,format,photoGroundSize,photoGroundSize,0,format,GL_UNSIGNED_BYTE,data.data());
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
                gl.GenerateMipmap(GL_TEXTURE_2D);
            }
            // The licensed tile is optional: an allocation/upload failure
            // should keep the original renderer, not force the CPU backend.
            photoReady=photoTextures[0]!=0&&photoTextures[1]!=0&&gl.GetError()==GL_NO_ERROR;
            if(!photoReady){
                gl.DeleteTextures(2,photoTextures);photoTextures[0]=photoTextures[1]=0;
                for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
            }
        }
        if(meadowAsset){
            const auto packed=packMeadow(*meadowAsset,relief[0]);
            if(packed){
                gl.GenTextures(2,meadowTextures);
                for(unsigned i=0;i<2;i++){
                    gl.ActiveTexture(i?GL_TEXTURE3:GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,meadowTextures[i]);
                    const auto& data=i?packed->groundRelief:packed->colorAO;
                    gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,photoGroundSize,photoGroundSize,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
                    gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                    gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                    gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
                    gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
                    gl.GenerateMipmap(GL_TEXTURE_2D);
                }
                meadowReady=meadowTextures[0]!=0&&meadowTextures[1]!=0&&gl.GetError()==GL_NO_ERROR;
                if(!meadowReady){
                    gl.DeleteTextures(2,meadowTextures);meadowTextures[0]=meadowTextures[1]=0;
                    for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
                }
            }
        }
        // These two units are multiplexed between programs or variants;
        // restore the original textures for initialization/readback smoke.
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);
        gl.ActiveTexture(GL_TEXTURE0);
        gl.GenBuffers(1,&treeMesh);gl.GenBuffers(2,staticMeshes);gl.GenBuffers(2,shadowMeshes);gl.GenBuffers(1,&stream);gl.GenBuffers(1,&indexStream);gl.GenBuffers(1,&ui);
        gl.GenBuffers(1,&quad);
        constexpr float quadVertices[]{-1,-1,1,-1,1,1,-1,-1,1,1,-1,1};
        gl.BindBuffer(GL_ARRAY_BUFFER,quad);gl.BufferData(GL_ARRAY_BUFFER,sizeof(quadVertices),quadVertices,GL_STATIC_DRAW);
        uploadStaticScene(treeMesh,treeSlot,treeVertices);
        uploadStaticScene(staticMeshes[0],0,low);staticCounts[0]=GLsizei(low.size());
        uploadStaticScene(staticMeshes[1],1,high);staticCounts[1]=GLsizei(high.size());
        uploadCasters(shadowMeshes[0],lowCast,0);shadowCounts[0]=GLsizei(lowCast.size());
        uploadCasters(shadowMeshes[1],highCast,1);shadowCounts[1]=GLsizei(highCast.size());
        overlay.reserve(16000);
        if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("GL buffer initialization failed");
        initDense(bakedGrassPigment?grassPigment:nullptr);if(grassPigment&&!bakedGrassPigment)initGrassPigment(*grassPigment);initLeaves(leafMeshVertices,leafObjects,photoLeaves);
        if(terrainSpecialization)initTerrain(high,highCast);
        std::cout<<"Depth renderer: "<<gl.GetString(GL_VERSION)<<" / "<<gl.GetString(GL_RENDERER)<<"\n";
        std::cout<<"Dense grass instancing: "<<(grassReady?gl.instancePath:"legacy geometry fallback")<<"\n";
    }
    void initAiryCanopy(const std::vector<Vertex>& opaque,const std::vector<VegetationObject>& objects,
                        const std::vector<Vertex>& cards,const std::vector<leaf_cards::Object>& cardObjects){
        if(!leafReady||!leafPhotoReady||opaque.empty()||cards.empty())return;
        try{
            if(objects.size()!=cardObjects.size()||!completeVegetation(objects,opaque.size())||!leaf_cards::valid(cardObjects,cards.size())||
               std::any_of(objects.begin(),objects.end(),[](const auto& o){return o.groundCover;}))
                throw std::runtime_error("Invalid airy canopy ranges");
            airyTrees=objects;airyLeafRanges=cardObjects;
            gl.GenBuffers(1,&airyTreeMesh);gl.GenBuffers(1,&airyLeafMesh);
            uploadStaticScene(airyTreeMesh,airyTreeSlot,opaque);uploadStaticScene(airyLeafMesh,airyLeafSlot,cards);
            if(!airyTreeMesh||!airyLeafMesh||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Airy canopy upload failed");
            airyReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional airy canopy fallback: "<<e.what()<<"\n";releaseAiry();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
    }
    void initScannedRock(const scanned_rock::Asset& asset,const std::vector<scanned_rock::Placement>& rocks,
                         const std::vector<Vertex>& filtered,const std::vector<SpatialRange>& ranges,const std::vector<Vertex>& casters,bool varied=false,bool contactPigment=false){
        if(!gl.DrawInstanced||!gl.Divisor||rocks.empty())return;
        try{
            if(!completeRanges(ranges,filtered.size()))throw std::runtime_error("Invalid filtered scene ranges");
            rockPlacements=rocks;rockStaticRanges=ranges;staticGroups[2]=makeRangeGroups(ranges);rockSelection.reset(rocks.size());
            if(terrainProgram)terrainMarked[2]=terrain_spans::mark(filtered);
            if(grassTerrainProgram)grassTerrainMarked[2]=terrain_spans::outerGrass(filtered);
            for(auto& v:rockUploaded)v.reserve(rocks.size());
            rockVaried=varied;rockProgram=link(shaders::scannedRockVertex(varied),shaders::scannedRockFragment());
            gl.UseProgram(rockProgram);
            const auto loc=[&](const char* name){return gl.GetUniformLocation(rockProgram,name);};
            rockU={loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),
                loc("uShadowQuality"),loc("uShadowTexel"),loc("uRelief"),loc("uAtmosphere")};
            gl.Uniform1i(loc("uRockColor"),0);gl.Uniform1i(loc("uRockDetail"),7);gl.Uniform1i(loc("uShadowMap"),2);
            gl.GenTextures(2,rockTextures);gl.GenBuffers(3,rockTemplates);gl.GenBuffers(3,rockStreams);
            const auto rootedColor=contactPigment?scanned_rock::rockContactColor(asset):std::vector<std::uint8_t>{};
            for(unsigned i=0;i<2;i++){
                gl.ActiveTexture(i?GL_TEXTURE7:GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,rockTextures[i]);
                gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,scanned_rock::textureSize,scanned_rock::textureSize,0,GL_RGBA,GL_UNSIGNED_BYTE,i||!contactPigment?asset.textures[i].data():rootedColor.data());
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);gl.GenerateMipmap(GL_TEXTURE_2D);
            }
            for(unsigned i=0;i<3;i++){
                const auto& t=asset.tiers[i];
                uploadInstancedTemplate(rockTemplates[i],rockElements[i],rockCounts[i],rockUnique[i],t,rockTemplateIndexRequested,rockTemplateBefore,rockTemplateAfter);
                if(rockElements[i])std::cout<<"Scanned rock template "<<i<<" indexed "<<rockCounts[i]<<" -> "<<rockUnique[i]<<" unique\n";
            }
            gl.GenBuffers(1,&rockStatic);gl.GenBuffers(1,&rockCasters);
            uploadStaticScene(rockStatic,2,filtered);rockStaticCount=GLsizei(filtered.size());
            uploadCasters(rockCasters,casters,2);rockCasterCount=GLsizei(casters.size());
            initTerrainCoverage(1,casters);
            if(!rockStatic||!rockCasters||!rockTextures[0]||!rockTextures[1]||!rockTemplates[0]||!rockTemplates[1]||!rockTemplates[2]||!rockStreams[0]||!rockStreams[1]||!rockStreams[2]||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Scanned rock GPU allocation failed");
            rockReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional scanned rock fallback: "<<e.what()<<"\n";releaseRocks();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);gl.UseProgram(program);
    }
    void initFerns(const photo_fern::Asset& asset,const std::vector<photo_fern::Placement>& ferns,
                   const std::vector<Vertex>& filtered,const std::vector<SpatialRange>& ranges){
        if(!gl.DrawInstanced||!gl.Divisor||ferns.empty())return;
        try{
            if(!completeRanges(ranges,filtered.size()))throw std::runtime_error("Invalid fern-filtered ranges");
            fernPlacements=ferns;fernStaticRanges=ranges;staticGroups[3]=makeRangeGroups(ranges);fernSelection.reset(ferns.size());
            if(terrainProgram)terrainMarked[3]=terrain_spans::mark(filtered);
            if(grassTerrainProgram)grassTerrainMarked[3]=terrain_spans::outerGrass(filtered);
            for(auto& v:fernUploaded)v.reserve(ferns.size());
            fernProgram=link(shaders::fernVertex(),shaders::leafFragment());
            gl.UseProgram(fernProgram);
            const auto loc=[&](const char* name){return gl.GetUniformLocation(fernProgram,name);};
            fernU={loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),loc("uShadowQuality"),loc("uAtmosphere")};
            gl.Uniform1i(loc("uLeaves"),0);gl.Uniform1i(loc("uShadowMap"),2);gl.Uniform1i(loc("uPhotoLeaf"),1);
            gl.GenTextures(1,&fernTexture);gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,fernTexture);
            const auto mips=leaf_cards::mipChain(asset.atlas,true);
            if(mips.empty())throw std::runtime_error("Invalid fern photo atlas");
            for(std::size_t i=0;i<mips.size();i++){
                const auto& image=mips[i];
                gl.TexImage2D(GL_TEXTURE_2D,GLint(i),GL_RGBA,image.size,image.size,0,GL_RGBA,GL_UNSIGNED_BYTE,image.rgba.data());
            }
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            gl.GenBuffers(4,fernTemplates);gl.GenBuffers(4,fernStreams);
            for(unsigned i=0;i<4;i++){
                const auto& mesh=asset.meshes[i];
                uploadInstancedTemplate(fernTemplates[i],fernElements[i],fernCounts[i],fernUnique[i],mesh,fernTemplateIndexRequested,fernTemplateBefore,fernTemplateAfter);
                if(fernElements[i])std::cout<<"Photo fern template "<<i<<" indexed "<<fernCounts[i]<<" -> "<<fernUnique[i]<<" unique\n";
                if(!fernTemplates[i]||!fernStreams[i])throw std::runtime_error("Fern instance buffers failed");
            }
            gl.GenBuffers(1,&fernStatic);uploadStaticScene(fernStatic,3,filtered);fernStaticCount=GLsizei(filtered.size());
            if(!fernTexture||!fernStatic||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Fern GPU allocation failed");
            fernReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional photo fern fallback: "<<e.what()<<"\n";releaseFerns();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);gl.UseProgram(program);
    }
    void initBark(const GroundAsset& asset){
        if(asset.diffuse.size()!=photoGroundPixels*3||asset.detail.size()!=photoGroundPixels*4)return;
        try{
            barkProgram=link(shaders::worldVertex(),
                shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Environment,naturalMeadow,true,stoneWeathering,false,false,false,false,hillDetail));
            barkU=actorLocations(barkProgram);
            const auto loc=[&](const char* n){return gl.GetUniformLocation(barkProgram,n);};
            barkTier=loc("uBarkTier");barkMeadow=loc("uPhotoMeadow");
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);
            gl.Uniform1i(loc("uCanopy"),5);gl.Uniform1i(loc("uMeadowDiffuse"),6);
            gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
            gl.Uniform1i(loc("uPhotoGround"),0);gl.Uniform1i(barkMeadow,0);gl.Uniform1i(barkTier,0);
            gl.GenTextures(2,barkTextures);
            for(unsigned i=0;i<2;i++){
                const auto& bytes=i?asset.detail:asset.diffuse;
                const GLenum format=i?GL_RGBA:GL_RGB;
                gl.ActiveTexture(i?GL_TEXTURE0:GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,barkTextures[i]);
                gl.TexImage2D(GL_TEXTURE_2D,0,format,photoGroundSize,photoGroundSize,0,format,GL_UNSIGNED_BYTE,bytes.data());
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
                gl.GenerateMipmap(GL_TEXTURE_2D);
            }
            if(!barkTextures[0]||!barkTextures[1]||barkTier<0||gl.GetError()!=GL_NO_ERROR)
                throw std::runtime_error("Photo bark GPU allocation failed");
            barkReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional photo bark fallback: "<<e.what()<<"\n";releaseBark();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        restoreBarkBindings();
    }
    void initStone(const GroundAsset& asset,const std::array<std::vector<DrawSpan>,4>& marks,std::size_t highExpected=stone_facing::shaftVertices){
        if(asset.diffuse.size()!=photoGroundPixels*3||asset.detail.size()!=photoGroundPixels*4)return;
        try{
            if(!stone_facing::valid(marks[0],std::size_t(staticCounts[0]))||
                !stone_facing::valid(marks[1],std::size_t(staticCounts[1]),highExpected)||
                (rockReady&&!stone_facing::valid(marks[2],std::size_t(rockStaticCount),highExpected))||
                (fernReady&&!stone_facing::valid(marks[3],std::size_t(fernStaticCount),highExpected)))
                throw std::runtime_error("Invalid stone facing ranges");
            stoneMarked=marks;stoneBase.reserve(256);stoneVisible.reserve(16);
            stoneProgram=link(shaders::worldVertex(),shaders::stoneFragment(stoneWeathering));
            gl.UseProgram(stoneProgram);
            const auto loc=[&](const char* n){return gl.GetUniformLocation(stoneProgram,n);};
            stoneU={loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),loc("uStoneTier"),
                    loc("uShadowQuality"),loc("uShadowTexel"),loc("uAtmosphere")};
            gl.Uniform1i(loc("uStoneColor"),7);gl.Uniform1i(loc("uStoneDetail"),0);gl.Uniform1i(loc("uShadowMap"),2);
            gl.GenTextures(2,stoneTextures);
            for(unsigned i=0;i<2;i++){
                const auto& bytes=i?asset.detail:asset.diffuse;
                const GLenum format=i?GL_RGBA:GL_RGB;
                gl.ActiveTexture(i?GL_TEXTURE0:GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,stoneTextures[i]);
                gl.TexImage2D(GL_TEXTURE_2D,0,format,photoGroundSize,photoGroundSize,0,format,GL_UNSIGNED_BYTE,bytes.data());
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
                gl.GenerateMipmap(GL_TEXTURE_2D);
            }
            if(!stoneTextures[0]||!stoneTextures[1]||gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Photo masonry GPU allocation failed");
            stoneReady=true;
        }catch(const std::exception& e){
            std::cerr<<"Optional photo masonry fallback: "<<e.what()<<"\n";releaseStone();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);gl.UseProgram(program);
    }
    void initForest(bool fullLod=false,bool impostors=true,bool natural=false,bool wide=false,bool layered=false,bool compact=false,bool clustered=false,bool highAtlas=false,bool roundedConifer=false,bool scaledNormal=false,bool coherentConifer=false){
        fullForestLod=fullLod;wideForestRequested=wide;
        if(!gl.DrawInstanced||!gl.Divisor)return;
        try{
            auto t=distant_forest::makeTemplates(layered,compact,clustered,roundedConifer,coherentConifer);
            if(!distant_forest::validTemplates(t))throw std::runtime_error("Invalid forest templates");
            forestPlacements=distant_forest::placements(t);
            if(forestPlacements.empty())throw std::runtime_error("No forest placements");
            forestSelection.reset(forestPlacements.size());
            for(auto& v:forestUploaded)v.reserve(forestPlacements.size());
            forestProgram=link(shaders::forestVertex(),shaders::forestFragment());gl.UseProgram(forestProgram);
            const auto loc=[&](const char* name){return gl.GetUniformLocation(forestProgram,name);};
            forestU={loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),loc("uAtmosphere")};
            gl.Uniform1i(loc("uMaterials"),1);gl.Uniform1i(loc("uCanopy"),5);
            gl.GenBuffers(distant_forest::templateCount,forestTemplates);gl.GenBuffers(distant_forest::templateCount,forestStreams);
            for(unsigned i=0;i<distant_forest::templateCount;i++){
                const auto& mesh=t.meshes[i];
                uploadInstancedTemplate<distant_forest::Vertex,8>(forestTemplates[i],forestElements[i],forestCounts[i],forestUnique[i],
                    mesh,forestTemplateIndexRequested,forestTemplateBefore,forestTemplateAfter);
                if(forestElements[i]){forestIndexedSource[i]=forestTemplates[i];std::cout<<"Forest template "<<i<<" indexed "<<forestCounts[i]<<" -> "<<forestUnique[i]<<" unique\n";}
                if(!forestTemplates[i]||!forestStreams[i])throw std::runtime_error("Forest GPU buffers failed");
            }
            if(layered||compact){
                // The natural atlas still reads the unchanged reference
                // mid mesh. Only High scene rendering uses the refined
                // mid template; lower presets and fallback retain it.
                const auto richMid=distant_forest::fitLayeredConifer(t.bounds[1],false,compact,roundedConifer,coherentConifer);
                if(richMid.empty()||richMid.size()%3||richMid.size()/3>(compact?distant_forest::compactMidConiferBudget:distant_forest::layeredMidConiferBudget))
                    throw std::runtime_error("Invalid layered mid conifer");
                gl.GenBuffers(1,&forestRichMid);
                uploadInstancedTemplate<distant_forest::Vertex,8>(forestRichMid,forestRichMidElements,forestRichMidCount,forestRichMidUnique,
                    richMid,forestTemplateIndexRequested,forestTemplateBefore,forestTemplateAfter);
                if(forestRichMidElements){forestRichMidSource=forestRichMid;std::cout<<"Forest conifer mid indexed "<<forestRichMidCount<<" -> "<<forestRichMidUnique<<" unique\n";}
                if(!forestRichMid)throw std::runtime_error("Layered mid conifer GPU buffer failed");
            }
            if(clustered){
                const auto broadMid=distant_forest::fitClusteredBroadleaf(t.bounds[0],false);
                if(broadMid.empty()||broadMid.size()!=t.meshes[1].size())
                    throw std::runtime_error("Invalid clustered broadleaf mesh");
                gl.GenBuffers(1,&forestBroadMid);
                uploadInstancedTemplate<distant_forest::Vertex,8>(forestBroadMid,forestBroadMidElements,forestBroadMidCount,forestBroadMidUnique,
                    broadMid,forestTemplateIndexRequested,forestTemplateBefore,forestTemplateAfter);
                if(forestBroadMidElements){forestBroadMidSource=forestBroadMid;std::cout<<"Forest broadleaf mid indexed "<<forestBroadMidCount<<" -> "<<forestBroadMidUnique<<" unique\n";}
                if(!forestBroadMid)throw std::runtime_error("Clustered broadleaf buffer failed");
            }
            if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("Forest GPU allocation failed");
            forestReady=true;
            if(impostors&&!fullLod)initForestImpostors(t,natural,highAtlas,scaledNormal);
            std::cout<<"Distant woodland "<<forestPlacements.size()<<" placements, six shared meshes; "<<(compact?(roundedConifer?(coherentConifer?"coherent compact High-detail conifers":"rounded compact High-detail conifers"):"flat compact High-detail conifers"):layered?"layered High-detail conifers":"original conifers")<<"; "<<(clustered?"clustered High-detail broadleaf":"original broadleaf")<<"\n";
        }catch(const std::exception& e){
            std::cerr<<"Optional distant forest fallback: "<<e.what()<<"\n";releaseForest();
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;i++){}
        }
        gl.ActiveTexture(GL_TEXTURE0);gl.UseProgram(program);
    }
    void begin(int w,int h){
        terrainVertices=terrainDraws=0;
        screenW=std::max(1,w);screenH=std::max(1,h);overlay.clear();scaleApplied=false;edgeResolveActive=false;activeSky=0;activeShadow=0;activePhoto=0;activeMeadow=0;activeStone=0;activeBark=0;stoneVertices=stoneDraws=0;activeDense=false;activeRock=false;activeAiry=false;rockInstances=rockTriangles=rockDraws=rockBytes=rockIndexedDraws=rockTemplateInputs=0;leafDraws=leafVertices=0;fernInstances=fernTriangles=fernDraws=fernBytes=fernIndexedDraws=fernTemplateInputs=0;forestInstances=forestTriangles=forestDraws=forestBytes=forestImpostors=forestIndexedDraws=forestTemplateInputs=0;grassDraws=grassInstances=grassTriangles=grassBytes=grassUploads=grassReuses=grassIndexedDraws=grassTemplateInputs=0;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Viewport(0,0,screenW,screenH);
        gl.UseProgram(program);gl.Uniform1i(atmosphereEnabled,0);gl.Uniform1i(photoMode,0);gl.Uniform1i(meadowMode,0);gl.Disable(GL_BLEND);gl.Disable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);
        gl.ClearColor(12/255.f,25/255.f,40/255.f,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    }
    template<class Camera>
    void world(const Camera& cam,const std::vector<Vertex>& dynamic,bool detailed,bool textured,unsigned scale,bool shadows,const std::vector<Index>& indices={},bool culling=true,const std::vector<SpatialRange>& actorRanges={},bool relief=true,bool lod=true,bool atmosphere=true,bool skyLast=true,bool cover=true,bool multi=true,bool photoGround=true,bool photoMeadow=true,bool denseGrass=true,float windPhase=0,bool grassCache=true,bool leafCards=true,bool fixedLod=false,bool clearAerial=true,const IndexedMesh* casterOverride=nullptr){
        timer.stage(GpuPass::ActorUpload);
        const unsigned i=detailed?1:0;
        const int aerialMode=atmosphere?(detailed&&clearAerial?2:1):0;
        activeRock=detailed&&rockReady;const unsigned casterKey=i+(activeRock?2u:0u);
        // Optional fixed actor shadow representation. Upload its stream
        // only when the light pass actually changes, then restore the scene
        // stream before camera drawing. The default path remains identical.
        const auto& casterVertices=casterOverride?casterOverride->vertices:dynamic;
        const auto& casterIndices=casterOverride?casterOverride->indices:indices;
        if(!casterOverride){upload(stream,dynamic,GL_STREAM_DRAW);uploadTopology(indices);}
        frameVertices=dynamic.size();frameIndices=indices.size();
        timer.stage(GpuPass::Shadow);
        int shadowLevel=0;
        if(shadows&&textured&&worldShadowTarget(detailed)){
            shadowLevel=detailed?2:1;
            if(sameCasters(casterKey,casterVertices,casterIndices)){
                ++shadowReuses;
            }else{
                const auto staticMesh=activeRock?rockCasters:shadowMeshes[i];
                const auto staticCount=activeRock?rockCasterCount:shadowCounts[i];
                const GLuint staticCasterElements=casterElements[activeRock?2:i];
                const bool seeded=seedStaticShadow(casterKey,staticMesh,staticCount,staticCasterElements);
                if(!seeded){
                    beginShadow();drawStaticCasters(staticMesh,staticCount,staticCasterElements);
                    ++staticShadowFullDraws;staticShadowVertices+=std::uint64_t(staticCount);
                }
                const bool packed=casterOverride&&drawPackedCaster(casterVertices,casterIndices);
                if(!packed){
                    if(casterOverride){
                        upload(stream,casterVertices,GL_STREAM_DRAW);uploadTopology(casterIndices);
                        ++casterTraffic.sharedRefreshes;casterTraffic.sharedBytes+=casterVertices.size()*sizeof(Vertex);
                    }
                    bindPosition(stream,3,sizeof(Vertex));drawDynamic(casterVertices.size(),casterIndices);
                }
                endShadow();
                if(packed){
                    // Keep the exact positions already packed for this
                    // map. No second per-vertex copy for the reuse key.
                    cachedCasterPositions.swap(packedCasterPositions);cacheCasterKey(casterKey,casterIndices);
                }else cacheCasters(casterKey,casterVertices,casterIndices);
                if(seeded&&partialShadowRequested)
                    liveShadowRestore.remember(casterKey,shadowSize,cachedCasterPositions);
                ++shadowUpdates;
            }
        }
        timer.stage(GpuPass::SceneSetup);
        if(casterOverride){upload(stream,dynamic,GL_STREAM_DRAW);uploadTopology(indices);}
        gl.UseProgram(program);activeShadow=shadowLevel;gl.Uniform1i(shadowQuality,shadowLevel);gl.Uniform1i(atmosphereEnabled,aerialMode);
        const int w=std::max(1,screenW*int(scale)/100),h=std::max(1,screenH*int(scale)/100);
        scaleApplied=(scale<100||(edgeResolveProgram&&textured))&&scaledTarget(w,h);
        edgeResolveActive=scaleApplied&&edgeResolveProgram&&textured;
        if(scaleApplied){gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,w,h);}
        else gl.Viewport(0,0,screenW,screenH);
        gl.Disable(GL_BLEND);gl.Disable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);
        gl.Uniform3f(eye,cam.eye.x,cam.eye.y,cam.eye.z);
        gl.Uniform3f(right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(up,cam.up.x,cam.up.y,cam.up.z);
        gl.Uniform3f(forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(projection,1.72f*screenH/screenW,1.72f);
        gl.UseProgram(skyProgram);
        gl.Uniform3f(skyRight,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(skyUp,cam.up.x,cam.up.y,cam.up.z);
        gl.Uniform3f(skyForward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(skyProjection,1.72f*screenH/screenW,1.72f);
        activeSky=atmosphere?(detailed?(volumeCloudRequested&&volumeCloudReady?4:3):textured?2:1):0;
        gl.Uniform1i(skyQuality,activeSky);
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        const auto drawSky=[&](){
            gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,activeSky==4?volumeCloudTexture:cloudTexture);gl.ActiveTexture(GL_TEXTURE0);
            fullscreen(skyProgram);
        };
        if(!skyLast){timer.stage(GpuPass::Sky);drawSky();}
        timer.stage(GpuPass::StaticOpaque);
        gl.UseProgram(program);gl.Enable(GL_DEPTH_TEST);gl.DepthFunc(GL_LEQUAL);
        gl.Uniform1i(detail,textured?(detailed&&relief?2:1):0);
        activePhoto=photoGround&&photoReady&&textured?(detailed&&relief?2:1):0;
        gl.Uniform1i(photoMode,activePhoto);
        activeMeadow=photoMeadow&&meadowReady&&textured?(detailed&&relief?2:1):0;
        gl.Uniform1i(meadowMode,activeMeadow);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,activeMeadow==2?meadowTextures[1]:reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,activeMeadow?meadowTextures[0]:cloudTexture);
        // Unit 0 is shared only between different programs (normal/ARM
        // detail during world, scene color during the final blit). Rebind
        // after the scaled target and shadow setup have finished.
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,activePhoto?photoTextures[1]:0);
        const bool activeFern=detailed&&fernReady;
        const Frustum frustum(cam,screenW,screenH);
        visibleSpansGrouped(activeFern?fernStaticRanges:activeRock?rockStaticRanges:spatialRanges[i],staticGroups[activeFern?3:activeRock?2:i],frustum,visible,culling);
        totalStatic=std::size_t(activeFern?fernStaticCount:activeRock?rockStaticCount:staticCounts[i]);submittedStatic=0;drawsStatic=visible.size();
        bind(activeFern?fernStatic:activeRock?rockStatic:staticMeshes[i]);
        for(const auto& span:visible)submittedStatic+=span.count;
        activeStone=textured&&stoneReady?(detailed&&relief?2:1):0;
        const unsigned variant=activeFern?3:activeRock?2:i;activeStaticVariant=variant;
        const int materialTier=textured?(detailed&&relief?2:1):0;
        if(activeStone){
            stone_facing::split(visible,stoneMarked[variant],stoneBase,stoneVisible);
            drawsStatic=stoneBase.size()+stoneVisible.size();
            staticApiDraws=drawStaticBase(cam,stoneBase,variant,detailed,multi,materialTier,aerialMode);
            staticApiDraws+=drawStone(cam,stoneVisible,activeStone,multi,aerialMode,staticElements[variant]);
        }else staticApiDraws=drawStaticBase(cam,visible,variant,detailed,multi,materialTier,aerialMode);
        // Fixed reference is available only for controlled benchmark runs.
        const int sceneHeight=(!fixedLod&&scaleApplied)?h:screenH;
        if(activeRock)drawRocks(cam,frustum,sceneHeight,culling,lod,relief,aerialMode);
        timer.stage(GpuPass::OpaqueVegetation);
        activeDense=denseGrass&&cover&&lod&&detailed&&grassReady;
        activeAiry=detailed&&leafCards&&airyReady&&leafPhotoReady;
        vegetationSpans(activeAiry?airyTrees:trees,frustum,cullPoint(cam.eye),sceneHeight,detailed,lod,culling,vegetation,visible,cover&&!activeDense);
        totalStatic+=vegetation.baseline;submittedStatic+=vegetation.submitted;drawsStatic+=visible.size();
        bind(activeAiry?airyTreeMesh:treeMesh);
        const auto treeElements=staticElements[activeAiry?airyTreeSlot:treeSlot];
        // The existing tree batch contains no Earth or Grass terrain.
        // Only the optional tree shader owns units 7/0 during this draw;
        // the unified/environment/actor shaders remain unchanged.
        if(detailed&&textured&&barkReady&&!visible.empty()){
            activeBark=relief?2:1;
            gl.UseProgram(barkProgram);setActorView(barkU,cam,activeBark,activeShadow,aerialMode,1.72f*screenH/screenW);
            gl.Uniform1i(barkTier,activeBark);gl.Uniform1i(barkMeadow,activeMeadow);
            gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,barkTextures[0]);
            gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,barkTextures[1]);
            staticApiDraws+=drawSpans(visible,treeElements!=0,multi,treeElements,staticWide[activeAiry?airyTreeSlot:treeSlot]);
            restoreBarkBindings();
        }else staticApiDraws+=drawSpans(visible,treeElements!=0,multi,treeElements,staticWide[activeAiry?airyTreeSlot:treeSlot]);
        // The alternate buffer contains trees and optional flower clusters. Preserve the separately
        // stored original ground cover on devices with no dense instancing.
        if(activeAiry&&cover&&!activeDense){
            vegetationSpans(trees,frustum,cullPoint(cam.eye),sceneHeight,detailed,lod,culling,coverOnlySelection,visible,true,false);
            totalStatic+=coverOnlySelection.baseline;submittedStatic+=coverOnlySelection.submitted;drawsStatic+=visible.size();
            vegetation.baseline+=coverOnlySelection.baseline;vegetation.submitted+=coverOnlySelection.submitted;
            vegetation.coverSubmitted=coverOnlySelection.coverSubmitted;vegetation.coverByTier=coverOnlySelection.coverByTier;
            bind(treeMesh);const auto coverElements=staticElements[treeSlot];
            staticApiDraws+=drawSpans(visible,coverElements!=0,multi,coverElements,staticWide[treeSlot]);
        }
        if(detailed&&forestReady)drawForest(cam,frustum,sceneHeight,culling,lod,detailed,aerialMode);
        timer.stage(GpuPass::Actors);
        if(actorProgram){
            gl.UseProgram(actorProgram);
            setActorView(actorU,cam,textured?(detailed&&relief?2:1):0,activeShadow,aerialMode,1.72f*screenH/screenW);
        }
        bind(stream);
        submittedActors=0;drawsActors=0;actorApiDraws=0;
        if(!indices.empty()&&!actorRanges.empty()&&completeRanges(actorRanges,indices.size())){
            // Only the camera scene is culled. The light pass above submitted
            // every actor, including off-camera casters.
            visibleSpans(actorRanges,frustum,visible,culling);
            for(const auto& span:visible)submittedActors+=span.count;
            drawsActors=visible.size();actorApiDraws=drawSpans(visible,true,multi);
        }else{drawDynamic(dynamic.size(),indices);submittedActors=indices.empty()?dynamic.size():indices.size();drawsActors=actorApiDraws=1;}
        if(actorProgram)gl.UseProgram(program);
        timer.stage(GpuPass::DenseGrass);
        if(activeDense)drawDense(cam,frustum,sceneHeight,culling,windPhase,aerialMode,grassCache,relief);
        timer.stage(GpuPass::LeavesFerns);
        if(leafCards&&leafReady&&detailed)drawLeaves(cam,frustum,culling,multi,aerialMode);
        if(activeFern)drawFerns(cam,frustum,sceneHeight,culling,lod,aerialMode);
        if(skyLast){
            timer.stage(GpuPass::Sky);
            gl.DepthMask(GL_FALSE);drawSky();gl.DepthMask(GL_TRUE);
        }
        timer.stage(GpuPass::Resolve);
        gl.Disable(GL_DEPTH_TEST);
        if(scaleApplied){
            // All world depth users have finished. Color is still needed
            // by the blit; next frame clears depth before any scene draw.
            gl.transientDepth.finishScaledScene(true);
            gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Viewport(0,0,screenW,screenH);
            resolveColor(edgeResolveActive,w,h,screenW,screenH);
        }
    }
    bool splitMaterialShaders()const{return actorProgram!=0;}
    bool terrainShaderAvailable()const{return terrainProgram!=0;}
    std::size_t terrainShaderVertices()const{return terrainVertices;}
    std::size_t terrainShaderDraws()const{return terrainDraws;}
    bool multiDrawArraysAvailable()const{return gl.MultiDrawArrays!=nullptr;}
    bool multiDrawElementsAvailable()const{return gl.MultiDrawElements!=nullptr;}
    std::size_t staticSubmissions()const{return staticApiDraws;}
    std::size_t actorSubmissions()const{return actorApiDraws;}
    GpuTimer& benchmarkTimer(){return timer;}
    std::size_t leafCardVertices()const{return leafVertices;}
    std::size_t leafCardDraws()const{return leafDraws;}
    bool leafCardAvailable()const{return leafReady;}
    bool photoLeafAvailable()const{return leafPhotoReady;}
    bool fineLeafAvailable()const{return fineLeafReady;}
    bool airyCanopyAvailable()const{return airyReady;}
    bool airyCanopyActive()const{return activeAiry;}
    bool distantForestAvailable()const{return forestReady;}
    bool fullDistantForestLod()const{return fullForestLod;}
    bool distantForestImpostorsAvailable()const{return forestImpostorReady;}
    bool wideForestImpostorsAvailable()const{return wideForestRequested&&naturalForestAtlas&&forestImpostorReady&&!fullForestLod;}
    std::size_t distantForestImpostors()const{return forestImpostors;}
    std::size_t distantForestInstances()const{return forestInstances;}
    std::size_t distantForestTriangles()const{return forestTriangles;}
    std::size_t distantForestDraws()const{return forestDraws;}
    std::size_t distantForestIndexedDraws()const{return forestIndexedDraws;}
    std::size_t distantForestTemplateInputs()const{return forestTemplateInputs;}
    std::size_t distantForestTemplateBefore()const{return forestTemplateBefore+forestImpostorBefore;}
    std::size_t distantForestTemplateAfter()const{return forestTemplateAfter+forestImpostorAfter;}
    std::size_t distantForestBytes()const{return forestBytes;}
    bool photoFernAvailable()const{return fernReady;}
    std::size_t photoFernInstances()const{return fernInstances;}
    std::size_t photoFernTriangles()const{return fernTriangles;}
    std::size_t photoFernDraws()const{return fernDraws;}
    std::size_t photoFernIndexedDraws()const{return fernIndexedDraws;}
    std::size_t photoFernTemplateInputs()const{return fernTemplateInputs;}
    std::size_t photoFernTemplateBefore()const{return fernTemplateBefore;}
    std::size_t photoFernTemplateAfter()const{return fernTemplateAfter;}
    std::size_t photoFernBytes()const{return fernBytes;}
    bool scannedRockAvailable()const{return rockReady;}
    bool scannedRockActive()const{return activeRock;}
    std::size_t scannedRockInstances()const{return rockInstances;}
    std::size_t scannedRockTriangles()const{return rockTriangles;}
    std::size_t scannedRockDraws()const{return rockDraws;}
    std::size_t scannedRockIndexedDraws()const{return rockIndexedDraws;}
    std::size_t scannedRockTemplateInputs()const{return rockTemplateInputs;}
    std::size_t scannedRockTemplateBefore()const{return rockTemplateBefore;}
    std::size_t scannedRockTemplateAfter()const{return rockTemplateAfter;}
    std::size_t scannedRockBytes()const{return rockBytes;}
    bool denseGrassAvailable()const{return grassReady;}
    bool bladeLightingAvailable()const{return grassReady&&grassLighting;}
    bool curvedGrassAvailable()const{return grassReady&&curvedGrass;}
    bool fineGrassAvailable()const{return grassReady&&fineGrass;}
    bool spreadGrassAvailable()const{return grassReady&&spreadGrass;}
    bool grassPigmentAvailable()const{return grassReady&&grassPigmentReady;}
    bool grassBakedAvailable()const{return grassReady&&grassBakedReady;}
    bool seamlessGrassAvailable()const{return grassReady&&seamlessGrass;}
    bool denseGrassActive()const{return activeDense;}
    const char* denseGrassPath()const{return grassReady?gl.instancePath:"legacy";}
    std::size_t denseGrassDraws()const{return grassDraws;}
    std::size_t denseGrassIndexedDraws()const{return grassIndexedDraws;}
    std::size_t denseGrassTemplateInputs()const{return grassTemplateInputs;}
    std::size_t denseGrassInstances()const{return grassInstances;}
    std::size_t denseGrassTriangles()const{return grassTriangles;}
    std::size_t denseGrassBytes()const{return grassBytes;}
    std::size_t denseGrassUploads()const{return grassUploads;}
    std::size_t denseGrassReuses()const{return grassReuses;}
    const std::array<std::size_t,2>& denseGrassPatches()const{return grassSelection.patches;}
    bool stonePhotoAvailable()const{return stoneReady;}
    bool barkPhotoAvailable()const{return barkReady;}
    int barkPhotoTier()const{return activeBark;}
    int stonePhotoTier()const{return activeStone;}
    std::size_t stoneFacingVertices()const{return stoneVertices;}
    std::size_t stoneFacingDraws()const{return stoneDraws;}
    bool groundPhotoAvailable()const{return photoReady;}
    int groundPhotoTier()const{return activePhoto;}
    bool fullMeadowSamples()const{return fullMeadowSampling;}
    bool meadowPhotoAvailable()const{return meadowReady;}
    int meadowPhotoTier()const{return activeMeadow;}
    void discardSceneDepth(bool requested){gl.transientDepth.request(requested);}
    bool sceneDepthDiscardRequested()const{return gl.transientDepth.enabled();}
    bool sceneDepthDiscardAvailable()const{return gl.transientDepth.available();}
    const char* sceneDepthDiscardPath()const{return gl.transientDepth.path();}
    std::uint64_t sceneDepthDiscards()const{return gl.transientDepth.count();}
    void enableEdgeResolve(){
        if(edgeResolveProgram)return;
        try{
            edgeResolveProgram=link(shaders::fullscreenVertex,shaders::edgeResolveFragment());
            gl.UseProgram(edgeResolveProgram);
            gl.Uniform1i(gl.GetUniformLocation(edgeResolveProgram,"uScene"),0);
            edgeTexel=gl.GetUniformLocation(edgeResolveProgram,"uTexel");
            edgeOutputTexel=gl.GetUniformLocation(edgeResolveProgram,"uOutputTexel");
            if(edgeTexel<0||edgeOutputTexel<0||gl.GetError()!=GL_NO_ERROR)
                throw std::runtime_error("Edge resolve uniforms unavailable");
        }catch(const std::exception& e){
            std::cerr<<"Optional edge resolve fallback: "<<e.what()<<"\n";
            if(edgeResolveProgram)gl.DeleteProgram(edgeResolveProgram);
            edgeResolveProgram=0;
            for(unsigned i=0;i<8&&gl.GetError()!=GL_NO_ERROR;++i){}
        }
        gl.UseProgram(program);
    }
    bool edgeResolveAvailable()const{return edgeResolveProgram!=0;}
    bool edgeResolveUsed()const{return edgeResolveActive;}
    bool didScale()const{return scaleApplied;}
    int sceneWidth()const{return scaleApplied?targetW:screenW;}
    int sceneHeight()const{return scaleApplied?targetH:screenH;}
    bool isSoftware()const{return softwareDriver;}
    // Configure before init; no live mesh mutation.
    void useIndexedStaticCasters(bool requested,bool automatic=false){indexedCasterRequested=requested;indexedCasterAutomatic=automatic;}
    std::size_t staticCasterBytesBefore()const{return casterOriginalBytes[0]+casterOriginalBytes[1]+casterOriginalBytes[2];}
    std::size_t staticCasterBytesAfter()const{return casterStoredBytes[0]+casterStoredBytes[1]+casterStoredBytes[2];}
    unsigned staticCasterIndexedCount()const{return unsigned(casterElements[0]!=0)+unsigned(casterElements[1]!=0)+unsigned(casterElements[2]!=0);}
    void staticShadowCache(bool requested){
        if(staticShadowRequested==requested)return;
        cacheValid=false;staticShadowValid=false;liveShadowRestore.invalidate();staticShadowRequested=requested;
        if(!requested)releaseStaticShadow();
    }
    bool staticShadowCacheAvailable()const{return staticShadowRequested&&gl.BlitFramebuffer&&!staticShadowFailed;}
    void partialStaticShadow(bool requested){
        if(partialShadowRequested==requested)return;
        partialShadowRequested=requested;liveShadowRestore.invalidate();cacheValid=false;
    }
    bool partialStaticShadowRequested()const{return partialShadowRequested;}
    unsigned partialStaticShadowCopies()const{return staticShadowPartialCopies;}
    unsigned emptyStaticShadowRestores()const{return staticShadowEmptyRestores;}
    std::uint64_t copiedStaticShadowPixels()const{return staticShadowCopiedPixels;}

    unsigned bakedStaticShadows()const{return staticShadowBakes;}
    unsigned copiedStaticShadows()const{return staticShadowCopies;}
    unsigned fullStaticShadowDraws()const{return staticShadowFullDraws;}
    std::uint64_t drawnStaticShadowVertices()const{return staticShadowVertices;}
    bool supportsShadows()const{return !shadowUnavailable;}
    int activeShadowQuality()const{return activeShadow;}
    // Only opt in after the GLES context is loaded; do not query caps or
    // allocate the 4x larger buffer on the default performance path.
    void highShadowResolution(bool requested){
        highShadowRequested=requested;highShadowAvailable=false;
        if(!requested)return;
        GLint textureLimit{},renderbufferLimit{};
        gl.GetIntegerv(GL_MAX_TEXTURE_SIZE,&textureLimit);
        gl.GetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&renderbufferLimit);
        highShadowAvailable=gl.GetError()==GL_NO_ERROR&&textureLimit>=2048&&renderbufferLimit>=2048;
        if(!highShadowAvailable)std::cout<<"2048 shadow resolution unsupported; using standard resolution\n";
    }
    bool highShadowResolutionRequested()const{return highShadowRequested;}
    bool highShadowResolutionAvailable()const{return highShadowAvailable;}
    int activeShadowResolution()const{return activeShadow?shadowSize:0;}
    void useVolumeClouds(bool requested){volumeCloudRequested=requested;}
    bool volumeCloudsAvailable()const{return volumeCloudReady;}
    int activeSkyQuality()const{return activeSky;}
    void usePackedCasterStream(bool requested){packedCasterRequested=requested;}
    bool packedCasterStreamRequested()const{return packedCasterRequested;}
    bool packedCasterStreamFailed()const{return packedCasterFailed;}
    std::uint64_t packedCasterRefreshes()const{return casterTraffic.packedRefreshes;}
    std::uint64_t sharedCasterRefreshes()const{return casterTraffic.sharedRefreshes;}
    std::uint64_t packedCasterVertexBytes()const{return casterTraffic.packedBytes;}
    std::uint64_t sharedCasterVertexBytes()const{return casterTraffic.sharedBytes;}
    std::uint64_t packedCasterTopologyUploads()const{return casterTraffic.packedIndexUploads;}
    std::uint64_t packedCasterTopologyReuses()const{return casterTraffic.packedIndexReuses;}
    unsigned updatedShadows()const{return shadowUpdates;}
    unsigned reusedShadows()const{return shadowReuses;}
    unsigned uploadedTopologies()const{return indexUploads;}
    unsigned reusedTopologies()const{return indexReuses;}
    std::size_t dynamicVertices()const{return frameVertices;}
    std::size_t dynamicIndices()const{return frameIndices;}
    const std::array<std::size_t,3>& vegetationCounts()const{return vegetation.visibleByTier;}
    const std::array<std::size_t,3>& flowerCounts()const{return vegetation.flowerByTier;}
    std::size_t flowerSubmitted()const{return vegetation.flowerSubmitted;}
    const std::array<std::size_t,3>& coverCounts()const{return vegetation.coverByTier;}
    std::size_t coverSubmitted()const{return vegetation.coverSubmitted;}
    std::size_t vegetationSubmitted()const{return vegetation.submitted;}
    std::size_t vegetationBaseline()const{return vegetation.baseline;}
    std::size_t staticSubmitted()const{return submittedStatic;}
    std::size_t staticTotal()const{return totalStatic;}
    bool indexedStaticActive()const{return staticElements[activeStaticVariant]!=0;}
    std::size_t staticUniqueStored()const{return staticPackedVertices[activeStaticVariant];}
    std::size_t staticStorageBefore()const{return staticExpandedBytes[activeStaticVariant];}
    std::size_t staticStorageAfter()const{return staticStoredBytes[activeStaticVariant];}
    std::size_t foliageStorageBefore()const{std::size_t sum=0;for(unsigned i=treeSlot;i<immutableSlots;++i)sum+=staticExpandedBytes[i];return sum;}
    std::size_t foliageStorageAfter()const{std::size_t sum=0;for(unsigned i=treeSlot;i<immutableSlots;++i)sum+=staticStoredBytes[i];return sum;}
    unsigned foliageIndexedCount()const{unsigned sum=0;for(unsigned i=treeSlot;i<immutableSlots;++i)sum+=staticElements[i]!=0;return sum;}
    std::size_t staticDraws()const{return drawsStatic;}
    std::size_t actorSubmitted()const{return submittedActors;}
    std::size_t actorDraws()const{return drawsActors;}
    // A real framebuffer readback: farther green triangle is submitted after
    // nearer red, then in reverse order. The same nearer pixel must win.
    bool denseGrassSmoke(){
        if(!grassReady)return false;
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(grassProgram);
        gl.Uniform3f(grassU.eye,0,.30f,0);gl.Uniform3f(grassU.right,1,0,0);
        gl.Uniform3f(grassU.up,0,1,0);gl.Uniform3f(grassU.forward,0,0,1);gl.Uniform2f(grassU.projection,1.72f,1.72f);
        gl.Uniform1f(grassU.wind,0);gl.Uniform1i(grassU.shadowQuality,0);
        gl.Uniform1i(grassU.atmosphere,0);gl.Uniform1i(grassU.meadow,0);
        const std::vector<dense_grass::Instance> sample{
            {-.60f,0,2,1,0,.65f,.95f,220,20,25,255},
            {.60f,0,2,0,1,.65f,.95f,20,220,25,255}
        };
        gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        grassBatch(1,sample,true,grassLighting);
        std::array<unsigned char,64*64*4> image{};gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,image.data());
        unsigned red=0,green=0,wrong=0;
        for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
            const auto i=(y*64+x)*4;
            if(int(image[i])>int(image[i+1])+30){if(x<32)++red;else ++wrong;}
            if(int(image[i+1])>int(image[i])+30){if(x>=32)++green;else ++wrong;}
        }
        std::array<unsigned char,64*64*4> reused{},windy{};
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);grassBatch(1,sample,false,grassLighting);
        gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,reused.data());
        gl.Uniform1f(grassU.wind,3.14159265f);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);grassBatch(1,sample,false,grassLighting);
        gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,windy.data());
        unsigned changed=0;
        for(std::size_t i=0;i<image.size();i+=4)if(image[i]!=windy[i]||image[i+1]!=windy[i+1]||image[i+2]!=windy[i+2])++changed;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        return red>10&&green>10&&wrong==0&&image==reused&&changed>10&&check();
    }
    // Same program, actual instanced array and indexed draw entry
    // points, identical cached instance bytes. The live expanded VBO
    // remains available as a reference and fallback for pigment UVs.
    bool grassIndexedSmoke(){
        if(!grassElements[1])return true;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(grassProgram);
        gl.Uniform3f(grassU.eye,0,.30f,0);gl.Uniform3f(grassU.right,1,0,0);
        gl.Uniform3f(grassU.up,0,1,0);gl.Uniform3f(grassU.forward,0,0,1);gl.Uniform2f(grassU.projection,1.72f,1.72f);
        gl.Uniform1i(grassU.shadowQuality,0);gl.Uniform1i(grassU.sky,woodlandSky);
        using Image=std::array<unsigned char,96*96*4>;
        unsigned pairs=0,covered=0,mismatch=0,paths=0,lowControls=0;
        const auto read=[&](unsigned tier,const std::vector<dense_grass::Instance>& sample,bool array,bool upload){
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const bool indexed=grassBatch(tier,sample,upload,grassLighting,false,array);
            paths+=indexed!=(tier==1&&!array);
            Image img{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,img.data());return img;
        };
        for(float yaw:{0.f,.73f,1.56f,2.61f})for(float wind:{0.f,3.14159265f})
            for(float distance:{1.f,8.f})for(int atmosphere:{0,2}){
                gl.Uniform1f(grassU.wind,wind);gl.Uniform1i(grassU.atmosphere,atmosphere);
                gl.Uniform1i(grassU.meadow,2);
                const std::vector<dense_grass::Instance> sample{
                    {-.48f*distance,0,1.50f*distance,std::cos(yaw),std::sin(yaw),.70f*distance,.85f*distance,106,145,62,118},
                    {.48f*distance,0,1.65f*distance,std::cos(yaw+.72f),std::sin(yaw+.72f),.66f*distance,.92f*distance,91,125,56,255}};
                const auto a=read(1,sample,true,true),b=read(1,sample,false,false);
                const auto repeat=read(1,sample,false,false);++pairs;
                for(std::size_t j=0;j<a.size();j+=4){
                    covered+=a[j]||a[j+1]||a[j+2];
                    for(unsigned c=0;c<4;++c)mismatch+=a[j+c]!=b[j+c]||b[j+c]!=repeat[j+c];
                }
                const auto lowArray=read(0,sample,true,true);
                const auto lowFallback=read(0,sample,false,false);
                if(lowArray==lowFallback)++lowControls;
            }
        GLint binding=0;gl.GetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&binding);
        gl.UseProgram(program);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);attributes(15);
        const bool clean=check()&&binding==GLint(indexStream);
        std::cout<<"Grass indexed template: "<<pairs<<" actual draw pairs; covered pixels="<<covered
            <<"; differing channels="<<mismatch<<"; wrong draw path="<<paths<<"; low controls="<<lowControls<<"; clean="<<clean<<"\n";
        return pairs==32&&covered>10000&&mismatch==0&&paths==0&&lowControls==pairs&&clean;
    }
    // Render identical cached grass fragments before/after the linear
    // aerial fusion, including the two exact optical breakpoints,
    // low/high geometry, ordinary atmosphere and sky variants.
    bool grassLinearAerialSmoke(){
        if(!grassReady)return false;
        begin(96,96);if(!scaledTarget(96,96))return false;
        const GLuint prior=link(shaders::grassVertex(grassLighting,woodlandSky),
            shaders::grassFragment(grassLighting,woodlandSky,false,false));
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,96*96*4>;
        const auto render=[&](GLuint p,unsigned tier,float depth,int atmosphere,int meadow,std::uint8_t sky){
            gl.UseProgram(p);const auto loc=[&](const char* name){return gl.GetUniformLocation(p,name);};
            gl.Uniform3f(loc("uEye"),0,0,0);gl.Uniform3f(loc("uRight"),1,0,0);
            gl.Uniform3f(loc("uUp"),0,1,0);gl.Uniform3f(loc("uForward"),0,0,1);
            gl.Uniform2f(loc("uProjection"),1.72f,1.72f);gl.Uniform1f(loc("uWind"),.72f);
            gl.Uniform1i(loc("uShadowQuality"),0);gl.Uniform1i(loc("uShadowMap"),2);
            gl.Uniform1i(loc("uAtmosphere"),atmosphere);gl.Uniform1i(loc("uPhotoMeadow"),meadow);
            gl.Uniform1i(loc("uGrassSky"),woodlandSky);
            // Diagnostic projected size stays constant at greater
            // depth, exercising enough sample pixels around each break.
            const std::vector<dense_grass::Instance> sample{
                {-.23f*depth,-.18f*depth,depth,1,0,.36f*depth,.46f*depth,106,145,62,sky},
                {.23f*depth,-.18f*depth,depth,0,1,.36f*depth,.46f*depth,174,118,31,sky}
            };
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            grassBatch(tier,sample,true,grassLighting);
            Image image{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
        };
        unsigned samples=0,covered=0,peak=0,controlPeak=0,mask=0,changed=0;
        for(unsigned tier:{0u,1u})for(float depth:{1.5f,3.f,3.1f,12.f,25.f,25.1f,48.f})
            for(int atm:{0,1,2})for(int meadow:{0,2})for(std::uint8_t sky:{std::uint8_t(118),std::uint8_t(255)}){
                const auto a=render(prior,tier,depth,atm,meadow,sky),b=render(grassProgram,tier,depth,atm,meadow,sky);++samples;
                for(std::size_t i=0;i<a.size();i+=4){
                    const bool av=a[i]||a[i+1]||a[i+2],bv=b[i]||b[i+1]||b[i+2];
                    covered+=av;mask+=av!=bv;
                    for(unsigned c=0;c<4;c++){
                        const unsigned d=unsigned(std::abs(int(a[i+c])-int(b[i+c])));peak=std::max(peak,d);
                        if(atm!=2)controlPeak=std::max(controlPeak,d);
                        changed+=d!=0;
                    }
                }
            }
        gl.UseProgram(program);gl.DeleteProgram(prior);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);attributes(15);const bool clean=check();
        std::cout<<"Grass linear aerial: "<<samples<<" GPU draws pairs, "<<covered<<" covered pixels; max channel difference="<<peak
            <<"; other modes max="<<controlPeak<<"; changed channels="<<changed<<"; mask differences="<<mask<<"; clean="<<clean<<"\n";
        return covered>20000&&peak<=1&&controlPeak==0&&mask==0&&clean;
    }
    // Real shader A/B on identical template positions and instance bytes.
    // Lighting may change only existing covered pixels, not geometry,
    // wind displacement, tier prefix, or ground placement.
    bool grassLightSmoke(){
        if(!grassReady||!grassLighting)return false;
        begin(96,96);if(!scaledTarget(96,96))return false;
        const GLuint reference=link(shaders::grassVertex(false,woodlandSky),shaders::grassFragment(false,woodlandSky));
        // Keep the original lighting/geometry tests independent of
        // the baked-pigment A/B. Restore the selected live template after.
        const GLuint liveHigh=grassTufts[1];
        GLuint unbaked{};
        if(grassBakedReady){
            const auto original=dense_grass::spreadLitTuft(true,curvedGrass,fineGrass,spreadGrass);
            gl.GenBuffers(1,&unbaked);gl.BindBuffer(GL_ARRAY_BUFFER,unbaked);
            gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(original.size()*sizeof(original[0])),original.data(),GL_STATIC_DRAW);
            if(!unbaked||gl.GetError()!=GL_NO_ERROR){
                if(unbaked)gl.DeleteBuffers(1,&unbaked);
                gl.DeleteProgram(reference);return false;
            }
            grassTufts[1]=unbaked;
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,96*96*4>;
        const auto render=[&](GLuint p,bool lit,unsigned tier,float angle,float wind,int meadow,std::uint8_t sky=255,bool enabled=false){
            gl.UseProgram(p);const auto loc=[&](const char* n){return gl.GetUniformLocation(p,n);};
            gl.Uniform3f(loc("uEye"),0,.30f,0);gl.Uniform3f(loc("uRight"),1,0,0);
            gl.Uniform3f(loc("uUp"),0,1,0);gl.Uniform3f(loc("uForward"),0,0,1);gl.Uniform2f(loc("uProjection"),1.72f,1.72f);
            gl.Uniform1f(loc("uWind"),wind);gl.Uniform1i(loc("uShadowQuality"),0);
            gl.Uniform1i(loc("uShadowMap"),2);gl.Uniform1i(loc("uAtmosphere"),0);gl.Uniform1i(loc("uPhotoMeadow"),meadow);gl.Uniform1i(loc("uGrassSky"),enabled);
            const std::vector<dense_grass::Instance> sample{
                {-.48f,0,1.30f,std::cos(angle),std::sin(angle),.70f,.85f,106,145,62,sky},
                {.48f,0,1.60f,std::cos(angle+.72f),std::sin(angle+.72f),.66f,.92f,106,145,62,sky}
            };
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            grassBatch(tier,sample,true,lit);
            Image image{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
        };
        unsigned covered=0,changed=0,maskDiff=0;
        for(unsigned tier=0;tier<2;tier++)for(float angle:{0.f,.73f,1.56f})for(float wind:{0.f,3.14159265f}){
            const auto old=render(reference,false,tier,angle,wind,1),lit=render(grassProgram,true,tier,angle,wind,1);
            for(unsigned i=0;i<old.size();i+=4){
                const bool a=old[i]||old[i+1]||old[i+2],b=lit[i]||lit[i+1]||lit[i+2];
                covered+=a;maskDiff+=a!=b;
                changed+=a&&b&&(std::abs(int(old[i+1])-int(lit[i+1]))>3||
                    std::abs(int(old[i])-int(lit[i]))>3);
            }
        }
        unsigned skyChanged=0,skyInvalid=0,skyControls=0;
        if(woodlandSky)for(bool lit:{false,true})for(unsigned tier:{0u,1u}){
            const GLuint p=lit?grassProgram:reference;
            const auto base=render(p,lit,tier,.73f,0.f,1,255,true);
            const auto shade=render(p,lit,tier,.73f,0.f,1,118,true);
            const auto disabled=render(p,lit,tier,.73f,0.f,1,118,false);
            const auto normal=render(p,lit,tier,.73f,0.f,1,255,false);
            skyControls+=(disabled==base&&normal==base);
            for(unsigned k=0;k<base.size();k+=4){
                const bool a=base[k]||base[k+1]||base[k+2],b=shade[k]||shade[k+1]||shade[k+2];
                skyInvalid+=a!=b||base[k+3]!=shade[k+3];
                unsigned delta=0;
                for(unsigned c=0;c<3;c++){skyInvalid+=shade[k+c]>base[k+c];delta+=unsigned(std::max(0,int(base[k+c])-int(shade[k+c])));}
                skyChanged+=a&&delta>3;
            }
        }
        unsigned oldCoverage=0,fineCoverage=0,maskChanged=0,fineColorChanged=0,oldBasal=0,newBasal=0;
        bool fineValid=true;
        if(fineGrass){
            // Exercise the original and new actual GPU templates with
            // exactly the same shader, camera, instances and wind.
            const auto legacy=spreadGrass?dense_grass::fineLitTuft(true,curvedGrass,true):dense_grass::litTuft(true,curvedGrass);
            GLuint referenceMesh{};gl.GenBuffers(1,&referenceMesh);
            const auto current=grassTufts[1];
            if(!referenceMesh||legacy.size()!=std::size_t(grassVertices[1]))fineValid=false;
            if(fineValid){
                gl.BindBuffer(GL_ARRAY_BUFFER,referenceMesh);
                gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(legacy.size()*sizeof(legacy[0])),legacy.data(),GL_STATIC_DRAW);
                for(float angle:{0.f,.73f,1.56f,2.61f})for(float wind:{0.f,3.14159265f}){
                    const auto after=render(grassProgram,true,1,angle,wind,1,255,true);
                    grassTufts[1]=referenceMesh;
                    const auto before=render(grassProgram,true,1,angle,wind,1,255,true);
                    grassTufts[1]=current;
                    for(unsigned k=0;k<before.size();k+=4){
                        const bool a=before[k]||before[k+1]||before[k+2],b=after[k]||after[k+1]||after[k+2];
                        oldCoverage+=a;fineCoverage+=b;maskChanged+=a!=b;
                        if((k/4)/96<44){oldBasal+=a;newBasal+=b;}
                        fineColorChanged+=a&&b&&(std::abs(int(before[k+1])-int(after[k+1]))>2||
                            std::abs(int(before[k])-int(after[k]))>2);
                    }
                }
            }
            grassTufts[1]=current;
            if(referenceMesh)gl.DeleteBuffers(1,&referenceMesh);
            // A real change in occupied pixels is required, but reject
            // a significantly thinned-out or overfilled silhouette.
            fineValid=fineValid&&oldCoverage>1000&&fineCoverage*100>oldCoverage*78&&
                fineCoverage*100<oldCoverage*130&&maskChanged>oldCoverage/10&&fineColorChanged>oldCoverage/30;
            if(spreadGrass)fineValid=fineValid&&newBasal*100>oldBasal*110&&fineCoverage*100>oldCoverage*87;
        }
        grassTufts[1]=liveHigh;if(unbaked)gl.DeleteBuffers(1,&unbaked);
        gl.UseProgram(program);gl.DeleteProgram(reference);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);attributes(15);
        const bool clean=check();
        if(fineGrass)std::cout<<(spreadGrass?"Spread grass geometry A/B: old/new=":"Fine grass geometry A/B: old/new=")<<oldCoverage<<"/"<<fineCoverage<<"; mask changed="
            <<maskChanged<<"; covered color changed="<<fineColorChanged<<"; basal="<<oldBasal<<"/"<<newBasal<<"; valid="<<fineValid<<"\n";
        std::cout<<"Grass blade light A/B: covered="<<covered<<"; color changed="<<changed
            <<"; silhouette differences="<<maskDiff<<"; clean="<<clean<<"\n";
        std::cout<<"Grass sky occlusion: changed="<<skyChanged<<"; invalid="<<skyInvalid<<"; exact controls="<<skyControls<<"\n";
        return covered>1000&&changed>covered/5&&maskDiff==0&&(!woodlandSky||(skyChanged>300&&skyInvalid==0&&skyControls==4))&&fineValid&&clean;
    }
    // Actual same-shader, same-layout High comparison: swap only the
    // static scalar tint data. No UV stream or pigment sampler exists
    // in the baked runtime path. Lower geometry remains exact.
    bool grassBakedSmoke(){
        if(!grassBakedReady)return true;
        begin(128,128);if(!scaledTarget(128,128))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,128,128);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        const auto mesh=dense_grass::spreadLitTuft(true,curvedGrass,fineGrass,spreadGrass);
        GLuint original{};const auto live=grassTufts[1];gl.GenBuffers(1,&original);
        gl.BindBuffer(GL_ARRAY_BUFFER,original);gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(mesh.size()*sizeof(mesh[0])),mesh.data(),GL_STATIC_DRAW);
        if(!original||gl.GetError()!=GL_NO_ERROR){
            if(original)gl.DeleteBuffers(1,&original);
            gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);return false;
        }
        using Image=std::array<unsigned char,128*128*4>;
        const auto read=[&](bool baked,unsigned tier,float angle,float wind,bool upload){
            grassTufts[1]=baked?live:original;
            gl.UseProgram(grassProgram);
            gl.Uniform3f(grassU.eye,0,.30f,0);gl.Uniform3f(grassU.right,1,0,0);
            gl.Uniform3f(grassU.up,0,1,0);gl.Uniform3f(grassU.forward,0,0,1);gl.Uniform2f(grassU.projection,1.72f,1.72f);
            gl.Uniform1f(grassU.wind,wind);gl.Uniform1i(grassU.shadowQuality,0);
            gl.Uniform1i(grassU.atmosphere,0);gl.Uniform1i(grassU.meadow,1);gl.Uniform1i(grassU.sky,woodlandSky);
            const std::vector<dense_grass::Instance> sample{
                {-.48f,0,1.50f,std::cos(angle),std::sin(angle),.70f,.85f,106,145,62,255},
                {.48f,0,1.65f,std::cos(angle+.72f),std::sin(angle+.72f),.66f,.92f,91,125,56,255}
            };
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            grassBatch(tier,sample,upload,grassLighting);
            Image image{};gl.ReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
        };
        unsigned cover=0,changed=0,maskDiff=0,repeats=0,lowControls=0;
        bool valid=true;
        for(float angle:{0.f,.73f,1.56f,2.61f})for(float wind:{0.f,3.14159265f}){
            const auto a=read(false,1,angle,wind,true),b=read(true,1,angle,wind,true);
            valid=valid&&b==read(true,1,angle,wind,false);++repeats;
            unsigned count=0,diff=0;
            for(std::size_t j=0;j<a.size();j+=4){
                const bool x=a[j]+a[j+1]+a[j+2]>0,y=b[j]+b[j+1]+b[j+2]>0;count+=x;maskDiff+=x!=y;
                diff+=std::abs(int(a[j])-int(b[j]))>3||std::abs(int(a[j+1])-int(b[j+1]))>3||
                    std::abs(int(a[j+2])-int(b[j+2]))>3;
            }
            valid=valid&&count>150&&diff>count/10;cover+=count;changed+=diff;
            const auto lowA=read(false,0,angle,wind,true),lowB=read(true,0,angle,wind,true);
            valid=valid&&lowA==lowB;++lowControls;
        }
        grassTufts[1]=live;gl.DeleteBuffers(1,&original);
        gl.UseProgram(program);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);attributes(15);
        const bool clean=check();
        std::cout<<"Grass baked pigment actual coverage="<<cover<<"; relit="<<changed<<"; exact mask differences="<<maskDiff
            <<"; cached repeats="<<repeats<<"; low controls="<<lowControls<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&maskDiff==0&&changed>cover/5&&repeats==8&&lowControls==8&&clean;
    }
    // Read the two actual high-instanced programs at identical
    // positions, UV-capable geometry, lighting, wind and instance bytes.
    // Pigment may relight a pixel but must not change the silhouette.
    bool grassPigmentSmoke(){
        if(!grassPigmentReady)return true;
        begin(128,128);if(!scaledTarget(128,128))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,128,128);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,128*128*4>;
        const auto read=[&](bool pigment,float angle,float wind,bool far,bool upload){
            gl.UseProgram(pigment?grassPigmentProgram:grassProgram);
            const auto& u=pigment?grassPigmentU:grassU;
            gl.Uniform3f(u.eye,0,.30f,0);gl.Uniform3f(u.right,1,0,0);
            gl.Uniform3f(u.up,0,1,0);gl.Uniform3f(u.forward,0,0,1);gl.Uniform2f(u.projection,1.72f,1.72f);
            gl.Uniform1f(u.wind,wind);gl.Uniform1i(u.shadowQuality,0);
            gl.Uniform1i(u.atmosphere,0);gl.Uniform1i(u.meadow,1);gl.Uniform1i(u.sky,woodlandSky);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,pigment?grassPigmentTexture:materialTexture);gl.ActiveTexture(GL_TEXTURE0);
            const float k=far?26.f:1.f;
            const std::vector<dense_grass::Instance> sample{
                {-.48f*k,0,1.50f*k,std::cos(angle),std::sin(angle),.70f*k,.85f*k,106,145,62,255},
                {.48f*k,0,1.65f*k,std::cos(angle+.72f),std::sin(angle+.72f),.66f*k,.92f*k,91,125,56,255}
            };
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            grassBatch(1,sample,upload,grassLighting,pigment);
            Image image{};gl.ReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
        };
        unsigned cover=0,changed=0,maskDiff=0,farControls=0,repeats=0;
        bool valid=true;
        for(float angle:{0.f,.73f,1.56f,2.61f})for(float wind:{0.f,3.14159265f}){
            const auto a=read(false,angle,wind,false,true),b=read(true,angle,wind,false,true);
            const auto repeated=read(true,angle,wind,false,false);
            valid=valid&&b==repeated;++repeats;
            unsigned count=0,diff=0;
            for(std::size_t j=0;j<a.size();j+=4){
                const bool x=a[j]+a[j+1]+a[j+2]>0,y=b[j]+b[j+1]+b[j+2]>0;
                count+=x;maskDiff+=x!=y;
                diff+=std::abs(int(a[j])-int(b[j]))>3||std::abs(int(a[j+1])-int(b[j+1]))>3||
                    std::abs(int(a[j+2])-int(b[j+2]))>3;
            }
            valid=valid&&count>150&&diff>count/5;
            cover+=count;changed+=diff;
            const auto farA=read(false,angle,wind,true,true),farB=read(true,angle,wind,true,true);
            unsigned colored=0;for(std::size_t j=0;j<farA.size();j+=4)colored+=farA[j]+farA[j+1]+farA[j+2]>0;
            valid=valid&&farA==farB&&colored>150;++farControls;
        }
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.UseProgram(program);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);attributes(15);
        const bool clean=check();
        std::cout<<"Grass photo pigment actual coverage="<<cover<<"; relit="<<changed<<"; exact mask differences="<<maskDiff
            <<"; cached repeats="<<repeats<<"; far fade controls="<<farControls<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&maskDiff==0&&changed>cover/5&&repeats==8&&farControls==8&&clean;
    }
    // Temporary expanded VBOs exist only for this actual GPU A/B.
    // Compare identical instances and program state, including tangent
    // handedness/relief or the fern alpha cutout, at every asset tier.
    template<class V,class Render>
    bool comparePhotoTemplate(const std::vector<V>& expanded,Render render,unsigned& pairs,std::size_t& covered){
        GLuint reference{};gl.GenBuffers(1,&reference);
        gl.BindBuffer(GL_ARRAY_BUFFER,reference);
        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(expanded.size()*sizeof(V)),expanded.data(),GL_STATIC_DRAW);
        if(!reference||gl.GetError()!=GL_NO_ERROR){if(reference)gl.DeleteBuffers(1,&reference);return false;}
        using Image=std::array<unsigned char,96*96*4>;
        bool valid=true;
        const auto read=[&](GLuint arrayReference,float angle,int mode){
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            render(arrayReference,angle,mode);
            Image img{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,img.data());return img;
        };
        for(float angle:{0.f,.73f,1.56f,2.61f})for(int mode:{0,1}){
            const auto a=read(reference,angle,mode),b=read(0,angle,mode),repeat=read(0,angle,mode);
            std::size_t pixels=0;
            for(std::size_t i=0;i<a.size();i+=4)pixels+=a[i]||a[i+1]||a[i+2];
            valid=valid&&pixels>30&&a==b&&b==repeat;covered+=pixels;++pairs;
        }
        gl.DeleteBuffers(1,&reference);
        return valid&&check();
    }
    bool scannedRockIndexedSmoke(const scanned_rock::Asset& asset){
        if(std::none_of(std::begin(rockElements),std::end(rockElements),[](GLuint b){return b!=0;}))return true;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(rockProgram);
        gl.Uniform3f(rockU.eye,0,0,0);gl.Uniform3f(rockU.right,1,0,0);gl.Uniform3f(rockU.up,0,1,0);gl.Uniform3f(rockU.forward,0,0,1);
        gl.Uniform2f(rockU.projection,1.72f,1.72f);gl.Uniform1i(rockU.shadow,0);gl.Uniform1i(rockU.atmosphere,2);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,rockTextures[1]);gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,rockTextures[0]);
        unsigned pairs=0,tiers=0;std::size_t covered=0;bool valid=true;
        const auto before=rockIndexedDraws;
        for(unsigned tier=0;tier<3;++tier)if(rockElements[tier]){
            ++tiers;
            valid=comparePhotoTemplate(asset.tiers[tier],[&](GLuint reference,float angle,int relief){
                gl.Uniform1i(rockU.relief,relief);
                const std::vector<scanned_rock::Instance> list{{-.85f,-.20f,3,.50f,std::cos(angle),std::sin(angle)},
                    {.85f,-.20f,3,.50f,std::cos(angle+.88f),std::sin(angle+.88f)}};
                rockBatch(tier,list,reference);
            },pairs,covered)&&valid;
        }
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        gl.UseProgram(program);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check(),path=rockIndexedDraws-before==pairs*2;
        std::cout<<"Scanned rock indexed: "<<tiers<<" tiers, "<<pairs<<" exact draw pairs/repeats, "<<covered
            <<" covered pixels; path="<<path<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&path&&clean&&pairs==tiers*8&&covered>1000;
    }
    bool photoFernIndexedSmoke(const photo_fern::Asset& asset){
        if(std::none_of(std::begin(fernElements),std::end(fernElements),[](GLuint b){return b!=0;}))return true;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(fernProgram);
        gl.Uniform3f(fernU.eye,0,.25f,0);gl.Uniform3f(fernU.right,1,0,0);gl.Uniform3f(fernU.up,0,1,0);gl.Uniform3f(fernU.forward,0,0,1);
        gl.Uniform2f(fernU.projection,1.72f,1.72f);gl.Uniform1i(fernU.shadow,0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,fernTexture);
        unsigned pairs=0,tiers=0;std::size_t covered=0;bool valid=true;
        const auto before=fernIndexedDraws;
        for(unsigned tier=0;tier<4;++tier)if(fernElements[tier]){
            ++tiers;
            valid=comparePhotoTemplate(asset.meshes[tier],[&](GLuint reference,float angle,int mode){
                gl.Uniform1i(fernU.atmosphere,mode?2:0);
                const std::vector<photo_fern::Instance> list{{-.82f,-.22f,2.5f,.95f,std::cos(angle),std::sin(angle)},
                    {.82f,-.22f,2.5f,.95f,std::cos(angle+.91f),std::sin(angle+.91f)}};
                fernBatch(tier,list,reference);
            },pairs,covered)&&valid;
        }
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        gl.UseProgram(program);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check(),path=fernIndexedDraws-before==pairs*2;
        std::cout<<"Photo fern indexed: "<<tiers<<" tiers, "<<pairs<<" exact draw pairs/repeats, "<<covered
            <<" covered pixels; path="<<path<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&path&&clean&&pairs==tiers*8&&covered>1000;
    }
    bool scannedRockSmoke(){
        if(!rockReady)return false;
        begin(192,192);if(!scaledTarget(192,192))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(rockProgram);
        gl.Uniform3f(rockU.eye,0,0,0);gl.Uniform3f(rockU.right,1,0,0);gl.Uniform3f(rockU.up,0,1,0);gl.Uniform3f(rockU.forward,0,0,1);
        gl.Uniform2f(rockU.projection,1.72f,1.72f);gl.Uniform1i(rockU.shadow,0);gl.Uniform1i(rockU.atmosphere,0);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,rockTextures[1]);gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,rockTextures[0]);
        const std::vector<scanned_rock::Instance> list{{-.9f,-.2f,3,.48f,1,0},{.9f,-.2f,3,.48f,0,1}};
        std::array<unsigned char,192*192*4> images[3]{};
        std::size_t reusedBytes=0;
        for(unsigned i=0;i<3;i++){
            gl.Uniform1i(rockU.relief,i==2?0:1);gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto before=rockBytes;rockBatch(2,list);if(i==1)reusedBytes=rockBytes-before;
            gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,images[i].data());
        }
        // Identical instances and textures, opposite geometric variant. A
        // real readback checks silhouettes, not merely shader compilation.
        const GLuint other=link(shaders::scannedRockVertex(!rockVaried),shaders::scannedRockFragment());
        gl.UseProgram(other);const auto loc=[&](const char* name){return gl.GetUniformLocation(other,name);};
        gl.Uniform1i(loc("uRockColor"),0);gl.Uniform1i(loc("uRockDetail"),7);gl.Uniform1i(loc("uShadowMap"),2);
        gl.Uniform3f(loc("uEye"),0,0,0);gl.Uniform3f(loc("uRight"),1,0,0);gl.Uniform3f(loc("uUp"),0,1,0);gl.Uniform3f(loc("uForward"),0,0,1);
        gl.Uniform2f(loc("uProjection"),1.72f,1.72f);gl.Uniform1i(loc("uShadowQuality"),0);
        gl.Uniform1i(loc("uAtmosphere"),0);gl.Uniform1i(loc("uRelief"),1);
        gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        const auto before=rockBytes;rockBatch(2,list);const auto shapeBytes=rockBytes-before;
        std::array<unsigned char,192*192*4> shape{};gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,shape.data());
        gl.UseProgram(rockProgram);gl.DeleteProgram(other);
        unsigned left=0,right=0,changed=0,silhouette=0;
        for(unsigned y=0;y<192;y++)for(unsigned x=0;x<192;x++){
            const auto k=(y*192+x)*4;
            if(images[0][k]>20&&images[0][k+1]>20){if(x<96)++left;else ++right;}
            if(std::abs(int(images[0][k])-int(images[2][k]))>3)++changed;
            const auto covered=[&](const auto& img){return img[k]>0||img[k+1]>0||img[k+2]>0;};
            silhouette+=covered(images[0])!=covered(shape);
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        const bool clean=check();
        std::cout<<"Scanned rock test left/right/relief="<<left<<"/"<<right<<"/"<<changed<<"; cached equal="<<(images[0]==images[1])<<"; reused bytes="<<reusedBytes<<"; shape silhouette="<<silhouette<<"; shape reused bytes="<<shapeBytes<<"; clean="<<clean<<"\n";
        return left>60&&right>60&&changed>40&&images[0]==images[1]&&reusedBytes==0&&silhouette>60&&shapeBytes==0&&clean;
    }
    // Compare the original expanded geometry and actual indexed
    // instanced renderer with identical instances and atlas state.
    // Temporary reference VBOs are never retained by normal gameplay.
    bool forestIndexedSmoke(bool layered,bool compact,bool clustered,bool rounded,bool coherent=false){
        const bool any=std::any_of(std::begin(forestElements),std::end(forestElements),[](GLuint b){return b!=0;})||
            forestRichMidElements||forestBroadMidElements||forestImpostorElements[0]||forestImpostorElements[1];
        if(!any)return true;
        const auto t=distant_forest::makeTemplates(layered,compact,clustered,rounded,coherent);
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(forestProgram);
        gl.Uniform3f(forestU.eye,0,0,0);gl.Uniform3f(forestU.right,1,0,0);
        gl.Uniform3f(forestU.up,0,1,0);gl.Uniform3f(forestU.forward,0,0,1);gl.Uniform2f(forestU.projection,1.72f,1.72f);
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
        gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);gl.ActiveTexture(GL_TEXTURE0);
        unsigned pairs=0,tiers=0,quads=0;std::size_t covered=0;bool valid=true;
        const auto before=forestIndexedDraws;
        const auto list=[](float angle){
            return std::vector<distant_forest::Instance>{{-1.9f,-1.7f,8,.60f,std::cos(angle),std::sin(angle)},
                {1.9f,-1.7f,8,.60f,std::cos(angle+.72f),std::sin(angle+.72f)}};
        };
        const auto meshCheck=[&](unsigned tier,const std::vector<distant_forest::Vertex>& expanded,GLuint live,GLuint elements,GLsizei count,GLsizei unique){
            if(!elements)return true;
            ++tiers;
            return comparePhotoTemplate(expanded,[&](GLuint reference,float angle,int mode){
                gl.Uniform1i(forestU.atmosphere,mode?2:0);
                forestMeshBatch(tier,list(angle),reference?reference:live,reference?0:elements,count,unique);
            },pairs,covered);
        };
        for(unsigned i=0;i<distant_forest::templateCount;++i)
            valid=meshCheck(i,t.meshes[i],forestTemplates[i],forestElements[i],forestCounts[i],forestUnique[i])&&valid;
        if(forestRichMidElements)valid=meshCheck(4,distant_forest::fitLayeredConifer(t.bounds[1],false,compact,rounded,coherent),
            forestRichMid,forestRichMidElements,forestRichMidCount,forestRichMidUnique)&&valid;
        if(forestBroadMidElements)valid=meshCheck(1,distant_forest::fitClusteredBroadleaf(t.bounds[0],false),
            forestBroadMid,forestBroadMidElements,forestBroadMidCount,forestBroadMidUnique)&&valid;
        if(forestImpostorReady){
            gl.UseProgram(forestImpostorProgram);
            const auto& u=forestImpostorU;
            gl.Uniform3f(u.eye,0,0,0);gl.Uniform3f(u.right,1,0,0);gl.Uniform3f(u.up,0,1,0);
            gl.Uniform3f(u.forward,0,0,1);gl.Uniform2f(u.projection,1.72f,1.72f);
            for(unsigned variant=0;variant<2;++variant)if(forestImpostorElements[variant]){
                ++quads;
                const auto quad=forest_impostor::quad(forestImpostorExtent[variant]);
                const std::vector<forest_impostor::QuadVertex> expanded(quad.begin(),quad.end());
                valid=comparePhotoTemplate(expanded,[&](GLuint reference,float angle,int mode){
                    const bool high=mode&&forestHighAtlasReady;
                    const auto* atlas=high?forestHighImpostorTextures:forestImpostorTextures;
                    gl.Uniform1f(forestTileResolution,high?128.f:64.f);gl.Uniform1i(u.atmosphere,mode?2:0);
                    gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,atlas[0]);
                    gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,atlas[1]);gl.ActiveTexture(GL_TEXTURE0);
                    forestCardBatch(variant,list(angle),reference);
                },pairs,covered)&&valid;
            }
        }
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
        gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
        gl.UseProgram(program);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check(),path=forestIndexedDraws-before==pairs*2;
        std::cout<<"Indexed forest: "<<tiers<<" mesh templates, "<<quads<<" billboard quads, "<<pairs
            <<" exact draw pairs/repeats; covered="<<covered<<"; path="<<path<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&path&&clean&&pairs==(tiers+quads)*8&&covered>1000;
    }
    bool distantForestSmoke(){
        if(!forestReady)return false;
        begin(192,192);if(!scaledTarget(192,192))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        struct Camera{CullPoint eye{0,0,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
        const Camera cam;const Frustum frustum(cam,192,192);
        auto saved=std::move(forestPlacements);
        const auto t=distant_forest::makeTemplates();
        forestPlacements={distant_forest::place(t,{-1.9f,-1.7f,8,.60f,1,0},0),
                          distant_forest::place(t,{1.9f,-1.7f,8,.60f,0,1},1)};
        forestSelection.reset(2);
        const bool savedFull=fullForestLod;fullForestLod=false;
        std::vector<std::array<unsigned char,192*192*4>> images(6);
        std::size_t reused=0,ultraReused=0,ultraTriangles=0,ultraImpostors=0;
        for(unsigned i=0;i<6;i++){
            if(i==5){
                // Rotate both trees at fixed centers; the actual view tile
                // and local-normal lighting must follow the instance.
                forestPlacements[0]=distant_forest::place(t,{-1.9f,-1.7f,8,.60f,.70710678f,.70710678f},0);
                forestPlacements[1]=distant_forest::place(t,{1.9f,-1.7f,8,.60f,-1,0},1);
            }
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto before=forestBytes,triangles=forestTriangles,impostors=forestImpostors;
            drawForest(cam,frustum,i>=3?32:192,false,i>=3,i!=2,false);
            if(i==3){ultraTriangles=forestTriangles-triangles;ultraImpostors=forestImpostors-impostors;}
            if(i==4)ultraReused=forestBytes-before;
            if(i==1)reused=forestBytes-before;
            gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,images[i].data());
        }
        unsigned left=0,right=0,low=0,ultra=0;
        for(unsigned y=0;y<192;y++)for(unsigned x=0;x<192;x++){
            const auto i=(y*192+x)*4;
            if(images[0][i+1]>20&&images[0][i+1]>images[0][i]){if(x<96)++left;else ++right;}
            if(images[2][i+1]>20&&images[2][i+1]>images[2][i])++low;
            if(images[3][i+1]>20&&images[3][i+1]>images[3][i])++ultra;
        }
        forestPlacements=std::move(saved);forestSelection.reset(forestPlacements.size());fullForestLod=savedFull;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        const bool clean=check();
        std::cout<<"Forest test left/right/mid/ultra="<<left<<"/"<<right<<"/"<<low<<"/"<<ultra<<"; cached equal="<<(images[0]==images[1])<<"; reused bytes="<<reused<<"; ultra cached="<<(images[3]==images[4])<<"; rotated="<<(images[3]!=images[5])<<"; ultra triangles/impostors/reused bytes="<<ultraTriangles<<"/"<<ultraImpostors<<"/"<<ultraReused<<"; clean="<<clean<<"\n";
        return left>80&&right>80&&low>160&&ultra>160&&images[0]==images[1]&&images[0]!=images[2]&&images[2]!=images[3]&&reused==0&&images[3]==images[4]&&images[3]!=images[5]&&ultraReused==0
            &&(forestImpostorReady?(ultraTriangles==4&&ultraImpostors==2):(ultraTriangles>4&&ultraImpostors==0))&&clean;
    }
    // Compare both real shader programs across view tiles, rotations,
    // coverage filtering and atmosphere using the existing atlas buffers.
    bool forestScaledNormalSmoke(bool liveScaled=false){
        if(!forestImpostorReady)return true;
        begin(192,192);if(!scaledTarget(192,192))return false;
        const GLuint live=forestImpostorProgram;
        const auto liveU=forestImpostorU;
        const auto liveVariant=forestVariant,liveTile=forestTileResolution;
        const GLuint prior=link(shaders::forestImpostorVertex(),shaders::forestImpostorFragment(!liveScaled));
        gl.UseProgram(prior);
        const auto loc=[&](const char* name){return gl.GetUniformLocation(prior,name);};
        const ForestUniforms priorU{loc("uEye"),loc("uRight"),loc("uUp"),loc("uForward"),loc("uProjection"),loc("uAtmosphere")};
        const auto priorVariant=loc("uVariant"),priorTile=loc("uTileResolution");
        gl.Uniform1i(loc("uAtlasColor"),1);gl.Uniform1i(loc("uAtlasNormal"),5);
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        auto saved=std::move(forestPlacements);
        const bool savedFull=fullForestLod;fullForestLod=false;
        const auto t=distant_forest::makeTemplates();
        struct Camera{CullPoint eye{0,0,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
        const Camera cam;const Frustum f(cam,192,192);
        using Image=std::array<unsigned char,192*192*4>;
        unsigned pairs=0,covered=0,changed=0,mask=0,peak=0;
        bool valid=true;
        for(bool high:{false,true}){
            if(high&&!forestHighAtlasReady)continue;
            for(unsigned variant=0;variant<2;variant++)for(unsigned octant=0;octant<8;octant++)
                for(float depth:{8.f,32.f,96.f})for(int atmosphere:{0,2}){
                    const float yaw=flora::pi*float(octant)/4.f+.11f;
                    forestPlacements={distant_forest::place(t,{0,-1.7f,depth,.60f,std::cos(yaw),std::sin(yaw)},variant)};
                    const auto read=[&](bool useLive){
                        forestImpostorProgram=useLive?live:prior;forestImpostorU=useLive?liveU:priorU;
                        forestVariant=useLive?liveVariant:priorVariant;forestTileResolution=useLive?liveTile:priorTile;
                        forestSelection.reset(1);
                        const auto before=forestImpostors,triangles=forestTriangles,draws=forestDraws,trees=forestInstances;
                        gl.ClearColor(0,0,0,0);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                        drawForest(cam,f,32,false,true,high,atmosphere);
                        valid=valid&&forestImpostors-before==1&&forestTriangles-triangles==2&&forestDraws-draws==1&&forestInstances-trees==1;
                        Image image{};gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
                    };
                    const auto a=read(false),b=read(true);++pairs;
                    for(std::size_t k=0;k<a.size();k+=4){
                        const bool av=a[k]||a[k+1]||a[k+2],bv=b[k]||b[k+1]||b[k+2];
                        covered+=av;mask+=av!=bv;
                        for(unsigned c=0;c<4;c++){
                            const unsigned d=unsigned(std::abs(int(a[k+c])-int(b[k+c])));
                            peak=std::max(peak,d);changed+=d!=0;
                        }
                    }
                }
        }
        forestImpostorProgram=live;forestImpostorU=liveU;forestVariant=liveVariant;forestTileResolution=liveTile;
        forestPlacements=std::move(saved);forestSelection.reset(forestPlacements.size());fullForestLod=savedFull;
        gl.UseProgram(program);gl.DeleteProgram(prior);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);attributes(15);const bool clean=check();
        std::cout<<"Forest scaled normal: "<<pairs<<" GPU draw pairs, "<<covered<<" covered pixels; max channel difference="<<peak
            <<"; changed channels="<<changed<<"; mask differences="<<mask<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return pairs>=96&&covered>10000&&peak<=1&&mask==0&&valid&&clean;
    }
    // Real instanced readback at identical camera/placement in both live
    // tiers. Substitute the original buffers only during this diagnostic;
    // atlas, lower tier, bounds and instance stream remain intact.
    bool clusteredBroadleafSmoke(){
        if(!forestBroadMid)return true;
        begin(192,192);if(!scaledTarget(192,192))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        const auto old=distant_forest::makeTemplates();
        GLuint legacyHigh{};
        gl.GenBuffers(1,&legacyHigh);gl.BindBuffer(GL_ARRAY_BUFFER,legacyHigh);
        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(old.meshes[2].size()*sizeof(distant_forest::Vertex)),old.meshes[2].data(),GL_STATIC_DRAW);
        if(!legacyHigh||gl.GetError()!=GL_NO_ERROR){
            if(legacyHigh)gl.DeleteBuffers(1,&legacyHigh);
            gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);return false;
        }
        const auto liveHigh=forestTemplates[2],liveMid=forestBroadMid;
        const bool savedFull=fullForestLod,savedWide=wideForestRequested;
        fullForestLod=false;wideForestRequested=false;
        auto saved=std::move(forestPlacements);
        struct Camera{CullPoint eye{0,0,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
        const Camera cam;const Frustum f(cam,192,192);
        using Image=std::array<unsigned char,192*192*4>;
        unsigned changes=0,silhouette=0,oldCovered=0,newCovered=0,controls=0,tests=0;
        bool valid=true;
        for(float yaw:{0.f,.78539816f,1.57079633f,2.35619449f}){
            forestPlacements={distant_forest::place(old,{0,-1.7f,8,.60f,std::cos(yaw),std::sin(yaw)},0)};
            const float perPixel=projectedExtent(forestPlacements[0].bounds,cam.eye,1);
            const auto read=[&](bool live,bool near,bool detailed){
                forestTemplates[2]=live?liveHigh:legacyHigh;forestBroadMid=live?liveMid:0;
                forestSelection.reset(1);
                const auto before=forestTriangles,instances=forestInstances,draws=forestDraws;
                gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                const int height=near?192:std::max(1,int(std::lround(61.f/perPixel)));
                drawForest(cam,f,height,false,!near,detailed,0);
                valid=valid&&forestTriangles-before==(near&&detailed?192u:136u)&&forestInstances-instances==1&&forestDraws-draws==1;
                Image image{};gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
            };
            for(bool near:{false,true}){
                const auto a=read(false,near,true),b=read(true,near,true);
                unsigned ca=0,cb=0,changed=0,maskChanged=0;
                for(std::size_t k=0;k<a.size();k+=4){
                    const bool av=a[k]+a[k+1]+a[k+2]>30,bv=b[k]+b[k+1]+b[k+2]>30;
                    ca+=av;cb+=bv;maskChanged+=av!=bv;
                    changed+=std::abs(int(a[k])-int(b[k]))>3||std::abs(int(a[k+1])-int(b[k+1]))>3||
                        std::abs(int(a[k+2])-int(b[k+2]))>3;
                }
                valid=valid&&ca>500&&cb*5>=ca*4&&cb*4<=ca*5&&changed>200&&maskChanged>40;
                oldCovered+=ca;newCovered+=cb;changes+=changed;silhouette+=maskChanged;++tests;
            }
            valid=(read(false,true,false)==read(true,true,false))&&valid;++controls;
        }
        forestTemplates[2]=liveHigh;forestBroadMid=liveMid;gl.DeleteBuffers(1,&legacyHigh);
        forestPlacements=std::move(saved);forestSelection.reset(forestPlacements.size());fullForestLod=savedFull;wideForestRequested=savedWide;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        const bool clean=check();
        std::cout<<"Clustered broadleaf actual old/new coverage="<<oldCovered<<"/"<<newCovered
            <<"; changed="<<changes<<"; silhouette changed="<<silhouette<<"; "<<tests
            <<" equal-count tests; lower controls="<<controls<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&tests==8&&controls==4&&clean;
    }
    // Isolate compact-conifer lighting on the actual GPU path.
    // Same camera, triangles, coverage, shader and texture; compare the
    // active normals to the rounded (coherent mode) or flat reference.
    bool roundedConiferSmoke(bool coherent=false){
        if(!forestRichMid||forestCounts[5]!=GLsizei(distant_forest::compactConiferBudget*3))return true;
        begin(192,192);if(!scaledTarget(192,192))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        const auto old=distant_forest::makeTemplates(false,true,false,coherent);
        const auto mid=distant_forest::fitLayeredConifer(old.bounds[1],false,true,coherent);
        GLuint flat[2]{};
        gl.GenBuffers(2,flat);
        for(unsigned i=0;i<2;i++){
            const auto& mesh=i?old.meshes[5]:mid;
            gl.BindBuffer(GL_ARRAY_BUFFER,flat[i]);
            gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(mesh.size()*sizeof(mesh[0])),mesh.data(),GL_STATIC_DRAW);
        }
        const auto liveHigh=forestTemplates[5],liveMid=forestRichMid;
        const bool savedFull=fullForestLod,savedWide=wideForestRequested;
        fullForestLod=false;wideForestRequested=false;
        auto saved=std::move(forestPlacements);
        struct Camera{CullPoint eye{0,0,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
        const Camera cam;const Frustum f(cam,192,192);
        using Image=std::array<unsigned char,192*192*4>;
        unsigned changed=0,covered=0,tests=0,controls=0;
        bool valid=flat[0]&&flat[1]&&gl.GetError()==GL_NO_ERROR;
        for(float yaw:{0.f,.78539816f,1.57079633f,2.35619449f}){
            forestPlacements={distant_forest::place(old,{0,-1.7f,8,.60f,std::cos(yaw),std::sin(yaw)},1)};
            const float perPixel=projectedExtent(forestPlacements[0].bounds,cam.eye,1);
            const auto read=[&](bool live,int tier,bool detailed,bool repeat=false){
                forestTemplates[5]=live?liveHigh:flat[1];forestRichMid=live?liveMid:flat[0];
                if(!repeat)forestSelection.reset(1);
                const auto before=forestTriangles,instances=forestInstances,draws=forestDraws,bytes=forestBytes;
                gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                const int height=tier==2?192:std::max(1,int(std::lround((tier==1?61.f:25.f)/perPixel)));
                drawForest(cam,f,height,false,tier!=2,detailed,0);
                const auto triangles=tier==0?(forestImpostorReady?2u:std::size_t(forestCounts[3])/3):
                    !detailed?std::size_t(forestCounts[4])/3:tier==1?distant_forest::compactMidConiferBudget:distant_forest::compactConiferBudget;
                valid=valid&&forestTriangles-before==triangles&&forestInstances-instances==1&&forestDraws-draws==1&&(!repeat||forestBytes==bytes);
                Image result{};gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,result.data());return result;
            };
            for(int tier:{1,2}){
                const auto a=read(false,tier,true),b=read(true,tier,true);
                valid=valid&&read(true,tier,true,true)==b;
                unsigned pixels=0,diff=0,mask=0;
                for(std::size_t k=0;k<a.size();k+=4){
                    const bool av=a[k]+a[k+1]+a[k+2]>0,bv=b[k]+b[k+1]+b[k+2]>0;
                    pixels+=av;mask+=av!=bv;
                    diff+=std::abs(int(a[k])-int(b[k]))>3||std::abs(int(a[k+1])-int(b[k+1]))>3||
                          std::abs(int(a[k+2])-int(b[k+2]))>3;
                }
                valid=valid&&pixels>500&&mask==0&&diff>(coherent?0u:100u);
                covered+=pixels;changed+=diff;++tests;
            }
            valid=valid&&read(false,2,false)==read(true,2,false);++controls;
            valid=valid&&read(false,0,true)==read(true,0,true);++controls;
        }
        forestTemplates[5]=liveHigh;forestRichMid=liveMid;gl.DeleteBuffers(2,flat);
        forestPlacements=std::move(saved);forestSelection.reset(forestPlacements.size());fullForestLod=savedFull;wideForestRequested=savedWide;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        const bool clean=check();
        std::cout<<(coherent?"Coherent conifer":"Rounded conifer")<<" actual coverage="<<covered<<"; relit pixels="<<changed
            <<"; exact silhouette, cached redraw and same triangles in "<<tests<<" views; lower/atlas controls="
            <<controls<<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&tests==8&&controls==8&&clean;
    }
    // Actual instanced draw comparison around the optional mid/card band.
    // Change the LOD sizing input, not the view, so readbacks compare the
    // identical tree in both representations without camera noise.
    bool wideForestSmoke(){
        if(!wideForestImpostorsAvailable())return true;
        begin(192,192);if(!scaledTarget(192,192))return false;
        const bool savedHigh=forestHighAtlasReady;forestHighAtlasReady=false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        struct Camera{CullPoint eye{0,0,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
        const Camera cam;const Frustum f(cam,192,192);
        auto saved=std::move(forestPlacements);
        const auto t=distant_forest::makeTemplates();
        using Image=std::array<unsigned char,192*192*4>;
        bool valid=true;unsigned changed=0,oldCovered=0,newCovered=0;
        for(unsigned variant=0;variant<2;variant++){
            forestPlacements={distant_forest::place(t,{0,-1.7f,8,.60f,1,0},variant)};
            forestSelection.reset(1);
            const float perPixel=projectedExtent(forestPlacements[0].bounds,cam.eye,1);
            const auto sample=[&](float target,bool card,bool expectReuse=false){
                const auto before=forestBytes,triangles=forestTriangles,trees=forestInstances,impostors=forestImpostors;
                gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                drawForest(cam,f,std::max(1,int(std::lround(target/perPixel))),false,true,true,0);
                valid=valid&&forestInstances-trees==1&&forestImpostors-impostors==(card?1u:0u)
                    &&forestTriangles-triangles==(card?2u:std::size_t(variant==1&&forestRichMid?forestRichMidCount:forestCounts[variant*3+1])/3)
                    &&(!expectReuse||forestBytes==before);
                Image image{};gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
            };
            wideForestRequested=false;
            const auto mesh=sample(45.f,false);
            wideForestRequested=true;
            const auto card=sample(45.f,true);
            valid=(sample(45.f,true,true)==card)&&valid;
            valid=(sample(55.f,true,true)==card)&&valid;
            valid=(sample(64.f,false)==mesh)&&valid;
            valid=(sample(55.f,false,true)==mesh)&&valid;
            valid=(sample(48.f,true)==card)&&valid;
            wideForestRequested=false;
            valid=(sample(48.f,false)==mesh)&&valid;
            unsigned changes=0,a=0,b=0;
            for(std::size_t i=0;i<mesh.size();i+=4){
                const bool av=mesh[i]+mesh[i+1]+mesh[i+2]>30,bv=card[i]+card[i+1]+card[i+2]>30;
                a+=av;b+=bv;
                changes+=std::abs(int(mesh[i])-int(card[i]))>3||
                         std::abs(int(mesh[i+1])-int(card[i+1]))>3||
                         std::abs(int(mesh[i+2])-int(card[i+2]))>3;
            }
            valid=valid&&a>200&&b>200&&b*3>a*2&&b*2<a*3&&changes>100;
            oldCovered+=a;newCovered+=b;changed+=changes;
        }
        wideForestRequested=true;forestHighAtlasReady=savedHigh;
        forestPlacements=std::move(saved);forestSelection.reset(forestPlacements.size());
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        const bool clean=check();
        std::cout<<"Wide forest band actual mid/card coverage="<<oldCovered<<"/"<<newCovered
            <<"; changed pixels="<<changed<<"; hysteresis/cache/fallback="<<valid<<"; clean="<<clean<<"\n";
        return valid&&clean;
    }
    // Actual 64/128px card readback with the same world position,
    // direction, quad and shader. Verify the new projected band and
    // the lower preset's old texture pair rather than just CPU bytes.
    bool highForestAtlasSmoke(){
        if(!forestHighAtlasReady)return true;
        begin(192,192);if(!scaledTarget(192,192))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        struct Camera{CullPoint eye{0,0,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
        const Camera cam;const Frustum f(cam,192,192);
        auto saved=std::move(forestPlacements);
        const auto t=distant_forest::makeTemplates();
        const bool savedWide=wideForestRequested,savedFull=fullForestLod;
        wideForestRequested=true;fullForestLod=false;
        using Image=std::array<unsigned char,192*192*4>;
        bool valid=true;unsigned changed=0,oldCovered=0,newCovered=0,controls=0,bandTests=0;
        for(unsigned variant=0;variant<2;variant++)for(float yaw:{0.f,.78539816f}){
            forestPlacements={distant_forest::place(t,{0,-1.7f,8,.60f,std::cos(yaw),std::sin(yaw)},variant)};
            const float perPixel=projectedExtent(forestPlacements[0].bounds,cam.eye,1);
            const auto read=[&](bool high,float target,bool detailed,bool reset,unsigned triangles,bool card){
                forestHighAtlasReady=high;if(reset)forestSelection.reset(1);
                const auto before=forestTriangles,trees=forestInstances,cards=forestImpostors,draws=forestDraws;
                gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                drawForest(cam,f,std::max(1,int(std::lround(target/perPixel))),false,true,detailed,0);
                valid=valid&&forestInstances-trees==1&&forestImpostors-cards==(card?1u:0u)&&
                    forestTriangles-before==triangles&&forestDraws-draws==1;
                Image image{};gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
            };
            const auto a=read(false,30,true,true,2,true),b=read(true,30,true,true,2,true);
            unsigned ca=0,cb=0,differences=0;
            for(std::size_t k=0;k<a.size();k+=4){
                ca+=a[k]+a[k+1]+a[k+2]>30;cb+=b[k]+b[k+1]+b[k+2]>30;
                differences+=std::abs(int(a[k])-int(b[k]))>3||std::abs(int(a[k+1])-int(b[k+1]))>3||
                    std::abs(int(a[k+2])-int(b[k+2]))>3;
            }
            valid=valid&&ca>200&&cb*5>=ca*4&&cb*4<=ca*5&&differences>100;
            oldCovered+=ca;newCovered+=cb;changed+=differences;
            valid=(read(false,30,false,true,2,true)==read(true,30,false,true,2,true))&&valid;++controls;
            const unsigned mid=unsigned(variant==1&&forestRichMid?forestRichMidCount:forestCounts[variant*3+1])/3;
            const unsigned near=unsigned(forestCounts[variant*3+2])/3;
            // At 60px, legacy uses the live medium mesh and High uses
            // a detailed card. Retain that card to 78px, but never
            // lower a baseline near mesh when its hysteresis engages.
            read(false,60,true,true,mid,false);++bandTests;
            read(true,60,true,true,2,true);++bandTests;
            read(true,78,true,false,2,true);++bandTests;
            read(true,86,true,false,near,false);++bandTests;
            read(true,70,true,false,near,false);++bandTests;
            read(true,58,true,false,2,true);++bandTests;
            // Switch back to the lower-resolution band with a fresh
            // expanded-band history, independent of prior High card.
            read(false,58,true,false,mid,false);++bandTests;
        }
        forestHighAtlasReady=true;wideForestRequested=savedWide;fullForestLod=savedFull;
        forestPlacements=std::move(saved);forestSelection.reset(forestPlacements.size());
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        const bool clean=check();
        std::cout<<"High forest atlas actual 64/128 coverage="<<oldCovered<<"/"<<newCovered
            <<"; changed="<<changed<<"; exact lower="<<controls<<"; band checks="<<bandTests
            <<"; valid="<<valid<<"; clean="<<clean<<"\n";
        return valid&&controls==4&&bandTests==28&&clean;
    }
    bool photoFernSmoke(){
        if(!fernReady)return false;
        begin(192,192);if(!scaledTarget(192,192))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,192,192);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        struct Camera{CullPoint eye{0,.25f,0},right{1,0,0},up{0,1,0},forward{0,0,1};};
        const Camera cam;const Frustum frustum(cam,192,192);
        auto saved=std::move(fernPlacements);
        fernPlacements={{{-.82f,-.22f,2.5f,.95f,1,0},{{-1.6f,-.3f,1.8f},{0,.6f,3.2f}},0},
                         {{.82f,-.22f,2.5f,.95f,0,1},{{0,-.3f,1.8f},{1.6f,.6f,3.2f}},1}};
        fernSelection.reset(2);
        std::array<unsigned char,192*192*4> images[2]{};
        std::size_t reused=0;
        for(unsigned i=0;i<2;i++){
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto before=fernBytes;
            drawFerns(cam,frustum,192,false,false,false);
            if(i)reused=fernBytes-before;
            gl.ReadPixels(0,0,192,192,GL_RGBA,GL_UNSIGNED_BYTE,images[i].data());
        }
        unsigned left=0,right=0;
        for(unsigned y=0;y<192;y++)for(unsigned x=0;x<192;x++){
            const auto k=(y*192+x)*4;
            if(images[0][k+1]>20&&images[0][k+1]>images[0][k]){if(x<96)++left;else ++right;}
        }
        fernPlacements=std::move(saved);fernSelection.reset(fernPlacements.size());
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        const bool clean=check();
        std::cout<<"Photo fern test left/right="<<left<<"/"<<right<<"; cached equal="<<(images[0]==images[1])<<"; reused bytes="<<reused<<"; clean="<<clean<<"\n";
        return left>50&&right>50&&left<5000&&right<5000&&images[0]==images[1]&&reused==0&&clean;
    }
    bool leafCardSmoke(){
        if(!leafReady)return false;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        const auto quadSample=[](float z,float extent,float r,float g,float b){
            const std::array<Vertex,4> v{{
                {-extent,-extent,z,0,1,0,r,g,b,1,0,0},{extent,-extent,z,0,1,0,r,g,b,1,1,0},
                {extent,extent,z,0,1,0,r,g,b,1,1,1},{-extent,extent,z,0,1,0,r,g,b,1,0,1}}};
            return std::vector<Vertex>{v[0],v[1],v[2],v[0],v[2],v[3]};
        };
        const auto foreground=quadSample(2,1.7f,0,1,0),background=quadSample(4,5,1,0,0);
        std::array<unsigned char,96*96*4> images[2]{};
        for(unsigned i=0;i<2;i++){
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto near=[&](){
                gl.UseProgram(leafProgram);
                gl.Uniform3f(leafU.eye,0,0,0);gl.Uniform3f(leafU.right,1,0,0);gl.Uniform3f(leafU.up,0,1,0);gl.Uniform3f(leafU.forward,0,0,1);
                gl.Uniform2f(leafU.projection,1,1);gl.Uniform1i(leafU.shadow,0);gl.Uniform1i(leafU.atmosphere,0);
                gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,leafTexture);
                upload(stream,foreground,GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            };
            const auto far=[&](){
                gl.UseProgram(program);gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);
                gl.Uniform3f(eye,0,0,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,1,0);gl.Uniform3f(forward,0,0,1);gl.Uniform2f(projection,1,1);
                upload(stream,background,GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            };
            if(i){near();far();}else{far();near();}
            gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,images[i].data());
        }
        unsigned red=0,green=0;
        for(unsigned y=12;y<84;y++)for(unsigned x=12;x<84;x++){
            const auto at=(y*96+x)*4;
            if(images[0][at]>images[0][at+1]+40)++red;
            if(images[0][at+1]>images[0][at]+40)++green;
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        return red>1200&&green>400&&images[0]==images[1]&&check();
    }
    bool depthSmoke(){
        begin(64,64);gl.Viewport(0,0,64,64);
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,0,0);gl.Uniform3f(right,1,0,0);
        gl.Uniform3f(up,0,1,0);gl.Uniform3f(forward,0,0,1);gl.Uniform2f(projection,1,1);
        const std::array<Vertex,3> near{{{-1,-1,2,0,1,0,1,0,0,1},{1,-1,2,0,1,0,1,0,0,1},{0,1,2,0,1,0,1,0,0,1}}};
        const std::array<Vertex,3> far{{{-2,-2,4,0,1,0,0,1,0,1},{2,-2,4,0,1,0,0,1,0,1},{0,2,4,0,1,0,0,1,0,1}}};
        std::array<unsigned char,4> pixels[2]{};
        for(int i=0;i<2;i++){
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            std::vector<Vertex> test;
            const auto& first=i?far:near;const auto& second=i?near:far;
            test.insert(test.end(),first.begin(),first.end());test.insert(test.end(),second.begin(),second.end());
            upload(stream,test,GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            gl.ReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixels[i].data());
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        return pixels[0]==pixels[1]&&pixels[0][0]>pixels[0][1]+40&&check();
    }
    bool multiDrawSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,0,0);gl.Uniform3f(right,1,0,0);
        gl.Uniform3f(up,0,1,0);gl.Uniform3f(forward,0,0,1);gl.Uniform2f(projection,1,1);
        // Red near overlaps blue far, with a closer green triangle skipped.
        const std::vector<Vertex> mesh{
            {-1,-1,2,0,1,0,1,0,0,1},{1,-1,2,0,1,0,1,0,0,1},{0,1,2,0,1,0,1,0,0,1},
            {-1,-1,1,0,1,0,0,1,0,1},{1,-1,1,0,1,0,0,1,0,1},{0,1,1,0,1,0,0,1,0,1},
            {-2,-2,3,0,1,0,0,0,1,1},{2,-2,3,0,1,0,0,0,1,1},{0,2,3,0,1,0,0,0,1,1}};
        const std::vector<DrawSpan> spans{{0,3},{6,3}};
        const std::vector<Index> indices{6,7,8,3,4,5,0,1,2};
        const unsigned n=indexUploads,r=indexReuses;
        upload(stream,mesh,GL_STREAM_DRAW);uploadTopology(indices);
        bool valid=true;
        for(bool indexed:{false,true}){
            std::array<unsigned char,64*64*4> plain{},batched{};
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto plainCalls=drawSpans(spans,indexed,false);
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,plain.data());
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto batchCalls=drawSpans(spans,indexed,true);
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,batched.data());
            const auto center=(32*64+32)*4;
            const bool available=indexed?multiDrawElementsAvailable():multiDrawArraysAvailable();
            valid=valid&&plainCalls==2&&batchCalls==(available?1u:2u)&&plain==batched&&
                batched[center]>batched[center+1]+40&&batched[center]>batched[center+2]+40;
            // Exercise 256+1 split, keeping a single visible triangle.
            const std::vector<DrawSpan> many(maxBatch+1,indexed?DrawSpan{6,3}:DrawSpan{0,3});
            const std::vector<DrawSpan> single{many.front()};
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);drawSpans(single,indexed,false);
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,plain.data());
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto chunkCalls=drawSpans(many,indexed,true);
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,batched.data());
            valid=valid&&(chunkCalls==(available?2u:maxBatch+1))&&plain==batched;
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        indexUploads=n;indexReuses=r;cacheValid=false;
        return valid&&check();
    }
    bool wideElementSmoke(){
        if(!gl.wideElements){
            std::cout<<"Wide element readback: uint indices unavailable; array fallback retained\n";
            return true;
        }
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,0,0);gl.Uniform3f(right,1,0,0);
        gl.Uniform3f(up,0,1,0);gl.Uniform3f(forward,0,0,1);gl.Uniform2f(projection,1,1);
        const std::vector<Vertex> mesh{
            {-1,-1,2,0,1,0,1,0,0,1},{1,-1,2,0,1,0,1,0,0,1},{0,1,2,0,1,0,1,0,0,1},
            {-1,-1,1,0,1,0,0,1,0,1},{1,-1,1,0,1,0,0,1,0,1},{0,1,1,0,1,0,0,1,0,1},
            {-2,-2,3,0,1,0,0,0,1,1},{2,-2,3,0,1,0,0,0,1,1},{0,2,3,0,1,0,0,0,1,1}};
        const std::vector<DrawSpan> spans{{0,3},{6,3}};
        // Reverse visible primitive order in the EBO and use only
        // references above uint16 max; the green middle span is skipped.
        constexpr std::uint32_t base=65536;
        const std::vector<std::uint32_t> indices{base+6,base+7,base+8,base+3,base+4,base+5,base,base+1,base+2};
        std::vector<Vertex> expanded;for(auto i:indices)expanded.push_back(mesh[i-base]);
        using Image=std::array<unsigned char,64*64*4>;
        Image expected{},actual{},batched{};
        upload(stream,expanded,GL_STREAM_DRAW);
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        const auto control=drawSpans(spans,false,false);
        gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,expected.data());
        std::vector<Vertex> large(base,mesh[3]);large.insert(large.end(),mesh.begin(),mesh.end());
        GLuint ebo{};gl.GenBuffers(1,&ebo);
        if(!ebo)return false;
        upload(stream,large,GL_STREAM_DRAW);
        gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        gl.BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(indices.size()*sizeof(std::uint32_t)),indices.data(),GL_STATIC_DRAW);
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        const auto single=drawSpans(spans,true,false,ebo,true);
        gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        const auto multi=drawSpans(spans,true,true,ebo,true);
        gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,batched.data());
        const auto center=(32*64+32)*4;
        const bool valid=control==2&&single==2&&multi==(gl.MultiDrawElements?1u:2u)&&
            expected==actual&&actual==batched&&actual[center]>actual[center+1]+40&&actual[center]>actual[center+2]+40;
        gl.DeleteBuffers(1,&ebo);gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexStream);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);cacheValid=false;
        const bool clean=check();
        std::cout<<"Wide element readback: high-index references, skipped span, single/batched parity="<<valid<<"; clean="<<clean<<"\n";
        return valid&&clean;
    }
    bool aerialSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        const auto fragment=std::string(shaders::precision)+
            "uniform vec3 uColor;uniform float uDepth;uniform int uTier;\n"+shaders::aerialPerspective+
            "void main(){gl_FragColor=vec4(applyAerial(uColor,uDepth,uTier),1.0);}";
        const GLuint p=link(shaders::fullscreenVertex,fragment);
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Disable(GL_DEPTH_TEST);gl.UseProgram(p);
        const GLint color=gl.GetUniformLocation(p,"uColor"),depth=gl.GetUniformLocation(p,"uDepth"),tier=gl.GetUniformLocation(p,"uTier");
        unsigned samples=0,maxDiff=0;
        for(int mode=0;mode<3;mode++)for(const auto rgb:{std::array<float,3>{.08f,.18f,.10f},
            std::array<float,3>{.32f,.57f,.28f},std::array<float,3>{.93f,.86f,.72f}}){
            gl.Uniform1i(tier,mode);gl.Uniform3f(color,rgb[0],rgb[1],rgb[2]);
            for(float distance:{-1.f,0.f,3.f,5.f,10.f,25.f,40.f,90.f,179.f}){
                gl.Uniform1f(depth,distance);fullscreen(p);
                std::array<unsigned char,4> pixel{};gl.ReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());
                const auto expected=aerialColor(rgb,distance,mode);
                for(unsigned c=0;c<3;c++)maxDiff=std::max(maxDiff,unsigned(std::abs(int(pixel[c])-int(std::lround(std::clamp(expected[c],0.f,1.f)*255.f)))));
                ++samples;
            }
        }
        gl.UseProgram(program);gl.DeleteProgram(p);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        std::cout<<"Shared aerial perspective samples="<<samples<<"; max channel error="<<maxDiff<<"\n";
        return samples==81&&maxDiff<=2&&check();
    }
    // Compare the actual highp fragment resolve with the old path.
    // The diagnostic covers negative, dim, midrange and over-range light;
    // a dense spatial gradient exposes quantization near channel edges.
    bool opaqueAerialSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        const bool selected=shaders::linearOpaqueAerial;
        const auto fragment=[](bool linear){
            shaders::linearOpaqueAerial=linear;
            return std::string(shaders::precision)+
                "uniform float uDepth;uniform int uTier;\n"+shaders::aerialPerspective+
                shaders::opaqueAerialResolve()+R"GLSL(void main(){
                    vec2 uv=gl_FragCoord.xy/64.0;
                    vec3 light=vec3(uv.x*1.5-.12,uv.y*1.26,uv.x*uv.y*1.7);
                    gl_FragColor=vec4(resolveOpaque(light,uDepth,uTier),1.0);
                })GLSL";
        };
        const auto oldSource=fragment(false),newSource=fragment(true);
        shaders::linearOpaqueAerial=selected;
        const GLuint prior=link(shaders::fullscreenVertex,oldSource),next=link(shaders::fullscreenVertex,newSource);
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Disable(GL_DEPTH_TEST);
        using Image=std::array<unsigned char,64*64*4>;
        const auto render=[&](GLuint p,int mode,float depth){
            gl.UseProgram(p);gl.Uniform1i(gl.GetUniformLocation(p,"uTier"),mode);
            gl.Uniform1f(gl.GetUniformLocation(p,"uDepth"),depth);fullscreen(p);
            Image image{};gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
        };
        unsigned pairs=0,peak=0,controlPeak=0,changed=0,alpha=0;
        for(int mode:{0,1,2})for(float depth:{-1.f,0.f,3.f,3.001f,5.f,17.f,25.f,25.001f,40.f,90.f,179.f}){
            const auto a=render(prior,mode,depth),b=render(next,mode,depth);++pairs;
            for(std::size_t i=0;i<a.size();++i){
                const unsigned d=unsigned(std::abs(int(a[i])-int(b[i])));
                peak=std::max(peak,d);changed+=d!=0;
                if(mode!=2||depth<=3.f)controlPeak=std::max(controlPeak,d);
                if(i%4==3)alpha+=a[i]!=255||b[i]!=255;
            }
        }
        gl.UseProgram(program);gl.DeleteProgram(prior);gl.DeleteProgram(next);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);cacheValid=false;
        const bool clean=check();
        std::cout<<"Opaque linear aerial: "<<pairs<<" GPU draw pairs, peak channel="<<peak
            <<"; control peak="<<controlPeak<<"; changed channels="<<changed
            <<"; alpha errors="<<alpha<<"; clean="<<clean<<"\n";
        return pairs==33&&peak<=1&&controlPeak==0&&alpha==0&&clean;
    }
    bool skySmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.UseProgram(skyProgram);gl.Uniform3f(skyRight,1,0,0);gl.Uniform3f(skyUp,0,1,0);
        gl.Uniform3f(skyForward,0,0,1);gl.Uniform2f(skyProjection,1,1);
        const std::vector<Vertex> triangle{{-1,-1,2,0,1,0,.85f,.12f,.1f,1},
            {1,-1,2,0,1,0,.85f,.12f,.1f,1},{0,1,2,0,1,0,.85f,.12f,.1f,1}};
        upload(stream,triangle,GL_STREAM_DRAW);
        std::array<unsigned char,64*64*4> first{},last{},clearSky{};
        const auto opaque=[&](){
            gl.UseProgram(program);gl.Enable(GL_DEPTH_TEST);gl.DepthFunc(GL_LEQUAL);gl.DepthMask(GL_TRUE);
            gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);gl.Uniform1i(atmosphereEnabled,0);
            gl.Uniform3f(eye,0,0,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,1,0);
            gl.Uniform3f(forward,0,0,1);gl.Uniform2f(projection,1,1);
            bind(stream);gl.DrawArrays(GL_TRIANGLES,0,3);
        };
        const auto setSky=[&](int tier){
            gl.UseProgram(skyProgram);gl.Uniform1i(skyQuality,tier);
            gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,tier==4?volumeCloudTexture:cloudTexture);gl.ActiveTexture(GL_TEXTURE0);
        };
        const auto renderTier=[&](int tier,std::array<unsigned char,64*64*4>& skyOnly){
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gl.Disable(GL_DEPTH_TEST);
            setSky(tier);fullscreen(skyProgram);opaque();
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,first.data());
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);opaque();
            setSky(tier);gl.DepthMask(GL_FALSE);fullscreen(skyProgram);gl.DepthMask(GL_TRUE);
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,last.data());
            gl.Disable(GL_DEPTH_TEST);setSky(tier);fullscreen(skyProgram);
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,skyOnly.data());
            setSky(1);fullscreen(skyProgram);
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,clearSky.data());
            unsigned changed=0;
            for(unsigned y=48;y<64;y++)for(unsigned x=0;x<64;x++){
                const unsigned i=(y*64+x)*4;
                if(std::abs(int(last[i])-int(clearSky[i]))>4)++changed;
            }
            const unsigned center=(32*64+32)*4;
            return first==last&&last[center]>last[center+1]+40&&changed>30&&check();
        };
        std::array<unsigned char,64*64*4> legacySky{},volumeSky{};
        const bool legacy=renderTier(3,legacySky);
        bool modern=true;
        if(volumeCloudReady){
            modern=renderTier(4,volumeSky);
            unsigned changed=0,horizon=0;
            for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x){
                const unsigned i=(y*64+x)*4;
                bool diff=false;
                for(unsigned c=0;c<3;++c)diff|=std::abs(int(volumeSky[i+c])-int(legacySky[i+c]))>4;
                if(y>=48&&diff)++changed;
                // Negative-altitude rays must retain the identical horizon
                // and clear sky gradient, not tint the landscape boundary.
                if(y<16)for(unsigned c=0;c<4;++c)horizon+=volumeSky[i+c]!=legacySky[i+c];
            }
            modern=modern&&changed>30&&horizon==0;
            std::cout<<"Volume cloud readback: upper sky changed="<<changed<<"; lower sky channel differences="<<horizon
                <<"; order parity="<<modern<<"\n";
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        return legacy&&modern&&check();
    }
    bool materialSmoke(){
        begin(64,64);gl.Viewport(0,0,64,64);
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,0,0);gl.Uniform3f(right,1,0,0);
        gl.Uniform3f(up,0,1,0);gl.Uniform3f(forward,0,0,1);gl.Uniform2f(projection,1,1);
        const float m=float(Surface::Masonry);
        const std::vector<Vertex> face{{-1,-1,2,0,1,0,.7f,.7f,.7f,1,0,0,m,.82f},
            {1,-1,2,0,1,0,.7f,.7f,.7f,1,0,0,m,.82f},{0,1,2,0,1,0,.7f,.7f,.7f,1,0,0,m,.82f}};
        upload(stream,face,GL_STREAM_DRAW);
        std::array<unsigned char,4> pixels[2]{};
        for(int i=0;i<2;i++){
            gl.Uniform1i(detail,i);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,3);gl.ReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixels[i].data());
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        return pixels[0][0]>pixels[1][0]+12&&pixels[1][0]>20&&check();
    }
    bool canopySmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,2,0);gl.Uniform3f(right,1,0,0);
        gl.Uniform3f(up,0,0,1);gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        const float m=float(Surface::Canopy);
        const Vertex a{-2,0,-2,0,1,0,.4f,.65f,.3f,1,0,0,m,.85f};
        const Vertex b{2,0,-2,0,1,0,.4f,.65f,.3f,1,.5f,0,m,.85f};
        const Vertex c{2,0,2,0,1,0,.4f,.65f,.3f,1,.5f,.5f,m,.85f};
        const Vertex d{-2,0,2,0,1,0,.4f,.65f,.3f,1,0,.5f,m,.85f};
        upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
        std::array<unsigned char,64*64*4> flat{},leaves{};
        gl.Uniform1i(detail,0);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,flat.data());
        gl.Uniform1i(detail,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,leaves.data());
        unsigned changed=0;int low=255,high=0;
        for(std::size_t i=1;i<flat.size();i+=4){
            if(std::abs(int(flat[i])-int(leaves[i]))>8)++changed;
            low=std::min(low,int(leaves[i]));high=std::max(high,int(leaves[i]));
        }
        gl.Uniform1i(detail,0);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        return changed>500&&high-low>15&&check();
    }
    // Compare both real texture variants in the ordinary environment
    // shader. Keep opacity, all geometry and all non-canopy paths fixed.
    bool canopyPigmentSmoke(bool liveVeined){
        begin(96,96);if(!scaledTarget(96,96))return false;
        GLuint other{};gl.GenTextures(1,&other);
        gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,other);
        const auto tile=flora::makeCanopyTexture(!liveVeined);
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,flora::canopyTextureSize,flora::canopyTextureSize,0,GL_RGBA,GL_UNSIGNED_BYTE,tile.data());
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        gl.GenerateMipmap(GL_TEXTURE_2D);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(program);gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,2,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,0,1);
        gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        using Image=std::array<unsigned char,96*96*4>;
        const auto read=[&](GLuint texture,float material,int tier,float repeat){
            gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,texture);gl.ActiveTexture(GL_TEXTURE0);
            const Vertex a{-2,0,-2,0,1,0,.4f,.65f,.3f,1,0,0,material,.85f},
                b{2,0,-2,0,1,0,.4f,.65f,.3f,1,repeat,0,material,.85f},
                c{2,0,2,0,1,0,.4f,.65f,.3f,1,repeat,repeat,material,.85f},
                d{-2,0,2,0,1,0,.4f,.65f,.3f,1,0,repeat,material,.85f};
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
            gl.Uniform1i(detail,tier);gl.ClearColor(0,0,0,0);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);
            Image image{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
        };
        unsigned changed=0,mask=0,controlPeak=0,pairs=0;
        for(float repeat:{.5f,1.f,2.f})for(int tier:{0,1,2})for(auto material:{Surface::Canopy,Surface::Bark}){
            const auto a=read(canopyTexture,float(material),tier,repeat),b=read(other,float(material),tier,repeat);++pairs;
            for(std::size_t k=0;k<a.size();k+=4){
                const bool av=a[k]||a[k+1]||a[k+2],bv=b[k]||b[k+1]||b[k+2];
                mask+=av!=bv;
                const auto delta=std::max({std::abs(int(a[k])-int(b[k])),std::abs(int(a[k+1])-int(b[k+1])),
                    std::abs(int(a[k+2])-int(b[k+2]))});
                if(material==Surface::Canopy&&tier!=0)changed+=delta>3;
                else controlPeak=std::max(controlPeak,unsigned(delta));
                if(a[k+3]!=b[k+3])++mask;
            }
        }
        gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.DeleteTextures(1,&other);gl.Uniform1i(detail,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();std::cout<<"Canopy pigment: "<<pairs<<" actual draw pairs, "<<changed
            <<" changed pixels >3; noncanopy/Low max="<<controlPeak<<"; mask differences="<<mask<<"; clean="<<clean<<"\n";
        return changed>2000&&controlPeak==0&&mask==0&&clean;
    }
    bool rockSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,2,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,0,1);
        gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);gl.ActiveTexture(GL_TEXTURE0);
        const float m=float(Surface::Rock);
        const Vertex a{-2,0,-2,0,1,0,.55f,.54f,.48f,1,0,0,m,.94f},b{2,0,-2,0,1,0,.55f,.54f,.48f,1,1,0,m,.94f},
            c{2,0,2,0,1,0,.55f,.54f,.48f,1,1,1,m,.94f},d{-2,0,2,0,1,0,.55f,.54f,.48f,1,0,1,m,.94f};
        upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
        std::array<unsigned char,64*64*4> images[3]{};
        for(int tier=0;tier<3;tier++){
            gl.Uniform1i(detail,tier);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,images[tier].data());
        }
        unsigned textureChanged=0,reliefChanged=0;int lo=255,hi=0;
        for(std::size_t i=0;i<images[0].size();i+=4){
            if(std::abs(int(images[0][i])-int(images[1][i]))>3)++textureChanged;
            if(std::abs(int(images[1][i])-int(images[2][i]))>3)++reliefChanged;
            lo=std::min(lo,int(images[1][i]));hi=std::max(hi,int(images[1][i]));
        }
        gl.Uniform1i(detail,0);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        return textureChanged>500&&reliefChanged>100&&hi-lo>8&&check();
    }
    bool cutStoneSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,2,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,0,1);
        gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);gl.ActiveTexture(GL_TEXTURE0);
        const float m=float(Surface::CutStone);
        const Vertex a{-2,0,-2,0,1,0,.55f,.54f,.48f,1,0,0,m,.87f},b{2,0,-2,0,1,0,.55f,.54f,.48f,1,1,0,m,.87f},
            c{2,0,2,0,1,0,.55f,.54f,.48f,1,1,1,m,.87f},d{-2,0,2,0,1,0,.55f,.54f,.48f,1,0,1,m,.87f};
        upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
        std::array<unsigned char,64*64*4> images[3]{};
        for(int tier=0;tier<3;tier++){
            gl.Uniform1i(detail,tier);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,images[tier].data());
        }
        unsigned textureChanged=0,reliefChanged=0;int lo=255,hi=0;
        for(std::size_t i=0;i<images[0].size();i+=4){
            if(std::abs(int(images[0][i])-int(images[1][i]))>3)++textureChanged;
            if(std::abs(int(images[1][i])-int(images[2][i]))>3)++reliefChanged;
            lo=std::min(lo,int(images[1][i]));hi=std::max(hi,int(images[1][i]));
        }
        gl.Uniform1i(detail,0);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        std::cout<<"Dressed stone color/relief changed="<<textureChanged<<"/"<<reliefChanged<<"; range="<<hi-lo<<"\n";
        return textureChanged>500&&reliefChanged>100&&hi-lo>8&&check();
    }
    bool furSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(actorProgram?actorProgram:program);
        const auto u=actorOrUnified();
        gl.Uniform1i(u.shadowQuality,0);gl.Uniform1i(u.atmosphere,0);
        gl.Uniform3f(u.eye,0,2,0);gl.Uniform3f(u.right,1,0,0);gl.Uniform3f(u.up,0,0,1);
        gl.Uniform3f(u.forward,0,-1,0);gl.Uniform2f(u.projection,1,1);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);gl.ActiveTexture(GL_TEXTURE0);
        const float m=float(Surface::Fur);
        const Vertex a{-2,0,-2,0,1,0,.55f,.54f,.48f,1,0,0,m,.93f},b{2,0,-2,0,1,0,.55f,.54f,.48f,1,2,0,m,.93f},
            c{2,0,2,0,1,0,.55f,.54f,.48f,1,2,2,m,.93f},d{-2,0,2,0,1,0,.55f,.54f,.48f,1,0,2,m,.93f};
        upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
        std::array<unsigned char,64*64*4> images[3]{};
        for(int tier=0;tier<3;tier++){
            gl.Uniform1i(u.detail,tier);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,images[tier].data());
        }
        unsigned textureChanged=0,reliefChanged=0;int lo=255,hi=0;
        for(std::size_t i=0;i<images[0].size();i+=4){
            if(std::abs(int(images[0][i])-int(images[1][i]))>3)++textureChanged;
            if(std::abs(int(images[1][i])-int(images[2][i]))>3)++reliefChanged;
            lo=std::min(lo,int(images[1][i]));hi=std::max(hi,int(images[1][i]));
        }
        gl.Uniform1i(u.detail,0);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        std::cout<<"Fur readback changed="<<textureChanged<<" tier difference="<<reliefChanged<<" range="<<hi-lo<<"\n";
        return textureChanged>500&&images[1]==images[2]&&hi-lo>8&&check();
    }
    bool playerMaterialSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(actorProgram?actorProgram:program);
        const auto u=actorOrUnified();
        gl.Uniform1i(u.shadowQuality,0);gl.Uniform1i(u.atmosphere,0);
        gl.Uniform3f(u.eye,0,2,0);gl.Uniform3f(u.right,1,0,0);gl.Uniform3f(u.up,0,0,1);
        gl.Uniform3f(u.forward,0,-1,0);gl.Uniform2f(u.projection,1,1);
        std::array<unsigned char,64*64*4> flat{},medium{},high{};
        bool pass=true;
        for(const auto material:{Surface::WovenCloth,Surface::ForgedSteel,Surface::TannedLeather}){
            const float m=float(material),r=mapping(material).roughness;
            const Vertex a{-2,0,-2,0,1,0,.55f,.54f,.48f,1,0,0,m,r},
                b{2,0,-2,0,1,0,.55f,.54f,.48f,1,1,0,m,r},
                c{2,0,2,0,1,0,.55f,.54f,.48f,1,1,1,m,r},
                d{-2,0,2,0,1,0,.55f,.54f,.48f,1,0,1,m,r};
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
            const auto read=[&](int tier,auto& out){
                gl.Uniform1i(u.detail,tier);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
            };
            read(0,flat);read(1,medium);read(2,high);
            unsigned changed=0;int lo=255,hi=0;
            for(unsigned y=8;y<56;y++)for(unsigned x=8;x<56;x++){
                const auto i=(y*64+x)*4;
                if(std::abs(int(flat[i])-int(medium[i]))>3)++changed;
                lo=std::min(lo,int(medium[i]));hi=std::max(hi,int(medium[i]));
            }
            std::cout<<"Player material "<<int(material)<<" readback changed="<<changed<<"; center range="<<hi-lo<<"\n";
            pass=pass&&changed>300&&hi-lo>5&&((metalLighting&&material==Surface::ForgedSteel)?medium!=high:medium==high);
        }
        gl.Uniform1i(u.detail,0);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        return pass&&check();
    }
    // Real GLSL A/B at several metal/hide tints and normal incidences.
    // Compare the exact same actor shader specialization, material map
    // and camera with only the selected material feature compiled in/out.
    bool actorMaterialReflectionSmoke(bool detailOnly=false,bool hammeredOnly=false,bool leatherOnly=false){
        if(leatherOnly?!pebbledLeather:(!metalLighting||((detailOnly||hammeredOnly)&&!forgeGrain)||(hammeredOnly&&!hammeredForge)))return true;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        GLuint legacy{};
        bool valid=true;unsigned affected=0,controls=0,unexpected=0,saturated=0,viewVariation=0;
        using Image=std::array<unsigned char,96*96*4>;
        try{
            legacy=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,
                actorProgram?shaders::MaterialPass::Actors:shaders::MaterialPass::Unified,
                naturalMeadow,false,stoneWeathering,leatherOnly?metalLighting:detailOnly||hammeredOnly,leatherOnly?forgeGrain:hammeredOnly,leatherOnly?hammeredForge:false,leatherOnly?false:pebbledLeather,hillDetail));
            const auto oldU=actorLocations(legacy),liveU=actorOrUnified();
            const auto live=actorProgram?actorProgram:program;
            const auto loc=[&](const char* name){return gl.GetUniformLocation(legacy,name);};
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);
            gl.Uniform1i(loc("uCanopy"),5);gl.Uniform1i(loc("uMeadowDiffuse"),6);
            gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
            gl.Uniform1i(loc("uPhotoGround"),0);gl.Uniform1i(loc("uPhotoMeadow"),0);
            struct Camera{CullPoint eye{0,2,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};
            Camera cam;
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE0);
            const auto render=[&](GLuint p,const ActorUniforms& u,int tier){
                gl.UseProgram(p);setActorView(u,cam,tier,0,0,1.72f);
                gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gl.DrawArrays(GL_TRIANGLES,0,6);
                Image img{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,img.data());return img;
            };
            const auto mesh=[&](Surface material,CullPoint normal,std::array<float,3> c){
                const float m=float(material),r=mapping(material).roughness;
                const auto v=[&](float x,float z,float u,float w){
                    return Vertex{x*cam.eye.y/2.f,0,z*cam.eye.y/2.f,normal.x,normal.y,normal.z,c[0],c[1],c[2],1,u,w,m,r};
                };
                const auto a=v(-2,-2,0,0),b=v(2,-2,1,0),c0=v(2,2,1,1),d=v(-2,2,0,1);
                upload(stream,{a,b,c0,a,c0,d},GL_STREAM_DRAW);
            };
            const auto compare=[&](const Image& legacyImage,const Image& liveImage,bool expect){
                unsigned diff=0,colored=0,clip=0;
                for(unsigned y=12;y<84;y++)for(unsigned x=12;x<84;x++){
                    const auto i=(y*96+x)*4;
                    unsigned delta=0;
                    for(unsigned k=0;k<3;k++)delta=std::max(delta,unsigned(std::abs(int(legacyImage[i+k])-int(liveImage[i+k]))));
                    diff+=delta>(expect?3u:1u);colored+=liveImage[i]+liveImage[i+1]+liveImage[i+2]>30;
                    clip+=liveImage[i]==255&&liveImage[i+1]==255&&liveImage[i+2]==255;
                }
                if(expect){affected+=diff;saturated+=clip;valid=valid&&diff>((detailOnly||hammeredOnly||leatherOnly)?80u:500u)&&colored>4000&&clip<500;}
                else{++controls;unexpected+=diff;valid=valid&&diff==0&&colored>4000;}
            };
            constexpr std::array<float,3> steel{.49f,.54f,.55f},bronze{.66f,.47f,.24f},
                darkHide{.39f,.25f,.15f},lightHide{.56f,.36f,.22f};
            const Surface subject=leatherOnly?Surface::TannedLeather:Surface::ForgedSteel;
            const std::array<CullPoint,3> normals=(detailOnly||hammeredOnly||leatherOnly)?
                std::array<CullPoint,3>{{{.60f,.80f,0},{.96f,.28f,0},{0,.80f,.60f}}}:
                std::array<CullPoint,3>{{{0,1,0},{.96f,.28f,0},{0,-1,0}}};
            for(const auto color:leatherOnly?std::array{darkHide,lightHide}:std::array{steel,bronze}){
                Image faceOn{};
                for(unsigned i=0;i<normals.size();i++){
                    mesh(subject,normals[i],color);
                    const auto a=render(legacy,oldU,2),b=render(live,liveU,2);
                    compare(a,b,true);
                    if(i==0)faceOn=b;
                    if(i==1){
                        for(std::size_t k=0;k<b.size();k+=4)
                            viewVariation+=std::abs(int(faceOn[k])-int(b[k]))>3;
                    }
                    for(int tier:{0,1})compare(render(legacy,oldU,tier),render(live,liveU,tier),false);
                }
            }
            if(detailOnly||hammeredOnly||leatherOnly){
                // Full-distance fade, and the two degenerate polar axes:
                // no relief contribution, even on the selected High material.
                for(const auto normal:{CullPoint{0,1,0},CullPoint{0,-1,0}}){
                    mesh(subject,normal,leatherOnly?darkHide:steel);
                    compare(render(legacy,oldU,2),render(live,liveU,2),false);
                }
                cam.eye.y=18;
                mesh(subject,{.6f,.8f,0},leatherOnly?darkHide:steel);
                compare(render(legacy,oldU,2),render(live,liveU,2),false);
                cam.eye.y=2;
            }
            for(const auto material:{Surface::WovenCloth,leatherOnly?Surface::ForgedSteel:Surface::TannedLeather,Surface::Steel,Surface::Skin,Surface::Fur}){
                mesh(material,{.6f,.8f,0},steel);
                for(int tier:{0,1,2})compare(render(legacy,oldU,tier),render(live,liveU,tier),false);
            }
        }catch(const std::exception& e){std::cerr<<"Actor material comparison failed: "<<e.what()<<"\n";valid=false;}
        gl.UseProgram(program);if(legacy)gl.DeleteProgram(legacy);
        gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();
        std::cout<<(leatherOnly?"Pebbled tanned leather":hammeredOnly?"Isotropic hammered forge":detailOnly?"Forged micro-normal detail":"Microfacet forged metal")<<": affected="<<affected<<"; controls="<<controls
            <<"; unexpected="<<unexpected<<"; white clipped="<<saturated<<"; incidence changed="<<viewVariation<<"; clean="<<clean<<"\n";
        return valid&&viewVariation>1000&&clean;
    }
    // Compare the new tagged skin with the original Skin material on
    // the same shader, so even future material/lighting changes have an
    // actual numerical isolation check. Legacy Skin also covers ivory.
    bool humanSkinSmoke(){
        begin(64,64);cacheValid=false;
        if(!shadowTarget(512))return false;
        const auto quad=[](float y,float half,CullPoint n,std::array<float,3> c,Surface m){
            const float r=mapping(m).roughness,id=float(m);
            const auto v=[&](float x,float z,float u,float w){
                return Vertex{x,y,z,n.x,n.y,n.z,c[0],c[1],c[2],1,u,w,id,r};
            };
            const auto a=v(-half,-half,0,0),b=v(half,-half,1,0),
                c0=v(half,half,1,1),d=v(-half,half,0,1);
            return std::vector<Vertex>{a,b,c0,a,c0,d};
        };
        const std::array<float,3> lightSkin{.72f,.54f,.40f};
        upload(stream,quad(2,1.2f,{0,1,0},lightSkin,Surface::Flat),GL_STREAM_DRAW);
        beginShadow();bindPosition(stream,3,sizeof(Vertex));gl.DrawArrays(GL_TRIANGLES,0,6);endShadow();
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(actorProgram?actorProgram:program);
        const auto u=actorOrUnified();
        struct Camera{CullPoint eye{0,8,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};
        const Camera cam;
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);gl.ActiveTexture(GL_TEXTURE0);
        using Image=std::array<unsigned char,64*64*4>;
        const auto read=[&](Surface m,CullPoint n,std::array<float,3> c,int tier,int shadow){
            upload(stream,quad(0,7,n,c,m),GL_STREAM_DRAW);
            setActorView(u,cam,tier,shadow,0,1.0f);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);
            Image img{};gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,img.data());return img;
        };
        bool pass=true;unsigned affected=0,controls=0,unexpected=0,clipped=0,shadowed=0;
        for(const auto tint:{lightSkin,std::array<float,3>{.49f,.34f,.24f},std::array<float,3>{.30f,.18f,.125f}})
            for(const auto n:{CullPoint{0,1,0},CullPoint{.8f,.6f,0},CullPoint{0,-1,0}})
                for(int tier:{0,1,2}){
                    const auto a=read(Surface::Skin,n,tint,tier,0),b=read(Surface::HumanSkin,n,tint,tier,0);
                    unsigned changed=0;
                    for(unsigned y=8;y<56;y++)for(unsigned x=8;x<56;x++){
                        const auto k=(y*64+x)*4;
                        unsigned delta=0;
                        for(unsigned c=0;c<3;c++)delta=std::max(delta,unsigned(std::abs(int(a[k+c])-int(b[k+c]))));
                        changed+=delta>(tier==2?2u:0u);
                        if(tier==2)clipped+=b[k]==255&&b[k+1]==255&&b[k+2]==255;
                    }
                    if(tier==2){pass=pass&&changed>300;affected+=changed;}
                    else{++controls;unexpected+=changed;pass=pass&&changed==0;}
                }
        // A real raised occluder, not a simulated shadow scalar. The
        // skin-specific lobe must still be substantially shadowed.
        const auto lit=read(Surface::HumanSkin,{0,1,0},lightSkin,2,0);
        const auto dark=read(Surface::HumanSkin,{0,1,0},lightSkin,2,2);
        const auto oldDark=read(Surface::Skin,{0,1,0},lightSkin,2,2);
        for(unsigned y=8;y<56;y++)for(unsigned x=8;x<56;x++){
            const auto k=(y*64+x)*4;
            if(int(lit[k])-int(dark[k])>20){
                ++shadowed;
                pass=pass&&int(dark[k])-int(oldDark[k])<28;
            }
        }
        gl.Uniform1i(u.detail,0);gl.Uniform1i(u.shadowQuality,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);cacheValid=false;
        const bool clean=check();
        std::cout<<"Human skin readback: affected="<<affected<<"; lower controls="<<controls
                 <<"; unexpected="<<unexpected<<"; white clipped="<<clipped<<"; shadowed="<<shadowed<<"; clean="<<clean<<"\n";
        return pass&&affected>4000&&shadowed>50&&clipped==0&&clean;
    }
    // Actual actor shader readback on mapped eye tints. Tag isolation
    // must preserve every lower tier and fully faded far surface, and
    // the visible direct glint must respect a real shadow-map occluder.
    bool humanEyeSmoke(){
        begin(96,96);cacheValid=false;
        if(!shadowTarget(512))return false;
        const auto quad=[](float y,float half,CullPoint n,std::array<float,3> c,Surface m){
            const float r=mapping(m).roughness,id=float(m);
            const auto v=[&](float x,float z,float u,float w){
                return Vertex{x,y,z,n.x,n.y,n.z,c[0],c[1],c[2],1,u,w,id,r};
            };
            const auto a=v(-half,-half,0,0),b=v(half,-half,1,0),
                c0=v(half,half,1,1),d=v(-half,half,0,1);
            return std::vector<Vertex>{a,b,c0,a,c0,d};
        };
        constexpr std::array<float,3> pupil{.082f,.071f,.059f},iris{.26f,.19f,.118f},
            sclera{.706f,.667f,.608f};
        upload(stream,quad(2,1.2f,{0,1,0},sclera,Surface::Flat),GL_STREAM_DRAW);
        beginShadow();bindPosition(stream,3,sizeof(Vertex));gl.DrawArrays(GL_TRIANGLES,0,6);endShadow();
        if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(actorProgram?actorProgram:program);
        const auto u=actorOrUnified();
        struct Camera{CullPoint eye{0,2,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};
        Camera cam;
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);gl.ActiveTexture(GL_TEXTURE0);
        using Image=std::array<unsigned char,96*96*4>;
        const auto read=[&](Surface m,CullPoint n,std::array<float,3> c,int tier,int shadow){
            upload(stream,quad(0,cam.eye.y,n,c,m),GL_STREAM_DRAW);
            setActorView(u,cam,tier,shadow,0,1.0f);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);
            Image img{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,img.data());return img;
        };
        bool pass=true;unsigned nearChanged=0,controls=0,unexpected=0,clipped=0,shadowed=0;
        const auto compare=[&](const Image& a,const Image& b,bool expect){
            unsigned changed=0;
            for(unsigned y=12;y<84;y++)for(unsigned x=12;x<84;x++){
                const auto k=(y*96+x)*4;
                unsigned delta=0;
                for(unsigned c=0;c<3;c++)delta=std::max(delta,unsigned(std::abs(int(a[k+c])-int(b[k+c]))));
                changed+=delta>(expect?2u:0u);
                if(expect)clipped+=b[k]==255&&b[k+1]==255&&b[k+2]==255;
            }
            if(expect){nearChanged+=changed;pass=pass&&changed>300;}
            else{++controls;unexpected+=changed;pass=pass&&changed==0;}
        };
        for(const auto tint:{pupil,iris,sclera}){
            for(const auto normal:{CullPoint{0,1,0},CullPoint{-.24f,.96f,-.13f},CullPoint{.35f,.92f,.15f}}){
                for(int tier:{0,1,2})compare(read(Surface::Skin,normal,tint,tier,0),
                    read(Surface::HumanEye,normal,tint,tier,0),tier==2);
                cam.eye.y=12;
                compare(read(Surface::Skin,normal,tint,2,0),read(Surface::HumanEye,normal,tint,2,0),false);
                cam.eye.y=2;
            }
        }
        // Back-facing dark pupil gets no environment sheen.
        compare(read(Surface::Skin,{0,-1,0},pupil,2,0),read(Surface::HumanEye,{0,-1,0},pupil,2,0),false);
        const auto lit=read(Surface::HumanEye,{0,1,0},sclera,2,0);
        const auto dark=read(Surface::HumanEye,{0,1,0},sclera,2,2);
        const auto oldDark=read(Surface::Skin,{0,1,0},sclera,2,2);
        for(unsigned y=12;y<84;y++)for(unsigned x=12;x<84;x++){
            const auto k=(y*96+x)*4;
            if(int(lit[k])-int(dark[k])>20){
                ++shadowed;pass=pass&&int(dark[k])-int(oldDark[k])<30;
            }
        }
        gl.Uniform1i(u.detail,0);gl.Uniform1i(u.shadowQuality,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);cacheValid=false;
        const bool clean=check();
        std::cout<<"Human eye readback: affected="<<nearChanged<<"; controls="<<controls
            <<"; unexpected="<<unexpected<<"; white clipped="<<clipped<<"; shadowed="<<shadowed<<"; clean="<<clean<<"\n";
        return pass&&nearChanged>10000&&shadowed>50&&clipped==0&&clean;
    }
    bool terrainSpecializationSmoke(){
        if(!terrainProgram)return true;
        begin(64,64);cacheValid=false;
        if(!shadowTarget(512))return false;
        const Vertex a{-1.2f,2,-1.2f,0,1,0,.7f,.7f,.7f,1},b{1.2f,2,-1.2f,0,1,0,.7f,.7f,.7f,1},
            c{1.2f,2,1.2f,0,1,0,.7f,.7f,.7f,1},d{-1.2f,2,1.2f,0,1,0,.7f,.7f,.7f,1};
        upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
        beginShadow();bindPosition(stream,3,sizeof(Vertex));gl.DrawArrays(GL_TRIANGLES,0,6);endShadow();
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        const ActorUniforms worldU{eye,right,up,forward,projection,detail,shadowQuality,shadowTexel,atmosphereEnabled};
        struct Camera{CullPoint eye{0,8,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};
        struct Case{int tier,photo,meadow;float height,x;CullPoint normal;};
        const std::array<Case,16> cases{{
            {0,0,0,8,0,{0,1,0}},{1,0,0,8,0,{0,1,0}},{2,0,0,8,0,{0,1,0}},
            {1,1,1,8,4,{0,1,0}},{2,2,2,8,4,{0,1,0}},{2,2,2,25,0,{.16f,.95f,.18f}},
            {2,2,2,42,0,{0,1,0}},{2,2,0,8,0,{0,1,0}},
            {2,0,2,8,0,{.6f,.8f,0}},{2,2,2,8,0,{.8f,.6f,0}},
            {2,2,2,5,8,{.987f,.16f,0}},{2,2,2,5,-8,{-.987f,.16f,0}},
            {2,2,2,12,9,{0,.151f,.988f}},{2,2,2,12,-9,{0,.151f,-.988f}},
            {2,2,2,18,4,{-.81f,.38f,.44f}},{2,2,2,7,4,{.00001f,1.f,-.00002f}}
        }};
        std::array<GLuint,2> coverageTest{};
        const bool reject=terrainCoverageEnabled>=0;
        std::optional<shadow_restore::Rect> dynamicRect;
        unsigned coverageDiff=0,coverageChecks=0,negativeChanged=0;
        if(reject){
            std::vector<shadow_coverage::Position> positions;
            packPositions(positions,std::vector<Vertex>{a,b,c,a,c,d});
            const auto occupied=shadow_coverage::make(positions),empty=shadow_coverage::make({});
            dynamicRect=shadow_restore::project(positions,512);
            if(!occupied||!empty||!dynamicRect)return false;
            gl.GenTextures(2,coverageTest.data());
            for(unsigned i=0;i<2;i++){
                gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,coverageTest[i]);
                gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,shadow_coverage::size,shadow_coverage::size,0,GL_RGBA,GL_UNSIGNED_BYTE,
                    i?empty->data():occupied->data());
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
                gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            }
            gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);gl.ActiveTexture(GL_TEXTURE0);
        }
        unsigned maxDiff=0,changed=0,large=0,tests=0,grassPeak=0,grassCases=0,grassChanged=0;
        std::size_t compared=0;
        using Image=std::array<unsigned char,64*64*4>;
        for(const auto& t:cases)for(const auto surface:{Surface::Grass,Surface::Earth})for(int shadow:{0,2}){
            const auto photo=photoReady?t.photo:0,meadow=meadowReady?t.meadow:0;
            const Camera cam{{t.x,t.height,0}};
            const auto v=[&](float x,float z){
                const auto m=mapping(surface);
                return Vertex{x,0,z,t.normal.x,t.normal.y,t.normal.z,.42f,.55f,.34f,1,
                    x*m.repeats,z*m.repeats,float(surface),m.roughness};
            };
            const float half=t.height*.9f;
            const auto a0=v(t.x-half,-half),b0=v(t.x+half,-half),c0=v(t.x+half,half),d0=v(t.x-half,half);
            upload(stream,{a0,b0,c0,a0,c0,d0},GL_STREAM_DRAW);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,meadow==2?meadowTextures[1]:reliefTextures[0]);
            gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,meadow?meadowTextures[0]:cloudTexture);
            gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
            gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,photo?photoTextures[1]:0);
            const auto read=[&](GLuint p,const ActorUniforms& u,GLint ph,GLint me){
                gl.UseProgram(p);setActorView(u,cam,t.tier,shadow,2,1.72f);
                gl.Uniform1i(ph,photo);gl.Uniform1i(me,meadow);
                gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gl.DrawArrays(GL_TRIANGLES,0,6);
                Image img{};gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,img.data());return img;
            };
            const auto base=read(program,worldU,photoMode,meadowMode),special=read(terrainProgram,terrainU,terrainPhoto,terrainMeadow);
            for(std::size_t k=0;k<base.size();k++){
                const unsigned delta=unsigned(std::abs(int(base[k])-int(special[k])));
                maxDiff=std::max(maxDiff,delta);changed+=delta!=0;large+=delta>1;
            }
            if(grassTerrainProgram&&surface==Surface::Grass){
                const auto grass=read(grassTerrainProgram,grassTerrainU,grassTerrainPhoto,grassTerrainMeadow);
                ++grassCases;
                for(unsigned k=0;k<special.size();++k){
                    const unsigned d=unsigned(std::abs(int(grass[k])-int(special[k])));
                    grassPeak=std::max(grassPeak,d);grassChanged+=d!=0;
                }
            }
            if(reject&&shadow==2){
                gl.UseProgram(terrainProgram);gl.Uniform1i(terrainCoverageEnabled,1);
                gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,coverageTest[0]);gl.ActiveTexture(GL_TEXTURE0);
                gl.Uniform4f(terrainDynamicCoverage,1.f,1.f,0.f,0.f);
                const auto fixed=read(terrainProgram,terrainU,terrainPhoto,terrainMeadow);
                gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,coverageTest[1]);gl.ActiveTexture(GL_TEXTURE0);
                constexpr float inv=1.f/512.f;
                gl.Uniform4f(terrainDynamicCoverage,dynamicRect->x0*inv,dynamicRect->y0*inv,dynamicRect->x1*inv,dynamicRect->y1*inv);
                const auto moving=read(terrainProgram,terrainU,terrainPhoto,terrainMeadow);
                gl.Uniform4f(terrainDynamicCoverage,1.f,1.f,0.f,0.f);
                const auto negative=read(terrainProgram,terrainU,terrainPhoto,terrainMeadow);
                for(unsigned k=0;k<special.size();k++){
                    coverageDiff+=fixed[k]!=special[k]||moving[k]!=special[k];
                    negativeChanged+=negative[k]!=special[k];
                }
                coverageChecks+=2;
                gl.Uniform1i(terrainCoverageEnabled,0);
                gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);gl.ActiveTexture(GL_TEXTURE0);
            }
            compared+=base.size();++tests;
        }
        if(reject)gl.DeleteTextures(2,coverageTest.data());
        gl.UseProgram(program);gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);
        gl.Uniform1i(atmosphereEnabled,0);gl.Uniform1i(photoMode,0);gl.Uniform1i(meadowMode,0);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);cacheValid=false;
        const bool clean=check();
        std::cout<<"Terrain specialized readback: "<<tests<<" cases, max/changed/>1="
                 <<maxDiff<<"/"<<changed<<"/"<<large<<" of "<<compared<<" channels; clean="<<clean<<"\n";
        if(reject)std::cout<<"Terrain shadow rejection: "<<coverageChecks<<" exact static/dynamic comparisons, mismatched channels="
            <<coverageDiff<<"; deliberate empty-negative changed="<<negativeChanged<<"\n";
        if(grassTerrainProgram)std::cout<<"Grass terrain lane: "<<grassCases<<" GPU draw pairs; max channel="<<grassPeak
            <<"; changed channels="<<grassChanged<<"\n";
        return tests==64&&large==0&&(!grassTerrainProgram||(grassCases==32&&grassPeak<=1))&&
            (!reject||(coverageChecks==64&&coverageDiff==0&&negativeChanged>300))&&clean;
    }
    // Vertex alpha on scenic Grass is a baked ambient sky factor, not
    // transparency. Actual shader readback distinguishes its effect
    // from direct light and verifies other materials/tiers are isolated.
    bool terrainSkySmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,64*64*4>;
        const ActorUniforms worldU{eye,right,up,forward,projection,detail,shadowQuality,shadowTexel,atmosphereEnabled};
        struct Camera{CullPoint eye{0,8,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};
        const Camera cam;
        const auto render=[&](GLuint p,const ActorUniforms& u,GLint ph,GLint me,Surface surface,int tier,float sky,bool lit){
            gl.UseProgram(p);setActorView(u,cam,tier,0,0,1.f);gl.Uniform1i(ph,0);gl.Uniform1i(me,0);
            const auto n=lit?flora::Point{0,1,0}:flora::unit({.80f,.03f,.60f});
            const auto v=[&](float x,float z){
                const auto m=mapping(surface);
                return Vertex{x,0,z,n.x,n.y,n.z,.36f,.50f,.29f,sky,
                    x*m.repeats,z*m.repeats,float(surface),m.roughness};
            };
            const auto a=v(-8,-8),b=v(8,-8),c=v(8,8),d=v(-8,8);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);gl.ActiveTexture(GL_TEXTURE0);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            Image img{};gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,img.data());return img;
        };
        unsigned changed=0,unexpected=0,controls=0,terrainMax=0;
        std::array<double,2> relative{};
        for(unsigned facing=0;facing<2;facing++){
            const bool lit=facing==1;
            const auto a=render(program,worldU,photoMode,meadowMode,Surface::Grass,2,1.f,lit);
            const auto b=render(program,worldU,photoMode,meadowMode,Surface::Grass,2,.6f,lit);
            double oldSum=0,deltaSum=0;
            for(unsigned i=0;i<a.size();i+=4){
                unsigned peak=0;
                for(unsigned c=0;c<3;c++){
                    const int delta=int(a[i+c])-int(b[i+c]);
                    unexpected+=delta<0;peak=std::max(peak,unsigned(std::max(0,delta)));
                    oldSum+=a[i+c];deltaSum+=delta;
                }
                unexpected+=a[i+3]!=255||b[i+3]!=255;changed+=peak>2;
            }
            relative[facing]=deltaSum/std::max(1.,oldSum);
            if(terrainProgram){
                const auto narrow=render(terrainProgram,terrainU,terrainPhoto,terrainMeadow,Surface::Grass,2,.6f,lit);
                for(unsigned k=0;k<narrow.size();k++)
                    terrainMax=std::max(terrainMax,unsigned(std::abs(int(narrow[k])-int(b[k]))));
            }
            for(int tier:{0,1,2})for(auto surface:{Surface::Grass,Surface::Earth,Surface::Masonry}){
                if(tier==2&&surface==Surface::Grass)continue;
                const auto before=render(program,worldU,photoMode,meadowMode,surface,tier,1.f,lit);
                const auto after=render(program,worldU,photoMode,meadowMode,surface,tier,.6f,lit);
                unexpected+=before!=after;++controls;
            }
        }
        gl.UseProgram(program);gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);
        gl.Uniform1i(atmosphereEnabled,0);gl.Uniform1i(photoMode,0);gl.Uniform1i(meadowMode,0);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();
        std::cout<<"Terrain sky visibility changed="<<changed<<"; unexpected="<<unexpected<<"; exact controls="<<controls
            <<"; shadowed/lit relative RGB loss="<<relative[0]<<"/"<<relative[1]<<"; terrain max difference="<<terrainMax<<"; clean="<<clean<<"\n";
        return changed>7000&&unexpected==0&&relative[0]>relative[1]+.04&&relative[1]>.025&&terrainMax<=1&&clean;
    }
    // The palette changes the existing light coefficients only. Compare
    // both actual unified shaders with identical geometry, textures,
    // normals, and atmosphere; separate lit and unlit neutral controls.
    bool daylightContrastSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        GLuint programs[2]{};ActorUniforms uniforms[2]{};
        for(unsigned i=0;i<2;i++){
            programs[i]=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Unified,
                naturalMeadow,false,stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail,false,false,scenicMineral,true,i!=0));
            uniforms[i]=actorLocations(programs[i]);
            const auto loc=[&](const char* n){return gl.GetUniformLocation(programs[i],n);};
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);
            gl.Uniform1i(loc("uCanopy"),5);gl.Uniform1i(loc("uPhotoDiffuse"),7);
            gl.Uniform1i(loc("uPhotoDetail"),0);gl.Uniform1i(loc("uMeadowDiffuse"),6);
            gl.Uniform1i(loc("uPhotoGround"),0);gl.Uniform1i(loc("uPhotoMeadow"),0);
        }
        gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);
        gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);gl.ActiveTexture(GL_TEXTURE0);
        struct TestCamera{CullPoint eye{0,3,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};
        const TestCamera cam;
        using Image=std::array<unsigned char,64*64*4>;
        unsigned mask=0,changed=0,pairs=0;std::array<std::array<int,3>,2> lit{},dark{};
        for(auto surface:{Surface::Flat,Surface::Grass,Surface::Earth,Surface::Masonry,Surface::Bark,
            Surface::Canopy,Surface::Skin,Surface::ForgedSteel})for(int tier:{0,2})for(float side:{-1.f,1.f})for(int haze:{0,2}){
            const auto m=float(surface),r=mapping(surface).roughness;
            const Vertex a{-2,0,-2,0,side,0,.6f,.6f,.6f,1,0,0,m,r},
                b{2,0,-2,0,side,0,.6f,.6f,.6f,1,1,0,m,r},
                c{2,0,2,0,side,0,.6f,.6f,.6f,1,1,1,m,r},
                d{-2,0,2,0,side,0,.6f,.6f,.6f,1,0,1,m,r};
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
            const auto read=[&](unsigned variant){
                gl.UseProgram(programs[variant]);setActorView(uniforms[variant],cam,tier,0,haze,1.72f);
                gl.ClearColor(0,0,0,0);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                gl.DrawArrays(GL_TRIANGLES,0,6);
                Image out{};gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,out.data());return out;
            };
            const auto old=read(0),contrast=read(1);++pairs;
            for(std::size_t k=0;k<old.size();k+=4){
                mask+=old[k+3]!=contrast[k+3];
                changed+=std::abs(int(old[k])-int(contrast[k]))>3||std::abs(int(old[k+1])-int(contrast[k+1]))>3||
                    std::abs(int(old[k+2])-int(contrast[k+2]))>3;
            }
            if(surface==Surface::Flat&&tier==0&&haze==2){
                const auto px=(32*64+32)*4;
                auto& v=side>0?lit:dark;
                for(unsigned c0=0;c0<3;c0++){v[0][c0]=old[px+c0];v[1][c0]=contrast[px+c0];}
            }
        }
        gl.UseProgram(program);for(auto p:programs)gl.DeleteProgram(p);
        gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();
        const auto sum=[](const auto& rgb){return rgb[0]+rgb[1]+rgb[2];};
        const int litDelta=sum(lit[1])-sum(lit[0]),darkDelta=sum(dark[1])-sum(dark[0]);
        std::cout<<"Daylight palette: "<<pairs<<" actual draw pairs, "<<changed<<" changed pixels >3; mask="<<mask
            <<"; neutral lit RGB sum change="<<litDelta<<"; unlit="<<darkDelta<<"; clean="<<clean<<"\n";
        return pairs==64&&changed>20000&&mask==0&&std::abs(litDelta)<25&&darkDelta<-12&&clean;
    }
    bool materialSpecializationSmoke(){
        if(!actorProgram)return true; // intentional unified path
        GLuint reference{};
        bool valid=true;unsigned large=0,changed=0,maxDiff=0;
        std::size_t compared=0;
        try{
            reference=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Unified,naturalMeadow,false,stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail,false,false,scenicMineral));
            const auto ref=actorLocations(reference);
            const auto loc=[&](const char* n){return gl.GetUniformLocation(reference,n);};
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);
            gl.Uniform1i(loc("uCanopy"),5);gl.Uniform1i(loc("uPhotoDiffuse"),7);
            gl.Uniform1i(loc("uPhotoDetail"),0);gl.Uniform1i(loc("uMeadowDiffuse"),6);
            gl.Uniform1i(loc("uPhotoGround"),0);gl.Uniform1i(loc("uPhotoMeadow"),0);
            const ActorUniforms worldU{eye,right,up,forward,projection,detail,shadowQuality,shadowTexel,atmosphereEnabled};
            begin(64,64);cacheValid=false;
            if(!shadowTarget(512))throw std::runtime_error("No comparison shadow target");
            const Vertex qa{-1.2f,2,-1.2f,0,1,0,.7f,.7f,.7f,1},qb{1.2f,2,-1.2f,0,1,0,.7f,.7f,.7f,1},
                qc{1.2f,2,1.2f,0,1,0,.7f,.7f,.7f,1},qd{-1.2f,2,1.2f,0,1,0,.7f,.7f,.7f,1};
            upload(stream,{qa,qb,qc,qa,qc,qd},GL_STREAM_DRAW);
            beginShadow();bindPosition(stream,3,sizeof(Vertex));gl.DrawArrays(GL_TRIANGLES,0,6);endShadow();
            if(!scaledTarget(64,64))throw std::runtime_error("No comparison framebuffer");
            gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
            gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
            gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);
            gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);gl.ActiveTexture(GL_TEXTURE0);
            struct TestCamera{CullPoint eye{0,8,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};
            const TestCamera cam;
            for(const auto surface:{Surface::Flat,Surface::Grass,Surface::Earth,Surface::Masonry,Surface::Bark,
                Surface::Foliage,Surface::Cloth,Surface::Leather,Surface::Steel,Surface::Skin,Surface::Canopy,
                Surface::GrassBlade,Surface::Rock,Surface::Fur,Surface::CutStone,Surface::WovenCloth,Surface::ForgedSteel,Surface::TannedLeather,Surface::HumanSkin,Surface::HumanEye}){
                const auto m=float(surface),r=mapping(surface).roughness;
                const bool actor=(surface>=Surface::Cloth&&surface<=Surface::Skin)||surface==Surface::Fur||surface>=Surface::WovenCloth;
                const Vertex a{-7,0,-7,0,1,0,.62f,.57f,.51f,1,0,0,m,r},b{7,0,-7,0,1,0,.62f,.57f,.51f,1,2,0,m,r},
                    c{7,0,7,0,1,0,.62f,.57f,.51f,1,2,2,m,r},d{-7,0,7,0,1,0,.62f,.57f,.51f,1,0,2,m,r};
                upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
                std::array<unsigned char,64*64*4> baseline{},specialized{};
                for(int tier=0;tier<3;tier++)for(int shadow:{0,2})for(int haze:{0,1,2}){
                    const auto read=[&](GLuint p,const ActorUniforms& u,auto& out){
                        gl.UseProgram(p);setActorView(u,cam,tier,shadow,haze,1.72f);
                        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gl.DrawArrays(GL_TRIANGLES,0,6);
                        gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
                    };
                    read(reference,ref,baseline);read(actor?actorProgram:program,actor?actorU:worldU,specialized);
                    for(std::size_t i=0;i<baseline.size();i++){
                        const unsigned diff=unsigned(std::abs(int(baseline[i])-int(specialized[i])));
                        maxDiff=std::max(maxDiff,diff);changed+=diff>0;large+=diff>2;
                    }
                    compared+=baseline.size();
                }
            }
        }catch(const std::exception& e){std::cerr<<"Material specialization comparison failed: "<<e.what()<<"\n";valid=false;}
        gl.UseProgram(program);if(reference)gl.DeleteProgram(reference);
        gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);cacheValid=false;
        std::cout<<"Specialized material comparison max/changed/>2="<<maxDiff<<"/"<<changed<<"/"<<large
                 <<" of "<<compared<<" channels\n";
        return valid&&compared>0&&large==0&&check();
    }
    bool photoGroundSmoke(){
        if(!photoReady)return false;
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(shadowQuality,0);gl.Uniform1i(detail,2);
        gl.Uniform3f(eye,0,2,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,0,1);
        gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,photoTextures[1]);
        std::array<unsigned char,64*64*4> images[3]{};
        bool valid=true;
        for(const Surface surface:{Surface::Earth,Surface::Grass}){
            const float m=float(surface);
            const Vertex a{-2,0,-2,0,1,0,.7f,.7f,.7f,1,0,0,m,.93f},b{2,0,-2,0,1,0,.7f,.7f,.7f,1,1,0,m,.93f},
                c{2,0,2,0,1,0,.7f,.7f,.7f,1,1,1,m,.93f},d{-2,0,2,0,1,0,.7f,.7f,.7f,1,0,1,m,.93f};
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
            for(int tier=0;tier<3;tier++){
                gl.Uniform1i(photoMode,tier);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,images[tier].data());
            }
            unsigned albedoChanged=0,detailChanged=0;
            for(std::size_t i=0;i<images[0].size();i+=4){
                if(std::abs(int(images[0][i])-int(images[1][i]))>5)++albedoChanged;
                if(std::abs(int(images[1][i])-int(images[2][i]))>3)++detailChanged;
            }
            valid=valid&&(surface==Surface::Earth?albedoChanged>500&&detailChanged>100:images[0]==images[1]&&images[1]==images[2]);
        }
        gl.Uniform1i(photoMode,0);gl.Uniform1i(detail,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.BindTexture(GL_TEXTURE_2D,0);
        return valid&&check();
    }
    // The two world programs must interpret the same tagged Earth
    // vertex identically. Compare colored packed gravel with the legacy
    // alpha, tagged neutral edges, other materials and lower presets.
    bool roadWearSmoke(){
        if(!photoReady)return false;
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,64*64*4>;
        const ActorUniforms worldU{eye,right,up,forward,projection,detail,shadowQuality,shadowTexel,atmosphereEnabled};
        struct Camera{CullPoint eye{0,3,0},right{1,0,0},up{0,0,1},forward{0,-1,0};};const Camera cam;
        const auto render=[&](GLuint p,const ActorUniforms& u,GLint ph,GLint me,Surface surface,int tier,int photo,
                               flora::Rgb color,std::uint8_t tag){
            gl.UseProgram(p);setActorView(u,cam,tier,0,0,1.f);gl.Uniform1i(ph,photo);gl.Uniform1i(me,0);
            const auto v=[&](float x,float z){return Vertex{x,0,z,0,1,0,color[0]/255.f,color[1]/255.f,color[2]/255.f,tag/255.f,
                x*mapping(surface).repeats,z*mapping(surface).repeats,float(surface),mapping(surface).roughness};};
            const auto a=v(-4,-4),b=v(4,-4),c=v(4,4),d=v(-4,4);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
            gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoTextures[0]);
            gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,photoTextures[1]);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            Image out{};gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,out.data());return out;
        };
        const flora::Rgb neutral{160,142,105},worn{182,153,111};
        unsigned changed=0,alphaInvalid=0,controlMax=0,terrainMax=0,controls=0;
        const auto maxDelta=[](const Image& a,const Image& b){
            unsigned result=0;for(unsigned k=0;k<a.size();k++)
                result=std::max(result,unsigned(std::abs(int(a[k])-int(b[k]))));
            return result;
        };
        const auto draw=[&](Surface surface,int tier,int photo,flora::Rgb color,std::uint8_t tag){
            return render(program,worldU,photoMode,meadowMode,surface,tier,photo,color,tag);
        };
        const auto old=draw(Surface::Earth,2,2,worn,255),packed=draw(Surface::Earth,2,2,worn,104);
        const auto base=draw(Surface::Earth,2,2,neutral,255),edge=draw(Surface::Earth,2,2,neutral,216);
        controlMax=std::max(controlMax,maxDelta(base,edge));++controls;
        for(unsigned k=0;k<old.size();k+=4){
            unsigned delta=0;for(unsigned c=0;c<3;c++)delta+=unsigned(std::abs(int(old[k+c])-int(packed[k+c])));
            changed+=delta>6;alphaInvalid+=old[k+3]!=255||packed[k+3]!=255;
        }
        // Grass alpha has a different High sky-occlusion purpose, so
        // compare it only at lower tiers. Earth without the photo and
        // unrelated masonry/shader tiers are exact controls.
        for(const auto surface:{Surface::Earth,Surface::Grass,Surface::Masonry})for(int tier:{0,1,2})for(int photo:{0,1,2}){
            if((surface==Surface::Earth&&tier==2&&photo>0)||(surface==Surface::Grass&&tier==2))continue;
            controlMax=std::max(controlMax,maxDelta(draw(surface,tier,photo,worn,255),
                draw(surface,tier,photo,worn,104)));++controls;
        }
        if(terrainProgram)for(int photo:{1,2})for(auto tag:{std::uint8_t(104),std::uint8_t(216),std::uint8_t(255)}){
            const auto full=draw(Surface::Earth,2,photo,worn,tag);
            const auto narrow=render(terrainProgram,terrainU,terrainPhoto,terrainMeadow,Surface::Earth,2,photo,worn,tag);
            terrainMax=std::max(terrainMax,maxDelta(full,narrow));
        }
        gl.UseProgram(program);gl.Uniform1i(detail,0);gl.Uniform1i(photoMode,0);gl.Uniform1i(meadowMode,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.BindTexture(GL_TEXTURE_2D,0);
        const bool clean=check();
        std::cout<<"Worn gravel readback: changed="<<changed<<"; alpha invalid="<<alphaInvalid<<"; controls="<<controls
            <<"; control max="<<controlMax<<"; terrain max="<<terrainMax<<"; clean="<<clean<<"\n";
        return changed>2500&&alphaInvalid==0&&controls==23&&controlMax<=1&&terrainMax<=1&&clean;
    }
    bool barkPhotoSmoke(){
        if(!barkReady)return false;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(barkProgram);gl.Uniform1i(barkU.shadowQuality,0);gl.Uniform1i(barkU.detail,2);
        gl.Uniform1i(barkMeadow,0);gl.Uniform1i(barkU.atmosphere,0);gl.Uniform2f(barkU.projection,1,1);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,barkTextures[0]);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,barkTextures[1]);
        using Image=std::array<unsigned char,96*96*4>;
        unsigned colorCount=0,reliefCount=0,controls=0;bool valid=true;
        for(unsigned plane=0;plane<3;plane++)for(float sign:{-1.f,1.f}){
            const CullPoint n=plane==0?CullPoint{0,sign,0}:plane==1?CullPoint{sign,0,0}:CullPoint{0,0,sign};
            const CullPoint U=plane==1?CullPoint{0,0,1}:CullPoint{1,0,0},V=plane==0?CullPoint{0,0,1}:CullPoint{0,1,0};
            const auto mesh=[&](float r,float chart,Surface material){
                const auto v=[&](float u,float w){
                    return Vertex{U.x*u+V.x*w,U.y*u+V.y*w,U.z*u+V.z*w,n.x,n.y,n.z,93.f/255,70.f/255,46.f/255,chart,u*.8f,w*.8f,float(material),.90f};
                };
                const auto a=v(-r,-r),b=v(r,-r),c=v(r,r),d=v(-r,r);
                return std::vector<Vertex>{a,b,c,a,c,d};
            };
            const auto render=[&](float distance,int tier,float chart,Surface material){
                gl.Uniform3f(barkU.eye,n.x*distance,n.y*distance,n.z*distance);
                gl.Uniform3f(barkU.right,U.x,U.y,U.z);gl.Uniform3f(barkU.up,V.x,V.y,V.z);
                gl.Uniform3f(barkU.forward,-n.x,-n.y,-n.z);gl.Uniform1i(barkTier,tier);
                gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                upload(stream,mesh(distance*1.25f,chart,material),GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
                Image image{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
            };
            const float chart=float(64*(plane+1))/255.f;
            const auto old=render(3,0,chart,Surface::Bark),photo=render(3,1,chart,Surface::Bark),relief=render(3,2,chart,Surface::Bark);
            unsigned changed=0,detailChanged=0;
            for(std::size_t i=0;i<old.size();i+=4){
                changed+=std::abs(int(old[i])-int(photo[i]))>5;
                detailChanged+=std::abs(int(photo[i])-int(relief[i]))>2;
            }
            valid=valid&&changed>300&&detailChanged>100;colorCount+=changed;reliefCount+=detailChanged;
            valid=valid&&render(32,0,chart,Surface::Bark)==render(32,2,chart,Surface::Bark);
            valid=valid&&render(3,0,1,Surface::Bark)==render(3,2,1,Surface::Bark);
            valid=valid&&render(3,0,chart,Surface::GrassBlade)==render(3,2,chart,Surface::GrassBlade);
            controls+=3;
        }
        gl.Uniform1i(barkTier,0);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);restoreBarkBindings();
        const bool clean=check();
        std::cout<<"Bark photo six-direction color/relief="<<colorCount<<"/"<<reliefCount<<"; controls="<<controls<<"; clean="<<clean<<"\n";
        return valid&&clean;
    }
    // Compare the actual two material programs with weathering compiled
    // in/out. Close ground-level stone must change, while lower presets,
    // upper dry stone, distant stone and other materials must remain dry.
    bool stoneWeatherSmoke(){
        if(!stoneWeathering)return true;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        GLuint dryWorld{},dryPhoto{};
        bool valid=true;unsigned affected=0,unaffected=0,unexpected=0;
        using Image=std::array<unsigned char,96*96*4>;
        try{
            dryWorld=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,
                actorProgram?shaders::MaterialPass::Environment:shaders::MaterialPass::Unified,naturalMeadow,false,false,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail));
            if(stoneReady)dryPhoto=link(shaders::worldVertex(),shaders::stoneFragment());
            const auto read=[&](GLuint p,bool photo,int tier,float height,float distance){
                gl.UseProgram(p);
                const auto loc=[&](const char* n){return gl.GetUniformLocation(p,n);};
                gl.Uniform1i(loc("uMaterials"),1);gl.Uniform1i(loc("uShadowMap"),2);
                gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);
                gl.Uniform1i(loc("uCanopy"),5);gl.Uniform1i(loc("uMeadowDiffuse"),6);
                gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
                gl.Uniform1i(loc("uStoneColor"),7);gl.Uniform1i(loc("uStoneDetail"),0);
                gl.Uniform1i(loc("uPhotoGround"),0);gl.Uniform1i(loc("uPhotoMeadow"),0);
                gl.Uniform1i(loc("uShadowQuality"),0);gl.Uniform1i(loc("uAtmosphere"),0);
                gl.Uniform1i(loc(photo?"uStoneTier":"uDetail"),tier);
                gl.Uniform3f(loc("uEye"),0,height,-distance);
                gl.Uniform3f(loc("uRight"),1,0,0);gl.Uniform3f(loc("uUp"),0,1,0);
                gl.Uniform3f(loc("uForward"),0,0,1);gl.Uniform2f(loc("uProjection"),distance*.51f,distance*.80f);
                gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
                gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
                gl.ActiveTexture(GL_TEXTURE4);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[1]);
                gl.ActiveTexture(GL_TEXTURE5);gl.BindTexture(GL_TEXTURE_2D,canopyTexture);
                gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photo?stoneTextures[0]:0);
                gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,photo?stoneTextures[1]:0);
                gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                gl.DrawArrays(GL_TRIANGLES,0,6);
                Image image{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
            };
            const auto sample=[&](Surface material,bool photo,int tier,float height,float distance,bool expect){
                const float m=float(material),r=mapping(material).roughness;
                const auto v=[&](float x,float y){return Vertex{x,y,0,0,0,-1,.60f,.60f,.557f,1,x,y,m,r};};
                const auto a=v(-2,height-1.3f),b=v(2,height-1.3f),c=v(2,height+1.3f),d=v(-2,height+1.3f);
                upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
                const auto dry=read(photo?dryPhoto:dryWorld,photo,tier,height,distance);
                const auto wet=read(photo?stoneProgram:program,photo,tier,height,distance);
                unsigned changed=0,colored=0;
                for(std::size_t i=0;i<dry.size();i+=4){
                    unsigned delta=0;
                    for(unsigned k=0;k<3;k++)delta=std::max(delta,unsigned(std::abs(int(dry[i+k])-int(wet[i+k]))));
                    colored+=dry[i]+dry[i+1]+dry[i+2]>30;
                    changed+=delta>(expect?3u:1u);
                }
                if(expect){affected+=changed;valid=valid&&changed>500;}
                else{++unaffected;unexpected+=changed;valid=valid&&changed==0;}
                valid=valid&&colored>4000;
            };
            for(bool photo:{false,true}){
                if(photo&&!stoneReady)continue;
                for(Surface material:{Surface::Masonry,Surface::CutStone}){
                    if(photo&&material==Surface::CutStone)continue;
                    sample(material,photo,2,.75f,4.f,true);
                    sample(material,photo,1,.75f,4.f,false);
                    if(!photo)sample(material,photo,0,.75f,4.f,false);
                    sample(material,photo,2,5.5f,4.f,false);
                    sample(material,photo,2,.75f,52.f,false);
                }
            }
            sample(Surface::Rock,false,2,.75f,4.f,false);
            sample(Surface::Grass,false,2,.75f,4.f,false);
        }catch(const std::exception& e){std::cerr<<"Stone weather readback failed: "<<e.what()<<"\n";valid=false;}
        gl.UseProgram(program);if(dryWorld)gl.DeleteProgram(dryWorld);if(dryPhoto)gl.DeleteProgram(dryPhoto);
        gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoReady?photoTextures[0]:0);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        std::cout<<"Stone weather near changed="<<affected<<"; dry cases="<<unaffected
            <<"; unexpected dry changes="<<unexpected<<"\n";
        return valid&&check();
    }
    bool stoneFacingSmoke(){
        if(!stoneReady)return false;
        begin(96,96);if(!scaledTarget(96,96))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        struct Camera{CullPoint eye,right,up,forward;};
        bool valid=true;
        const std::vector<DrawSpan> spans{{0,6}};
        unsigned changedTotal=0;
        for(unsigned axis=0;axis<2;axis++)for(float sign:{-1.f,1.f}){
            const CullPoint n=axis?CullPoint{sign,0,0}:CullPoint{0,0,sign};
            const Camera cam{scale(n,3),axis?CullPoint{0,0,sign}:CullPoint{-sign,0,0},{0,1,0},scale(n,-1)};
            const auto vertex=[&](float u,float y){
                return Vertex{axis?0.f:u,y,axis?u:0.f,n.x,n.y,n.z,.6f,.6f,.557f,1,u,y,float(Surface::Masonry),.82f};
            };
            const auto a=vertex(-2,-2),b=vertex(2,-2),c=vertex(2,2),d=vertex(-2,2);
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
            std::array<unsigned char,96*96*4> images[2]{};
            for(unsigned i=0;i<2;i++){
                gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                drawStone(cam,spans,int(i+1),false,false);
                gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,images[i].data());
            }
            unsigned changed=0;int lo=255,hi=0;
            for(std::size_t i=0;i<images[0].size();i+=4){
                if(std::abs(int(images[0][i])-int(images[1][i]))>2)++changed;
                lo=std::min(lo,int(images[0][i]));hi=std::max(hi,int(images[0][i]));
            }
            valid=valid&&changed>100&&hi-lo>20;changedTotal+=changed;
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.UseProgram(program);
        const bool clean=check();
        std::cout<<"Stone wall four-axis detail changed pixels "<<changedTotal<<"; clean="<<clean<<"\n";
        return valid&&clean;
    }
    bool meadowSmoke(){
        if(!meadowReady)return false;
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(shadowQuality,0);gl.Uniform1i(detail,2);gl.Uniform1i(photoMode,0);
        gl.Uniform3f(eye,0,2,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,0,1);
        gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,meadowTextures[0]);gl.ActiveTexture(GL_TEXTURE0);
        std::array<unsigned char,64*64*4> images[3]{};
        bool valid=true;
        for(const Surface surface:{Surface::Grass,Surface::Earth,Surface::Masonry}){
            const float m=float(surface);
            const Vertex a{-2,0,-2,0,1,0,.7f,.7f,.7f,1,0,0,m,.93f},b{2,0,-2,0,1,0,.7f,.7f,.7f,1,1,0,m,.93f},
                c{2,0,2,0,1,0,.7f,.7f,.7f,1,1,1,m,.93f},d{-2,0,2,0,1,0,.7f,.7f,.7f,1,0,1,m,.93f};
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
            for(int tier=0;tier<3;tier++){
                gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,tier==2?meadowTextures[1]:reliefTextures[0]);
                gl.ActiveTexture(GL_TEXTURE0);
                gl.Uniform1i(meadowMode,tier);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,images[tier].data());
            }
            unsigned albedoChanged=0,detailChanged=0,detailDelta=0;
            for(std::size_t i=0;i<images[0].size();i+=4){
                if(std::abs(int(images[0][i])-int(images[1][i]))>4)++albedoChanged;
                unsigned delta=0;
                for(unsigned c=0;c<3;c++)delta+=unsigned(std::abs(int(images[1][i+c])-int(images[2][i+c])));
                detailChanged+=delta>0;detailDelta+=delta;
            }
            const bool pass=surface==Surface::Grass?albedoChanged>500&&detailChanged>100&&detailDelta>200:
                images[0]==images[1]&&images[1]==images[2];
            if(!pass)std::cerr<<"Meadow readback material "<<int(surface)<<" changed "<<albedoChanged<<"/"<<detailChanged
                <<" pixels, detail RGB delta "<<detailDelta<<"\n";
            valid=valid&&pass;
        }
        gl.Uniform1i(meadowMode,0);gl.Uniform1i(detail,0);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        return valid&&check();
    }
    // Actual GLSL A/B at several distances including the fade boundaries,
    // plus a sloping quad where vDepth crosses the branch in one draw.
    // Alternate shader is constructed only for this diagnostic.
    bool meadowDistanceSmoke(){
        if(!meadowReady)return false;
        begin(96,96);if(!scaledTarget(96,96))return false;
        const GLuint alternate=link(shaders::worldVertex(),shaders::worldFragment(!fullMeadowSampling,shaders::MaterialPass::Unified,naturalMeadow,false,stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail,false,false,scenicMineral));
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,96*96*4>;
        const auto fixedQuad=[](float d,bool slope){
            const float extent=d*1.25f;
            const auto n=flora::unit({.25f,1.f,.17f});
            const float a=slope?20.f:0.f,b=slope?-20.f:0.f,m=float(Surface::Grass);
            const Vertex p{-extent,a,-extent,n.x,n.y,n.z,.41f,.59f,.28f,1,-extent,-extent,m,.93f},
                q{extent,a,-extent,n.x,n.y,n.z,.58f,.51f,.33f,1,extent,-extent,m,.93f},
                r{extent,b,extent,n.x,n.y,n.z,.30f,.45f,.22f,1,extent,extent,m,.93f},
                s{-extent,b,extent,n.x,n.y,n.z,.47f,.54f,.35f,1,-extent,extent,m,.93f};
            return std::vector<Vertex>{p,q,r,p,r,s};
        };
        const auto render=[&](GLuint p,float distance,int tier,bool slope,bool altered){
            gl.UseProgram(p);
            const auto loc=[&](const char* name){return gl.GetUniformLocation(p,name);};
            gl.Uniform1i(loc("uMaterials"),1);gl.Uniform1i(loc("uShadowMap"),2);
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);gl.Uniform1i(loc("uCanopy"),5);
            gl.Uniform1i(loc("uMeadowDiffuse"),6);gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
            gl.Uniform1i(loc("uShadowQuality"),0);gl.Uniform1i(loc("uPhotoGround"),0);
            gl.Uniform1i(loc("uDetail"),tier==2?2:1);gl.Uniform1i(loc("uAtmosphere"),1);gl.Uniform1i(loc("uPhotoMeadow"),tier);
            gl.Uniform3f(loc("uEye"),0,distance,0);gl.Uniform3f(loc("uRight"),1,0,0);
            gl.Uniform3f(loc("uUp"),0,0,1);gl.Uniform3f(loc("uForward"),0,-1,0);gl.Uniform2f(loc("uProjection"),1,1);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,altered?reliefTextures[0]:meadowTextures[1]);
            gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,altered?cloudTexture:meadowTextures[0]);
            gl.ActiveTexture(GL_TEXTURE0);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            upload(stream,fixedQuad(distance,slope),GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            Image image{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());return image;
        };
        unsigned maxDiff=0,changed=0,large=0,total=0;
        const auto compare=[&](float distance,int tier,bool slope){
            const auto a=render(program,distance,tier,slope,false),b=render(alternate,distance,tier,slope,false);
            for(std::size_t i=0;i<a.size();i++){
                const auto d=unsigned(std::abs(int(a[i])-int(b[i])));maxDiff=std::max(maxDiff,d);
                changed+=d>0;large+=d>2;++total;
            }
        };
        for(int tier:{1,2}){
            for(float distance:{8.f,14.f,25.f,35.9f,36.f,36.1f,60.f})compare(distance,tier,false);
            compare(32.f,tier,true);
        }
        // Even a deliberately different map cannot affect a far pixel,
        // while a close meadow sample must visibly depend on the maps.
        const auto near=render(program,8,2,false,false),nearAlter=render(program,8,2,false,true);
        const auto far=render(program,60,2,false,false),farAlter=render(program,60,2,false,true);
        unsigned nearChanged=0,farColored=0;
        for(std::size_t i=0;i<near.size();i+=4){
            nearChanged+=std::abs(int(near[i+1])-int(nearAlter[i+1]))>5;
            farColored+=far[i+1]>20;
        }
        gl.UseProgram(program);gl.DeleteProgram(alternate);
        gl.Uniform1i(meadowMode,0);gl.Uniform1i(detail,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();
        std::cout<<"Meadow distance test max/changed/>2="<<maxDiff<<"/"<<changed<<"/"<<large
            <<" of "<<total<<" channels; near changed="<<nearChanged<<"; far colored="<<farColored
            <<"; far independent="<<(far==farAlter)<<"; clean="<<clean<<"\n";
        return maxDiff<=2&&large==0&&nearChanged>100&&farColored>8000&&far==farAlter&&clean;
    }
    // Compare the single-lookup scenic detail against the exact legacy
    // shader; the same geometry, textures and camera are used in both.
    bool hillDetailSmoke(){
        if(!hillDetail||!meadowReady)return true;
        begin(96,96);if(!scaledTarget(96,96))return false;
        const GLuint legacy=link(shaders::worldVertex(),shaders::worldFragment(
            fullMeadowSampling,actorProgram?shaders::MaterialPass::Environment:shaders::MaterialPass::Unified,naturalMeadow,false,
            stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,false));
        const GLuint priorGrain=link(shaders::worldVertex(),shaders::worldFragment(
            fullMeadowSampling,actorProgram?shaders::MaterialPass::Environment:shaders::MaterialPass::Unified,naturalMeadow,false,
            stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,true,false,false,scenicMineral,false));
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,96*96*4>;
        const auto render=[&](GLuint p,float x,float z,int tier,int meadow,Surface surface,bool altered){
            gl.UseProgram(p);const auto loc=[&](const char* n){return gl.GetUniformLocation(p,n);};
            gl.Uniform1i(loc("uMaterials"),1);gl.Uniform1i(loc("uShadowMap"),2);
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);
            gl.Uniform1i(loc("uCanopy"),5);gl.Uniform1i(loc("uMeadowDiffuse"),6);
            gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
            gl.Uniform1i(loc("uPhotoGround"),0);gl.Uniform1i(loc("uShadowQuality"),0);
            gl.Uniform1i(loc("uAtmosphere"),0);gl.Uniform1i(loc("uDetail"),tier);
            gl.Uniform1i(loc("uPhotoMeadow"),meadow);
            gl.Uniform3f(loc("uEye"),x,48,z);gl.Uniform3f(loc("uRight"),1,0,0);
            gl.Uniform3f(loc("uUp"),0,0,1);gl.Uniform3f(loc("uForward"),0,-1,0);
            gl.Uniform2f(loc("uProjection"),6,6);
            const auto n=flora::unit({.17f,1.f,.27f});
            const auto v=[&](float dx,float dz){return Vertex{x+dx,0,z+dz,n.x,n.y,n.z,
                .42f,.56f,.30f,1,(x+dx)*.65f,(z+dz)*.65f,float(surface),.94f};};
            const auto a=v(-8,-8),b=v(8,-8),c=v(8,8),d=v(-8,8);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,altered?reliefTextures[0]:meadowTextures[1]);
            gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,altered?cloudTexture:meadowTextures[0]);
            gl.ActiveTexture(GL_TEXTURE0);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            upload(stream,std::vector<Vertex>{a,b,c,a,c,d},GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            Image result{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,result.data());return result;
        };
        unsigned changed=0,grainChanged=0,controls=0,invalid=0,compared=0,maxDifference=0,clipped=0,controlMax=0;
        const auto compareControl=[&](const Image& a,const Image& b){
            unsigned peak=0;
            for(unsigned i=0;i<a.size();i++)peak=std::max(peak,unsigned(std::abs(int(a[i])-int(b[i]))));
            controlMax=std::max(controlMax,peak);invalid+=peak>2;
        };
        for(const auto center:std::array<std::array<float,2>,4>{{{{44,3}},{{-44,5}},{{8,66}},{{-8,-66}}}}){
            const auto x=center[0],z=center[1];
            const auto before=render(legacy,x,z,2,2,Surface::Grass,false);
            const auto after=render(program,x,z,2,2,Surface::Grass,false);
            const auto oldGrain=render(priorGrain,x,z,2,2,Surface::Grass,false);
            compareControl(after,render(program,x,z,2,2,Surface::Grass,true));
            for(unsigned i=0;i<after.size();i+=4){
                unsigned delta=0,grainDelta=0;
                for(unsigned c=0;c<3;c++){
                    delta=std::max(delta,unsigned(std::abs(int(before[i+c])-int(after[i+c]))));
                    grainDelta=std::max(grainDelta,unsigned(std::abs(int(oldGrain[i+c])-int(after[i+c]))));
                    clipped+=((after[i+c]==0||after[i+c]==255)&&before[i+c]!=after[i+c]);
                }
                changed+=delta>3;grainChanged+=grainDelta>3;
            }
            if(terrainProgram){
                const auto narrow=render(terrainProgram,x,z,2,2,Surface::Grass,false);
                for(unsigned i=0;i<narrow.size();i++){
                    maxDifference=std::max(maxDifference,unsigned(std::abs(int(narrow[i])-int(after[i]))));++compared;
                }
            }
            for(int tier:{0,1,2})for(int meadow:{0,1,2}){
                if(tier==2&&meadow==2)continue;
                compareControl(render(legacy,x,z,tier,meadow,Surface::Grass,false),
                    render(program,x,z,tier,meadow,Surface::Grass,false));++controls;
            }
            compareControl(render(legacy,x,z,2,2,Surface::Earth,false),
                render(program,x,z,2,2,Surface::Earth,false));++controls;
        }
        // All sampled points in the original flat square retain exact
        // old color, including the 24 m boundary at its edge.
        compareControl(render(legacy,16,0,2,2,Surface::Grass,false),
            render(program,16,0,2,2,Surface::Grass,false));++controls;
        compareControl(render(priorGrain,16,0,2,2,Surface::Grass,false),
            render(program,16,0,2,2,Surface::Grass,false));++controls;
        gl.UseProgram(program);gl.DeleteProgram(legacy);gl.DeleteProgram(priorGrain);
        gl.Uniform1i(meadowMode,0);gl.Uniform1i(detail,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();
        std::cout<<"Hill detail changed="<<changed<<"; prior grain changed="<<grainChanged<<"; control draws="<<controls<<"; control max difference="<<controlMax
            <<"; invalid="<<invalid<<"; newly clipped="<<clipped<<"; terrain max difference="<<maxDifference<<" of "<<compared<<" channels; clean="<<clean<<"\n";
        return changed>10000&&grainChanged>10000&&invalid==0&&clipped==0&&maxDifference<=2&&clean;
    }
    // Controlled actual GPU readback: steeper scenic Grass uses the
    // existing rock texture and relief; control materials, missing
    // assets, flat playable field, lower tiers and distant fade are exact.
    bool scenicMineralSmoke(){
        if(!scenicMineral||!photoReady||!meadowReady)return true;
        begin(96,96);if(!scaledTarget(96,96))return false;
        const GLuint legacy=link(shaders::worldVertex(),shaders::worldFragment(fullMeadowSampling,
            actorProgram?shaders::MaterialPass::Environment:shaders::MaterialPass::Unified,naturalMeadow,false,
            stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail));
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,96,96);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,96*96*4>;
        const auto render=[&](GLuint p,float x,float z,float h,float distance,bool sloped,
                              int tier,int photo,int meadow,Surface material,int altered){
            gl.UseProgram(p);const auto loc=[&](const char* n){return gl.GetUniformLocation(p,n);};
            gl.Uniform1i(loc("uMaterials"),1);gl.Uniform1i(loc("uShadowMap"),2);
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);
            gl.Uniform1i(loc("uCanopy"),5);gl.Uniform1i(loc("uMeadowDiffuse"),6);
            gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
            gl.Uniform1i(loc("uPhotoGround"),photo);gl.Uniform1i(loc("uShadowQuality"),0);
            gl.Uniform1i(loc("uAtmosphere"),0);gl.Uniform1i(loc("uDetail"),tier);
            gl.Uniform1i(loc("uPhotoMeadow"),meadow);
            gl.Uniform3f(loc("uEye"),x,h+distance,z);gl.Uniform3f(loc("uRight"),1,0,0);
            gl.Uniform3f(loc("uUp"),0,0,1);gl.Uniform3f(loc("uForward"),0,-1,0);
            gl.Uniform2f(loc("uProjection"),distance/8.f,distance/8.f);
            const auto n=sloped?flora::unit({.50f,.75f,.30f}):flora::Point{0,1,0};
            const auto v=[&](float dx,float dz){return Vertex{x+dx,h,z+dz,n.x,n.y,n.z,
                .46f,.53f,.32f,1.f,(x+dx)*.65f,(z+dz)*.65f,float(material),.94f};};
            const auto a=v(-8,-8),b=v(8,-8),c=v(8,8),d=v(-8,8);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,meadowTextures[1]);
            gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,meadowTextures[0]);
            gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,altered==1?meadowTextures[0]:photoTextures[0]);
            gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,altered==2?reliefTextures[0]:photoTextures[1]);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            upload(stream,std::vector<Vertex>{a,b,c,a,c,d},GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            Image result{};gl.ReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,result.data());return result;
        };
        const auto comparison=[](const Image& a,const Image& b){
            unsigned changed=0,peak=0;
            for(unsigned i=0;i<a.size();i+=4){
                unsigned d=0;for(unsigned j=0;j<3;++j)d=std::max(d,unsigned(std::abs(int(a[i+j])-int(b[i+j]))));
                changed+=d>3;peak=std::max(peak,d);
            }
            return std::pair<unsigned,unsigned>{changed,peak};
        };
        unsigned changed=0,albedo=0,relief=0,controlMax=0,terrainMax=0,clipped=0;
        for(const std::array<float,3> p:std::array<std::array<float,3>,3>{{{{54,12,12}},{{-56,66,14}},{{8,-72,17}}}}){
            const auto before=render(legacy,p[0],p[1],p[2],48,true,2,2,2,Surface::Grass,0);
            const auto after=render(program,p[0],p[1],p[2],48,true,2,2,2,Surface::Grass,0);
            changed+=comparison(before,after).first;
            albedo+=comparison(after,render(program,p[0],p[1],p[2],48,true,2,2,2,Surface::Grass,1)).first;
            relief+=comparison(after,render(program,p[0],p[1],p[2],48,true,2,2,2,Surface::Grass,2)).first;
            if(terrainProgram)terrainMax=std::max(terrainMax,comparison(after,
                render(terrainProgram,p[0],p[1],p[2],48,true,2,2,2,Surface::Grass,0)).second);
            for(unsigned i=0;i<after.size();i+=4)for(unsigned j=0;j<3;++j)
                clipped+=((after[i+j]==0||after[i+j]==255)&&before[i+j]!=after[i+j]);
        }
        const auto control=[&](float x,float h,float distance,bool slope,int tier,int photo,int meadow,Surface material){
            controlMax=std::max(controlMax,comparison(render(legacy,x,0,h,distance,slope,tier,photo,meadow,material,0),
                render(program,x,0,h,distance,slope,tier,photo,meadow,material,0)).second);
        };
        control(12,0,20,true,2,2,2,Surface::Grass); // entire square
        control(54,0,48,false,2,2,2,Surface::Grass);
        control(54,12,145,true,2,2,2,Surface::Grass);
        control(54,12,48,true,1,1,1,Surface::Grass);
        control(54,12,48,true,2,0,2,Surface::Grass);
        control(54,12,48,true,2,2,0,Surface::Grass);
        control(54,12,48,true,2,2,2,Surface::Earth);
        gl.UseProgram(program);gl.DeleteProgram(legacy);
        gl.Uniform1i(meadowMode,0);gl.Uniform1i(photoMode,0);gl.Uniform1i(detail,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();
        std::cout<<"Scenic mineral readback: changed/albedo/relief="<<changed<<"/"<<albedo<<"/"<<relief
            <<"; seven controls max="<<controlMax<<"; terrain max="<<terrainMax<<"; newly clipped="<<clipped<<"; clean="<<clean<<"\n";
        return changed>1000&&albedo>1000&&relief>100&&controlMax<=2&&terrainMax<=2&&clipped==0&&clean;
    }
    // A real ground-plane readback verifies the narrow gravel/grass
    // transition and that disabled/mid-tier/missing-road textures do not
    // introduce a new texture dependency away from it.
    bool meadowPaletteSmoke(){
        if(!meadowReady||!photoReady)return false;
        begin(128,128);if(!scaledTarget(128,128))return false;
        const GLuint alternate=link(shaders::worldVertex(),
            shaders::worldFragment(fullMeadowSampling,shaders::MaterialPass::Unified,!naturalMeadow,false,stoneWeathering,metalLighting,forgeGrain,hammeredForge,pebbledLeather,hillDetail,false,false,scenicMineral));
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,128,128);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        using Image=std::array<unsigned char,128*128*4>;
        const auto v=[](float x,float z){return Vertex{x,0,z,0,1,0,94.f/255,126.f/255,65.f/255,1,x,z,float(Surface::Grass),.93f};};
        const auto a=v(3.6f,-8),b=v(9,-8),c=v(9,8),d=v(3.6f,8);
        const std::vector<Vertex> mesh{a,b,c,a,c,d};
        const auto render=[&](GLuint p,int tier,bool road){
            gl.UseProgram(p);
            const auto loc=[&](const char* name){return gl.GetUniformLocation(p,name);};
            gl.Uniform1i(loc("uMaterials"),1);gl.Uniform1i(loc("uShadowMap"),2);
            gl.Uniform1i(loc("uGroundRelief"),3);gl.Uniform1i(loc("uWallRelief"),4);gl.Uniform1i(loc("uCanopy"),5);
            gl.Uniform1i(loc("uMeadowDiffuse"),6);gl.Uniform1i(loc("uPhotoDiffuse"),7);gl.Uniform1i(loc("uPhotoDetail"),0);
            gl.Uniform1i(loc("uShadowQuality"),0);gl.Uniform1i(loc("uPhotoGround"),road?tier:0);
            gl.Uniform1i(loc("uDetail"),tier);gl.Uniform1i(loc("uAtmosphere"),1);gl.Uniform1i(loc("uPhotoMeadow"),tier);
            gl.Uniform3f(loc("uEye"),0,10,0);gl.Uniform3f(loc("uRight"),1,0,0);
            gl.Uniform3f(loc("uUp"),0,0,1);gl.Uniform3f(loc("uForward"),0,-1,0);gl.Uniform2f(loc("uProjection"),1,1);
            gl.ActiveTexture(GL_TEXTURE1);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
            gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,meadowTextures[1]);
            gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,meadowTextures[0]);
            gl.ActiveTexture(GL_TEXTURE7);gl.BindTexture(GL_TEXTURE_2D,photoTextures[0]);
            gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,photoTextures[1]);
            gl.ClearColor(0,0,0,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            upload(stream,mesh,GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
            Image result{};gl.ReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,result.data());return result;
        };
        const auto x=render(program,2,true),y=render(alternate,2,true);
        const auto mid=render(program,1,true),midRef=render(alternate,1,true);
        const auto noRoad=render(program,2,false),noRoadRef=render(alternate,2,false);
        unsigned near=0,nearRed=0,far=0,farColored=0,midDiff=0,missingDiff=0;
        for(unsigned i=0;i<x.size();i+=4){
            const unsigned column=(i/4)%128;
            // A material can have similar red but very different green,
            // blue or normal response. Measure any changed RGB channel;
            // make the unchanged outer-region test stricter as well.
            const unsigned redDelta=unsigned(std::abs(int(x[i])-int(y[i])));
            const unsigned delta=std::max({redDelta,unsigned(std::abs(int(x[i+1])-int(y[i+1]))),
                unsigned(std::abs(int(x[i+2])-int(y[i+2])))});
            if(column>=88&&column<=97){near+=delta>4;nearRed+=redDelta>4;}
            if(column>=101&&column<=116){far+=delta>1;farColored+=x[i+1]>20;}
            for(unsigned c0=0;c0<3;c0++){
                midDiff+=mid[i+c0]!=midRef[i+c0];
                missingDiff+=std::abs(int(noRoad[i+c0])-int(noRoadRef[i+c0]))>1;
            }
        }
        gl.UseProgram(program);gl.DeleteProgram(alternate);
        gl.Uniform1i(meadowMode,0);gl.Uniform1i(photoMode,0);gl.Uniform1i(detail,0);gl.Uniform1i(atmosphereEnabled,0);
        gl.ActiveTexture(GL_TEXTURE3);gl.BindTexture(GL_TEXTURE_2D,reliefTextures[0]);
        gl.ActiveTexture(GL_TEXTURE6);gl.BindTexture(GL_TEXTURE_2D,cloudTexture);
        gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        const bool clean=check();
        std::cout<<"Meadow verge readback: near RGB changed="<<near<<"; red-only="<<nearRed<<"; far changed/colored="<<far<<"/"<<farColored
            <<"; medium differing="<<midDiff<<"; missing road differing="<<missingDiff<<"; clean="<<clean<<"\n";
        return near>150&&far==0&&farColored>800&&midDiff==0&&missingDiff==0&&clean;
    }
    // Read back the real world program, comparing high-tier color with and
    // without its normal perturbation. This isolates relief from color tint.
    bool reliefSmoke(){
        begin(64,64);gl.Viewport(0,0,64,64);
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,2,0);gl.Uniform3f(right,1,0,0);
        gl.Uniform3f(up,0,0,1);gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        bool valid=true;
        for(unsigned surface=0;surface<=4;surface++){
            const float m=float(surface);
            const Vertex a{-2,0,-2,0,1,0,.7f,.7f,.7f,1,0,0,m,.82f};
            const Vertex b{2,0,-2,0,1,0,.7f,.7f,.7f,1,1,0,m,.82f};
            const Vertex c{2,0,2,0,1,0,.7f,.7f,.7f,1,1,1,m,.82f};
            const Vertex d{-2,0,2,0,1,0,.7f,.7f,.7f,1,0,1,m,.82f};
            upload(stream,{a,b,c,a,c,d},GL_STREAM_DRAW);
            std::array<unsigned char,64*64*4> flat{},bumped{};
            gl.Uniform1i(detail,3);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,flat.data());
            gl.Uniform1i(detail,2);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,bumped.data());
            unsigned changed=0;
            for(std::size_t j=0;j<flat.size();j+=4)
                if(std::abs(int(flat[j])-int(bumped[j]))>2)++changed;
            valid=valid&&(surface==0?flat==bumped:changed>100);
        }
        gl.Uniform1i(detail,0);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        return valid&&check();
    }
    bool weightedShadowSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        // The same four-tap helper shipped in every receiving shader;
        // known packed depths include both sub-texel transition and
        // receiver-plane correction. No scene texture or saved image.
        const std::string fragment=std::string(bilinearShadowRequested?"":"#define AINCRAD_BILINEAR_SHADOW 1\n")+
            shaders::precision+"uniform sampler2D uShadowMap;uniform vec2 uShadowTexel,uGrad;\n"+
            shaders::packedShadowTap+shaders::weightedShadow+
            R"GLSL(void main(){
#ifdef GL_FRAGMENT_PRECISION_HIGH
                float v=weightedShadow(gl_FragCoord.xy/64.0,.502,uGrad);
                gl_FragColor=vec4(v,1.0,0.0,1.0);
#else
                gl_FragColor=vec4(0.0,0.0,0.0,1.0);
#endif
            })GLSL";
        const GLuint test=link(shaders::fullscreenVertex,fragment);
        GLuint tex{};gl.GenTextures(1,&tex);gl.ActiveTexture(GL_TEXTURE2);gl.BindTexture(GL_TEXTURE_2D,tex);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        std::array<unsigned char,8*8*4> data{};
        for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++){
            const auto i=(y*8+x)*4;
            data[i]=static_cast<unsigned char>(105u+(x*19u+y*7u)%43u);
            data[i+1]=static_cast<unsigned char>((x*53u+y*29u)%255u);
            data[i+3]=255;
        }
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);gl.Disable(GL_DEPTH_TEST);
        gl.UseProgram(test);gl.Uniform1i(gl.GetUniformLocation(test,"uShadowMap"),2);
        gl.Uniform2f(gl.GetUniformLocation(test,"uShadowTexel"),.125f,.125f);
        const auto grad=gl.GetUniformLocation(test,"uGrad");
        unsigned samples=0,maxError=0,partial=0,dark=0,lit=0,ambiguous=0,invalid=0;
        bool supported=true;
        for(const auto g:{std::array<float,2>{0.f,0.f},{.14f,-.08f},{-.18f,.11f}}){
            gl.Uniform2f(grad,g[0],g[1]);fullscreen(test);
            std::array<unsigned char,64*64*4> pixels{};
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            if(pixels[1]!=255){supported=false;break;}
            for(int y=0;y<64;y++)for(int x=0;x<64;x++){
                const float u=(float(x)+.5f)/64.f,v=(float(y)+.5f)/64.f;
                const float qx=u*8.f-.5f,qy=v*8.f-.5f;
                const int ix=int(std::floor(qx)),iy=int(std::floor(qy));
                const float fx=qx-ix,fy=qy-iy;
                float expected=0.f,minimum=0.f,maximum=0.f;
                for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
                    const auto ti=(std::clamp(iy+dy,0,7)*8+std::clamp(ix+dx,0,7))*4;
                    const float depth=float(data[ti])/255.f+float(data[ti+1])/(255.f*255.f);
                    const float receiver=.502f+g[0]*(float(dx)-fx)*.125f+g[1]*(float(dy)-fy)*.125f;
                    const float weight=(dx?fx:1.f-fx)*(dy?fy:1.f-fy);
                    if(depth>=receiver)expected+=weight;
                    // The production sampler retains its existing
                    // default precision. A comparison within half a
                    // binary16 ULP near .5 can legitimately flip on
                    // implementations with 16-bit sampler results.
                    constexpr float compareTolerance=.00025f;
                    if(depth>receiver+compareTolerance)minimum+=weight;
                    if(depth>=receiver-compareTolerance)maximum+=weight;
                }
                const auto actual=pixels[(y*64+x)*4];
                const unsigned err=unsigned(std::abs(int(actual)-int(std::lround(expected*255.f))));
                if(minimum==maximum)maxError=std::max(maxError,err);
                else ++ambiguous;
                if(int(actual)<std::lround(minimum*255.f)-2||int(actual)>std::lround(maximum*255.f)+2)++invalid;
                ++samples;partial+=actual>0&&actual<255;dark+=actual==0;lit+=actual==255;
            }
        }
        gl.UseProgram(program);gl.DeleteProgram(test);gl.DeleteTextures(1,&tex);
        gl.ActiveTexture(GL_TEXTURE2);gl.BindTexture(GL_TEXTURE_2D,shadowTexture);gl.ActiveTexture(GL_TEXTURE0);
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        if(!supported){std::cout<<"Bilinear PCF: fragment highp unavailable, using legacy comparison\n";return check();}
        std::cout<<"Bilinear PCF: "<<samples<<" packed-depth samples; partial/dark/lit="<<partial<<"/"<<dark<<"/"<<lit
            <<"; definite max error="<<maxError<<"; ambiguous/invalid="<<ambiguous<<"/"<<invalid<<"\n";
        return samples==3*4096&&maxError<=2&&ambiguous<200&&invalid==0&&partial>1000&&dark>100&&lit>100&&check();
    }
    bool shadowSmoke(){
        cacheValid=false;begin(64,64);
        if(!shadowTarget(512))return false;
        const auto square=[](float y,float half){
            const Vertex a{-half,y,-half,0,1,0,.72f,.72f,.72f,1};
            const Vertex b{half,y,-half,0,1,0,.72f,.72f,.72f,1};
            const Vertex c{half,y,half,0,1,0,.72f,.72f,.72f,1};
            const Vertex d{-half,y,half,0,1,0,.72f,.72f,.72f,1};
            return std::vector<Vertex>{a,b,c,a,c,d};
        };
        upload(stream,square(2.f,1.2f),GL_STREAM_DRAW);
        beginShadow();bindPosition(stream,3,sizeof(Vertex));gl.DrawArrays(GL_TRIANGLES,0,6);endShadow();
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);
        gl.UseProgram(program);gl.Uniform1i(detail,0);
        gl.Uniform3f(eye,0,8,0);gl.Uniform3f(right,1,0,0);
        gl.Uniform3f(up,0,0,1);gl.Uniform3f(forward,0,-1,0);gl.Uniform2f(projection,1,1);
        upload(stream,square(0.f,7.f),GL_STREAM_DRAW);
        std::array<unsigned char,4> under[3]{},lit[3]{};
        for(int i=0;i<3;i++){
            gl.Uniform1i(shadowQuality,i);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.DrawArrays(GL_TRIANGLES,0,6);
            gl.ReadPixels(36,34,1,1,GL_RGBA,GL_UNSIGNED_BYTE,under[i].data());
            gl.ReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,lit[i].data());
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);gl.Uniform1i(shadowQuality,0);
        auto sample=square(2.f,1.2f);cacheCasters(0,sample);
        const bool exact=sameCasters(0,sample);
        sample[0].x+=68.f/float(shadowSize)*.10f;
        const bool subPixel=sameCasters(0,sample);
        sample[0].x+=68.f/float(shadowSize)*.50f;
        const bool moved=!sameCasters(0,sample)&&!sameCasters(1,square(2.f,1.2f));
        cacheValid=false;
        const bool readback=exact&&subPixel&&moved&&under[0][0]>under[1][0]+20&&under[0][0]>under[2][0]+20&&
            std::abs(int(lit[0][0])-int(lit[1][0]))<=2&&std::abs(int(lit[0][0])-int(lit[2][0]))<=2&&check();
        if(!readback)return false;
        // Exercise the actual world reuse path with a paused caster, then
        // move it beyond the tolerance. Do not include self-tests in profiling.
        struct TestVec{float x,y,z;};
        struct TestCamera{TestVec eye,right,up,forward;};
        const TestCamera cam{{0,8,0},{1,0,0},{0,0,1},{0,-1,0}};
        const unsigned beforeUpdates=shadowUpdates,beforeReuses=shadowReuses;
        const unsigned beforeBakes=staticShadowBakes,beforeCopies=staticShadowCopies,beforeFull=staticShadowFullDraws;
        const auto beforeVertices=staticShadowVertices,beforePixels=staticShadowCopiedPixels;
        const auto beforePartial=staticShadowPartialCopies,beforeEmpty=staticShadowEmptyRestores;
        staticShadowValid=false;liveShadowRestore.invalidate();
        const bool cacheSupported=staticShadowCacheAvailable();
        sample=square(2.f,1.2f);
        begin(64,64);world(cam,sample,false,true,100,true);
        begin(64,64);world(cam,sample,false,true,100,true);
        sample[0].x+=.5f;
        begin(64,64);world(cam,sample,false,true,100,true);
        const bool staticCountsOk=cacheSupported?
            staticShadowBakes==beforeBakes+1&&staticShadowCopies==beforeCopies+2&&staticShadowFullDraws==beforeFull:
            staticShadowFullDraws==beforeFull+2&&staticShadowCopies==beforeCopies;
        const bool cached=shadowUpdates==beforeUpdates+2&&shadowReuses==beforeReuses+1&&staticCountsOk&&check();
        // Real world path with an independent indexed caster. Changing
        // camera geometry/topology must reuse the same light result, but
        // changing the fixed caster must refresh it. Scene indices are
        // restored after each shadow pass (including after cache reuse).
        IndexedMesh fixed;fixed.vertices=square(2.f,1.2f);fixed.indices={0,1,2,3,4,5};
        const auto updates=shadowUpdates,reuses=shadowReuses;
        const auto savedTraffic=casterTraffic;
        const bool request=packedCasterRequested;
        const auto uploaded=indexUploads,reused=indexReuses;
        const std::vector<Index> sceneIndices{0,1,2};
        const auto separate=[&](const std::vector<Index>& sceneTopology){
            begin(64,64);
            world(cam,sample,false,true,100,true,sceneTopology,true,{},true,true,true,true,true,true,true,true,true,0.f,true,true,false,true,&fixed);
            return uploadedIndices==sceneTopology&&check();
        };
        // Compare complete scene and encoded shadow-color map from
        // the two actual rendering paths before changing either geometry.
        std::vector<unsigned char> oldShadow(std::size_t(shadowSize)*shadowSize*4),newShadow(oldShadow.size());
        std::array<unsigned char,64*64*4> oldScene{},newScene{};
        const auto capture=[&](auto& sceneImage,auto& shadowImage){
            gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,sceneImage.data());
            gl.BindFramebuffer(GL_FRAMEBUFFER,shadowFramebuffer);
            gl.ReadPixels(0,0,shadowSize,shadowSize,GL_RGBA,GL_UNSIGNED_BYTE,shadowImage.data());
            gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
            return check();
        };
        cacheValid=false;packedCasterRequested=false;
        bool independent=separate(sceneIndices)&&capture(oldScene,oldShadow);
        cacheValid=false;packedCasterRequested=true;
        independent=separate(sceneIndices)&&capture(newScene,newShadow)&&independent;
        independent=independent&&oldScene==newScene&&oldShadow==newShadow;
        const bool packedAvailable=!packedCasterFailed;
        if(packedAvailable){
            independent=independent&&casterTraffic.sharedRefreshes==savedTraffic.sharedRefreshes+1&&
                casterTraffic.sharedBytes==savedTraffic.sharedBytes+fixed.vertices.size()*sizeof(Vertex);
            independent=independent&&casterTraffic.packedRefreshes==savedTraffic.packedRefreshes+1&&
                casterTraffic.packedBytes==savedTraffic.packedBytes+fixed.vertices.size()*sizeof(CasterPosition)&&
                casterTraffic.packedIndexUploads==savedTraffic.packedIndexUploads+1;
        }else{
            // Optional allocation failure must still produce the exact
            // shared-stream reference rather than broken/missing shadows.
            independent=independent&&casterTraffic.sharedRefreshes==savedTraffic.sharedRefreshes+2;
        }
        sample[0].x+=.7f;
        independent=separate(fixed.indices)&&independent;
        fixed.vertices[0].x+=.5f;
        independent=separate(sceneIndices)&&independent;
        if(packedAvailable)independent=independent&&casterTraffic.packedRefreshes==savedTraffic.packedRefreshes+2&&
            casterTraffic.packedIndexUploads==savedTraffic.packedIndexUploads+1&&
            casterTraffic.packedIndexReuses==savedTraffic.packedIndexReuses+1;
        fixed.indices={0,1,2};
        independent=separate(sceneIndices)&&independent;
        if(packedAvailable)independent=independent&&casterTraffic.packedIndexUploads==savedTraffic.packedIndexUploads+2&&
            casterTraffic.packedRefreshes==savedTraffic.packedRefreshes+3&&packedCasterIndices==fixed.indices;
        independent=independent&&shadowUpdates==updates+4&&shadowReuses==reuses+1;
        std::cout<<"Independent actor caster stream: "<<(packedAvailable?"packed/shared readbacks":"shared allocation fallback")
            <<"; scene/shadow exact="<<(oldScene==newScene)<<"/"<<(oldShadow==newShadow)
            <<"; topology upload/reuse and shadow key="<<independent<<"\n";
        packedCasterRequested=request;releasePackedCaster();casterTraffic=savedTraffic;
        indexUploads=uploaded;indexReuses=reused;
        shadowUpdates=beforeUpdates;shadowReuses=beforeReuses;cacheValid=false;vegetation.reset();
        staticShadowBakes=beforeBakes;staticShadowCopies=beforeCopies;staticShadowFullDraws=beforeFull;
        staticShadowVertices=beforeVertices;staticShadowCopiedPixels=beforePixels;
        staticShadowPartialCopies=beforePartial;staticShadowEmptyRestores=beforeEmpty;
        staticShadowValid=false;liveShadowRestore.invalidate();
        return cached&&independent;
    }
    // Synthetic shadow-only readback: the far quad is entirely occluded
    // by the static quad. The near quad partly overlaps it and changes
    // the result. Compare full rasterization against both cached copies,
    // plus a key change and resize. This would fail on a color-only copy.
    bool staticShadowSmoke(){
        if(!staticShadowCacheAvailable())return false;
        begin(64,64);
        const unsigned bakes=staticShadowBakes,copies=staticShadowCopies,full=staticShadowFullDraws;
        const auto vertices=staticShadowVertices,pixels=staticShadowCopiedPixels;
        const auto partial=staticShadowPartialCopies,empty=staticShadowEmptyRestores;
        staticShadowValid=false;cacheValid=false;liveShadowRestore.invalidate();
        const auto L=flora::unit({-.42f,.82f,-.27f});
        const auto R=flora::unit(flora::cross({0,1,0},L));
        const auto U=flora::cross(L,R);
        const auto quad=[&](float along,float lateral,float half){
            const auto center=L*along+R*lateral;
            const auto a=center-R*half-U*half,b=center+R*half-U*half;
            const auto c=center+R*half+U*half,d=center-R*half+U*half;
            std::vector<Vertex> result;
            for(const auto& p:{a,b,c,a,c,d})result.push_back({p.x,p.y,p.z,0,1,0,1,1,1,1});
            return result;
        };
        GLuint testMesh=0;gl.GenBuffers(1,&testMesh);
        const auto staticQuad=quad(0,0,7),far=quad(-5,0,3),near=quad(5,6,4);
        uploadExpandedCasters(testMesh,staticQuad);
        const auto render=[&](unsigned key,const std::vector<Vertex>& actors,bool cached){
            if(cached){
                if(!seedStaticShadow(key,testMesh,6))return std::vector<unsigned char>{};
            }else{
                beginShadow();bindPosition(testMesh,3,sizeof(std::array<float,3>));gl.DrawArrays(GL_TRIANGLES,0,6);
            }
            if(!actors.empty()){
                upload(stream,actors,GL_STREAM_DRAW);bindPosition(stream,3,sizeof(Vertex));
                gl.DrawArrays(GL_TRIANGLES,0,GLsizei(actors.size()));
            }
            std::vector<unsigned char> rgba(std::size_t(shadowSize)*shadowSize*4);
            gl.ReadPixels(0,0,shadowSize,shadowSize,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
            endShadow();return rgba;
        };
        bool ok=testMesh&&shadowTarget(128);
        if(ok){
            const auto only=render(99,{},false);
            const auto baselineFar=render(99,far,false),baselineNear=render(99,near,false);
            const auto copiedFar=render(99,far,true),copiedNear=render(99,near,true);
            ok=!only.empty()&&only==baselineFar&&only!=baselineNear&&
               copiedFar==baselineFar&&copiedNear==baselineNear&&
               render(100,near,true)==baselineNear;
        }
        if(ok&&shadowTarget(64)){
            const auto baseline=render(100,far,false);
            ok=!baseline.empty()&&render(100,far,true)==baseline;
        }else ok=false;
        ok=ok&&staticShadowBakes==bakes+3&&staticShadowCopies==copies+4&&
           staticShadowFullDraws==full&&staticShadowVertices==vertices+18&&check();
        gl.DeleteBuffers(1,&testMesh);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);releaseStaticShadow();cacheValid=false;
        staticShadowBakes=bakes;staticShadowCopies=copies;staticShadowFullDraws=full;staticShadowVertices=vertices;
        staticShadowCopiedPixels=pixels;staticShadowPartialCopies=partial;staticShadowEmptyRestores=empty;
        gl.UseProgram(program);return ok;
    }
    // Compare a whole sequence of retained shadow maps against fresh
    // full rasterization, including actor removal, out-of-map casters,
    // a farther actor reusing the previous near actor's region (tests
    // restored depth, not just RG color), static key change and resize.
    bool partialShadowSmoke(){
        if(!staticShadowCacheAvailable()||!partialShadowRequested)return true;
        begin(64,64);cacheValid=false;staticShadowValid=false;liveShadowRestore.invalidate();
        const auto bakes=staticShadowBakes,copies=staticShadowCopies,fullDraws=staticShadowFullDraws,
            partial=staticShadowPartialCopies,empty=staticShadowEmptyRestores;
        const auto vertices=staticShadowVertices,pixels=staticShadowCopiedPixels;
        const auto L=flora::unit({-.42f,.82f,-.27f});
        const auto R=flora::unit(flora::cross({0,1,0},L));
        const auto U=flora::cross(L,R);
        const auto quad=[&](float along,float lateral,float half){
            const auto center=L*along+R*lateral;
            const auto a=center-R*half-U*half,b=center+R*half-U*half;
            const auto c=center+R*half+U*half,d=center-R*half+U*half;
            std::vector<Vertex> out;
            for(const auto p:{a,b,c,a,c,d})out.push_back({p.x,p.y,p.z,0,1,0,1,1,1,1});
            return out;
        };
        GLuint mesh=0;gl.GenBuffers(1,&mesh);
        const auto staticA=quad(0,0,7),staticB=quad(0,-5,6);
        const auto near=quad(8,6,4),behind=quad(2,6,3),far=quad(-5,0,3),outside=quad(8,80,2);
        using Image=std::vector<unsigned char>;
        const auto read=[&](unsigned key,const std::vector<Vertex>& actors,bool seeded){
            uploadExpandedCasters(mesh,key==99?staticA:staticB);
            if(seeded){
                if(!seedStaticShadow(key,mesh,6))return Image{};
            }else{
                beginShadow();bindPosition(mesh,3,sizeof(CasterPosition));gl.DrawArrays(GL_TRIANGLES,0,6);
            }
            if(!actors.empty()){
                upload(stream,actors,GL_STREAM_DRAW);bindPosition(stream,3,sizeof(Vertex));
                gl.DrawArrays(GL_TRIANGLES,0,GLsizei(actors.size()));
            }
            Image rgba(std::size_t(shadowSize)*shadowSize*4);
            gl.ReadPixels(0,0,shadowSize,shadowSize,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
            endShadow();
            if(seeded){
                std::vector<CasterPosition> positions;packPositions(positions,actors);
                liveShadowRestore.remember(key,shadowSize,positions);
            }
            return rgba;
        };
        bool ok=mesh&&shadowTarget(128);
        unsigned compared=0,covered=0;
        if(ok){
            struct Case{unsigned key;std::vector<Vertex> actors;};
            const std::array<Case,7> cases{{{99,near},{99,behind},{99,far},{99,{}},{99,outside},{99,near},{100,near}}};
            const auto only=read(99,{},false);
            std::array<Image,cases.size()> reference;
            for(unsigned j=0;j<cases.size();j++){
                const auto& c=cases[j];reference[j]=read(c.key,c.actors,false);
                if(c.key==99){
                    std::vector<CasterPosition> pos;packPositions(pos,c.actors);
                    const auto rect=shadow_restore::project(pos,shadowSize);
                    ok=ok&&bool(rect);
                    if(rect)for(int y=0;y<shadowSize;y++)for(int x=0;x<shadowSize;x++){
                        const auto k=(std::size_t(y)*shadowSize+x)*4;
                        const bool changed=reference[j][k]!=only[k]||reference[j][k+1]!=only[k+1];
                        if(changed){
                            ++covered;ok=ok&&x>=rect->x0&&x<rect->x1&&y>=rect->y0&&y<rect->y1;
                        }
                    }
                }
            }
            ok=ok&&!only.empty()&&reference[0]!=only&&reference[1]!=reference[0]&&reference[1]!=only&&
                reference[2]==only&&reference[3]==only&&reference[4]==only;
            for(unsigned j=0;j<cases.size();j++){
                const auto& c=cases[j];const auto result=read(c.key,c.actors,true);
                ok=ok&&!result.empty()&&result==reference[j];++compared;
            }
        }
        if(ok&&shadowTarget(64)){
            const auto a=read(100,near,false),b=read(100,behind,false);
            ok=!a.empty()&&!b.empty()&&read(100,near,true)==a&&read(100,behind,true)==b;
            compared+=2;
        }else ok=false;
        const auto restored=staticShadowCopiedPixels-pixels;
        const std::uint64_t fullPixels=std::uint64_t(7)*128*128+std::uint64_t(2)*64*64;
        ok=ok&&compared==9&&covered>100&&staticShadowBakes==bakes+3&&
            staticShadowCopies==copies+7&&staticShadowPartialCopies==partial+4&&
            staticShadowEmptyRestores==empty+2&&staticShadowFullDraws==fullDraws&&
            restored<fullPixels&&staticShadowVertices==vertices+18&&check();
        std::cout<<"Partial shadow restore: "<<compared<<" exact maps; "<<covered
            <<" changed texels enclosed; partial/empty restores="<<staticShadowPartialCopies-partial<<"/"
            <<staticShadowEmptyRestores-empty<<"; restored texels="<<restored<<"/"<<fullPixels
            <<"; clean="<<ok<<"\n";
        gl.DeleteBuffers(1,&mesh);gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        gl.Disable(GL_DEPTH_TEST);releaseStaticShadow();cacheValid=false;
        staticShadowBakes=bakes;staticShadowCopies=copies;staticShadowFullDraws=fullDraws;
        staticShadowVertices=vertices;staticShadowCopiedPixels=pixels;
        staticShadowPartialCopies=partial;staticShadowEmptyRestores=empty;
        gl.UseProgram(program);return ok;
    }
    // A direct framebuffer comparison between expanded and indexed triangles
    // verifies the actual GLES2 draw-elements path and topology reuse.
    bool indexedSmoke(){
        begin(64,64);if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.UseProgram(program);
        gl.Uniform1i(detail,0);gl.Uniform1i(shadowQuality,0);
        gl.Uniform3f(eye,0,0,0);gl.Uniform3f(right,1,0,0);gl.Uniform3f(up,0,1,0);
        gl.Uniform3f(forward,0,0,1);gl.Uniform2f(projection,1,1);
        const std::vector<Vertex> unique{{-1,-1,2,0,1,0,.8f,.2f,.3f,1},
            {1,-1,2,0,1,0,.3f,.8f,.2f,1},{1,1,2,0,1,0,.2f,.3f,.8f,1},{-1,1,2,0,1,0,.5f,.4f,.1f,1}};
        const std::vector<Index> indices{0,1,2,0,2,3};
        std::vector<Vertex> expanded;for(auto i:indices)expanded.push_back(unique[i]);
        std::array<unsigned char,64*64*4> a{},b{};
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);upload(stream,expanded,GL_STREAM_DRAW);
        drawDynamic(expanded.size(),{});gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,a.data());
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);upload(stream,unique,GL_STREAM_DRAW);
        const unsigned n=indexUploads,r=indexReuses;
        uploadTopology(indices);uploadTopology(indices);
        drawDynamic(unique.size(),indices);gl.ReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,b.data());
        const bool reuse=indexUploads==n+1&&indexReuses==r+1;
        cacheCasters(0,unique,indices);
        auto changed=indices;changed[1]=3;
        const bool key=sameCasters(0,unique,indices)&&!sameCasters(0,unique,changed);
        cacheValid=false;indexUploads=n;indexReuses=r;
        // Force a fresh topology upload on the first measured actor frame.
        uploadedIndices.clear();
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Disable(GL_DEPTH_TEST);
        return a==b&&reuse&&key&&check();
    }
    // Actual NPOT GLES readback against a subpixel area reference. The
    // source is immutable for each A/B, and the UI is drawn only afterward.
    bool edgeResolveSmoke(){
        if(!edgeResolveProgram)return false;
        constexpr int w=71,h=59,ow=83,oh=67;
        begin(w,h);if(!scaledTarget(w,h))return false;
        std::vector<unsigned char> input(w*h*4),a,b;
        const auto write=[&](auto sample){
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                const auto i=std::size_t((y*w+x)*4);
                input[i]=input[i+1]=input[i+2]=sample(x,y);input[i+3]=255;
            }
            gl.ActiveTexture(GL_TEXTURE0);gl.BindTexture(GL_TEXTURE_2D,color);
            gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,input.data());
            gl.BindTexture(GL_TEXTURE_2D,0);
        };
        const auto read=[&](bool edge,int dw,int dh,std::vector<unsigned char>& out){
            gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Viewport(0,0,dw,dh);
            gl.Disable(GL_DEPTH_TEST);gl.Disable(GL_BLEND);
            resolveColor(edge,w,h,dw,dh);out.resize(std::size_t(dw*dh*4));
            gl.ReadPixels(0,0,dw,dh,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
        };
        unsigned controls=0,changed=0;bool ok=true;
        const auto equal=[&](auto sample,bool scaled){
            const auto compare=[&](bool scaledControl){
                int maxDelta=0;unsigned differences=0;
                for(std::size_t i=0;i<a.size();++i){
                    const int d=std::abs(int(a[i])-int(b[i]));
                    maxDelta=std::max(maxDelta,d);differences+=d!=0;
                }
                std::cout<<"Edge control "<<controls<<": "<<differences<<" channels, maximum "<<maxDelta<<"\n";
                ok=ok&&maxDelta<=(scaledControl?1:0);++controls;
            };
            write(sample);read(false,w,h,a);read(true,w,h,b);compare(false);
            if(scaled){read(false,ow,oh,a);read(true,ow,oh,b);compare(true);}
        };
        equal([](int,int){return 109;},true);
        equal([](int x,int){return x<35?24:224;},true);
        equal([](int,int y){return y<29?24:224;},true);
        equal([](int x,int y){return (x+y)%2?24:224;},false);
        equal([](int x,int y){return 85+(x+y)%12;},false);
        double rawError=0,edgeError=0;
        for(float slope:{-.45f,-1.f,-1.65f,.45f,1.f,1.65f})for(float phase:{.19f,.50f,.81f}){
            const auto inside=[&](float x,float y){return (x-w*.5f)+slope*(y-h*.5f)>phase;};
            write([&](int x,int y){return inside(x+.5f,y+.5f)?224:24;});
            read(false,w,h,a);read(true,w,h,b);
            for(int y=2;y<h-2;++y)for(int x=2;x<w-2;++x){
                const auto i=std::size_t((y*w+x)*4);unsigned coverage=0;
                for(int sy=0;sy<16;++sy)for(int sx=0;sx<16;++sx)
                    coverage+=inside(x+(sx+.5f)/16.f,y+(sy+.5f)/16.f);
                const double reference=24.+200.*coverage/256.;
                const double da=a[i]-reference,db=b[i]-reference;
                rawError+=da*da;edgeError+=db*db;
                if(a[i]!=b[i])++changed;
                ok=ok&&b[i]>=24&&b[i]<=224&&b[i+1]==b[i]&&b[i+2]==b[i]&&b[i+3]==255;
            }
        }
        // Deliberately cover a filtered edge with an opaque overlay.
        read(true,w,h,b);rect({30,24,11,11},{31,217,80,255});flush();
        std::array<unsigned char,4> pixel{};
        gl.ReadPixels(35,29,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());
        ok=ok&&pixel==std::array<unsigned char,4>{31,217,80,255};
        overlay.clear();gl.UseProgram(program);
        ok=ok&&changed>100&&edgeError<rawError*.88&&check();
        std::cout<<"Edge resolve readback: "<<controls<<" identity controls, "<<changed
            <<" relit edge samples; squared error "<<rawError<<" -> "<<edgeError
            <<"; overlay "<<(pixel==std::array<unsigned char,4>{31,217,80,255})
            <<"; "<<(ok?"PASS":"FAIL")<<"\n";
        return ok;
    }
    bool uiSmoke(){
        begin(64,64);
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,64,64);
        gl.ClearColor(0,0,1,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        rect({16,16,32,32},{255,0,0,128});flush();
        std::array<unsigned char,4> center{},corner{};
        gl.ReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center.data());
        gl.ReadPixels(3,3,1,1,GL_RGBA,GL_UNSIGNED_BYTE,corner.data());
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);
        return std::abs(int(center[0])-128)<=1&&center[1]==0&&std::abs(int(center[2])-127)<=1&&
            corner[0]==0&&corner[1]==0&&corner[2]==255&&check();
    }
    void rect(SDL_Rect r,SDL_Color c){
        const float x=float(r.x),y=float(r.y),w=float(r.w),h=float(r.h);
        triangle({x,y},{x+w,y},{x+w,y+h},c);triangle({x,y},{x+w,y+h},{x,y+h},c);
    }
    void geometry(const SDL_Vertex* points,const int* indices,int count){
        for(int i=0;i<count;i++)overlay.push_back(screenVertex(points[indices[i]].position,points[indices[i]].color));
    }
    void lines(const SDL_FPoint* points,int count,SDL_Color c){
        for(int i=1;i<count;i++){auto a=points[i-1],b=points[i];float dx=b.x-a.x,dy=b.y-a.y;
            float len=std::hypot(dx,dy);if(len<.001f)continue;
            float x=-dy/len*.6f,y=dx/len*.6f;
            triangle({a.x+x,a.y+y},{b.x+x,b.y+y},{b.x-x,b.y-y},c);
            triangle({a.x+x,a.y+y},{b.x-x,b.y-y},{a.x-x,a.y-y},c);}
    }
    void flush(){
        timer.stage(GpuPass::Overlay);
        gl.Disable(GL_DEPTH_TEST);gl.Enable(GL_BLEND);gl.BlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        gl.UseProgram(uiProgram);attributes(5);gl.BindBuffer(GL_ARRAY_BUFFER,ui);
        gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(overlay.size()*sizeof(UiVertex)),overlay.data(),GL_STREAM_DRAW);
        gl.VertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(UiVertex),nullptr);
        gl.VertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(UiVertex),reinterpret_cast<void*>(offsetof(UiVertex,r)));
        gl.DrawArrays(GL_TRIANGLES,0,GLsizei(overlay.size()));
        gl.Disable(GL_BLEND);
    }
    std::vector<unsigned char> readCurrentRgba(){
        std::vector<unsigned char> pixels(std::size_t(screenW)*screenH*4);
        gl.ReadPixels(0,0,screenW,screenH,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        if(gl.GetError()!=GL_NO_ERROR)return {};
        return pixels;
    }
    bool screenshot(const std::string& path){
        const auto pixels=readCurrentRgba();
        if(pixels.empty())return false;
        SDL_Surface* s=SDL_CreateRGBSurfaceWithFormat(0,screenW,screenH,32,SDL_PIXELFORMAT_RGBA32);
        if(!s)return false;
        for(int y=0;y<screenH;y++)std::memcpy(static_cast<unsigned char*>(s->pixels)+y*s->pitch,
            pixels.data()+std::size_t(screenH-y-1)*screenW*4,std::size_t(screenW)*4);
        bool ok=SDL_SaveBMP(s,path.c_str())==0;SDL_FreeSurface(s);return ok;
    }
    bool check(){return gl.GetError()==GL_NO_ERROR;}
    void finish(){gl.Finish();}
};
} // namespace aincrad_render
