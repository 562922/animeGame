#pragma once

#if defined(__has_include)
# if __has_include("CoreMinimal.h")
#  include "CoreMinimal.h"
#  include "Blueprint/UserWidget.h"
#  include "AnimeLoginWidget.generated.h"
# endif
#endif

// Template UUserWidget header for login/sign-up/character creation UI.
#if defined(CoreMinimal_h)
UCLASS()
class UAnimeLoginWidget : public UUserWidget {
  GENERATED_BODY()

public:
  // Called by Blueprint when user presses "Sign In"
  UFUNCTION(BlueprintImplementableEvent, Category = "AnimeGame|Login")
  void OnSignInRequested(const FString& SlotName);

  // Called by Blueprint when user presses "Sign Up"
  UFUNCTION(BlueprintImplementableEvent, Category = "AnimeGame|Login")
  void OnSignUpRequested(const FString& PlayerName);

  // Called by Blueprint when user creates character
  UFUNCTION(BlueprintImplementableEvent, Category = "AnimeGame|Login")
  void OnCreateCharacterRequested(const FString& CharacterName);
};
#endif
