#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>

// Music track information
struct MusicTrack {
  int trackID;
  std::string trackName;
  std::string composer;
  int duration; // in seconds
  int bpm;
  std::string genre;
  std::string filePath;
  bool loopable;
  float volume;
};

// Location music mapping
struct LocationMusicMap {
  std::string mapID;
  std::string mapName;
  int trackID;
  std::string trackName;
  std::string musicType; // Exploration, Dungeon, Boss, etc.
  float fadeTime; // in seconds
};

// Combat music mapping
struct CombatMusicMap {
  std::string combatType;
  int trackID;
  std::string trackName;
  std::string musicType;
  float fadeTime;
};

// Event music mapping
struct EventMusicMap {
  std::string eventType;
  int trackID;
  std::string trackName;
  std::string musicType;
  int priority; // Higher = more important
};

// Playback state
enum class MusicState {
  STOPPED = 0,
  PLAYING = 1,
  PAUSED = 2,
  FADING_OUT = 3,
  FADING_IN = 4
};

class MusicSystem {
public:
  MusicSystem(const std::string& assetsRoot);
  ~MusicSystem();
  
  // Initialization
  bool loadMusicCatalog();
  
  // Playback control
  void playTrack(int trackID, bool loop = true);
  void playLocationMusic(const std::string& mapID);
  void playCombatMusic(const std::string& combatType);
  void playEventMusic(const std::string& eventType);
  void stopMusic();
  void pauseMusic();
  void resumeMusic();
  void fadeOutMusic(float duration = 2.0f);
  void fadeInMusic(float duration = 2.0f);
  void transitionToMusic(int trackID, float fadeTime = 2.0f);
  
  // Volume control
  void setVolume(float volume);
  void setTrackVolume(int trackID, float volume);
  float getVolume() const { return masterVolume; }
  
  // State queries
  MusicState getPlaybackState() const { return playbackState; }
  int getCurrentTrackID() const { return currentTrackID; }
  std::string getCurrentTrackName() const;
  float getCurrentPlaybackTime() const { return currentPlaybackTime; }
  float getCurrentTrackDuration() const;
  bool isPlaying() const { return playbackState == MusicState::PLAYING; }
  bool isLooping() const { return currentLooping; }
  
  // Track data access
  MusicTrack* getTrack(int trackID);
  const std::vector<MusicTrack>& getAllTracks() const { return musicTracks; }
  LocationMusicMap* getLocationMusic(const std::string& mapID);
  CombatMusicMap* getCombatMusic(const std::string& combatType);
  EventMusicMap* getEventMusic(const std::string& eventType);
  
  // Update
  void update(float deltaTime);
  
private:
  std::string assetsRoot;
  
  // Music data
  std::vector<MusicTrack> musicTracks;
  std::map<std::string, LocationMusicMap> locationMusicMap;
  std::map<std::string, CombatMusicMap> combatMusicMap;
  std::map<std::string, EventMusicMap> eventMusicMap;
  
  // Playback state
  MusicState playbackState = MusicState::STOPPED;
  int currentTrackID = -1;
  float currentPlaybackTime = 0.0f;
  float masterVolume = 0.8f;
  bool currentLooping = false;
  
  // Fade control
  float fadeTargetVolume = 0.8f;
  float fadeDuration = 0.0f;
  float fadeElapsedTime = 0.0f;
  int nextTrackID = -1; // For transitions
  
  // Previous track for crossfade
  int previousTrackID = -1;
};
