#include "../client/transient_depth.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string_view>
using namespace aincrad_render;

static unsigned coreCalls{},extCalls{},coreLoads{},extLoads{};
static void GL_APIENTRY coreDiscard(GLenum target,GLsizei count,const GLenum* attachments){
    assert(target==GL_FRAMEBUFFER&&count==1&&attachments[0]==GL_DEPTH_ATTACHMENT);
    ++coreCalls;
}
static void GL_APIENTRY extDiscard(GLenum target,GLsizei count,const GLenum* attachments){
    assert(target==GL_FRAMEBUFFER&&count==1&&attachments[0]==GL_DEPTH_ATTACHMENT);
    ++extCalls;
}
int main(){
    TransientDepth hint;
    bool corePresent=true,extPresent=true;
    const auto load=[&](const char* name)->void*{
        const std::string_view n{name};
        if(n=="glInvalidateFramebuffer"){++coreLoads;return corePresent?reinterpret_cast<void*>(coreDiscard):nullptr;}
        assert(n=="glDiscardFramebufferEXT");++extLoads;
        return extPresent?reinterpret_cast<void*>(extDiscard):nullptr;
    };
    // Dispatch must not be attempted for unadvertised features even
    // when a platform returns a non-null symbol for every function.
    hint.load(false,false,load);assert(!hint.available()&&coreLoads==0&&extLoads==0);
    hint.finishScaledScene(true);assert(hint.count()==0);
    hint.load(true,true,load);assert(!hint.enabled());hint.finishScaledScene(true);assert(hint.count()==0);hint.request(true);assert(hint.available()&&std::strcmp(hint.path(),"GLES3 core")==0&&coreLoads==1&&extLoads==0);
    hint.finishScaledScene(false);assert(hint.count()==0&&coreCalls==0);
    hint.finishScaledScene(true);assert(hint.count()==1&&coreCalls==1);
    hint.request(false);hint.finishScaledScene(true);assert(hint.count()==1&&coreCalls==1);
    hint.request(true);
    hint.load(false,true,load);assert(hint.available()&&std::strcmp(hint.path(),"EXT")==0&&coreLoads==1&&extLoads==1);
    hint.finishScaledScene(true);assert(hint.count()==1&&extCalls==1);
    corePresent=false;
    hint.load(true,true,load);assert(hint.available()&&std::strcmp(hint.path(),"EXT")==0);
    hint.finishScaledScene(true);assert(hint.count()==1&&extCalls==2);
    extPresent=false;
    hint.load(false,true,load);assert(!hint.available());
    hint.finishScaledScene(true);assert(hint.count()==0&&extCalls==2);
    hint.load(true,false,load);assert(!hint.available());
    hint.finishScaledScene(true);assert(hint.count()==0&&coreCalls==1);
    std::cout<<"Transient scaled depth: core/EXT routing, unsupported/disabled/direct no-op, exact single depth attachment PASS\n";
}
