#include "AnimeGameManager.h"

#if defined(CoreMinimal_h)
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"

AAnimeGameManager::AAnimeGameManager() {
  PrimaryActorTick.bCanEverTick = true;
}

void AAnimeGameManager::BeginPlay() {
  Super::BeginPlay();
  // In Unreal: create the login widget if class provided
  if (LoginWidgetClass) {
    LoginWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), LoginWidgetClass);
    if (LoginWidgetInstance) {
      LoginWidgetInstance->AddToViewport();
    }
  }
}

void AAnimeGameManager::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);
  // Real-time update: call GameLogic->update(DeltaTime) if integrated
}

void AAnimeGameManager::InitializeGameFromUI(const FString& PlayerName) {
  // When called from UI (Blueprint), forward to GameLogic wrapper
  // Convert FString to std::string and call GameLogic API in your project
}

void AAnimeGameManager::ShowLoginWidget() {
  if (LoginWidgetInstance == nullptr && LoginWidgetClass) {
    LoginWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), LoginWidgetClass);
    if (LoginWidgetInstance) LoginWidgetInstance->AddToViewport();
  } else if (LoginWidgetInstance) {
    LoginWidgetInstance->SetVisibility(ESlateVisibility::Visible);
  }
}
#endif
