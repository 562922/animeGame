#pragma once
#include "cardinal/vertical_slice.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace cardinal {
// Platform-independent normalized touch controls. Each finger owns its
// control until release; no global "last finger" state.
enum class TouchAction { None, Move, Orbit, Attack, Sprint, Respawn, Menu };
class TouchInput {
public:
    static TouchAction region(float x,float y) noexcept {
        if(x>.88f&&y<.18f)return TouchAction::Menu;
        if(x<.42f&&y>.48f)return TouchAction::Move;
        if(x>.78f&&y>.63f)return TouchAction::Attack;
        if(x>.59f&&x<=.78f&&y>.68f)return TouchAction::Sprint;
        if(x>.43f&&x<=.59f&&y>.82f)return TouchAction::Respawn;
        if(x>.45f&&y>.17f&&y<=.68f)return TouchAction::Orbit;
        return TouchAction::None;
    }
    void down(std::int64_t id,float x,float y) noexcept {
        if(!valid(x,y))return;
        up(id);
        for(auto& f:fingers_)if(!f.active){
            f={true,id,region(x,y),x,y,x,y};
            if(f.action==TouchAction::Menu)menu_=true;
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
    void clear() noexcept {for(auto& f:fingers_)f.active=false;orbit_=0;menu_=false;}
    bool consumeMenu() noexcept {bool v=menu_;menu_=false;return v;}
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
        return out;
    }
private:
    struct Finger{bool active{};std::int64_t id{};TouchAction action{};float startX{},startY{},x{},y{};};
    static bool valid(float x,float y) noexcept{return std::isfinite(x)&&std::isfinite(y)&&x>=0&&x<=1&&y>=0&&y<=1;}
    std::array<Finger,10> fingers_{};
    float orbit_{};
    bool menu_{};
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
