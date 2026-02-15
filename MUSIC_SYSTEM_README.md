# Music System Implementation

## Overview
The music system is a comprehensive audio management system that handles location-based music, combat music, event music, and a player-accessible music jukebox menu.

## Components

### 1. MusicSystem Class (C++)
Located in: `game/src/logic/cpp/MusicSystem.h/cpp`

**Key Features:**
- Location-based music playback
- Combat music transitions
- Event music triggers (victory, defeat, quest completion)
- Fade in/out with configurable duration
- Master volume control
- Track looping control
- Playback state management

**Main Methods:**
- `playTrack(trackID, loop)` - Play a specific track
- `playLocationMusic(mapID)` - Play music for a location
- `playCombatMusic(combatType)` - Play combat music (regular or boss)
- `playEventMusic(eventType)` - Play event-triggered music
- `transitionToMusic(trackID, fadeTime)` - Smooth transition between tracks
- `setVolume(volume)` - Set master volume (0.0 - 1.0)
- `update(deltaTime)` - Handle fade transitions and playback updates

### 2. Music Catalog JSON
Located in: `game/assets/MUSIC/music_catalog.json`

**Structure:**
- `musicTracks[]` - Array of all available music tracks with metadata
- `locationMusicMap{}` - Maps map IDs to music tracks
- `combatMusicMap{}` - Maps combat types to music tracks
- `eventMusicMap{}` - Maps event types to music tracks

### 3. UIManager Integration
**New UI Panel:** `UIPanel::MUSIC` (value: 11)

**Music Menu Methods:**
- `showMusicMenu()` - Display music selection menu
- `hideMusicMenu()` - Hide music selection menu
- `selectMusicTrack(trackID)` - Player selection
- `isMusicMenuVisible()` - Query menu state
- `getSelectedMusicTrack()` - Get current selection

### 4. GameLogic Integration
**New Methods:**
- `changeLocationMusic(mapID)` - Switch location music
- `changeCombatMusic(isBoss)` - Switch combat music
- `playEventMusic(eventType)` - Trigger event music
- `getMusicSystem()` - Access music system

## Music Tracks

### Current Catalog (8 tracks):

1. **Town of Beginnings** (Track 0)
   - Duration: 180s | BPM: 120 | Genre: Ambient
   - Usage: Town/exploration areas
   - Loopable: Yes

2. **Forest Exploration** (Track 1)
   - Duration: 240s | BPM: 140 | Genre: Adventure
   - Usage: Forest areas
   - Loopable: Yes

3. **Combat Theme** (Track 2)
   - Duration: 120s | BPM: 160 | Genre: Action
   - Usage: Regular combat
   - Loopable: Yes

4. **Boss Battle - Illfang** (Track 3)
   - Duration: 300s | BPM: 180 | Genre: Epic
   - Usage: Boss encounters
   - Loopable: Yes

5. **Dungeon Theme** (Track 4)
   - Duration: 220s | BPM: 130 | Genre: Dark
   - Usage: Dungeon floors
   - Loopable: Yes

6. **Victory Theme** (Track 5)
   - Duration: 60s | BPM: 140 | Genre: Triumphant
   - Usage: Quest/combat victory
   - Loopable: No

7. **Defeat Theme** (Track 6)
   - Duration: 45s | BPM: 60 | Genre: Melancholic
   - Usage: Combat defeat/failure
   - Loopable: No

8. **Quest Completion** (Track 7)
   - Duration: 90s | BPM: 120 | Genre: Cheerful
   - Usage: Quest completion
   - Loopable: No

## Usage Examples

### In Game Code

```cpp
// Change music when entering a new area
gameLogic->changeLocationMusic("forest_edge");

// Start combat music
gameLogic->changeCombatMusic(false); // regular combat

// Boss combat
gameLogic->changeCombatMusic(true);  // boss combat

// Trigger victory music
gameLogic->playEventMusic("victory");

// Access music system directly
MusicSystem* music = gameLogic->getMusicSystem();
music->setVolume(0.7f);
music->getFadeOutMusic(2.0f);
```

### JavaScript/UI (Future)

```javascript
// Show music selection menu to player
uiManager.showMusicMenu();

// Player selects a track to listen to
uiManager.selectMusicTrack(1); // Forest Exploration
gameLogic.getMusicSystem().playTrack(1, true);

// Hide menu
uiManager.hideMusicMenu();
```

## Location-to-Music Mapping

| Map ID | Map Name | Track | Music Type |
|--------|----------|-------|-----------|
| town_of_beginnings | Town of Beginnings | 0 | Exploration |
| tolbana | Tolbana Town | 0 | Exploration |
| forest_edge | Forest Edge | 1 | Exploration |
| deep_forest | Deep Forest | 1 | Exploration |
| dungeon_floor_1 | Dungeon Floor 1 | 4 | Dungeon |
| dungeon_floor_2 | Dungeon Floor 2 | 4 | Dungeon |
| illfang_boss_room | Illfang's Chamber | 3 | Boss |

## Combat-to-Music Mapping

| Combat Type | Track | Music Type |
|-----------|-------|-----------|
| regularCombat | 2 | Combat |
| bossCombat | 3 | Boss |
| dungeonCombat | 2 | Combat |

## Event-to-Music Mapping

| Event Type | Track | Music Type | Priority |
|-----------|-------|-----------|----------|
| victory | 5 | Event | 100 |
| defeat | 6 | Event | 100 |
| questComplete | 7 | Event | 80 |

## Fade Transitions

The system supports smooth fade transitions between tracks:
- Fade-out duration is configurable per location/event
- Default fade times:
  - Exploration: 2.0-2.5 seconds
  - Dungeon: 3.0 seconds
  - Boss: 4.0 seconds
  - Combat transition: 1.5-2.0 seconds

## Adding New Tracks

To add a new music track:

1. Add track to `musicTracks[]` in `music_catalog.json`:
```json
{
  "trackID": 8,
  "trackName": "New Track Name",
  "composer": "Composer Name",
  "duration": 180,
  "bpm": 120,
  "genre": "Genre",
  "filePath": "audio/music/new_track.ogg",
  "loopable": true,
  "volume": 0.8
}
```

2. (Optional) Add location mapping:
```json
"new_location": {
  "mapID": "new_location",
  "mapName": "New Location Name",
  "trackID": 8,
  "trackName": "New Track Name",
  "musicType": "Exploration",
  "fadeTime": 2.0
}
```

3. Recompile and reload assets

## Technical Details

### Playback States
- `STOPPED` - No music playing
- `PLAYING` - Music actively playing
- `PAUSED` - Music paused (can resume)
- `FADING_OUT` - Fade-out transition in progress
- `FADING_IN` - Fade-in transition in progress

### Volume Handling
- Master volume: 0.0 (silent) to 1.0 (full)
- Individual track volume: 0.0 to 1.0
- Fade calculations use linear interpolation
- Applied volumes: track volume × master volume

### Update Loop
The music system must be updated every frame:
```cpp
if (musicSystem) {
  musicSystem->update(deltaTime);
}
```

## Future Enhancements

1. **Dynamic Music** - Music that changes based on game state (intensity)
2. **Cross-fading** - Blend between tracks for smoother transitions
3. **Stereo Positioning** - Positional audio for environmental effects
4. **Music Mute** - Independent music mute from master volume
5. **Playlist Support** - Queue multiple tracks
6. **Audio Visualization** - Display waveform/equalizer in UI
7. **Custom Volume Per Location** - Override catalog volume per map
8. **Battle Intensity Scaling** - Music volume/speed changes during combat

## File Structure

```
game/
├── assets/
│   ├── MUSIC/
│   │   └── music_catalog.json
│   └── ...
└── src/
    └── logic/
        └── cpp/
            ├── MusicSystem.h
            ├── MusicSystem.cpp
            ├── GameLogic.h (updated)
            ├── GameLogic.cpp (updated)
            ├── UIManager.h (updated)
            └── UIManager.cpp (updated)
```
