# AnimeGame

Engine-free native RPG R&D inspired by the game design of Aincrad. The first
native milestone is a **headless C++17 simulation core**; a previous browser
vertical slice remains playable, and prior Godot/Unreal experiments are retained
as references, not the target architecture or production-ready builds.

## Native core (new)

No game engine, graphical dependency or package download is required for this
headless milestone. A C++17 compiler is sufficient. With CMake 3.16+:

```sh
cmake -S engine -B build/cardinal -DCMAKE_BUILD_TYPE=Release
cmake --build build/cardinal --config Release
ctest --test-dir build/cardinal -C Release --output-on-failure
```

Alternatively, on a system with GCC/Clang:

```sh
mkdir -p build/cardinal
c++ -std=c++17 -O2 -Wall -Wextra -Iengine/include engine/src/core.cpp engine/src/main.cpp -o build/cardinal/cardinal-sim
c++ -std=c++17 -O2 -Wall -Wextra -Iengine/include engine/src/core.cpp engine/tests/core_test.cpp -o build/cardinal/core-tests
build/cardinal/core-tests
build/cardinal/cardinal-sim --single
build/cardinal/cardinal-sim --private --permadeath
build/cardinal/cardinal-sim --public
```

The executable simulates session rules locally; it does **not** open sockets or
host an actual server. Public multiplayer policy always enables character
permadeath; private and single-player sessions can choose the rule at creation.
Defeated permanent characters are marked retired, not physically deleted from
disk. No real-world consequences. Native graphics, audio, persisted characters,
network transport, multiplayer security and server deployments are future work.

Implemented in the core: all 100 ordered floor gates, fixed-step simulation
clock, configurable session policies, defeat/respawn state transitions, character
XP, skill proficiencies and slots, and validated video/audio/gameplay settings
data. The XP curve is provisional original tuning; no claim of canonical stats.

## Lore reference catalog

`game/assets/LORE/aincrad-floors.json` contains an ordered entry for every floor
1–100. Each lore fact records a source, continuity and verification level;
undocumented fields remain unknown. This is not a finished playable 100-floor
world or an assertion that all 100 floors have published descriptions. The
anime's original SAO game ends on floor 75; later and alternate continuities
have additional references with separate tags.

New implementable content should use original art, dialogue, quests, models,
music and level design. Short factual source references are not a license to
reproduce protected material. Licensed assets can be integrated if supplied
and authorized. See [development plan](docs/ENGINE_ROADMAP.md).

## Existing browser prototype

```sh
npm run start:web
```

Open <http://localhost:8080/game/web/>. For local-only testing, instead run
`python3 -m http.server 8080 --bind 127.0.0.1`. The browser prototype includes
movement, combat, NPC/merchant interaction, inventory, quest, and local save
systems. It is not a multiplayer server. Controls: WASD move, Shift sprint,
Space jump, mouse orbit/zoom, click attack, B guard, Shift+D dodge, E interact,
I inventory, Q journal, F5 save, F9 load, R respawn.

## JavaScript tests

```sh
npm run test:unit
npm test
```

Both documented commands preserve the checkout's existing saves. Persistence
and smoke tests work only in unique temporary asset fixtures and clean up those
fixtures; direct invocation of the persistence test is also isolated. These
are logic tests, not graphical validation. Never run the legacy engine entry
point directly against a checkout with important local saves.

## Repository layout

- `engine/`: dependency-free C++17 native runtime foundation, tests and CLI
- `game/assets/`: legacy content plus separately sourced lore index
- `game/web/`: existing browser vertical slice
- `game/src/logic/javascript/`, `game/src/logic/cpp/`: previous gameplay prototypes
- `game/tests/`: safe JavaScript tests
- `native/`, `unreal/`: legacy experiments preserved for comparison; not the new engine
- `docs/ENGINE_ROADMAP.md`: architecture, delivery gates and coverage limitations

The previous top-level CMake project builds the legacy C++ library and optional
SDL visualizer with third-party dependencies. Its historical integration notes
and completion summaries describe earlier experiments, not current release status.
