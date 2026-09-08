#include "SaveSystem.h"
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>

namespace {
constexpr int CURRENT_SAVE_VERSION = 1;
}

SaveSystem::SaveSystem(const std::string& savePath) : savePath(savePath) {
  // Ensure save directory exists
  #ifdef _WIN32
    system(("mkdir " + savePath).c_str());
  #else
    system(("mkdir -p " + savePath).c_str());
  #endif
}

std::string SaveSystem::getSavePath(const std::string& saveSlot) {
  return savePath + sanitizeSlotName(saveSlot) + ".sav";
}

std::string SaveSystem::sanitizeSlotName(const std::string& slotName) {
  std::string result = slotName;
  for (char& c : result) {
    if (!std::isalnum(c)) c = '_';
  }
  return result;
}

bool SaveSystem::savePlayer(const Player& player, const std::string& saveSlot) {
  std::string path = getSavePath(saveSlot);
  std::ofstream file(path);
  if (!file.is_open()) {
    return false;
  }
  
  nlohmann::json data = {
    {"saveVersion", CURRENT_SAVE_VERSION},
    {"playerID", player.playerID},
    {"displayName", player.displayName},
    {"level", player.level},
    {"experience", player.experience},
    {"maxHP", player.maxHP},
    {"currentHP", player.currentHP},
    {"maxMana", player.maxMana},
    {"currentMana", player.currentMana},
    {"gold", player.gold},
    {"posX", player.posX},
    {"posY", player.posY},
    {"currentMap", player.currentMap},
    {"savedAt", player.lastSavedAt}
  };
  file << data.dump(2) << '\n';
  file.close();
  
  return true;
}

bool SaveSystem::loadPlayer(Player& player, const std::string& saveSlot) {
  std::string path = getSavePath(saveSlot);
  std::ifstream file(path);
  if (!file.is_open()) {
    return false;
  }
  
  try {
    nlohmann::json data;
    file >> data;
    const int version = data.value("saveVersion", 0);
    if (version > CURRENT_SAVE_VERSION) return false;

    player.playerID = data.value("playerID", player.playerID);
    player.displayName = data.value("displayName", player.displayName);
    player.level = data.value("level", player.level);
    player.experience = data.value("experience", player.experience);
    player.maxHP = data.value("maxHP", player.maxHP);
    player.currentHP = data.value("currentHP", player.currentHP);
    player.maxMana = data.value("maxMana", player.maxMana);
    player.currentMana = data.value("currentMana", player.currentMana);
    player.gold = data.value("gold", player.gold);
    player.posX = data.value("posX", player.posX);
    player.posY = data.value("posY", player.posY);
    player.currentMap = data.value("currentMap", player.currentMap);
    player.lastSavedAt = data.value("savedAt", player.lastSavedAt);
  } catch (const nlohmann::json::exception&) {
    return false;
  }
  file.close();
  
  return true;
}

bool SaveSystem::deletePlayerSave(const std::string& saveSlot) {
  std::string path = getSavePath(saveSlot);
  return std::remove(path.c_str()) == 0;
}

std::vector<SaveFile> SaveSystem::listSaves() {
  std::vector<SaveFile> saves;
  // Implementation would list .sav files in savePath
  return saves;
}

bool SaveSystem::saveWorldState(const std::string& mapID, const std::string& stateData) {
  std::string path = savePath + "world_" + sanitizeSlotName(mapID) + ".sav";
  std::ofstream file(path);
  if (!file.is_open()) return false;
  file << stateData;
  file.close();
  return true;
}

bool SaveSystem::loadWorldState(const std::string& mapID, std::string& stateData) {
  std::string path = savePath + "world_" + sanitizeSlotName(mapID) + ".sav";
  std::ifstream file(path);
  if (!file.is_open()) return false;
  std::stringstream buffer;
  buffer << file.rdbuf();
  stateData = buffer.str();
  file.close();
  return true;
}

bool SaveSystem::saveSettings(const std::string& settingsJSON) {
  std::string path = savePath + "settings.sav";
  std::ofstream file(path);
  if (!file.is_open()) return false;
  file << settingsJSON;
  file.close();
  return true;
}

bool SaveSystem::loadSettings(std::string& settingsJSON) {
  std::string path = savePath + "settings.sav";
  std::ifstream file(path);
  if (!file.is_open()) return false;
  std::stringstream buffer;
  buffer << file.rdbuf();
  settingsJSON = buffer.str();
  file.close();
  return true;
}

bool SaveSystem::isValidSaveFile(const std::string& saveSlot) {
  std::string path = getSavePath(saveSlot);
  std::ifstream file(path);
  return file.good();
}
