#include "ChessAudioManagerSubsystem.h"

#include "ChessSettingsSaveGame.h"
#include "Components/AudioComponent.h"
#include "Data/ChessAudioDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Data/ChessAudioSettings.h"

const FString UChessAudioManagerSubsystem::SaveSlotName = TEXT("ChessplosionSaveSlot");
const int32 UChessAudioManagerSubsystem::UserIndex = 0;

UChessAudioManagerSubsystem::UChessAudioManagerSubsystem()
{
	AudioDataAsset = nullptr;
	CurrentSaveGame = nullptr;

	MasterVolume = 1.0f;
	MusicVolume = 1.0f;
	SFXVolume = 1.0f;
	UIVolume = 1.0f;
	bIsMuted = false;

	MusicAudioComponent = nullptr;
}

void UChessAudioManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadAudioSettings();
	InitializeAudioDataAsset();

	UE_LOG(LogTemp, Log, TEXT("ChessAudioManagerSubsystem initialized."));
}

void UChessAudioManagerSubsystem::SetAudioDataAsset(UChessAudioDataAsset* NewAudioDataAsset)
{
	AudioDataAsset = NewAudioDataAsset;

	if (!AudioDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioManagerSubsystem received a null AudioDataAsset."));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("ChessAudioManagerSubsystem audio data asset set to '%s'."), *AudioDataAsset->GetName());

	ValidateAudioDataAsset();
}

UChessAudioDataAsset* UChessAudioManagerSubsystem::GetAudioDataAsset() const
{
	return AudioDataAsset;
}

bool UChessAudioManagerSubsystem::ValidateAudioDataAsset() const
{
	if (!AudioDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioManagerSubsystem cannot validate audio data because AudioDataAsset is null."));
		return false;
	}

	return AudioDataAsset->ValidateAudioDataAsset();
}

void UChessAudioManagerSubsystem::LoadAudioSettings()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex))
	{
		CurrentSaveGame = Cast<UChessSettingsSaveGame>(
			UGameplayStatics::LoadGameFromSlot(SaveSlotName, UserIndex)
		);
	}
	else
	{
		CurrentSaveGame = Cast<UChessSettingsSaveGame>(
			UGameplayStatics::CreateSaveGameObject(UChessSettingsSaveGame::StaticClass())
		);

		SaveAudioSettings();
	}

	if (!CurrentSaveGame)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to load or create ChessSettingsSaveGame."));
		return;
	}

	MasterVolume = CurrentSaveGame->MasterVolume;
	MusicVolume = CurrentSaveGame->MusicVolume;
	SFXVolume = CurrentSaveGame->SFXVolume;
	UIVolume = CurrentSaveGame->UIVolume;
	bIsMuted = CurrentSaveGame->bIsMuted;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Audio settings loaded. Master: %.2f, Music: %.2f, SFX: %.2f, UI: %.2f, Muted: %s"),
		MasterVolume,
		MusicVolume,
		SFXVolume,
		UIVolume,
		bIsMuted ? TEXT("true") : TEXT("false")
	);
}

void UChessAudioManagerSubsystem::SaveAudioSettings()
{
	if (!CurrentSaveGame)
	{
		CurrentSaveGame = Cast<UChessSettingsSaveGame>(
			UGameplayStatics::CreateSaveGameObject(UChessSettingsSaveGame::StaticClass())
		);
	}

	if (!CurrentSaveGame)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to save audio settings because CurrentSaveGame is null."));
		return;
	}

	CurrentSaveGame->MasterVolume = MasterVolume;
	CurrentSaveGame->MusicVolume = MusicVolume;
	CurrentSaveGame->SFXVolume = SFXVolume;
	CurrentSaveGame->UIVolume = UIVolume;
	CurrentSaveGame->bIsMuted = bIsMuted;

	const bool bSaveSucceeded = UGameplayStatics::SaveGameToSlot(CurrentSaveGame, SaveSlotName, UserIndex);

	if (!bSaveSucceeded)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to save audio settings to slot '%s'."), *SaveSlotName);
	}
}

void UChessAudioManagerSubsystem::SetMasterVolume(float NewVolume)
{
	MasterVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	ApplyMusicVolume();
	SaveAudioSettings();
}

void UChessAudioManagerSubsystem::SetMusicVolume(float NewVolume)
{
	MusicVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	ApplyMusicVolume();
	SaveAudioSettings();
}

void UChessAudioManagerSubsystem::SetSFXVolume(float NewVolume)
{
	SFXVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	SaveAudioSettings();
}

void UChessAudioManagerSubsystem::SetUIVolume(float NewVolume)
{
	UIVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	SaveAudioSettings();
}

void UChessAudioManagerSubsystem::SetMuted(bool bNewMuted)
{
	bIsMuted = bNewMuted;
	ApplyMusicVolume();
	SaveAudioSettings();
}

void UChessAudioManagerSubsystem::ToggleMute()
{
	SetMuted(!bIsMuted);

	if (bIsMuted)
	{
		return;
	}
	// TODO: Get Game Context to decide whiich music to play , for now just play menu music
	PlayMusic(AudioDataAsset ? AudioDataAsset->GetMenuMusic() : nullptr);
}

bool UChessAudioManagerSubsystem::IsMuted() const
{
	return bIsMuted;
}

void UChessAudioManagerSubsystem::PlayUISound(USoundBase* Sound)
{
	if (bIsMuted)
	{
		return;
	}

	if (!Sound)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayUISound called with null Sound."));
		return;
	}

	const float FinalVolume = MasterVolume * UIVolume;

	UGameplayStatics::PlaySound2D(this, Sound, FinalVolume);
}

USoundBase* UChessAudioManagerSubsystem::GetForwardNavigationSound() const
{
	if (!AudioDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot get ForwardNavigationSound because AudioDataAsset is null."));
		return nullptr;
	}

	return AudioDataAsset->GetForwardNavigationSound();
}

USoundBase* UChessAudioManagerSubsystem::GetBackwardNavigationSound() const
{
	if (!AudioDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot get BackwardNavigationSound because AudioDataAsset is null."));
		return nullptr;
	}

	return AudioDataAsset->GetBackwardNavigationSound();
}

USoundBase* UChessAudioManagerSubsystem::GetActionNotAllowedSound() const
{
	if (!AudioDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot get ActionNotAllowedSound because AudioDataAsset is null."));
		return nullptr;
	}

	return AudioDataAsset->GetActionNotAllowedSound();
}

float UChessAudioManagerSubsystem::GetMasterVolume() const
{
	return MasterVolume;
}

float UChessAudioManagerSubsystem::GetMusicVolume() const
{
	return MusicVolume;
}

float UChessAudioManagerSubsystem::GetSFXVolume() const
{
	return SFXVolume;
}

float UChessAudioManagerSubsystem::GetUIVolume() const
{
	return UIVolume;
}

void UChessAudioManagerSubsystem::PlayMusic(USoundBase* Sound)
{
	if (bIsMuted)
	{
		return;
	}

	if (!Sound)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayMusic called with null Sound."));
		return;
	}

	StopMusic();

	const float FinalVolume = MasterVolume * MusicVolume;
	MusicAudioComponent = UGameplayStatics::SpawnSound2D(this, Sound, FinalVolume);

	if (!MusicAudioComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to spawn music audio component for '%s'."), *Sound->GetName());
	}
}

void UChessAudioManagerSubsystem::StopMusic()
{
	if (!MusicAudioComponent)
	{
		return;
	}

	MusicAudioComponent->Stop();
	
}

void UChessAudioManagerSubsystem::PlaySFXSound(USoundBase* Sound)
{
	if (bIsMuted)
	{
		return;
	}

	if (!Sound)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlaySFXSound called with null Sound."));
		return;
	}

	const float FinalVolume = MasterVolume * SFXVolume;

	UGameplayStatics::PlaySound2D(this, Sound, FinalVolume);
}

void UChessAudioManagerSubsystem::InitializeAudioDataAsset()
{
	UE_LOG(LogTemp, Warning, TEXT("InitializeAudioDataAsset() was called."));

	const UChessAudioSettings* AudioSettings = GetDefault<UChessAudioSettings>();

	if (!IsValid(AudioSettings))
	{
		UE_LOG(LogTemp, Error, TEXT("ChessAudioManagerSubsystem: AudioSettings is invalid."));
		return;
	}

	if (AudioSettings->DefaultAudioDataAsset.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("ChessAudioManagerSubsystem: DefaultAudioDataAsset is not set in Project Settings."));
		return;
	}

	UChessAudioDataAsset* LoadedAudioDataAsset = AudioSettings->DefaultAudioDataAsset.LoadSynchronous();

	if (!IsValid(LoadedAudioDataAsset))
	{
		UE_LOG(LogTemp, Error, TEXT("ChessAudioManagerSubsystem: Failed to load DefaultAudioDataAsset."));
		return;
	}

	AudioDataAsset = LoadedAudioDataAsset;

	UE_LOG(LogTemp, Log, TEXT("ChessAudioManagerSubsystem: Loaded audio data asset successfully: %s"), *AudioDataAsset->GetName());
}

void UChessAudioManagerSubsystem::ApplyMusicVolume()
{
	if (!MusicAudioComponent)
	{
		return;
	}

	const float FinalVolume = bIsMuted ? 0.0f : MasterVolume * MusicVolume;
	MusicAudioComponent->SetVolumeMultiplier(FinalVolume);
}