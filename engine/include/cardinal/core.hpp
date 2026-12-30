#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace cardinal {

inline constexpr std::uint16_t floor_count = 100;
inline constexpr std::uint16_t max_skill_proficiency = 1000;
using FloorId = std::uint16_t;

enum class Mode : std::uint8_t { SinglePlayer, PrivateServer, PublicServer };
enum class Life : std::uint8_t { Alive, Defeated, Retired };
enum class DamageResult : std::uint8_t { Ignored, Survived, Defeated, Retired };

// Policy is owned by the session, not by client input, and immutable after creation.
// Retired characters retain a tombstone for audit; never remove files on death.
class Rules final {
public:
    explicit constexpr Rules(Mode mode, bool requestedPermadeath = false) noexcept
        : mode_(mode), permadeath_(mode == Mode::PublicServer || requestedPermadeath) {}
    constexpr Mode mode() const noexcept { return mode_; }
    constexpr bool permadeath() const noexcept { return permadeath_; }
private:
    const Mode mode_;
    const bool permadeath_;
};

struct Character final {
    std::uint64_t id{};
    std::uint32_t level{1};
    std::uint64_t xp{};
    std::uint32_t maxHealth{100};
    std::uint32_t health{100};
    Life life{Life::Alive};
};

DamageResult applyDamage(Character& character, const Rules& rules, std::uint32_t damage) noexcept;
bool respawn(Character& character, const Rules& rules) noexcept;

// XP curve is an original tuning placeholder, not an asserted canon formula.
std::uint64_t nextLevelXp(std::uint32_t level) noexcept;
bool addExperience(Character& character, std::uint64_t amount) noexcept;

// Slot milestones from the supplied setting reference; proficiency independent of level.
constexpr std::uint32_t skillSlots(std::uint32_t level) noexcept {
    return level < 6 ? 2 : level < 12 ? 3 : level < 20 ? 4 : 5 + (level - 20) / 10;
}
struct Skill final {
    std::uint16_t proficiency{};
    bool equipped{};
    bool completed() const noexcept { return proficiency == max_skill_proficiency; }
};
void trainSkill(Skill& skill, std::uint32_t amount) noexcept;
void unequipSkill(Skill& skill, bool preserveWithStorageItem = false) noexcept;

class FloorProgress final {
public:
    constexpr FloorId highestUnlocked() const noexcept { return unlocked_; }
    constexpr bool isUnlocked(FloorId floor) const noexcept { return floor >= 1 && floor <= floor_count && floor <= unlocked_; }
    constexpr bool cleared(FloorId floor) const noexcept { return floor >= 1 && floor <= floor_count && cleared_[floor - 1]; }
    constexpr bool completed() const noexcept { return cleared_[floor_count - 1]; }
    // Only authoritative encounter logic should issue a successful clear.
    bool clearBoss(FloorId floor) noexcept;
private:
    std::array<bool, floor_count> cleared_{};
    FloorId unlocked_{1};
};

enum class WindowMode : std::uint8_t { Windowed, Borderless, Fullscreen };
enum class Quality : std::uint8_t { Low, Medium, High, Ultra };
struct Settings final {
    std::uint16_t width{1920}, height{1080};
    std::uint16_t frameLimit{120}; // 0 = uncapped
    WindowMode windowMode{WindowMode::Borderless};
    Quality quality{Quality::High};
    bool vsync{true};
    bool subtitles{true};
    bool invertY{false};
    std::uint16_t renderScale{100}; // percent
    std::uint16_t fov{75};
    std::uint16_t sensitivity{100}; // percent
    std::uint8_t masterVolume{100}, musicVolume{75}, effectsVolume{100}, dialogueVolume{100};
    bool valid() const noexcept;
};

// Fixed simulation time quantum; cap catch-up after a stalled frame.
// Render frequency is independent of simulation tick frequency.
class SimulationClock final {
public:
    static constexpr std::uint64_t tickNs = 16'666'667;
    static constexpr std::uint32_t maxCatchUp = 8;
    std::uint32_t advance(std::uint64_t elapsedNs) noexcept;
    constexpr std::uint64_t ticks() const noexcept { return ticks_; }
    double interpolation() const noexcept;
private:
    std::uint64_t remainder_{};
    std::uint64_t ticks_{};
};

} // namespace cardinal
