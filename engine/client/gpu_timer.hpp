#pragma once
#include <SDL.h>
#ifndef SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#endif
#include <SDL_opengles2.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace aincrad_render {
// A frame can contain the same labelled stages in different order (sky
// first or last). Each stage has one nonoverlapping elapsed query. Keep
// whole-frame sample coverage aligned, not a different subset per pass.
enum class GpuPass : unsigned {
    FrameSetup,ActorUpload,Shadow,SceneSetup,Sky,StaticOpaque,OpaqueVegetation,
    Actors,DenseGrass,LeavesFerns,Resolve,Overlay,Count
};
inline constexpr std::size_t gpuPassCount=static_cast<unsigned>(GpuPass::Count);
inline constexpr std::array<const char*,gpuPassCount> gpuPassKeys{{
    "frame-setup","actor-upload","shadow","scene-setup","sky","static","vegetation",
    "actors","dense-grass","leaves-ferns","resolve","overlay"
}};
inline constexpr std::array<const char*,gpuPassCount> gpuPassNames{{
    "frame setup", "actor upload", "shadow", "scene setup", "sky", "static opaque + rocks",
    "opaque vegetation + woodland", "actors", "dense grass", "leaves + ferns", "resolve", "overlay"
}};

// Optional bounded asynchronous GLES elapsed-time query ring. Results are
// read only after AVAILABLE (never glFinish or blocking result waits).
// Khronos EXT_disjoint_timer_query: a disjoint invalidates clock values.
// Ordinary benchmarks retain a single query per frame. Pass diagnostics
// replace (never nest inside) that query with a set of consecutive queries.
class GpuTimer {
    PFNGLGENQUERIESEXTPROC gen{};
    PFNGLDELETEQUERIESEXTPROC del{};
    PFNGLBEGINQUERYEXTPROC beginQuery{};
    PFNGLENDQUERYEXTPROC endQuery{};
    PFNGLGETQUERYIVEXTPROC getQuery{};
    PFNGLGETQUERYOBJECTUIVEXTPROC available{};
    PFNGLGETQUERYOBJECTUI64VEXTPROC result{};
    PFNGLGETINTEGERVPROC integer{};
    static constexpr std::size_t capacity=16;
    static_assert(gpuPassCount>0&&gpuPassCount<32,"Pass mask must fit");
    static constexpr std::uint32_t allPasses=(std::uint32_t(1)<<gpuPassCount)-1;
    std::array<GLuint,capacity*gpuPassCount> ids{};
    std::size_t head{},pending{},skipped{},stride{1};
    std::uint32_t passMask{};
    GpuPass selected{GpuPass::Count};
    bool active{},frameActive{},enabled{},created{},invalid{},passes{};
    const char* reason{"not requested"};
    std::vector<double> times;
    std::array<std::vector<double>,gpuPassCount> passTimes;
    void invalidate(const char* why){
        invalid=true;enabled=false;times.clear();for(auto& v:passTimes)v.clear();reason=why;
    }
    bool disjoint(){
        GLint state{};integer(GL_GPU_DISJOINT_EXT,&state);
        if(state){
            // Entire timing series discarded, including already harvested
            // results, rather than report a selectively sampled fast run.
            invalidate("disjoint clock");
        }
        return state!=0;
    }
    void closeQuery(){
        if(active){endQuery(GL_TIME_ELAPSED_EXT);active=false;}
    }
    GLuint slot(std::size_t frame,std::size_t pass)const{return ids[frame*stride+pass];}
public:
    GpuTimer()=default;
    GpuTimer(const GpuTimer&)=delete;GpuTimer& operator=(const GpuTimer&)=delete;
    // Owner explicitly releases with the original context still current.
    void initialize(std::size_t sampleLimit,bool passMode=false,GpuPass selection=GpuPass::Count){
        initializeWith(sampleLimit,SDL_GL_ExtensionSupported("GL_EXT_disjoint_timer_query"),SDL_GL_GetProcAddress,passMode,selection);
    }
    template<class Loader>
    void initializeWith(std::size_t sampleLimit,bool supported,Loader load,bool passMode=false,GpuPass selection=GpuPass::Count){
        passes=passMode;selected=selection;
        if(static_cast<unsigned>(selected)>gpuPassCount){reason="invalid pass selection";return;}
        stride=passes&&selected==GpuPass::Count?gpuPassCount:1;
        if(!supported){reason="extension unavailable";return;}
        gen=reinterpret_cast<PFNGLGENQUERIESEXTPROC>(load("glGenQueriesEXT"));
        del=reinterpret_cast<PFNGLDELETEQUERIESEXTPROC>(load("glDeleteQueriesEXT"));
        beginQuery=reinterpret_cast<PFNGLBEGINQUERYEXTPROC>(load("glBeginQueryEXT"));
        endQuery=reinterpret_cast<PFNGLENDQUERYEXTPROC>(load("glEndQueryEXT"));
        getQuery=reinterpret_cast<PFNGLGETQUERYIVEXTPROC>(load("glGetQueryivEXT"));
        available=reinterpret_cast<PFNGLGETQUERYOBJECTUIVEXTPROC>(load("glGetQueryObjectuivEXT"));
        result=reinterpret_cast<PFNGLGETQUERYOBJECTUI64VEXTPROC>(load("glGetQueryObjectui64vEXT"));
        integer=reinterpret_cast<PFNGLGETINTEGERVPROC>(load("glGetIntegerv"));
        if(!gen||!del||!beginQuery||!endQuery||!getQuery||!available||!result||!integer){reason="entry point unavailable";return;}
        GLint bits{};getQuery(GL_TIME_ELAPSED_EXT,GL_QUERY_COUNTER_BITS_EXT,&bits);
        if(bits<=0){reason="elapsed timer unavailable";return;}
        times.reserve(sampleLimit);
        if(passes){
            if(selected==GpuPass::Count)for(auto& v:passTimes)v.reserve(sampleLimit);
            else passTimes[static_cast<unsigned>(selected)].reserve(sampleLimit);
        }
        gen(GLsizei(capacity*stride),ids.data());created=true;
        for(std::size_t j=0;j<capacity*stride;j++)if(!ids[j]){reason="query allocation failed";return;}
        enabled=true;reason="available";
    }
    void beginMeasurement(){
        if(enabled){
            // Establish a fresh disjoint baseline after unmeasured warm-up.
            GLint ignored{};integer(GL_GPU_DISJOINT_EXT,&ignored);
        }
    }
    void poll(){
        if(!enabled||frameActive)return;
        if(disjoint())return;
        while(pending){
            // Do not read even the first result until all queries in this
            // frame are ready. A saturated ring drops a complete frame.
            bool complete=true;
            for(std::size_t j=0;j<stride;j++){
                GLuint ready{};available(slot(head,j),GL_QUERY_RESULT_AVAILABLE_EXT,&ready);
                if(!ready){complete=false;break;}
            }
            if(!complete)break;
            double sum=0;
            for(std::size_t j=0;j<stride;j++){
                GLuint64 ns{};result(slot(head,j),GL_QUERY_RESULT_EXT,&ns);
                const double ms=double(ns)/1e6;sum+=ms;
                if(passes)passTimes[selected==GpuPass::Count?j:static_cast<unsigned>(selected)].push_back(ms);
            }
            times.push_back(sum);
            head=(head+1)%capacity;--pending;
        }
        disjoint();
    }
    void begin(){
        if(!enabled||frameActive)return;
        poll();if(!enabled)return;
        if(pending==capacity){++skipped;return;}
        frameActive=true;passMask=0;
        if(passes)stage(GpuPass::FrameSetup);
        else{beginQuery(GL_TIME_ELAPSED_EXT,slot((head+pending)%capacity,0));active=true;}
    }
    void stage(GpuPass pass){
        // Unmeasured warmup, interactive rendering, unsupported timers and
        // the normal full-frame timing mode incur no query calls.
        if(!passes||!enabled||!frameActive)return;
        closeQuery();
        const auto j=static_cast<unsigned>(pass);
        if(j>=gpuPassCount||(passMask&(std::uint32_t(1)<<j))){
            frameActive=false;invalidate("invalid pass sequence");return;
        }
        passMask|=std::uint32_t(1)<<j;
        // A targeted diagnostic uses only one elapsed query per frame,
        // reducing query-boundary perturbation on drivers that do not
        // provide additive elapsed intervals for a sequence of passes.
        if(selected==GpuPass::Count||selected==pass){
            beginQuery(GL_TIME_ELAPSED_EXT,slot((head+pending)%capacity,selected==GpuPass::Count?j:0));active=true;
        }
    }
    void end(){
        if(!frameActive)return;
        closeQuery();frameActive=false;
        if(passes&&passMask!=allPasses){invalidate("incomplete pass sequence");return;}
        ++pending;
    }
    void release(){
        if(!created)return;
        end();closeQuery();
        del(GLsizei(capacity*stride),ids.data());ids.fill(0);created=false;enabled=false;
    }
    const std::vector<double>& samples()const{return times;}
    const std::vector<double>& passSamples(GpuPass pass)const{return passTimes[static_cast<unsigned>(pass)];}
    const char* status()const{return reason;}
    std::size_t pendingCount()const{return pending;}
    std::size_t skippedCount()const{return skipped;}
    bool valid()const{return enabled&&!invalid;}
};
} // namespace aincrad_render
