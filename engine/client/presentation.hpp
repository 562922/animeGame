#pragma once
#include "pose.hpp"

namespace aincrad_render {
// Rendering consumes only these compact, read-only snapshots, never writes
// interpolated transforms back into the authoritative 60 Hz simulation.
struct DrawEnemy {
    cardinal::Vec2 position{};
    ActorPose pose{};
    unsigned maxHp{};
    bool visible{};
};
struct DrawSnapshot {
    cardinal::Vec2 position{};
    float yaw{},windPhase{};
    cardinal::Life life{cardinal::Life::Alive};
    ActorPose player{};
    std::array<DrawEnemy,3> enemies{};
};
inline DrawSnapshot capture(const cardinal::VerticalSlice& game,const ScenePose& pose){
    DrawSnapshot s{game.position(),game.yaw(),pose.windPhase,game.player().life,pose.player,{}};
    for(unsigned i=0;i<s.enemies.size();i++){
        const auto& e=game.enemies()[i];
        s.enemies[i]={e.position,pose.enemies[i],e.maxHp,e.hp>0};
    }
    return s;
}
inline float linear(float a,float b,float t)noexcept{return a+(b-a)*t;}
inline float shortAngle(float a,float b,float t)noexcept{
    return std::remainder(a+std::remainder(b-a,poseTau)*t,poseTau);
}
inline cardinal::Vec2 blendPosition(cardinal::Vec2 a,cardinal::Vec2 b,float t)noexcept{
    return {linear(a.x,b.x,t),linear(a.z,b.z,t)};
}
inline bool jumped(cardinal::Vec2 a,cardinal::Vec2 b)noexcept{
    return std::hypot(a.x-b.x,a.z-b.z)>1.5f;
}
inline ActorPose blendPose(const ActorPose& a,const ActorPose& b,float t)noexcept{
    // New combat animation starts immediately; never interpolate backward
    // from a completed attack to a newly registered hit.
    const bool newAttack=b.attackAge<a.attackAge;
    return {newAttack?b.heading:shortAngle(a.heading,b.heading,t),
        shortAngle(a.phase,b.phase,t),linear(a.stride,b.stride,t),
        newAttack?b.attackAge:linear(a.attackAge,b.attackAge,t)};
}
class Presentation {
    DrawSnapshot previous_{},current_{};
    bool ready_{};
public:
    void clear()noexcept{ready_=false;}
    void reset(const DrawSnapshot& s)noexcept{previous_=current_=s;ready_=true;}
    void reset(const cardinal::VerticalSlice& game,const ScenePose& pose)noexcept{reset(capture(game,pose));}
    void advance(const DrawSnapshot& s)noexcept{
        // Life changes, teleports and fresh session boundaries must not
        // show a ghost crossing the map or an old attack at the new spawn.
        if(!ready_||s.life!=current_.life||jumped(s.position,current_.position)){reset(s);return;}
        previous_=current_;current_=s;
        for(unsigned i=0;i<s.enemies.size();i++){
            const auto& old=previous_.enemies[i];const auto& now=current_.enemies[i];
            if(old.visible!=now.visible||jumped(old.position,now.position))previous_.enemies[i]=now;
        }
    }
    void advance(const cardinal::VerticalSlice& game,const ScenePose& pose)noexcept{advance(capture(game,pose));}
    DrawSnapshot sample(float alpha)const noexcept{
        if(!std::isfinite(alpha)||alpha>=1.f)return current_;
        const float t=std::clamp(alpha,0.f,1.f);
        DrawSnapshot out=current_; // all discrete state is current
        out.position=blendPosition(previous_.position,current_.position,t);
        out.yaw=shortAngle(previous_.yaw,current_.yaw,t);
        out.windPhase=shortAngle(previous_.windPhase,current_.windPhase,t);
        out.player=blendPose(previous_.player,current_.player,t);
        for(unsigned i=0;i<out.enemies.size();i++){
            const auto& a=previous_.enemies[i];const auto& b=current_.enemies[i];
            if(!b.visible)continue;
            out.enemies[i].position=blendPosition(a.position,b.position,t);
            out.enemies[i].pose=blendPose(a.pose,b.pose,t);
        }
        return out;
    }
};
} // namespace aincrad_render
