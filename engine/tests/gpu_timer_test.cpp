#define SDL_MAIN_HANDLED
#include "../client/gpu_timer.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
using aincrad_render::GpuTimer;
namespace {
bool ready{},disjoint{},missing{},active{};
int counterBits=64,allocated{},deleted{},reads{},begins{},ends{};
GLuint activeId{};
void GL_APIENTRY gen(GLsizei n,GLuint* ids){allocated=n;for(int i=0;i<n;i++)ids[i]=GLuint(i+1);}
void GL_APIENTRY del(GLsizei n,const GLuint*){assert(!active);deleted+=n;}
void GL_APIENTRY begin(GLenum target,GLuint id){assert(target==GL_TIME_ELAPSED_EXT&&!active&&id>0);active=true;activeId=id;++begins;}
void GL_APIENTRY end(GLenum target){assert(target==GL_TIME_ELAPSED_EXT&&active);active=false;++ends;}
void GL_APIENTRY bits(GLenum target,GLenum p,GLint* out){assert(target==GL_TIME_ELAPSED_EXT&&p==GL_QUERY_COUNTER_BITS_EXT);*out=counterBits;}
void GL_APIENTRY avail(GLuint id,GLenum p,GLuint* out){assert(id>0&&p==GL_QUERY_RESULT_AVAILABLE_EXT);*out=ready;}
void GL_APIENTRY result(GLuint id,GLenum p,GLuint64* out){assert(id>0&&p==GL_QUERY_RESULT_EXT&&ready);++reads;*out=2000000;}
void GL_APIENTRY integer(GLenum p,GLint* out){assert(p==GL_GPU_DISJOINT_EXT);*out=disjoint;disjoint=false;}
void* proc(const char* name){
    if(std::strcmp(name,"glGenQueriesEXT")==0)return reinterpret_cast<void*>(gen);
    if(std::strcmp(name,"glDeleteQueriesEXT")==0)return reinterpret_cast<void*>(del);
    if(std::strcmp(name,"glBeginQueryEXT")==0)return reinterpret_cast<void*>(begin);
    if(std::strcmp(name,"glEndQueryEXT")==0)return reinterpret_cast<void*>(end);
    if(std::strcmp(name,"glGetQueryivEXT")==0)return reinterpret_cast<void*>(bits);
    if(std::strcmp(name,"glGetQueryObjectuivEXT")==0)return reinterpret_cast<void*>(avail);
    if(std::strcmp(name,"glGetQueryObjectui64vEXT")==0)return missing?nullptr:reinterpret_cast<void*>(result);
    if(std::strcmp(name,"glGetIntegerv")==0)return reinterpret_cast<void*>(integer);
    return nullptr;
}
}
int main(){
    GpuTimer absent;absent.initializeWith(60,false,proc);assert(!absent.valid()&&allocated==0);
    GpuTimer unsupported;missing=true;unsupported.initializeWith(60,true,proc);assert(!unsupported.valid()&&allocated==0);missing=false;
    GpuTimer zero;counterBits=0;zero.initializeWith(60,true,proc);assert(!zero.valid()&&allocated==0);counterBits=64;
    GpuTimer timer;timer.initializeWith(100,true,proc);assert(timer.valid()&&allocated==16);
    disjoint=true;timer.beginMeasurement();assert(timer.valid()); // clears warm-up clock change
    for(int i=0;i<16;i++){timer.begin();assert(activeId==GLuint(i+1));timer.end();}
    assert(timer.pendingCount()==16&&reads==0&&begins==16&&ends==16);
    timer.begin();timer.end();assert(timer.skippedCount()==1&&begins==16&&reads==0);
    ready=true;timer.begin();assert(reads==16&&activeId==1);timer.end();timer.poll();
    assert(timer.samples().size()==17&&timer.samples()[0]==2.0&&timer.pendingCount()==0);
    disjoint=true;timer.poll();assert(!timer.valid()&&timer.samples().empty());
    timer.begin();timer.end();assert(begins==17&&ends==17);
    timer.release();assert(deleted==16);timer.release();assert(deleted==16);
    std::cout<<"Asynchronous query ring availability, wrap, saturation, disjoint and fallbacks passed\n";
}
