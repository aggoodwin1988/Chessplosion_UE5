#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChessSettingsSaveGame.h"
#include "ChessAudioManagerSubsystem.generated.h"

class UAudioComponent;
class UChessAudioDataAsset;
class USoundBase;

UCLASS()
class CHESSPLOSION_API UChessAudioManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UChessAudioManagerSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// Audio data asset management
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio|Data")
	void SetAudioDataAsset(UChessAudioDataAsset* NewAudioDataAsset);

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Data")
	UChessAudioDataAsset* GetAudioDataAsset() const;

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio|Debug")
	bool ValidateAudioDataAsset() const;

	// Audio settings management
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void LoadAudioSettings();

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SaveAudioSettings();

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetMasterVolume(float NewVolume);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetMusicVolume(float NewVolume);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetSFXVolume(float NewVolume);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetUIVolume(float NewVolume);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetMuted(bool bNewMuted);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void ToggleMute();

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	bool IsMuted() const;

	// UI audio
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio|UI")
	void PlayUISound(USoundBase* Sound);

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetForwardNavigationSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetBackwardNavigationSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetActionNotAllowedSound() const;

	// Audio setting getters
	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetMasterVolume() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetMusicVolume() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetSFXVolume() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetUIVolume() const;

	// Music and SFX playback
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio|Music")
	void PlayMusic(USoundBase* Sound);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio|Music")
	void StopMusic();

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio|SFX")
	void PlaySFXSound(USoundBase* Sound);

private:
	void InitializeAudioDataAsset();
	void ApplyMusicVolume();

	UPROPERTY()
	TObjectPtr<UChessAudioDataAsset> AudioDataAsset;

	UPROPERTY()
	TObjectPtr<UChessSettingsSaveGame> CurrentSaveGame;

	UPROPERTY()
	float MasterVolume;

	UPROPERTY()
	float MusicVolume;

	UPROPERTY()
	float SFXVolume;

	UPROPERTY()
	float UIVolume;

	UPROPERTY()
	bool bIsMuted;

	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicAudioComponent;

	static const FString SaveSlotName;

	static const int32 UserIndex;
};