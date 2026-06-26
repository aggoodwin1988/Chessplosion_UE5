#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChessSettingsSaveGame.h"
#include "ChessAudioManagerSubsystem.generated.h"

class USoundBase;
class UAudioComponent;

UCLASS()
class CHESSPLOSION_API UChessAudioManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UChessAudioManagerSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// Audio settings management
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void LoadAudioSettings();

	// Save the current audio settings to the save game
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SaveAudioSettings();

	// Setters for audio settings
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetMasterVolume(float NewVolume);

	// Setters for audio settings
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetMusicVolume(float NewVolume);

	// Setters for audio settings
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetSFXVolume(float NewVolume);

	// Setters for audio settings
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetUIVolume(float NewVolume);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void SetMuted(bool bNewMuted);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void ToggleMute();

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	bool IsMuted() const;

	// Play a UI sound effect
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void PlayUISound(USoundBase* Sound);

	// Getters for audio settings
	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetMasterVolume() const;

	// Getters for audio settings
	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetMusicVolume() const;

	// Getters for audio settings
	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetSFXVolume() const;

	// Getters for audio settings
	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetUIVolume() const;

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void PlayMusic(USoundBase* sound);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void StopMusic();

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio")
	void PlaySFXSound(USoundBase* sound);

	

private:
	void ApplyMusicVolume();

	// Save game object to hold the audio settings
	UPROPERTY()
	UChessSettingsSaveGame* CurrentSaveGame;

	// Audio settings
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
	UAudioComponent* MusicAudioComponent;


	// Save slot name and user index for saving/loading settings
	static const FString SaveSlotName;

	static const int32 UserIndex;

};