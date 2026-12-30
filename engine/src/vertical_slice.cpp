#include "cardinal/vertical_slice.hpp"
#include <algorithm>
namespace cardinal {
namespace {
float length(Vec2 v) noexcept { return std::sqrt(v.x*v.x+v.z*v.z); }
constexpr float boundary=24.0f;
}
VerticalSlice::VerticalSlice(bool permadeath):rules_(Mode::SinglePlayer,permadeath) {
    enemies_[0]={{-4,6},{-4,6},40,40,0};
    enemies_[1]={{5,10},{5,10},40,40,0};
    enemies_[2]={{0,19},{0,19},100,100,0};
}
void VerticalSlice::tick(ControlFrame in,float dt) noexcept {
    if(!std::isfinite(dt)||dt<=0) return;
    dt=std::min(dt,0.05f);
    if(!std::isfinite(in.forward)||!std::isfinite(in.strafe)||!std::isfinite(in.orbit)) return;
    yaw_=std::remainder(yaw_+std::clamp(in.orbit,-1.f,1.f)*2.2f*dt,6.2831853f);
    if(player_.life!=Life::Alive){
        if(in.respawn&&respawn(player_,rules_)) {position_={}; attackCooldown_=0;}
        return;
    }
    const float f=std::clamp(in.forward,-1.f,1.f), s=std::clamp(in.strafe,-1.f,1.f);
    Vec2 vel{std::sin(yaw_)*f+std::cos(yaw_)*s,std::cos(yaw_)*f-std::sin(yaw_)*s};
    const float speed=(in.sprint?7.f:4.3f)*dt/std::max(1.f,length(vel));
    position_.x=std::clamp(position_.x+vel.x*speed,-boundary,boundary);
    position_.z=std::clamp(position_.z+vel.z*speed,-boundary,boundary);
    attackCooldown_=std::max(0.f,attackCooldown_-dt);
    if(in.attack&&attackCooldown_<=0){
        EnemyState* target=nullptr;float best=2.6f;
        for(auto& e:enemies_) if(e.hp){
            float d=length({e.position.x-position_.x,e.position.z-position_.z});
            if(d<best){best=d;target=&e;}
        }
        if(target){
            target->hp-=std::min(target->hp,25u);
            attackCooldown_=0.46f;
            if(!target->hp){++defeats_;addExperience(player_,60);}
        }
    }
    for(auto& e:enemies_) if(e.hp){
        Vec2 d{position_.x-e.position.x,position_.z-e.position.z};
        const auto dist=length(d);
        if(dist<8.f&&dist>1.45f){
            const float step=std::min(dist-1.45f,2.0f*dt);
            e.position.x+=d.x/dist*step;e.position.z+=d.z/dist*step;
        }
        e.attackCooldown=std::max(0.f,e.attackCooldown-dt);
        if(dist<1.8f&&e.attackCooldown<=0.f){
            applyDamage(player_,rules_,e.maxHp==100?12:5);e.attackCooldown=1.1f;
            if(player_.life!=Life::Alive)break;
        }
    }
    if(defeats_==enemies_.size())floor_.clearBoss(1);
}
}
