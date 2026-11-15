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
	TArray<USoundBase*> Usable;
	for (USoundBase* Sound : SoundOptions) if (IsValid(Sound)) Usable.Add(Sound);
	if (Usable.IsEmpty())
	{
		UE_LOG(LogTemp, Verbose, TEXT("%s has no usable sound options assigned."), *DebugContext);
		return nullptr;
	}

	const int32 RandomIndex = FMath::RandRange(0, Usable.Num() - 1);
	USoundBase* SelectedSound = Usable[RandomIndex];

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
		return &EntitySounds.DefaultEntitySounds;
	}

	if (const FChessEntityAudioSet* FoundSet = EntitySounds.EntitySoundsByName.Find(EntityName))
	{
		return FoundSet;
	}

		UE_LOG(LogTemp, Verbose, TEXT("No entity audio set found for '%s' on '%s'. Falling back to default entity sounds."), *EntityName.ToString(), *GetName());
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
 bool bValid = true;
 const auto Require = [&bValid, this](bool bAssigned, const TCHAR* Group)
 {
  if (!bAssigned)
  {
   UE_LOG(LogTemp, Warning, TEXT("Audio validation failed: %s / %s is missing or contains null entries."), *GetName(), Group);
   bValid = false;
  }
 };
 const auto ValidArray = [](const TArray<TObjectPtr<USoundBase>>& Sounds)
 {
  return !Sounds.IsEmpty() && !Sounds.ContainsByPredicate([](const auto& Sound) { return !IsValid(Sound); });
 };
 Require(IsValid(UiSounds.ForwardNavigation), TEXT("UI.ForwardNavigation"));
 Require(IsValid(UiSounds.BackwardNavigation), TEXT("UI.BackwardNavigation"));
 Require(IsValid(UiSounds.ActionNotAllowed), TEXT("UI.ActionNotAllowed"));
 Require(IsValid(UiSounds.Confirm), TEXT("UI.Confirm"));
 Require(IsValid(UiSounds.Cancel), TEXT("UI.Cancel"));
 Require(ValidArray(EntitySounds.DefaultEntitySounds.SelectSounds), TEXT("Default.Select"));
 Require(ValidArray(EntitySounds.DefaultEntitySounds.MoveSounds), TEXT("Default.Move"));
 Require(ValidArray(EntitySounds.DefaultEntitySounds.AttackSounds), TEXT("Default.Attack"));
 Require(ValidArray(EntitySounds.DefaultEntitySounds.DeathSounds), TEXT("Default.Death"));
 Require(ValidArray(MusicSounds.MenuMusicOptions), TEXT("Music.Menu"));
 Require(ValidArray(MusicSounds.GameplayMusicOptions), TEXT("Music.Gameplay"));
 Require(ValidArray(ResultSounds.VictorySounds), TEXT("Result.Victory"));
 Require(ValidArray(ResultSounds.FailureSounds), TEXT("Result.Failure"));
 Require(ValidArray(ExplosionSounds.SmallExplosions), TEXT("Explosion.Small"));
 Require(ValidArray(ExplosionSounds.MediumExplosions), TEXT("Explosion.Medium"));
 Require(ValidArray(ExplosionSounds.LargeExplosions), TEXT("Explosion.Large"));
 for (const auto& Entry : EntitySounds.EntitySoundsByName)
 {
  // Empty per-entity arrays intentionally inherit defaults; null entries are authoring errors.
  const auto NoNulls = [](const auto& Sounds)
  {
   return !Sounds.ContainsByPredicate([](const auto& Sound) { return !IsValid(Sound); });
  };
  Require(!Entry.Key.IsNone() && NoNulls(Entry.Value.SelectSounds) && NoNulls(Entry.Value.MoveSounds)
   && NoNulls(Entry.Value.AttackSounds) && NoNulls(Entry.Value.DeathSounds), *Entry.Key.ToString());
 }
 if (bValid) UE_LOG(LogTemp, Log, TEXT("Chess audio validation passed: %s"), *GetName());
 return bValid;
}
