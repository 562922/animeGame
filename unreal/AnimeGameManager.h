#pragma once

#if defined(__has_include)
# if __has_include("CoreMinimal.h")
#  include "CoreMinimal.h"
#  include "GameFramework/Actor.h"
#  include "AnimeGameManager.generated.h"
# endif
#endif

// Template Unreal wrapper actor to manage GameLogic and UI login flow.
// Copy this file into your Unreal project's Source folder (replace include paths as needed).

#if defined(CoreMinimal_h)
UCLASS()
class AAnimeGameManager : public AActor {
  GENERATED_BODY()

public:
  AAnimeGameManager();
  virtual void BeginPlay() override;
  virtual void Tick(float DeltaTime) override;

  // Initialize the game from UI
  UFUNCTION(BlueprintCallable, Category = "AnimeGame")
  void InitializeGameFromUI(const FString& PlayerName);

  // Show login widget
  UFUNCTION(BlueprintCallable, Category = "AnimeGame")
  void ShowLoginWidget();

protected:
  // Login widget class set in editor
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimeGame|UI")
  TSubclassOf<class UUserWidget> LoginWidgetClass;

private:
  UPROPERTY()
  class UUserWidget* LoginWidgetInstance = nullptr;

  // pointer holder for the game logic instance (non-owning)
  void* GameLogicInstance = nullptr; // replace with GameLogic* when copied into UE project
};
#endif
