#pragma once
#include <SDL.h>
#ifndef SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#endif
#include <SDL_opengles2.h>
#include <array>
#include <cstddef>
#include <vector>

namespace aincrad_render {
// Optional bounded asynchronous GLES elapsed-time query ring. Results are
// read only after AVAILABLE (never glFinish or blocking result waits).
// Khronos EXT_disjoint_timer_query: a disjoint invalidates clock values.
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
    std::array<GLuint,capacity> ids{};
    std::size_t head{},pending{},skipped{};
    bool active{},enabled{},created{},invalid{};
    const char* reason{"not requested"};
    std::vector<double> times;
    bool disjoint(){
        GLint state{};integer(GL_GPU_DISJOINT_EXT,&state);
        if(state){
            // Entire timing series discarded, including already harvested
            // results, rather than report a selectively sampled fast run.
            invalid=true;enabled=false;times.clear();reason="disjoint clock";
        }
        return state!=0;
    }
public:
    GpuTimer()=default;
    GpuTimer(const GpuTimer&)=delete;GpuTimer& operator=(const GpuTimer&)=delete;
    // Owner explicitly releases with the original context still current.
    void initialize(std::size_t sampleLimit){
        initializeWith(sampleLimit,SDL_GL_ExtensionSupported("GL_EXT_disjoint_timer_query"),SDL_GL_GetProcAddress);
    }
    template<class Loader>
    void initializeWith(std::size_t sampleLimit,bool supported,Loader load){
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
        gen(GLsizei(ids.size()),ids.data());created=true;
        for(const auto id:ids)if(!id){reason="query allocation failed";return;}
        enabled=true;reason="available";
    }
    void beginMeasurement(){
        if(enabled){
            // Establish a fresh disjoint baseline after unmeasured warm-up.
            GLint ignored{};integer(GL_GPU_DISJOINT_EXT,&ignored);
        }
    }
    void poll(){
        if(!enabled||active)return;
        if(disjoint())return;
        while(pending){
            GLuint ready{};available(ids[head],GL_QUERY_RESULT_AVAILABLE_EXT,&ready);
            if(!ready)break;
            GLuint64 ns{};result(ids[head],GL_QUERY_RESULT_EXT,&ns);
            times.push_back(double(ns)/1e6);
            head=(head+1)%capacity;--pending;
        }
        disjoint();
    }
    void begin(){
        if(!enabled)return;
        poll();if(!enabled)return;
        if(pending==capacity){++skipped;return;}
        beginQuery(GL_TIME_ELAPSED_EXT,ids[(head+pending)%capacity]);active=true;
    }
    void end(){
        if(active){endQuery(GL_TIME_ELAPSED_EXT);active=false;++pending;}
    }
    void release(){
        if(!created)return;
        end();
        del(GLsizei(ids.size()),ids.data());ids.fill(0);created=false;enabled=false;
    }
    const std::vector<double>& samples()const{return times;}
    const char* status()const{return reason;}
    std::size_t pendingCount()const{return pending;}
    std::size_t skippedCount()const{return skipped;}
    bool valid()const{return enabled&&!invalid;}
};
} // namespace aincrad_render
