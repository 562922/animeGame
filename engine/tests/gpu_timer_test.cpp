#define SDL_MAIN_HANDLED
#include "../client/gpu_timer.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
using aincrad_render::GpuTimer;
using aincrad_render::GpuPass;
using aincrad_render::gpuPassCount;
namespace {
bool ready{},disjoint{},missing{},active{},labelValues{};
GLuint blockedId{};
int counterBits=64,allocated{},deleted{},reads{},begins{},ends{};
GLuint activeId{};
void GL_APIENTRY gen(GLsizei n,GLuint* ids){allocated=n;for(int i=0;i<n;i++)ids[i]=GLuint(i+1);}
void GL_APIENTRY del(GLsizei n,const GLuint*){assert(!active);deleted+=n;}
void GL_APIENTRY begin(GLenum target,GLuint id){assert(target==GL_TIME_ELAPSED_EXT&&!active&&id>0);active=true;activeId=id;++begins;}
void GL_APIENTRY end(GLenum target){assert(target==GL_TIME_ELAPSED_EXT&&active);active=false;++ends;}
void GL_APIENTRY bits(GLenum target,GLenum p,GLint* out){assert(target==GL_TIME_ELAPSED_EXT&&p==GL_QUERY_COUNTER_BITS_EXT);*out=counterBits;}
void GL_APIENTRY avail(GLuint id,GLenum p,GLuint* out){assert(id>0&&p==GL_QUERY_RESULT_AVAILABLE_EXT);*out=ready&&id!=blockedId;}
void GL_APIENTRY result(GLuint id,GLenum p,GLuint64* out){assert(id>0&&p==GL_QUERY_RESULT_EXT&&ready&&id!=blockedId);++reads;*out=labelValues?GLuint64(id)*1000000:2000000;}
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
    // Opt-in pass mode: each query ID belongs to its labelled stage.
    // Reversed stage order emulates a reordering such as sky-first.
    ready=false;labelValues=true;begins=ends=reads=deleted=0;
    GpuTimer passTimer;passTimer.initializeWith(100,true,proc,true);
    assert(passTimer.valid()&&allocated==int(16*gpuPassCount));
    const auto frame=[&](bool reversed){
        passTimer.begin();
        for(unsigned k=1;k<gpuPassCount;k++){
            const unsigned j=reversed?unsigned(gpuPassCount)-k:k;
            passTimer.stage(static_cast<GpuPass>(j));
        }
        passTimer.end();
    };
    for(int i=0;i<16;i++)frame(i&1);
    assert(passTimer.pendingCount()==16&&begins==int(16*gpuPassCount)&&begins==ends&&reads==0&&!active);
    frame(false);assert(passTimer.skippedCount()==1&&begins==int(16*gpuPassCount));
    // All-or-nothing alignment: first stage is ready, last one is not.
    ready=true;blockedId=GLuint(gpuPassCount);passTimer.poll();
    assert(reads==0&&passTimer.samples().empty()&&passTimer.pendingCount()==16);
    blockedId=0;passTimer.poll();
    assert(passTimer.samples().size()==16&&reads==int(16*gpuPassCount)&&passTimer.pendingCount()==0);
    for(unsigned j=0;j<gpuPassCount;j++){
        const auto& samples=passTimer.passSamples(static_cast<GpuPass>(j));
        assert(samples.size()==16&&samples.front()==double(j+1)&&samples.back()==double(15*gpuPassCount+j+1));
    }
    assert(passTimer.samples().front()==double(gpuPassCount*(gpuPassCount+1)/2));
    frame(true);passTimer.poll();assert(passTimer.samples().size()==17);
    for(unsigned j=0;j<gpuPassCount;j++)assert(passTimer.passSamples(static_cast<GpuPass>(j)).back()==double(j+1));
    disjoint=true;passTimer.poll();assert(!passTimer.valid()&&passTimer.samples().empty());
    for(unsigned j=0;j<gpuPassCount;j++)assert(passTimer.passSamples(static_cast<GpuPass>(j)).empty());
    passTimer.release();assert(deleted==int(16*gpuPassCount));passTimer.release();
    assert(deleted==int(16*gpuPassCount));
    GpuTimer incomplete;incomplete.initializeWith(60,true,proc,true);
    incomplete.begin();incomplete.stage(GpuPass::Sky);incomplete.end();
    assert(!incomplete.valid()&&!active&&incomplete.samples().empty());incomplete.release();
    GpuTimer duplicate;duplicate.initializeWith(60,true,proc,true);
    duplicate.begin();duplicate.stage(GpuPass::Sky);duplicate.stage(GpuPass::Sky);
    assert(!duplicate.valid()&&!active&&duplicate.samples().empty());duplicate.release();
    // One targeted stage per frame uses only the original 16 IDs.
    const int before=begins;GpuTimer selected;selected.initializeWith(60,true,proc,true,GpuPass::Sky);
    assert(selected.valid()&&allocated==16);selected.begin();
    for(unsigned j=1;j<gpuPassCount;j++)selected.stage(static_cast<GpuPass>(j));
    selected.end();selected.poll();
    assert(begins==before+1&&selected.samples().size()==1&&selected.passSamples(GpuPass::Sky).size()==1);
    assert(selected.passSamples(GpuPass::Actors).empty()&&selected.samples()[0]==selected.passSamples(GpuPass::Sky)[0]);
    selected.release();
    GpuTimer unavailable;unavailable.initializeWith(60,false,proc,true);
    unavailable.begin();unavailable.stage(GpuPass::Sky);unavailable.end();assert(!unavailable.valid()&&!active);
    std::cout<<"Pass query alignment, stage order, no nesting, frame saturation, wrap and disjoint invalidation passed\n";

}
