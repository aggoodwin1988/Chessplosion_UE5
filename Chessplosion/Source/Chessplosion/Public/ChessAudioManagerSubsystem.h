#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChessSettingsSaveGame.h"
#include "ChessAudioManagerSubsystem.generated.h"

class USoundBase;

UCLASS()
class CHESSPLOSION_API UChessAudioManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UChessAudioManagerSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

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
	void PlayUISound(USoundBase* Sound);

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetMasterVolume() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetMusicVolume() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetSFXVolume() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio")
	float GetUIVolume() const;

private:
	UPROPERTY()
	UChessSettingsSaveGame* CurrentSaveGame;

	UPROPERTY()
	float MasterVolume;

	UPROPERTY()
	float MusicVolume;

	UPROPERTY()
	float SFXVolume;

	UPROPERTY()
	float UIVolume;

	static const FString SaveSlotName;
	static const int32 UserIndex;
};