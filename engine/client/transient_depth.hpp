#pragma once
#include <SDL.h>
#ifndef SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#endif
#include <SDL_opengles2.h>
#include <cstdint>

namespace aincrad_render {
// Only the private scaled scene depth renderbuffer is transient. The
// caller invokes this at the end of that bound framebuffer's world pass,
// before binding another framebuffer and sampling its color texture.
class TransientDepth {
    using DiscardProc=void (GL_APIENTRYP)(GLenum,GLsizei,const GLenum*);
    DiscardProc discard{};
    const char* api{"unavailable"};
    bool requested{false};
    std::uint64_t calls{};
public:
    template<class Loader>
    void load(bool gles3,bool ext,Loader proc){
        discard=nullptr;api="unavailable";calls=0;
        if(gles3){
            discard=reinterpret_cast<DiscardProc>(proc("glInvalidateFramebuffer"));
            if(discard){api="GLES3 core";return;}
        }
        if(ext){
            discard=reinterpret_cast<DiscardProc>(proc("glDiscardFramebufferEXT"));
            if(discard)api="EXT";
        }
    }
    void request(bool enabled){requested=enabled;}
    bool enabled()const{return requested;}
    bool available()const{return discard!=nullptr;}
    const char* path()const{return api;}
    std::uint64_t count()const{return calls;}
    void finishScaledScene(bool scaled){
        if(!requested||!discard||!scaled)return;
        const GLenum attachment=GL_DEPTH_ATTACHMENT;
        discard(GL_FRAMEBUFFER,1,&attachment);
        ++calls;
    }
};
} // namespace aincrad_render
