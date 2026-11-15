#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Core/ChessTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChessAudioManagerSubsystem.generated.h"

class UAudioComponent;
class UChessAudioDataAsset;
class UChessSaveManagerSubsystem;
class USoundBase;
UENUM(BlueprintType)
enum class EChessMusicContext : uint8 { None, Menu, Gameplay, Custom };
UENUM(BlueprintType)
enum class EChessEntitySound : uint8 { Select, Move, Attack, Death };
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChessAudioSettingsChanged);

/** Local presentation service; controls update both active and future sounds. */
UCLASS()
class CHESSPLOSION_API UChessAudioManagerSubsystem : public UGameInstanceSubsystem
{
 GENERATED_BODY()
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual void Deinitialize() override;
 UPROPERTY(BlueprintAssignable, Category="Chessplosion|Audio")
 FChessAudioSettingsChanged OnAudioSettingsChanged;
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|Data")
 void SetAudioDataAsset(UChessAudioDataAsset* NewAudioDataAsset);
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio|Data")
 UChessAudioDataAsset* GetAudioDataAsset() const { return AudioDataAsset; }
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|Debug")
 bool ValidateAudioDataAsset() const;
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void LoadAudioSettings();
 /** Flush on Apply/menu close. Setters debounce automatic saves. */
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void SaveAudioSettings();
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void ResetAudioSettings();
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void SetMasterVolume(float NewVolume);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void SetMusicVolume(float NewVolume);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void SetSFXVolume(float NewVolume);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void SetUIVolume(float NewVolume);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void SetMuted(bool bNewMuted);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio")
 void ToggleMute() { SetMuted(!bIsMuted); }
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio")
 bool IsMuted() const { return bIsMuted; }
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio")
 float GetMasterVolume() const { return MasterVolume; }
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio")
 float GetMusicVolume() const { return MusicVolume; }
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio")
 float GetSFXVolume() const { return SFXVolume; }
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio")
 float GetUIVolume() const { return UIVolume; }
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|UI")
 void PlayUISound(USoundBase* Sound);
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio|UI")
 USoundBase* GetForwardNavigationSound() const;
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio|UI")
 USoundBase* GetBackwardNavigationSound() const;
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio|UI")
 USoundBase* GetActionNotAllowedSound() const;
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|SFX")
 void PlaySFXSound(USoundBase* Sound);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|SFX")
 void PlayEntitySound(FName EntityName, EChessEntitySound Event);
 /** Idempotent: requesting the same track does not restart it. */
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|Music")
 void PlayMusic(USoundBase* Sound);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|Music")
 void SetMusicContext(EChessMusicContext NewContext);
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio|Music")
 void StopMusic();
 UFUNCTION(BlueprintPure, Category="Chessplosion|Audio|Music")
 EChessMusicContext GetMusicContext() const { return MusicContext; }
 void PresentNetworkPosition(const FChessPosition& Position, int32 SelectedID,
  const FChessMatchResult& Result, EPlayerColor Perspective);
 void PlayMatchResult(const FChessMatchResult& Result, EPlayerColor Perspective);
private:
 friend class FChessAudioRuntimeTest;
 void InitializeAudioDataAsset();
 void ApplyVolumes();
 void SettingsChanged();
 void CopySettingsToSave();
 bool TickAudio(float DeltaSeconds);
 void HandleMapLoaded(UWorld* World);
 void EnterBackground();
 void EnterForeground();
 void LoseAudioFocus();
 void RegainAudioFocus();
 void StopOneShots();
 void StartMusic(USoundBase* Sound);
 void HandleMusicFinished(UAudioComponent* Component);
 void SpawnOneShot(USoundBase* Sound, bool bUI);
 float EffectiveGain(float CategoryVolume) const;
 UChessSaveManagerSubsystem* GetSaveManager() const;
 UPROPERTY(Transient) TObjectPtr<UChessAudioDataAsset> AudioDataAsset;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> MusicAudioComponent;
 UPROPERTY(Transient) TObjectPtr<USoundBase> CurrentMusic;
 TArray<TWeakObjectPtr<UAudioComponent>> ActiveUISounds, ActiveSFXSounds;
 float MasterVolume = 1.f, MusicVolume = 1.f, SFXVolume = 1.f, UIVolume = 1.f;
 bool bIsMuted = false, bInBackground = false, bFocusLost = false, bSettingsDirty = false;
 double SaveAfter = 0;
 EChessMusicContext MusicContext = EChessMusicContext::None;
 FTSTicker::FDelegateHandle TickHandle;
 FDelegateHandle MapHandle, BackgroundHandle, ForegroundHandle, FocusLostHandle, FocusGainedHandle, TerminateHandle;
 FChessPosition PreviousPosition;
 int32 PreviousSelectedID = INDEX_NONE;
 bool bHasPreviousPosition = false, bPresentedResult = false;
};
