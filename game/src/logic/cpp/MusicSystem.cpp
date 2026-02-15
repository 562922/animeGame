#include "MusicSystem.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>

MusicSystem::MusicSystem(const std::string& assetsRoot) 
  : assetsRoot(assetsRoot) {}

MusicSystem::~MusicSystem() {
  if (isPlaying()) {
    stopMusic();
  }
}

bool MusicSystem::loadMusicCatalog() {
  std::string catalogPath = assetsRoot + "/MUSIC/music_catalog.json";
  std::ifstream file(catalogPath);
  
  if (!file.is_open()) {
    std::cerr << "Failed to load music catalog: " << catalogPath << std::endl;
    return false;
  }
  
  // Simple naive JSON parsing for music catalog
  // In production, use nlohmann::json or similar
  std::string line;
  int trackID = -1, duration = 0, bpm = 0;
  std::string trackName, composer, genre, filePath;
  bool loopable = true;
  float volume = 0.8f;
  
  while (std::getline(file, line)) {
    // Very basic parsing - extract track data
    if (line.find("\"trackID\"") != std::string::npos) {
      size_t pos = line.find(":");
      trackID = std::stoi(line.substr(pos + 1));
    }
    if (line.find("\"trackName\"") != std::string::npos) {
      size_t start = line.find("\"", line.find(":") + 1) + 1;
      size_t end = line.find("\"", start);
      trackName = line.substr(start, end - start);
    }
    if (line.find("\"duration\"") != std::string::npos) {
      size_t pos = line.find(":");
      duration = std::stoi(line.substr(pos + 1));
    }
    if (line.find("\"bpm\"") != std::string::npos) {
      size_t pos = line.find(":");
      bpm = std::stoi(line.substr(pos + 1));
    }
    if (line.find("\"composer\"") != std::string::npos && composer.empty()) {
      size_t start = line.find("\"", line.find(":") + 1) + 1;
      size_t end = line.find("\"", start);
      composer = line.substr(start, end - start);
    }
    if (line.find("\"genre\"") != std::string::npos) {
      size_t start = line.find("\"", line.find(":") + 1) + 1;
      size_t end = line.find("\"", start);
      genre = line.substr(start, end - start);
    }
    if (line.find("\"filePath\"") != std::string::npos) {
      size_t start = line.find("\"", line.find(":") + 1) + 1;
      size_t end = line.find("\"", start);
      filePath = line.substr(start, end - start);
    }
    if (line.find("\"loopable\"") != std::string::npos) {
      loopable = line.find("true") != std::string::npos;
    }
    if (line.find("\"volume\"") != std::string::npos) {
      size_t pos = line.find(":");
      volume = std::stof(line.substr(pos + 1));
    }
    
    // When we have all the data, add track
    if (trackID >= 0 && !trackName.empty() && duration > 0) {
      MusicTrack track;
      track.trackID = trackID;
      track.trackName = trackName;
      track.composer = composer;
      track.duration = duration;
      track.bpm = bpm;
      track.genre = genre;
      track.filePath = filePath;
      track.loopable = loopable;
      track.volume = volume;
      
      musicTracks.push_back(track);
      
      // Reset for next track
      trackID = -1;
      trackName.clear();
      composer.clear();
      genre.clear();
      filePath.clear();
      loopable = true;
      volume = 0.8f;
    }
  }
  
  file.close();
  std::cout << "Loaded " << musicTracks.size() << " music tracks" << std::endl;
  return true;
}

void MusicSystem::playTrack(int trackID, bool loop) {
  if (trackID == currentTrackID && isPlaying()) {
    return; // Already playing
  }
  
  MusicTrack* track = getTrack(trackID);
  if (!track) {
    std::cerr << "Track " << trackID << " not found" << std::endl;
    return;
  }
  
  previousTrackID = currentTrackID;
  currentTrackID = trackID;
  currentLooping = loop && track->loopable;
  currentPlaybackTime = 0.0f;
  playbackState = MusicState::PLAYING;
  
  std::cout << "Playing track: " << track->trackName << std::endl;
}

void MusicSystem::playLocationMusic(const std::string& mapID) {
  LocationMusicMap* locMusic = getLocationMusic(mapID);
  if (locMusic) {
    transitionToMusic(locMusic->trackID, locMusic->fadeTime);
  }
}

void MusicSystem::playCombatMusic(const std::string& combatType) {
  CombatMusicMap* combatMusic = getCombatMusic(combatType);
  if (combatMusic) {
    transitionToMusic(combatMusic->trackID, combatMusic->fadeTime);
  }
}

void MusicSystem::playEventMusic(const std::string& eventType) {
  EventMusicMap* eventMusic = getEventMusic(eventType);
  if (eventMusic) {
    playTrack(eventMusic->trackID, false);
  }
}

void MusicSystem::stopMusic() {
  playbackState = MusicState::STOPPED;
  currentTrackID = -1;
  currentPlaybackTime = 0.0f;
  std::cout << "Music stopped" << std::endl;
}

void MusicSystem::pauseMusic() {
  if (isPlaying()) {
    playbackState = MusicState::PAUSED;
    std::cout << "Music paused" << std::endl;
  }
}

void MusicSystem::resumeMusic() {
  if (playbackState == MusicState::PAUSED) {
    playbackState = MusicState::PLAYING;
    std::cout << "Music resumed" << std::endl;
  }
}

void MusicSystem::fadeOutMusic(float duration) {
  if (!isPlaying()) return;
  
  playbackState = MusicState::FADING_OUT;
  fadeDuration = duration;
  fadeElapsedTime = 0.0f;
  fadeTargetVolume = 0.0f;
  std::cout << "Fading out music over " << duration << " seconds" << std::endl;
}

void MusicSystem::fadeInMusic(float duration) {
  if (playbackState == MusicState::STOPPED) {
    std::cerr << "Cannot fade in - no music playing" << std::endl;
    return;
  }
  
  playbackState = MusicState::FADING_IN;
  fadeDuration = duration;
  fadeElapsedTime = 0.0f;
  fadeTargetVolume = masterVolume;
  std::cout << "Fading in music over " << duration << " seconds" << std::endl;
}

void MusicSystem::transitionToMusic(int trackID, float fadeTime) {
  if (isPlaying()) {
    nextTrackID = trackID;
    fadeOutMusic(fadeTime);
  } else {
    playTrack(trackID);
    fadeInMusic(fadeTime);
  }
}

void MusicSystem::setVolume(float volume) {
  masterVolume = (volume < 0.0f) ? 0.0f : (volume > 1.0f) ? 1.0f : volume;
  std::cout << "Master volume set to " << masterVolume << std::endl;
}

void MusicSystem::setTrackVolume(int trackID, float volume) {
  MusicTrack* track = getTrack(trackID);
  if (track) {
    track->volume = (volume < 0.0f) ? 0.0f : (volume > 1.0f) ? 1.0f : volume;
  }
}

std::string MusicSystem::getCurrentTrackName() const {
  MusicTrack* track = const_cast<MusicSystem*>(this)->getTrack(currentTrackID);
  return track ? track->trackName : "None";
}

float MusicSystem::getCurrentTrackDuration() const {
  MusicTrack* track = const_cast<MusicSystem*>(this)->getTrack(currentTrackID);
  return track ? static_cast<float>(track->duration) : 0.0f;
}

MusicTrack* MusicSystem::getTrack(int trackID) {
  for (auto& track : musicTracks) {
    if (track.trackID == trackID) {
      return &track;
    }
  }
  return nullptr;
}

LocationMusicMap* MusicSystem::getLocationMusic(const std::string& mapID) {
  auto it = locationMusicMap.find(mapID);
  if (it != locationMusicMap.end()) {
    return &it->second;
  }
  return nullptr;
}

CombatMusicMap* MusicSystem::getCombatMusic(const std::string& combatType) {
  auto it = combatMusicMap.find(combatType);
  if (it != combatMusicMap.end()) {
    return &it->second;
  }
  return nullptr;
}

EventMusicMap* MusicSystem::getEventMusic(const std::string& eventType) {
  auto it = eventMusicMap.find(eventType);
  if (it != eventMusicMap.end()) {
    return &it->second;
  }
  return nullptr;
}

void MusicSystem::update(float deltaTime) {
  if (playbackState == MusicState::STOPPED || playbackState == MusicState::PAUSED) {
    return;
  }
  
  // Update playback time
  if (playbackState == MusicState::PLAYING) {
    currentPlaybackTime += deltaTime;
    
    MusicTrack* currentTrack = getTrack(currentTrackID);
    if (currentTrack && currentPlaybackTime >= currentTrack->duration) {
      if (currentLooping) {
        currentPlaybackTime = 0.0f;
      } else {
        stopMusic();
      }
    }
  }
  
  // Handle fade out
  if (playbackState == MusicState::FADING_OUT) {
    fadeElapsedTime += deltaTime;
    float progress = fadeElapsedTime / fadeDuration;
    progress = (progress > 1.0f) ? 1.0f : progress;
    
    float currentVolume = masterVolume * (1.0f - progress);
    
    if (progress >= 1.0f) {
      stopMusic();
      if (nextTrackID >= 0) {
        playTrack(nextTrackID);
        fadeInMusic(1.5f); // Default fade in
        nextTrackID = -1;
      }
    }
  }
  
  // Handle fade in
  if (playbackState == MusicState::FADING_IN) {
    fadeElapsedTime += deltaTime;
    float progress = fadeElapsedTime / fadeDuration;
    progress = (progress > 1.0f) ? 1.0f : progress;
    
    if (progress >= 1.0f) {
      playbackState = MusicState::PLAYING;
    }
  }
}
