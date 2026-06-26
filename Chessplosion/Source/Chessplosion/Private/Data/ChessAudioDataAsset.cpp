// ============================================================================
// ChessAudioDataAsset.cpp
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Implements lookup helpers and validation for the centralized Chessplosion
// audio data asset.
// ============================================================================

#include "Data/ChessAudioDataAsset.h"

#include "Sound/SoundBase.h"

USoundBase* UChessAudioDataAsset::GetRandomSoundFromArray(
	const TArray<TObjectPtr<USoundBase>>& SoundOptions,
	const FString& DebugContext
)
{
	if (SoundOptions.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s has no sound options assigned."), *DebugContext);
		return nullptr;
	}

	const int32 RandomIndex = FMath::RandRange(0, SoundOptions.Num() - 1);
	USoundBase* SelectedSound = SoundOptions[RandomIndex];

	if (!SelectedSound)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s selected a null sound at index %d."), *DebugContext, RandomIndex);
	}

	return SelectedSound;
}

const FChessEntityAudioSet* UChessAudioDataAsset::FindEntityAudioSet(FName EntityName) const
{
	if (EntityName.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("FindEntityAudioSet called with empty EntityName on '%s'. Falling back to default entity sounds."), *GetName());
		return &EntitySounds.DefaultEntitySounds;
	}

	if (const FChessEntityAudioSet* FoundSet = EntitySounds.EntitySoundsByName.Find(EntityName))
	{
		return FoundSet;
	}

	UE_LOG(LogTemp, Warning, TEXT("No entity audio set found for '%s' on '%s'. Falling back to default entity sounds."), *EntityName.ToString(), *GetName());
	return &EntitySounds.DefaultEntitySounds;
}

USoundBase* UChessAudioDataAsset::GetForwardNavigationSound() const
{
	if (!UiSounds.ForwardNavigation)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioDataAsset '%s' is missing UI ForwardNavigation sound."), *GetName());
	}

	return UiSounds.ForwardNavigation;
}

USoundBase* UChessAudioDataAsset::GetBackwardNavigationSound() const
{
	if (!UiSounds.BackwardNavigation)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioDataAsset '%s' is missing UI BackwardNavigation sound."), *GetName());
	}

	return UiSounds.BackwardNavigation;
}

USoundBase* UChessAudioDataAsset::GetActionNotAllowedSound() const
{
	if (!UiSounds.ActionNotAllowed)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioDataAsset '%s' is missing UI ActionNotAllowed sound."), *GetName());
	}

	return UiSounds.ActionNotAllowed;
}

USoundBase* UChessAudioDataAsset::GetConfirmSound() const
{
	if (!UiSounds.Confirm)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioDataAsset '%s' is missing UI Confirm sound."), *GetName());
	}

	return UiSounds.Confirm;
}

USoundBase* UChessAudioDataAsset::GetCancelSound() const
{
	if (!UiSounds.Cancel)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioDataAsset '%s' is missing UI Cancel sound."), *GetName());
	}

	return UiSounds.Cancel;
}

USoundBase* UChessAudioDataAsset::GetEntitySelectSound(FName EntityName) const
{
	const FChessEntityAudioSet* EntityAudioSet = FindEntityAudioSet(EntityName);

	if (!EntityAudioSet)
	{
		return nullptr;
	}

	USoundBase* SelectedSound = GetRandomSoundFromArray(
		EntityAudioSet->SelectSounds,
		FString::Printf(TEXT("Entity '%s' SelectSounds on '%s'"), *EntityName.ToString(), *GetName())
	);

	if (!SelectedSound && EntityAudioSet != &EntitySounds.DefaultEntitySounds)
	{
		return GetRandomSoundFromArray(
			EntitySounds.DefaultEntitySounds.SelectSounds,
			FString::Printf(TEXT("DefaultEntity SelectSounds fallback on '%s'"), *GetName())
		);
	}

	return SelectedSound;
}

USoundBase* UChessAudioDataAsset::GetEntityMoveSound(FName EntityName) const
{
	const FChessEntityAudioSet* EntityAudioSet = FindEntityAudioSet(EntityName);

	if (!EntityAudioSet)
	{
		return nullptr;
	}

	USoundBase* SelectedSound = GetRandomSoundFromArray(
		EntityAudioSet->MoveSounds,
		FString::Printf(TEXT("Entity '%s' MoveSounds on '%s'"), *EntityName.ToString(), *GetName())
	);

	if (!SelectedSound && EntityAudioSet != &EntitySounds.DefaultEntitySounds)
	{
		return GetRandomSoundFromArray(
			EntitySounds.DefaultEntitySounds.MoveSounds,
			FString::Printf(TEXT("DefaultEntity MoveSounds fallback on '%s'"), *GetName())
		);
	}

	return SelectedSound;
}

USoundBase* UChessAudioDataAsset::GetEntityAttackSound(FName EntityName) const
{
	const FChessEntityAudioSet* EntityAudioSet = FindEntityAudioSet(EntityName);

	if (!EntityAudioSet)
	{
		return nullptr;
	}

	USoundBase* SelectedSound = GetRandomSoundFromArray(
		EntityAudioSet->AttackSounds,
		FString::Printf(TEXT("Entity '%s' AttackSounds on '%s'"), *EntityName.ToString(), *GetName())
	);

	if (!SelectedSound && EntityAudioSet != &EntitySounds.DefaultEntitySounds)
	{
		return GetRandomSoundFromArray(
			EntitySounds.DefaultEntitySounds.AttackSounds,
			FString::Printf(TEXT("DefaultEntity AttackSounds fallback on '%s'"), *GetName())
		);
	}

	return SelectedSound;
}

USoundBase* UChessAudioDataAsset::GetEntityDeathSound(FName EntityName) const
{
	const FChessEntityAudioSet* EntityAudioSet = FindEntityAudioSet(EntityName);

	if (!EntityAudioSet)
	{
		return nullptr;
	}

	USoundBase* SelectedSound = GetRandomSoundFromArray(
		EntityAudioSet->DeathSounds,
		FString::Printf(TEXT("Entity '%s' DeathSounds on '%s'"), *EntityName.ToString(), *GetName())
	);

	if (!SelectedSound && EntityAudioSet != &EntitySounds.DefaultEntitySounds)
	{
		return GetRandomSoundFromArray(
			EntitySounds.DefaultEntitySounds.DeathSounds,
			FString::Printf(TEXT("DefaultEntity DeathSounds fallback on '%s'"), *GetName())
		);
	}

	return SelectedSound;
}

USoundBase* UChessAudioDataAsset::GetPieceSelectedSound(FName PieceName) const
{
	return GetEntitySelectSound(PieceName);
}

USoundBase* UChessAudioDataAsset::GetPieceMoveSound(FName PieceName) const
{
	return GetEntityMoveSound(PieceName);
}

USoundBase* UChessAudioDataAsset::GetPieceAttackSound(FName PieceName) const
{
	return GetEntityAttackSound(PieceName);
}

USoundBase* UChessAudioDataAsset::GetPieceDeathSound(FName PieceName) const
{
	return GetEntityDeathSound(PieceName);
}

USoundBase* UChessAudioDataAsset::GetSmallExplosionSound() const
{
	return GetRandomSoundFromArray(
		ExplosionSounds.SmallExplosions,
		FString::Printf(TEXT("SmallExplosions on '%s'"), *GetName())
	);
}

USoundBase* UChessAudioDataAsset::GetMediumExplosionSound() const
{
	return GetRandomSoundFromArray(
		ExplosionSounds.MediumExplosions,
		FString::Printf(TEXT("MediumExplosions on '%s'"), *GetName())
	);
}

USoundBase* UChessAudioDataAsset::GetLargeExplosionSound() const
{
	return GetRandomSoundFromArray(
		ExplosionSounds.LargeExplosions,
		FString::Printf(TEXT("LargeExplosions on '%s'"), *GetName())
	);
}

USoundBase* UChessAudioDataAsset::GetVictorySound() const
{
	return GetRandomSoundFromArray(
		ResultSounds.VictorySounds,
		FString::Printf(TEXT("VictorySounds on '%s'"), *GetName())
	);
}

USoundBase* UChessAudioDataAsset::GetFailureSound() const
{
	return GetRandomSoundFromArray(
		ResultSounds.FailureSounds,
		FString::Printf(TEXT("FailureSounds on '%s'"), *GetName())
	);
}

USoundBase* UChessAudioDataAsset::GetMenuMusic() const
{
	return GetRandomSoundFromArray(
		MusicSounds.MenuMusicOptions,
		FString::Printf(TEXT("MenuMusicOptions on '%s'"), *GetName())
	);
}

USoundBase* UChessAudioDataAsset::GetRandomGameplayMusic() const
{
	return GetRandomSoundFromArray(
		MusicSounds.GameplayMusicOptions,
		FString::Printf(TEXT("GameplayMusicOptions on '%s'"), *GetName())
	);
}

bool UChessAudioDataAsset::ValidateAudioDataAsset() const
{
	bool bIsValid = true;

	if (!UiSounds.ForwardNavigation)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation failed: '%s' missing UI ForwardNavigation sound."), *GetName());
		bIsValid = false;
	}

	if (!UiSounds.BackwardNavigation)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation failed: '%s' missing UI BackwardNavigation sound."), *GetName());
		bIsValid = false;
	}

	if (!UiSounds.ActionNotAllowed)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing UI ActionNotAllowed sound."), *GetName());
	}

	if (EntitySounds.DefaultEntitySounds.SelectSounds.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing default entity SelectSounds."), *GetName());
	}

	if (EntitySounds.DefaultEntitySounds.MoveSounds.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing default entity MoveSounds."), *GetName());
	}

	if (EntitySounds.DefaultEntitySounds.AttackSounds.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing default entity AttackSounds."), *GetName());
	}

	if (EntitySounds.DefaultEntitySounds.DeathSounds.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing default entity DeathSounds."), *GetName());
	}

	if (ExplosionSounds.SmallExplosions.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing SmallExplosions."), *GetName());
	}

	if (ExplosionSounds.MediumExplosions.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing MediumExplosions."), *GetName());
	}

	if (ExplosionSounds.LargeExplosions.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing LargeExplosions."), *GetName());
	}

	if (ResultSounds.VictorySounds.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing VictorySounds."), *GetName());
	}

	if (ResultSounds.FailureSounds.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing FailureSounds."), *GetName());
	}

	if (MusicSounds.MenuMusicOptions.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing MenuMusicOptions."), *GetName());
	}

	if (MusicSounds.GameplayMusicOptions.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validation warning: '%s' missing GameplayMusicOptions."), *GetName());
	}

	if (bIsValid)
	{
		UE_LOG(LogTemp, Log, TEXT("ChessAudioDataAsset '%s' validation passed."), *GetName());
	}

	return bIsValid;
}