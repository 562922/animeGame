#pragma once
#include "cardinal/core.hpp"
#include <array>
#include <cmath>
#include <optional>
namespace cardinal {
struct Vec2 { float x{}, z{}; };
struct ControlFrame { float forward{}, strafe{}, orbit{}; bool attack{}, sprint{}, respawn{}; };
struct EnemyState { Vec2 position{}, spawn{}; unsigned hp{40}, maxHp{40}; float attackCooldown{}; };
class VerticalSlice final {
public:
    explicit VerticalSlice(bool permadeath);
    void tick(ControlFrame input, float dt) noexcept;
    const Character& player() const noexcept { return player_; }
    const auto& enemies() const noexcept { return enemies_; }
    const Vec2& position() const noexcept { return position_; }
    float yaw() const noexcept { return yaw_; }
    bool finished() const noexcept { return floor_.cleared(1); }
    bool permadeath() const noexcept { return rules_.permadeath(); }
    unsigned defeats() const noexcept { return defeats_; }
private:
    Rules rules_;
    Character player_{1};
    FloorProgress floor_;
    Vec2 position_{};
    float yaw_{}, attackCooldown_{};
    unsigned defeats_{};
    std::array<EnemyState,3> enemies_{};
};
}
