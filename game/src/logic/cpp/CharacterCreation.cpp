#include "CharacterCreation.h"
#include <algorithm>
#include <sstream>

CharacterCreation::CharacterCreation() {
  initializeClassTemplates();
  initializeSampleFriends();
}

CharacterCreation::~CharacterCreation() {}

void CharacterCreation::initializeClassTemplates() {
  // SWORDSMAN
  ClassTemplate swordsman;
  swordsman.classType = CharacterClass::SWORDSMAN;
  swordsman.className = "Swordsman";
  swordsman.description = "Expert with heavy armor and two-handed swords. High DEF.";
  swordsman.startingWeapons = {"iron_sword"};
  swordsman.startingArmor = {"iron_helmet", "iron_armor"};
  swordsman.startingItems = {"health_potion_small"};
  swordsman.strBonus = 5;
  swordsman.vitBonus = 3;
  swordsman.startingSkills = {"slash"};
  availableClasses.push_back(swordsman);
  
  // DUALWIELDER
  ClassTemplate dualwielder;
  dualwielder.classType = CharacterClass::DUALWIELDER;
  dualwielder.className = "Dual Wielder";
  dualwielder.description = "Swift combat with two weapons. High ATK and AGI.";
  dualwielder.startingWeapons = {"iron_sword", "shadow_dagger"};
  dualwielder.startingArmor = {"leather_helmet", "leather_armor"};
  dualwielder.startingItems = {"health_potion"};
  dualwielder.agiBonus = 5;
  dualwielder.dexBonus = 3;
  dualwielder.startingSkills = {"slash", "dual_strike"};
  availableClasses.push_back(dualwielder);
  
  // MAGE
  ClassTemplate mage;
  mage.classType = CharacterClass::MAGE;
  mage.className = "Mage";
  mage.description = "Master of magic. High INT and MP pool.";
  mage.startingWeapons = {"apprentice_staff"};
  mage.startingArmor = {"novice_hood", "novice_chest"};
  mage.startingItems = {"mana_potion"};
  mage.intBonus = 5;
  mage.vitBonus = 2;
  mage.startingSkills = {"fireball"};
  availableClasses.push_back(mage);
  
  // ARCHER
  ClassTemplate archer;
  archer.classType = CharacterClass::ARCHER;
  archer.className = "Archer";
  archer.description = "Ranged specialist. High DEX and AGI.";
  archer.startingWeapons = {"oak_longbow"};
  archer.startingArmor = {"leather_helmet", "leather_armor"};
  archer.startingItems = {"health_potion_small"};
  archer.dexBonus = 5;
  archer.agiBonus = 3;
  archer.startingSkills = {"arrow_shot"};
  availableClasses.push_back(archer);
  
  // PALADIN
  ClassTemplate paladin;
  paladin.classType = CharacterClass::PALADIN;
  paladin.className = "Paladin";
  paladin.description = "Balanced warrior. Strong STR and VIT.";
  paladin.startingWeapons = {"cleric_mace"};
  paladin.startingArmor = {"iron_helmet", "iron_armor"};
  paladin.startingItems = {"health_potion"};
  paladin.strBonus = 3;
  paladin.vitBonus = 4;
  paladin.intBonus = 2;
  paladin.startingSkills = {"slash"};
  availableClasses.push_back(paladin);
  
  // ROGUE
  ClassTemplate rogue;
  rogue.classType = CharacterClass::ROGUE;
  rogue.className = "Rogue";
  rogue.description = "Sneaky and precise. High CRT and AGI.";
  rogue.startingWeapons = {"shadow_dagger"};
  rogue.startingArmor = {"leather_helmet", "leather_armor"};
  rogue.startingItems = {"health_potion"};
  rogue.agiBonus = 5;
  rogue.dexBonus = 3;
  rogue.startingSkills = {"backstab"};
  availableClasses.push_back(rogue);
}

void CharacterCreation::initializeSampleFriends() {
  // Sample friends for friend lookup
  FriendEntry friend1;
  friend1.friendID = "friend_001";
  friend1.friendName = "Asuna";
  friend1.lastSeen = "2026-02-12 14:30";
  friend1.level = 15;
  friendsDatabase["asuna"] = friend1;
  
  FriendEntry friend2;
  friend2.friendID = "friend_002";
  friend2.friendName = "Klein";
  friend2.lastSeen = "2026-02-11 10:15";
  friend2.level = 12;
  friendsDatabase["klein"] = friend2;
  
  FriendEntry friend3;
  friend3.friendID = "friend_003";
  friend3.friendName = "Agil";
  friend3.lastSeen = "2026-02-10 22:45";
  friend3.level = 18;
  friendsDatabase["agil"] = friend3;
  
  FriendEntry friend4;
  friend4.friendID = "friend_004";
  friend4.friendName = "Silica";
  friend4.lastSeen = "2026-02-12 09:20";
  friend4.level = 10;
  friendsDatabase["silica"] = friend4;
}

void CharacterCreation::applyClassTemplate(CharacterClass classType, CharacterCustomization& outCustom) {
  for (const auto& tmpl : availableClasses) {
    if (tmpl.classType == classType) {
      // Class template applied; customization remains player's choice
      return;
    }
  }
}

std::vector<FriendEntry> CharacterCreation::searchFriends(const std::string& searchTerm) {
  std::vector<FriendEntry> results;
  std::string lower = searchTerm;
  std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
  
  for (const auto& pair : friendsDatabase) {
    std::string name = pair.second.friendName;
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    
    if (name.find(lower) != std::string::npos) {
      results.push_back(pair.second);
    }
  }
  return results;
}

std::vector<FriendEntry> CharacterCreation::getAllFriends() {
  std::vector<FriendEntry> results;
  for (const auto& pair : friendsDatabase) {
    results.push_back(pair.second);
  }
  return results;
}

bool CharacterCreation::addFriend(const std::string& friendName) {
  auto search = searchFriends(friendName);
  return !search.empty();
}

bool CharacterCreation::isValidCustomization(const CharacterCustomization& custom) const {
  if (custom.bodyType.empty()) return false;
  if (custom.hairStyle.empty()) return false;
  if (custom.skinColor.empty()) return false;
  if (custom.height < 0.5f || custom.height > 2.0f) return false;
  return true;
}

std::string CharacterCreation::serializeCustomization(const CharacterCustomization& custom) const {
  std::stringstream ss;
  ss << custom.bodyType << "|"
     << custom.faceShape << "|"
     << custom.skinColor << "|"
     << custom.hairStyle << "|"
     << custom.hairColor << "|"
     << custom.eyeColor << "|"
     << custom.eyeShape << "|"
     << custom.noseType << "|"
     << custom.mouthType << "|"
     << custom.height << "|"
     << custom.weight << "|"
     << custom.voiceType << "|"
     << custom.markings << "|"
     << custom.presentation;
  return ss.str();
}

CharacterCustomization CharacterCreation::deserializeCustomization(const std::string& data) const {
  CharacterCustomization custom;
  std::stringstream ss(data);
  std::string token;
  
  std::getline(ss, custom.bodyType, '|');
  std::getline(ss, custom.faceShape, '|');
  std::getline(ss, custom.skinColor, '|');
  std::getline(ss, custom.hairStyle, '|');
  std::getline(ss, custom.hairColor, '|');
  std::getline(ss, custom.eyeColor, '|');
  std::getline(ss, custom.eyeShape, '|');
  std::getline(ss, custom.noseType, '|');
  std::getline(ss, custom.mouthType, '|');
  
  std::getline(ss, token, '|');
  custom.height = std::stof(token);
  
  std::getline(ss, token, '|');
  custom.weight = std::stof(token);
  
  std::getline(ss, custom.voiceType, '|');
  std::getline(ss, custom.markings, '|');
  std::getline(ss, custom.presentation);
  
  return custom;
}
