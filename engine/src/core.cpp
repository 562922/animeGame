#include "cardinal/core.hpp"
#include <algorithm>

namespace cardinal {
DamageResult applyDamage(Character& c, const Rules& rules, std::uint32_t damage) noexcept {
    if (c.life != Life::Alive || damage == 0) return DamageResult::Ignored;
    if (damage < c.health) {
        c.health -= damage;
        return DamageResult::Survived;
    }
    c.health = 0;
    c.life = rules.permadeath() ? Life::Retired : Life::Defeated;
    return c.life == Life::Retired ? DamageResult::Retired : DamageResult::Defeated;
}

bool respawn(Character& c, const Rules& rules) noexcept {
    if (rules.permadeath() || c.life != Life::Defeated || c.maxHealth == 0) return false;
    c.health = c.maxHealth;
    c.life = Life::Alive;
    return true;
}

std::uint64_t nextLevelXp(std::uint32_t level) noexcept {
    return static_cast<std::uint64_t>(std::max(1u, level)) * 100;
}

bool addExperience(Character& c, std::uint64_t amount) noexcept {
    if (c.life != Life::Alive || c.level == 0 || c.level == std::numeric_limits<std::uint32_t>::max()) return false;
    // Saturation avoids wrapping unsigned input. A binary search avoids an
    // unbounded loop for large XP awards. Sum 100*(level + ... + level+n-1)
    // fits only for some ranges, so compare via division before multiplication.
    const auto room = std::numeric_limits<std::uint64_t>::max() - c.xp;
    const auto available = c.xp + std::min(room, amount);
    const auto affordable = [=](std::uint64_t n) {
        if (n == 0) return true;
        std::uint64_t a = n, b = 2ULL * c.level + n - 1;
        if ((a & 1) == 0) a /= 2; else b /= 2;
        return a <= (available / 100) / b;
    };
    std::uint64_t lo = 0, hi = std::numeric_limits<std::uint32_t>::max() - c.level;
    while (lo < hi) {
        const auto mid = lo + (hi - lo + 1) / 2;
        if (affordable(mid)) lo = mid; else hi = mid - 1;
    }
    std::uint64_t a = lo, b = 2ULL * c.level + lo - 1;
    if ((a & 1) == 0) a /= 2; else b /= 2;
    const auto cost = lo == 0 ? 0ULL : a * b * 100;
    c.level += static_cast<std::uint32_t>(lo);
    c.xp = c.level == std::numeric_limits<std::uint32_t>::max() ? 0 : available - cost;
    return lo != 0;
}

void trainSkill(Skill& skill, std::uint32_t amount) noexcept {
    if (!skill.equipped) return;
    const auto current = std::min<std::uint32_t>(skill.proficiency, max_skill_proficiency);
    skill.proficiency = static_cast<std::uint16_t>(current + std::min<std::uint32_t>(max_skill_proficiency - current, amount));
}

void unequipSkill(Skill& skill, bool preserveWithStorageItem) noexcept {
    skill.equipped = false;
    if (!preserveWithStorageItem) skill.proficiency = 0;
}

bool FloorProgress::clearBoss(FloorId floor) noexcept {
    if (floor < 1 || floor > floor_count || !isUnlocked(floor) || cleared(floor)) return false;
    cleared_[floor - 1] = true;
    if (floor == unlocked_ && floor < floor_count) ++unlocked_;
    return true;
}

bool Settings::valid() const noexcept {
    return width >= 640 && width <= 7680 && height >= 360 && height <= 4320 &&
           (frameLimit == 0 || (frameLimit >= 30 && frameLimit <= 480)) &&
           windowMode <= WindowMode::Fullscreen && quality <= Quality::Ultra &&
           renderScale >= 50 && renderScale <= 200 && fov >= 50 && fov <= 120 &&
           sensitivity >= 1 && sensitivity <= 400 && masterVolume <= 100 &&
           musicVolume <= 100 && effectsVolume <= 100 && dialogueVolume <= 100;
}

std::uint32_t SimulationClock::advance(std::uint64_t elapsedNs) noexcept {
    remainder_ += std::min(elapsedNs, tickNs * maxCatchUp);
    const auto steps = static_cast<std::uint32_t>(remainder_ / tickNs);
    remainder_ %= tickNs;
    ticks_ += steps;
    return steps;
}

double SimulationClock::interpolation() const noexcept {
    return static_cast<double>(remainder_) / static_cast<double>(tickNs);
}
} // namespace cardinal
