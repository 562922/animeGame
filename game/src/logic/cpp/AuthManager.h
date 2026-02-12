#pragma once
#include <string>
#include <memory>

class SaveSystem;
class GameLogic;
class UIManager;

// Simple console-based authentication and character creation manager.
class AuthManager {
public:
  AuthManager(SaveSystem* save);
  ~AuthManager();

  // Run the console authentication flow. Returns true if user signed-in/created character.
  bool runAuthentication(GameLogic* logic);

private:
  SaveSystem* saveSystem;
  bool showMainMenu();
  bool handleSignIn(GameLogic* logic);
  bool handleSignUp(GameLogic* logic);
  bool handleCreateCharacter(GameLogic* logic, const std::string& name);
};
