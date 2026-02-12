#pragma once

#include <string>
#include <vector>
#include <map>

// Character customization options (inspired by Hero Forge)
struct CharacterCustomization {
  // Physical appearance
  std::string bodyType;      // "slim", "athletic", "muscular", "heavy"
  std::string faceShape;     // "round", "oval", "square", "heart", "diamond"
  std::string skinColor;     // Hex color code, e.g., "#FDBCB4" (pale), "#D4A373" (tan), "#713E1D" (dark)
  
  // Hair
  std::string hairStyle;     // "short", "medium", "long", "bald", "ponytail", "bun", "wavy", "curly"
  std::string hairColor;     // Hex color code, e.g., "#000000" (black), "#8B4513" (brown), "#FFD700" (blonde)
  
  // Facial features
  std::string eyeColor;      // Hex color code
  std::string eyeShape;      // "almond", "round", "cat", "hooded"
  std::string noseType;      // "button", "pointed", "bulbous", "roman"
  std::string mouthType;     // "thin", "full", "wide", "pouty"
  
  // Body proportions
  float height = 1.0f;       // 0.8 (short) to 1.2 (tall) scale
  float weight = 1.0f;       // 0.8 to 1.2 scale
  
  // Additional cosmetics
  std::string voiceType;     // "alto", "soprano", "tenor", "bass"
  std::string markings;      // "none", "scars", "tattoo", "birthmarks"
  
  // Gender presentation (not restricted to typical binary)
  std::string presentation;  // "masculine", "feminine", "neutral", "androgynous"
};

// Character class determines starting gear and stat bonuses
enum class CharacterClass {
  SWORDSMAN = 0,    // Heavy armor, one-handed sword + shield or two-handed
  DUALWIELDER = 1,  // Medium armor, two weapons
  MAGE = 2,         // Light armor, staff, high INT
  ARCHER = 3,       // Medium armor, bow + quiver, high DEX
  PALADIN = 4,      // Heavy armor, mace + shield, balanced HP/DEF
  ROGUE = 5         // Light armor, daggers, high AGI/CRT
};

// Class starting gear template
struct ClassTemplate {
  CharacterClass classType;
  std::string className;
  std::string description;
  
  // Starting equipment IDs
  std::vector<std::string> startingWeapons;
  std::vector<std::string> startingArmor;
  std::vector<std::string> startingItems;
  
  // Stat bonuses
  int strBonus = 0;
  int agiBonus = 0;
  int intBonus = 0;
  int vitBonus = 0;
  int dexBonus = 0;
  
  // Starting skills
  std::vector<std::string> startingSkills;
};

// Friend entry for friend lookup
struct FriendEntry {
  std::string friendID;
  std::string friendName;
  std::string lastSeen;
  int level = 1;
};

// Character creation manager
class CharacterCreation {
public:
  CharacterCreation();
  ~CharacterCreation();
  
  // Get available classes
  const std::vector<ClassTemplate>& getAvailableClasses() const { return availableClasses; }
  
  // Apply class template to customization
  void applyClassTemplate(CharacterClass classType, CharacterCustomization& outCustom);
  
  // Friend lookup
  std::vector<FriendEntry> searchFriends(const std::string& searchTerm);
  std::vector<FriendEntry> getAllFriends();
  bool addFriend(const std::string& friendName);
  
  // Customization validation
  bool isValidCustomization(const CharacterCustomization& custom) const;
  std::string serializeCustomization(const CharacterCustomization& custom) const;
  CharacterCustomization deserializeCustomization(const std::string& data) const;
  
private:
  std::vector<ClassTemplate> availableClasses;
  std::map<std::string, FriendEntry> friendsDatabase;
  
  void initializeClassTemplates();
  void initializeSampleFriends();
};
