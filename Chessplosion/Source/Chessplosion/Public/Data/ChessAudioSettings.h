// ============================================================================
// ChessAudioSettings.h
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Project settings object for Chessplosion audio configuration. This lets the
// game choose its default audio data asset from Project Settings instead of
// hardcoding asset paths or wiring setup through level Blueprints.
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ChessAudioSettings.generated.h"

class UChessAudioDataAsset;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Chessplosion Audio"))
class CHESSPLOSION_API UChessAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UChessAudioSettings();

	virtual FName GetCategoryName() const override;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Audio Data")
	TSoftObjectPtr<UChessAudioDataAsset> DefaultAudioDataAsset;
};