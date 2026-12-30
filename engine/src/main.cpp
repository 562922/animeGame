#include "cardinal/core.hpp"
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    using namespace cardinal;
    Mode mode = Mode::SinglePlayer;
    bool permadeath = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--public") mode = Mode::PublicServer;
        else if (arg == "--private") mode = Mode::PrivateServer;
        else if (arg == "--single") mode = Mode::SinglePlayer;
        else if (arg == "--permadeath") permadeath = true;
        else if (arg == "--help") {
            std::cout << "cardinal-sim [--single|--private|--public] [--permadeath]\n"
                         "A headless local simulation of session rules, not a network server.\n";
            return 0;
        } else {
            std::cerr << "Unknown option: " << arg << '\n';
            return 2;
        }
    }
    const Rules rules(mode, permadeath);
    Character player{1};
    FloorProgress floors;
    SimulationClock clock;
    clock.advance(SimulationClock::tickNs);
    floors.clearBoss(1);
    addExperience(player, 100);
    applyDamage(player, rules, 100);
    const bool revived = respawn(player, rules);
    std::cout << "permadeath=" << rules.permadeath()
              << " retired=" << (player.life == Life::Retired)
              << " respawned=" << revived
              << " level=" << player.level
              << " unlocked_floor=" << floors.highestUnlocked()
              << " total_floors=" << floor_count
              << " ticks=" << clock.ticks() << '\n';
    return 0;
}
