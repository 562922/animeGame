#include "cardinal/core.hpp"
#include <cassert>
#include <iostream>

using namespace cardinal;

int main() {
    for (Mode mode : {Mode::SinglePlayer, Mode::PrivateServer, Mode::PublicServer}) {
        for (bool selected : {false, true}) {
            const Rules rules(mode, selected);
            const bool permanent = selected || mode == Mode::PublicServer;
            assert(rules.permadeath() == permanent);
            Character p{1};
            assert(applyDamage(p, rules, 0) == DamageResult::Ignored);
            assert(applyDamage(p, rules, 1) == DamageResult::Survived);
            assert(applyDamage(p, rules, 1000) == (permanent ? DamageResult::Retired : DamageResult::Defeated));
            assert(p.health == 0);
            assert(applyDamage(p, rules, 1) == DamageResult::Ignored);
            assert(!addExperience(p, 10'000));
            assert(respawn(p, rules) == !permanent);
            assert(respawn(p, Rules(Mode::SinglePlayer)) == false); // no tombstone bypass
        }
    }
    Character c{2};
    assert(!addExperience(c, 99));
    assert(addExperience(c, 1) && c.level == 2 && c.xp == 0);
    assert(addExperience(c, 500) && c.level == 4 && c.xp == 0);
    assert(addExperience(c, std::numeric_limits<std::uint64_t>::max()));
    assert(c.level > 4 && c.xp < nextLevelXp(c.level));
    assert(skillSlots(1) == 2 && skillSlots(5) == 2 && skillSlots(6) == 3);
    assert(skillSlots(12) == 4 && skillSlots(20) == 5 && skillSlots(30) == 6);
    Skill s{0, true};
    trainSkill(s, 999);
    assert(!s.completed());
    trainSkill(s, std::numeric_limits<std::uint32_t>::max());
    assert(s.completed());
    unequipSkill(s, true);
    assert(s.completed() && !s.equipped);
    unequipSkill(s);
    assert(s.proficiency == 0);

    FloorProgress world;
    assert(!world.clearBoss(0) && !world.clearBoss(101) && !world.clearBoss(2));
    for (FloorId f = 1; f <= floor_count; ++f) {
        assert(world.highestUnlocked() == f);
        assert(world.clearBoss(f));
        assert(world.cleared(f));
        assert(!world.clearBoss(f));
    }
    assert(world.completed() && world.highestUnlocked() == floor_count);
    Settings settings;
    assert(settings.valid());
    settings.masterVolume = 101;
    assert(!settings.valid());
    settings.masterVolume = 100; settings.renderScale = 0;
    assert(!settings.valid());

    SimulationClock clock;
    assert(clock.advance(SimulationClock::tickNs - 1) == 0);
    assert(clock.advance(1) == 1);
    assert(clock.advance(std::numeric_limits<std::uint64_t>::max()) == SimulationClock::maxCatchUp);
    assert(clock.ticks() == SimulationClock::maxCatchUp + 1);
    assert(clock.interpolation() == 0);
    std::cout << "Native core tests passed\n";
}
