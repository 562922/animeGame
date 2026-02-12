#include "AuthManager.h"
#include "SaveSystem.h"
#include "GameLogic.h"
#include <iostream>

AuthManager::AuthManager(SaveSystem* save) : saveSystem(save) {}
AuthManager::~AuthManager() {}

bool AuthManager::showMainMenu() {
  std::cout << "\n=== Welcome to AnimeGame ===\n";
  std::cout << "1) Sign In\n";
  std::cout << "2) Sign Up (Create New Account)\n";
  std::cout << "3) Create New Character (Quick)\n";
  std::cout << "4) Quit\n";
  std::cout << "Select option: ";
  int choice = 0;
  if (!(std::cin >> choice)) {
    std::cin.clear();
    std::cin.ignore(10000, '\n');
    return false;
  }
  if (choice == 1) return true; // Sign in
  if (choice == 2) return true; // Sign up
  if (choice == 3) return true; // Create character
  return false; // Quit or invalid
}

bool AuthManager::handleSignIn(GameLogic* logic) {
  std::cout << "Enter save slot name to sign in (e.g. player_0000): ";
  std::string slot;
  std::cin >> slot;
  if (logic->loadGame(slot)) {
    std::cout << "Loaded save slot: " << slot << "\n";
    return true;
  }
  std::cout << "Failed to load slot: " << slot << "\n";
  return false;
}

bool AuthManager::handleSignUp(GameLogic* logic) {
  std::cout << "Create account - enter player name: ";
  std::string name;
  std::cin >> std::ws;
  std::getline(std::cin, name);
  if (name.empty()) {
    std::cout << "Name cannot be empty.\n";
    return false;
  }
  // Initialize new game with player name and quicksave
  if (logic->initializeNewGame(name)) {
    if (logic->quickSave()) {
      std::cout << "Account created and saved as '" << name << "'.\n";
    } else {
      std::cout << "Account created but failed to quicksave.\n";
    }
    return true;
  }
  return false;
}

bool AuthManager::handleCreateCharacter(GameLogic* logic, const std::string& name) {
  // Simple wrapper to call initializeNewGame
  if (logic->initializeNewGame(name)) {
    std::cout << "Character '" << name << "' created.\n";
    logic->quickSave();
    return true;
  }
  return false;
}

bool AuthManager::runAuthentication(GameLogic* logic) {
  while (true) {
    std::cout << "\n=== Authentication ===\n";
    std::cout << "1) Sign In\n2) Sign Up\n3) Create Quick Character\n4) Quit\n";
    std::cout << "Choice: ";
    int c = 0;
    if (!(std::cin >> c)) {
      std::cin.clear();
      std::cin.ignore(10000, '\n');
      continue;
    }
    if (c == 1) {
      if (handleSignIn(logic)) return true;
    } else if (c == 2) {
      if (handleSignUp(logic)) return true;
    } else if (c == 3) {
      std::cout << "Enter character name: ";
      std::string name;
      std::cin >> std::ws;
      std::getline(std::cin, name);
      if (!name.empty() && handleCreateCharacter(logic, name)) return true;
    } else if (c == 4) {
      std::cout << "Exiting...\n";
      return false;
    }
  }
}
