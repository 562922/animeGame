#pragma once
#include <SDL.h>
#include "material.hpp"
#ifndef SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#endif
#include <SDL_opengles2.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Portable GLES2 subset; loaded through SDL, no platform GL linker dependency.
// The owner must keep its SDL GL context current until this object is destroyed.
namespace aincrad_render {
struct Vertex {
    float x,y,z,nx,ny,nz,r,g,b,a;
    float u{},v{},surface{},roughness{.85f};
};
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
 X(PFNGLUNIFORM1IPROC,Uniform1i) X(PFNGLUNIFORM2FPROC,Uniform2f) X(PFNGLUNIFORM3FPROC,Uniform3f) \
 X(PFNGLGENBUFFERSPROC,GenBuffers) X(PFNGLDELETEBUFFERSPROC,DeleteBuffers) X(PFNGLBINDBUFFERPROC,BindBuffer) \
 X(PFNGLBUFFERDATAPROC,BufferData) X(PFNGLENABLEVERTEXATTRIBARRAYPROC,EnableVertexAttribArray) \
 X(PFNGLVERTEXATTRIBPOINTERPROC,VertexAttribPointer) X(PFNGLDRAWARRAYSPROC,DrawArrays) \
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
    void load(){
#define LOAD(type,name) name=reinterpret_cast<type>(SDL_GL_GetProcAddress("gl" #name));if(!name)throw std::runtime_error("Missing GL function " #name);
        AINCRAD_GL_FUNCTIONS(LOAD)
#undef LOAD
    }
};
#undef AINCRAD_GL_FUNCTIONS

class Gpu {
    Gl gl;
    GLuint program{},staticMeshes[2]{},stream{},ui{},framebuffer{},color{},depth{},materialTexture{},defaultFramebuffer{};
    bool softwareDriver{};
    GLsizei staticCounts[2]{};
    GLint mode{},eye{},right{},up{},forward{},projection{},sampler{},materials{},detail{};
    int screenW{},screenH{},targetW{},targetH{};
    bool scaleApplied{};
    std::vector<Vertex> overlay;
    static constexpr const char* vertexSource=R"(
attribute vec3 aPosition;
attribute vec3 aNormal;
attribute vec4 aColor;
attribute vec4 aMaterial;
uniform mediump int uMode;
uniform mediump vec3 uEye;
uniform mediump vec3 uRight,uUp,uForward;
uniform mediump vec2 uProjection;
varying mediump vec4 vColor;
varying mediump vec3 vNormal,vPosition;
varying mediump float vDepth;
varying mediump vec2 vUv;
varying mediump vec4 vMaterial;
void main(){
    vColor=aColor;vNormal=aNormal;vPosition=aPosition;vMaterial=aMaterial;
    vUv=aPosition.xy*0.5+0.5;
    vDepth=0.0;
    if(uMode==0){
        vec3 d=aPosition-uEye;
        float z=dot(d,uForward);
        const float n=0.42,f=180.0;
        gl_Position=vec4(dot(d,uRight)*uProjection.x,
           dot(d,uUp)*uProjection.y-z*0.04,
           (f+n)/(f-n)*z-2.0*f*n/(f-n),z);
        vDepth=z;
    }else gl_Position=vec4(aPosition.xy,0.0,1.0);
})";
    static constexpr const char* fragmentSource=R"(
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
uniform mediump int uMode;
uniform sampler2D uScene,uMaterials;
uniform mediump int uDetail;
uniform mediump vec3 uEye,uRight,uUp,uForward;
uniform mediump vec2 uProjection;
varying mediump vec4 vColor;
varying mediump vec3 vNormal,vPosition;
varying mediump float vDepth;
varying mediump vec2 vUv;
varying mediump vec4 vMaterial;
void main(){
    if(uMode==1){gl_FragColor=vColor;return;}
    if(uMode==2){gl_FragColor=texture2D(uScene,vUv);return;}
    if(uMode==3){
       vec2 q=(vUv*2.0-1.0+vec2(0.0,.04))/uProjection;
       vec3 ray=normalize(uForward+q.x*uRight+q.y*uUp);
       vec3 sky=mix(vec3(.69,.78,.82),vec3(.18,.39,.66),smoothstep(0.0,.75,max(ray.y,0.0)));
       float glow=max(dot(ray,normalize(vec3(-.42,.82,-.27))),0.0);
       glow*=glow;glow*=glow;glow*=glow;
       sky+=glow*vec3(.17,.12,.06);
       gl_FragColor=vec4(sky,1.0);return;
    }
    vec3 n=normalize(vNormal),L=normalize(vec3(-0.42,0.82,-0.27));
    vec3 viewDir=normalize(uEye-vPosition);
    float sun=max(dot(n,L),0.0);
    float hemi=0.5+0.5*n.y;
    float material=vMaterial.z;
    float roughness=clamp(vMaterial.w,0.18,1.0);
    vec3 surface=vColor.rgb;
    if(uDetail!=0&&material>0.5){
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
    }
    vec3 base=surface*surface; // approximate linear conversion
    vec3 ambient=mix(vec3(0.23,0.25,0.27),vec3(0.42,0.53,0.65),hemi);
    vec3 lit=base*(ambient+sun*vec3(0.94,0.85,0.64));
    float spec=max(dot(n,normalize(L+viewDir)),0.0);
    spec*=spec;spec*=spec;
    float wide=spec;spec*=spec;spec*=spec;
    spec=mix(spec,wide,roughness)*sun*mix(.23,.025,roughness);
    lit+=spec*vec3(1.0,0.92,0.78);
    vec3 srgb=sqrt(max(lit,vec3(0.0)));
    float haze=clamp(max(vDepth,0.0)*0.012,0.0,0.85);
    gl_FragColor=vec4(mix(srgb,vec3(0.64,0.76,0.81),haze),1.0);
})";
    GLuint shader(GLenum type,const char* source){
        GLuint s=gl.CreateShader(type);
        gl.ShaderSource(s,1,&source,nullptr);gl.CompileShader(s);
        GLint ok{};gl.GetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if(!ok){char log[2048]{};gl.GetShaderInfoLog(s,sizeof log,nullptr,log);gl.DeleteShader(s);throw std::runtime_error(log);}
        return s;
    }
    void bind(GLuint b){
        gl.BindBuffer(GL_ARRAY_BUFFER,b);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        gl.VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,nx)));
        gl.VertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,r)));
        gl.VertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,u)));
    }
    void upload(GLuint b,const std::vector<Vertex>& v,GLenum usage){
        bind(b);gl.BufferData(GL_ARRAY_BUFFER,GLsizeiptr(v.size()*sizeof(Vertex)),v.data(),usage);
    }
    void fullscreen(int m){
        static const std::vector<Vertex> quad{
            {-1,-1,0,0,0,0,1,1,1,1},{1,-1,0,0,0,0,1,1,1,1},{1,1,0,0,0,0,1,1,1,1},
            {-1,-1,0,0,0,0,1,1,1,1},{1,1,0,0,0,0,1,1,1,1},{-1,1,0,0,0,0,1,1,1,1}};
        gl.Uniform1i(mode,m);upload(ui,quad,GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,6);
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
    Vertex screenVertex(SDL_FPoint p,SDL_Color c)const{
        return {2*p.x/screenW-1,1-2*p.y/screenH,0,0,0,0,c.r/255.f,c.g/255.f,c.b/255.f,c.a/255.f};
    }
    void triangle(SDL_FPoint a,SDL_FPoint b,SDL_FPoint c,SDL_Color colorValue){
        overlay.push_back(screenVertex(a,colorValue));overlay.push_back(screenVertex(b,colorValue));overlay.push_back(screenVertex(c,colorValue));
    }
public:
    Gpu()=default;
    Gpu(const Gpu&)=delete;Gpu& operator=(const Gpu&)=delete;
    ~Gpu(){release();}
    void release(){
        if(gl.DeleteBuffers){gl.DeleteBuffers(2,staticMeshes);gl.DeleteBuffers(1,&stream);gl.DeleteBuffers(1,&ui);}
        if(gl.DeleteFramebuffers)gl.DeleteFramebuffers(1,&framebuffer);
        if(gl.DeleteTextures){gl.DeleteTextures(1,&color);gl.DeleteTextures(1,&materialTexture);}
        if(gl.DeleteRenderbuffers)gl.DeleteRenderbuffers(1,&depth);
        if(program&&gl.DeleteProgram)gl.DeleteProgram(program);
        program=stream=ui=framebuffer=color=depth=materialTexture=staticMeshes[0]=staticMeshes[1]=0;
    }
    void init(const std::vector<Vertex>& low,const std::vector<Vertex>& high){
        gl.load();
        GLint currentFramebuffer{};gl.GetIntegerv(GL_FRAMEBUFFER_BINDING,&currentFramebuffer);
        defaultFramebuffer=GLuint(currentFramebuffer);
        const auto* driver=gl.GetString(GL_RENDERER);
        const std::string name=driver?reinterpret_cast<const char*>(driver):"unknown";
        softwareDriver=name.find("llvmpipe")!=std::string::npos||name.find("softpipe")!=std::string::npos||
            name.find("SwiftShader")!=std::string::npos||name.find("Software Rasterizer")!=std::string::npos;
        GLuint vs=shader(GL_VERTEX_SHADER,vertexSource),fs{};
        try{fs=shader(GL_FRAGMENT_SHADER,fragmentSource);}catch(...){gl.DeleteShader(vs);throw;}
        program=gl.CreateProgram();gl.AttachShader(program,vs);gl.AttachShader(program,fs);
        gl.BindAttribLocation(program,0,"aPosition");gl.BindAttribLocation(program,1,"aNormal");gl.BindAttribLocation(program,2,"aColor");gl.BindAttribLocation(program,3,"aMaterial");
        gl.LinkProgram(program);gl.DeleteShader(vs);gl.DeleteShader(fs);
        GLint ok{};gl.GetProgramiv(program,GL_LINK_STATUS,&ok);
        if(!ok){char log[2048]{};gl.GetProgramInfoLog(program,sizeof log,nullptr,log);throw std::runtime_error(log);}
        gl.UseProgram(program);mode=gl.GetUniformLocation(program,"uMode");eye=gl.GetUniformLocation(program,"uEye");
        right=gl.GetUniformLocation(program,"uRight");up=gl.GetUniformLocation(program,"uUp");forward=gl.GetUniformLocation(program,"uForward");
        projection=gl.GetUniformLocation(program,"uProjection");sampler=gl.GetUniformLocation(program,"uScene");
        detail=gl.GetUniformLocation(program,"uDetail");materials=gl.GetUniformLocation(program,"uMaterials");
        gl.Uniform1i(sampler,0);gl.Uniform1i(materials,1);
        gl.ActiveTexture(GL_TEXTURE1);gl.GenTextures(1,&materialTexture);gl.BindTexture(GL_TEXTURE_2D,materialTexture);
        const auto tile=makeMaterialTexture();
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,materialTextureSize,materialTextureSize,0,GL_RGBA,GL_UNSIGNED_BYTE,tile.data());
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        gl.GenerateMipmap(GL_TEXTURE_2D);
        gl.ActiveTexture(GL_TEXTURE0);
        gl.GenBuffers(2,staticMeshes);gl.GenBuffers(1,&stream);gl.GenBuffers(1,&ui);
        for(unsigned i=0;i<4;i++)gl.EnableVertexAttribArray(i);
        upload(staticMeshes[0],low,GL_STATIC_DRAW);staticCounts[0]=GLsizei(low.size());
        upload(staticMeshes[1],high,GL_STATIC_DRAW);staticCounts[1]=GLsizei(high.size());
        overlay.reserve(16000);
        if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("GL buffer initialization failed");
        std::cout<<"Depth renderer: "<<gl.GetString(GL_VERSION)<<" / "<<gl.GetString(GL_RENDERER)<<"\n";
    }
    void begin(int w,int h){
        screenW=std::max(1,w);screenH=std::max(1,h);overlay.clear();scaleApplied=false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Viewport(0,0,screenW,screenH);
        gl.UseProgram(program);gl.Disable(GL_BLEND);gl.Disable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);
        gl.ClearColor(12/255.f,25/255.f,40/255.f,1);gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    }
    template<class Camera>
    void world(const Camera& cam,const std::vector<Vertex>& dynamic,bool detailed,bool textured,unsigned scale){
        const int w=std::max(1,screenW*int(scale)/100),h=std::max(1,screenH*int(scale)/100);
        scaleApplied=scale<100&&scaledTarget(w,h);
        if(scaleApplied){gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);gl.Viewport(0,0,w,h);}
        gl.Disable(GL_BLEND);gl.Disable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);
        gl.Uniform3f(eye,cam.eye.x,cam.eye.y,cam.eye.z);
        gl.Uniform3f(right,cam.right.x,cam.right.y,cam.right.z);
        gl.Uniform3f(up,cam.up.x,cam.up.y,cam.up.z);
        gl.Uniform3f(forward,cam.forward.x,cam.forward.y,cam.forward.z);
        gl.Uniform2f(projection,1.72f*screenH/screenW,1.72f);
        gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);fullscreen(3);
        gl.Enable(GL_DEPTH_TEST);gl.DepthFunc(GL_LEQUAL);
        gl.Uniform1i(mode,0);gl.Uniform1i(detail,textured?1:0);
        const unsigned i=detailed?1:0;bind(staticMeshes[i]);gl.DrawArrays(GL_TRIANGLES,0,staticCounts[i]);
        upload(stream,dynamic,GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,GLsizei(dynamic.size()));
        gl.Disable(GL_DEPTH_TEST);
        if(scaleApplied){
            gl.BindFramebuffer(GL_FRAMEBUFFER,defaultFramebuffer);gl.Viewport(0,0,screenW,screenH);
            gl.BindTexture(GL_TEXTURE_2D,color);fullscreen(2);gl.BindTexture(GL_TEXTURE_2D,0);
        }
    }
    bool didScale()const{return scaleApplied;}
    bool isSoftware()const{return softwareDriver;}
    // A real framebuffer readback: farther green triangle is submitted after
    // nearer red, then in reverse order. The same nearer pixel must win.
    bool depthSmoke(){
        begin(64,64);gl.Viewport(0,0,64,64);
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.Uniform1i(mode,0);gl.Uniform1i(detail,0);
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
    bool materialSmoke(){
        begin(64,64);gl.Viewport(0,0,64,64);
        if(!scaledTarget(64,64))return false;
        gl.BindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        gl.Enable(GL_DEPTH_TEST);gl.DepthMask(GL_TRUE);gl.DepthFunc(GL_LEQUAL);gl.Uniform1i(mode,0);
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
        gl.Disable(GL_DEPTH_TEST);gl.Enable(GL_BLEND);gl.BlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        gl.Uniform1i(mode,1);upload(ui,overlay,GL_STREAM_DRAW);gl.DrawArrays(GL_TRIANGLES,0,GLsizei(overlay.size()));
        gl.Disable(GL_BLEND);
    }
    bool screenshot(const std::string& path){
        std::vector<unsigned char> pixels(std::size_t(screenW)*screenH*4);
        gl.ReadPixels(0,0,screenW,screenH,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        if(gl.GetError()!=GL_NO_ERROR)return false;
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
