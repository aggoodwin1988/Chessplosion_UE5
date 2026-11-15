#include "Audio/ChessAudioBlueprintLibrary.h"
#include "ChessAudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
void UChessAudioBlueprintLibrary::PlayUISound(const UObject* WorldContextObject, USoundBase* Sound)
{
 if (auto* GI = UGameplayStatics::GetGameInstance(WorldContextObject))
  if (auto* Audio = GI->GetSubsystem<UChessAudioManagerSubsystem>())
  {
   UE_LOG(LogTemp, Display, TEXT("Startup UI audio: %s (master=%.2f, UI=%.2f, muted=%d)"),
    *GetNameSafe(Sound), Audio->GetMasterVolume(), Audio->GetUIVolume(), Audio->IsMuted());
   Audio->PlayUISound(Sound);
  }
}
