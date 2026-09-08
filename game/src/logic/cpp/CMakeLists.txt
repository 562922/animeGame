cmake_minimum_required(VERSION 3.10)
project(AnimeGameCPP)

set(CMAKE_CXX_STANDARD 17)

add_library(GameLogic STATIC
  GameLogic.cpp
  Player.cpp
  Enemy.cpp
  CombatSystem.cpp
  ItemManager.cpp
  UIManager.cpp
  InputHandler.cpp
  SaveSystem.cpp
  DialogueSystem.cpp
  SkillSystem.cpp
  AuthManager.cpp
  CharacterCreation.cpp
)

target_include_directories(GameLogic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

find_path(NLOHMANN_JSON_INCLUDE_DIR nlohmann/json.hpp
  PATHS /opt/conda/include
)
if(NOT NLOHMANN_JSON_INCLUDE_DIR)
  message(FATAL_ERROR "nlohmann/json.hpp is required to load canonical JSON assets")
endif()
target_include_directories(GameLogic PUBLIC ${NLOHMANN_JSON_INCLUDE_DIR})
