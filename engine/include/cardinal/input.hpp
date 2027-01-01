#pragma once
#include "cardinal/vertical_slice.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace cardinal {
// A shared pixel-space touch layout mapped from normalized SDL coordinates.
// Safe insets are injectable and tested; native mobile backends must supply
// real platform insets when packaged (SDL2 does not expose that API).
enum class TouchAction { None, Move, Orbit, Attack, Sprint, Respawn, Menu, View };
struct TouchInsets {int left{},top{},right{},bottom{};};
struct TouchButton {float x{},y{},radius{},hitRadius{};};
class TouchLayout {
    int width_,height_;
    TouchInsets insets_;
    float safeWidth_,safeHeight_;
public:
    explicit TouchLayout(int width=960,int height=600,TouchInsets safe={}) noexcept:
        width_(std::max(1,width)),height_(std::max(1,height)){
        insets_.left=std::clamp(safe.left,0,width_-1);
        insets_.right=std::clamp(safe.right,0,width_-1-insets_.left);
        insets_.top=std::clamp(safe.top,0,height_-1);
        insets_.bottom=std::clamp(safe.bottom,0,height_-1-insets_.top);
        safeWidth_=float(width_-insets_.left-insets_.right);
        safeHeight_=float(height_-insets_.top-insets_.bottom);
    }
    bool same(const TouchLayout& other)const noexcept{
        return width_==other.width_&&height_==other.height_&&insets_.left==other.insets_.left&&insets_.right==other.insets_.right&&insets_.top==other.insets_.top&&insets_.bottom==other.insets_.bottom;
    }
    TouchButton button(TouchAction action)const noexcept{
        float x=0,y=0,r=0,hit=0;
        switch(action){
        case TouchAction::Move:x=.19f;y=.77f;r=.112f;hit=.158f;break;
        case TouchAction::Attack:x=.90f;y=.80f;r=.073f;hit=.097f;break;
        case TouchAction::Sprint:x=.69f;y=.82f;r=.058f;hit=.077f;break;
        case TouchAction::Respawn:x=.51f;y=.91f;r=.045f;hit=.045f;break;
        case TouchAction::Menu:x=.94f;y=.09f;r=.045f;hit=.045f;break;
        case TouchAction::View:x=.86f;y=.22f;r=.055f;hit=.055f;break;
        default:return {};
        }
        const float edge=std::min(safeWidth_,safeHeight_);
        return {float(insets_.left)+x*safeWidth_,float(insets_.top)+y*safeHeight_,r*edge,hit*edge};
    }
    std::array<float,2> point(float x,float y)const noexcept{
        return {float(insets_.left)+x*safeWidth_,float(insets_.top)+y*safeHeight_};
    }
    TouchAction region(float nx,float ny)const noexcept {
        if(!std::isfinite(nx)||!std::isfinite(ny))return TouchAction::None;
        const float x=nx*width_,y=ny*height_;
        const float u=(x-insets_.left)/safeWidth_,v=(y-insets_.top)/safeHeight_;
        if(u<0||u>1||v<0||v>1)return TouchAction::None;
        // Navigation and respawn use the painted circle, no invisible
        // expanded hit area. Other buttons have modest intentional padding.
        for(auto action:{TouchAction::Menu,TouchAction::View,TouchAction::Respawn,TouchAction::Attack,TouchAction::Sprint,TouchAction::Move}){
            const auto b=button(action);const float dx=x-b.x,dy=y-b.y;
            if(dx*dx+dy*dy<=b.hitRadius*b.hitRadius)return action;
        }
        if(u>.45f&&v>.17f&&v<=.68f)return TouchAction::Orbit;
        return TouchAction::None;
    }
};
// Attack and respawn are held controls plus a single pending edge.
// Multiple presses before the next real tick coalesce; the simulation
// still owns cooldowns, eligibility and any held-to-repeat behavior.
// Each input source owns its own latch so disconnecting it cannot
// discard another source's intent.
class ActionEdges {
public:
    void attack() noexcept {attack_=true;}
    void respawn() noexcept {respawn_=true;}
    void clear() noexcept {attack_=respawn_=false;}
    void consume(ControlFrame& out) noexcept {
        out.attack=out.attack||attack_;
        out.respawn=out.respawn||respawn_;
        clear();
    }
private:
    bool attack_{},respawn_{};
};
// Each analog control has one owner until release. A second touch is
// tracked as None and does not silently become a joystick later.
class TouchInput {
public:
    void setLayout(const TouchLayout& layout)noexcept{
        if(!layout_.same(layout)){clear();layout_=layout;}
    }
    const TouchLayout& layout()const noexcept{return layout_;}
    static TouchAction region(float x,float y)noexcept{return TouchLayout{}.region(x,y);}
    void down(std::int64_t id,float x,float y) noexcept {
        if(!valid(x,y))return;
        for(const auto& f:fingers_)if(f.active&&f.id==id)return;
        auto action=layout_.region(x,y);
        if(action==TouchAction::Move||action==TouchAction::Orbit)
            for(const auto& f:fingers_)if(f.active&&f.action==action){action=TouchAction::None;break;}
        for(auto& f:fingers_)if(!f.active){
            f={true,id,action,x,y,x,y};
            if(f.action==TouchAction::Menu)menu_=true;
            if(f.action==TouchAction::View)view_=true;
            if(f.action==TouchAction::Attack)edges_.attack();
            if(f.action==TouchAction::Respawn)edges_.respawn();
            return;
        }
    }
    void motion(std::int64_t id,float x,float y) noexcept {
        if(!valid(x,y))return;
        for(auto& f:fingers_)if(f.active&&f.id==id){
            if(f.action==TouchAction::Orbit)orbit_=std::clamp(orbit_+(x-f.x)*15.f,-1.f,1.f);
            f.x=x;f.y=y;
        }
    }
    void up(std::int64_t id) noexcept {for(auto& f:fingers_)if(f.id==id)f.active=false;}
    void clear() noexcept {for(auto& f:fingers_)f.active=false;orbit_=0;menu_=view_=false;edges_.clear();}
    bool consumeMenu() noexcept {bool v=menu_;menu_=false;return v;}
    bool consumeView() noexcept {bool v=view_;view_=false;return v;}
    ControlFrame controls() noexcept {
        ControlFrame out{};out.orbit=orbit_;orbit_=0;
        for(auto& f:fingers_)if(f.active){
            switch(f.action){
            case TouchAction::Move:{
                // Floating-stick origin anchored at touch start.
                float x=std::clamp((f.x-f.startX)/.14f,-1.f,1.f);
                float y=std::clamp((f.startY-f.y)/.18f,-1.f,1.f);
                out.strafe=x;out.forward=y;break;}
            case TouchAction::Attack:out.attack=true;break;
            case TouchAction::Sprint:out.sprint=true;break;
            case TouchAction::Respawn:out.respawn=true;break;
            default:break;
            }
        }
        edges_.consume(out);
        return out;
    }
private:
    struct Finger{bool active{};std::int64_t id{};TouchAction action{};float startX{},startY{},x{},y{};};
    static bool valid(float x,float y) noexcept{return std::isfinite(x)&&std::isfinite(y)&&x>=0&&x<=1&&y>=0&&y<=1;}
    TouchLayout layout_{};
    std::array<Finger,10> fingers_{};
    float orbit_{};
    bool menu_{},view_{};
    ActionEdges edges_{};
};
inline float analogAxis(std::int16_t raw) noexcept{
    const float v=std::clamp(float(raw)/32767.f,-1.f,1.f),a=std::abs(v);
    return a<.18f?0.f:std::copysign((a-.18f)/.82f,v);
}
inline ControlFrame combineControls(ControlFrame a,ControlFrame b) noexcept{
    return {std::clamp(a.forward+b.forward,-1.f,1.f),std::clamp(a.strafe+b.strafe,-1.f,1.f),
      std::clamp(a.orbit+b.orbit,-1.f,1.f),a.attack||b.attack,a.sprint||b.sprint,a.respawn||b.respawn};
}
}
