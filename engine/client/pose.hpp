#pragma once
#include "cardinal/vertical_slice.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace aincrad_render {
constexpr float poseTau=6.28318530718f;
inline constexpr float humanCycleDistance=1.5f;
inline constexpr float boarCycleDistance=1.f;
struct ActorPose {
    float heading{},phase{},stride{},attackAge{1.f};
    float step(float offset=0.f)const noexcept {return std::sin(phase+offset)*stride;}
    float swing()const noexcept {return attackAge<.36f?std::sin(3.14159265359f*attackAge/.36f):0.f;}
};
// Presentation-only: derives pose from actual fixed simulation ticks and
// observed damage. No character movement, hit reach, or combat changes.
class ScenePose {
    cardinal::Vec2 lastPlayer{};
    std::array<cardinal::Vec2,3> lastEnemies{};
    std::array<unsigned,3> lastHp{};
    cardinal::Life life{cardinal::Life::Alive};
    bool initialized{};
    static void move(ActorPose& pose,cardinal::Vec2 before,cardinal::Vec2 after,float dt,float distancePerCycle){
        const float dx=after.x-before.x,dz=after.z-before.z,distance=std::hypot(dx,dz);
        if(distance>1.5f){pose.phase=0;pose.stride=0;return;} // spawn/teleport
        if(distance>0.0002f){
            const float target=std::atan2(dx,dz);
            const float turn=std::remainder(target-pose.heading,poseTau);
            pose.heading=std::remainder(pose.heading+std::clamp(turn,-18.f*dt,18.f*dt),poseTau);
            pose.phase=std::fmod(pose.phase+distance*poseTau/distancePerCycle,poseTau);
        }
        const float speed=std::clamp(distance/(std::max(dt,.001f)*3.2f),0.f,1.f);
        pose.stride+=(speed-pose.stride)*std::min(1.f,dt*11.f);
        if(pose.stride<.001f)pose.stride=0;
    }
public:
    ActorPose player;
    float windPhase{};
    std::array<ActorPose,3> enemies{};
    void reset(const cardinal::VerticalSlice& game){
        windPhase=0;player={};player.heading=game.yaw();lastPlayer=game.position();life=game.player().life;
        for(unsigned i=0;i<enemies.size();i++){
            const auto& e=game.enemies()[i];
            enemies[i]={};enemies[i].heading=std::atan2(lastPlayer.x-e.position.x,lastPlayer.z-e.position.z);
            lastEnemies[i]=e.position;lastHp[i]=e.hp;
        }
        initialized=true;
    }
    void tick(const cardinal::VerticalSlice& game,float dt){
        if(!initialized){reset(game);return;}
        if(!(dt>0.f)||!std::isfinite(dt))return;
        dt=std::min(dt,.05f);
        windPhase=std::fmod(windPhase+dt*1.8f,poseTau);
        if(life!=game.player().life&&game.player().life==cardinal::Life::Alive){reset(game);return;}
        move(player,lastPlayer,game.position(),dt,humanCycleDistance);
        player.attackAge=std::min(1.f,player.attackAge+dt);
        bool hit=false;cardinal::Vec2 struck{};
        for(unsigned i=0;i<enemies.size();i++){
            const auto& e=game.enemies()[i];
            move(enemies[i],lastEnemies[i],e.position,dt,boarCycleDistance);
            if(e.hp<lastHp[i]){hit=true;struck=e.position;}
            lastEnemies[i]=e.position;lastHp[i]=e.hp;
        }
        if(hit){player.attackAge=0.f;
            // Face the actual damaged target, including the last blow.
            const float dx=struck.x-game.position().x,dz=struck.z-game.position().z;
            if(std::hypot(dx,dz)>.01f)player.heading=std::atan2(dx,dz);
        }
        life=game.player().life;
        lastPlayer=game.position();
    }
};
} // namespace aincrad_render
