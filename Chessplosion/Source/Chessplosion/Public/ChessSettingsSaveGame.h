#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/ChessTypes.h"
#include "Core/ChessEnums.h"
#include "ChessSettingsSaveGame.generated.h"

UCLASS()
class CHESSPLOSION_API UChessSettingsSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UChessSettingsSaveGame();

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	float MasterVolume;

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	float MusicVolume;

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	float SFXVolume;

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	float UIVolume;

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	float UIBrightness;

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	bool bIsMuted;

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	float Brightness;

	UPROPERTY(BlueprintReadWrite, Category = "Settings")
	EDifficultyLevel SelectedDifficulty;

};