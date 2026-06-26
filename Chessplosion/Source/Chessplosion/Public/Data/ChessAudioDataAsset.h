// ============================================================================
// ChessAudioDataAsset.h
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Central data asset for Chessplosion audio references. This asset stores
// reusable UI, entity, explosion, result, and music sound groups so gameplay
// and UI systems can request sounds without hardcoding asset references.
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ChessAudioDataAsset.generated.h"

class USoundBase;

USTRUCT(BlueprintType)
struct FChessUiAudioSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|UI")
	TObjectPtr<USoundBase> ForwardNavigation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|UI")
	TObjectPtr<USoundBase> BackwardNavigation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|UI")
	TObjectPtr<USoundBase> ActionNotAllowed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|UI")
	TObjectPtr<USoundBase> Confirm;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|UI")
	TObjectPtr<USoundBase> Cancel;
};

USTRUCT(BlueprintType)
struct FChessEntityAudioSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Entity")
	TArray<TObjectPtr<USoundBase>> SelectSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Entity")
	TArray<TObjectPtr<USoundBase>> MoveSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Entity")
	TArray<TObjectPtr<USoundBase>> AttackSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Entity")
	TArray<TObjectPtr<USoundBase>> DeathSounds;
};

USTRUCT(BlueprintType)
struct FChessEntityAudioCollection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Entity")
	FChessEntityAudioSet DefaultEntitySounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Entity")
	TMap<FName, FChessEntityAudioSet> EntitySoundsByName;
};

USTRUCT(BlueprintType)
struct FChessExplosionAudioSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Explosions")
	TArray<TObjectPtr<USoundBase>> SmallExplosions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Explosions")
	TArray<TObjectPtr<USoundBase>> MediumExplosions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Explosions")
	TArray<TObjectPtr<USoundBase>> LargeExplosions;
};

USTRUCT(BlueprintType)
struct FChessResultAudioSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Results")
	TArray<TObjectPtr<USoundBase>> VictorySounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Results")
	TArray<TObjectPtr<USoundBase>> FailureSounds;
};

USTRUCT(BlueprintType)
struct FChessMusicAudioSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Music")
	TArray<TObjectPtr<USoundBase>> MenuMusicOptions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio|Music")
	TArray<TObjectPtr<USoundBase>> GameplayMusicOptions;
};

UCLASS(BlueprintType)
class CHESSPLOSION_API UChessAudioDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetForwardNavigationSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetBackwardNavigationSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetActionNotAllowedSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetConfirmSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|UI")
	USoundBase* GetCancelSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Entity")
	USoundBase* GetEntitySelectSound(FName EntityName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Entity")
	USoundBase* GetEntityMoveSound(FName EntityName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Entity")
	USoundBase* GetEntityAttackSound(FName EntityName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Entity")
	USoundBase* GetEntityDeathSound(FName EntityName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Pieces")
	USoundBase* GetPieceSelectedSound(FName PieceName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Pieces")
	USoundBase* GetPieceMoveSound(FName PieceName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Pieces")
	USoundBase* GetPieceAttackSound(FName PieceName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Pieces")
	USoundBase* GetPieceDeathSound(FName PieceName) const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Explosions")
	USoundBase* GetSmallExplosionSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Explosions")
	USoundBase* GetMediumExplosionSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Explosions")
	USoundBase* GetLargeExplosionSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Results")
	USoundBase* GetVictorySound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Results")
	USoundBase* GetFailureSound() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Music")
	USoundBase* GetMenuMusic() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Audio|Music")
	USoundBase* GetRandomGameplayMusic() const;

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Audio|Debug")
	bool ValidateAudioDataAsset() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio")
	FChessUiAudioSet UiSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio")
	FChessEntityAudioCollection EntitySounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio")
	FChessExplosionAudioSet ExplosionSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio")
	FChessResultAudioSet ResultSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chessplosion|Audio")
	FChessMusicAudioSet MusicSounds;

private:
	static USoundBase* GetRandomSoundFromArray(
		const TArray<TObjectPtr<USoundBase>>& SoundOptions,
		const FString& DebugContext
	);

	const FChessEntityAudioSet* FindEntityAudioSet(FName EntityName) const;
};