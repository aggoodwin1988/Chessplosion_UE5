#include "ChessAudioManagerSubsystem.h"

#include "ChessSettingsSaveGame.h"
#include "Components/AudioComponent.h"
#include "Data/ChessAudioDataAsset.h"
#include "Data/ChessAudioSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "SubSys/ChessSaveManagerSubsystem.h"

UChessAudioManagerSubsystem::UChessAudioManagerSubsystem()
{
	AudioDataAsset = nullptr;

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

	// I need the save manager initialized before I try to load audio settings.
	Collection.InitializeDependency<UChessSaveManagerSubsystem>();

	LoadAudioSettings();
	InitializeAudioDataAsset();

	UE_LOG(LogTemp, Log, TEXT("ChessAudioManagerSubsystem initialized."));
}

UChessSaveManagerSubsystem* UChessAudioManagerSubsystem::GetSaveManager() const
{
	if (!GetGameInstance())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessAudioManagerSubsystem cannot access SaveManager because GameInstance is null.")
		);

		return nullptr;
	}

	return GetGameInstance()->GetSubsystem<UChessSaveManagerSubsystem>();
}

void UChessAudioManagerSubsystem::SetAudioDataAsset(UChessAudioDataAsset* NewAudioDataAsset)
{
	AudioDataAsset = NewAudioDataAsset;

	if (!AudioDataAsset)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessAudioManagerSubsystem received a null AudioDataAsset.")
		);

		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("ChessAudioManagerSubsystem audio data asset set to '%s'."),
		*AudioDataAsset->GetName()
	);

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
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessAudioManagerSubsystem cannot validate audio data because AudioDataAsset is null.")
		);

		return false;
	}

	return AudioDataAsset->ValidateAudioDataAsset();
}

void UChessAudioManagerSubsystem::LoadAudioSettings()
{
	UChessSaveManagerSubsystem* SaveManager = GetSaveManager();

	if (!SaveManager)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to load audio settings because SaveManager is unavailable.")
		);

		return;
	}

	UChessSettingsSaveGame* SettingsSaveGame = SaveManager->GetSettingsSaveGame();

	if (!SettingsSaveGame)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to load audio settings because SettingsSaveGame is null.")
		);

		return;
	}

	MasterVolume = SettingsSaveGame->MasterVolume;
	MusicVolume = SettingsSaveGame->MusicVolume;
	SFXVolume = SettingsSaveGame->SFXVolume;
	UIVolume = SettingsSaveGame->UIVolume;
	bIsMuted = SettingsSaveGame->bIsMuted;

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
	UChessSaveManagerSubsystem* SaveManager = GetSaveManager();

	if (!SaveManager)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to save audio settings because SaveManager is unavailable.")
		);

		return;
	}

	UChessSettingsSaveGame* SettingsSaveGame = SaveManager->GetSettingsSaveGame();

	if (!SettingsSaveGame)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to save audio settings because SettingsSaveGame is null.")
		);

		return;
	}

	SettingsSaveGame->MasterVolume = MasterVolume;
	SettingsSaveGame->MusicVolume = MusicVolume;
	SettingsSaveGame->SFXVolume = SFXVolume;
	SettingsSaveGame->UIVolume = UIVolume;
	SettingsSaveGame->bIsMuted = bIsMuted;

	if (!SaveManager->SaveSettings())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessAudioManagerSubsystem failed to persist audio settings through SaveManager.")
		);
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

	// TODO: I need game context here to determine which music should play.
	// For now I play the menu music when audio is unmuted.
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
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("PlayUISound called with null Sound.")
		);

		return;
	}

	const float FinalVolume = MasterVolume * UIVolume;

	UGameplayStatics::PlaySound2D(this, Sound, FinalVolume);
}

USoundBase* UChessAudioManagerSubsystem::GetForwardNavigationSound() const
{
	if (!AudioDataAsset)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Cannot get ForwardNavigationSound because AudioDataAsset is null.")
		);

		return nullptr;
	}

	return AudioDataAsset->GetForwardNavigationSound();
}

USoundBase* UChessAudioManagerSubsystem::GetBackwardNavigationSound() const
{
	if (!AudioDataAsset)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Cannot get BackwardNavigationSound because AudioDataAsset is null.")
		);

		return nullptr;
	}

	return AudioDataAsset->GetBackwardNavigationSound();
}

USoundBase* UChessAudioManagerSubsystem::GetActionNotAllowedSound() const
{
	if (!AudioDataAsset)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Cannot get ActionNotAllowedSound because AudioDataAsset is null.")
		);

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
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("PlayMusic called with null Sound.")
		);

		return;
	}

	StopMusic();

	const float FinalVolume = MasterVolume * MusicVolume;

	MusicAudioComponent = UGameplayStatics::SpawnSound2D(
		this,
		Sound,
		FinalVolume
	);

	if (!MusicAudioComponent)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to spawn music audio component for '%s'."),
			*Sound->GetName()
		);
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
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("PlaySFXSound called with null Sound.")
		);

		return;
	}

	const float FinalVolume = MasterVolume * SFXVolume;

	UGameplayStatics::PlaySound2D(this, Sound, FinalVolume);
}

void UChessAudioManagerSubsystem::InitializeAudioDataAsset()
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("InitializeAudioDataAsset() was called.")
	);

	const UChessAudioSettings* AudioSettings = GetDefault<UChessAudioSettings>();

	if (!IsValid(AudioSettings))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("ChessAudioManagerSubsystem: AudioSettings is invalid.")
		);

		return;
	}

	if (AudioSettings->DefaultAudioDataAsset.IsNull())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("ChessAudioManagerSubsystem: DefaultAudioDataAsset is not set in Project Settings.")
		);

		return;
	}

	UChessAudioDataAsset* LoadedAudioDataAsset =
		AudioSettings->DefaultAudioDataAsset.LoadSynchronous();

	if (!IsValid(LoadedAudioDataAsset))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("ChessAudioManagerSubsystem: Failed to load DefaultAudioDataAsset.")
		);

		return;
	}

	AudioDataAsset = LoadedAudioDataAsset;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("ChessAudioManagerSubsystem: Loaded audio data asset successfully: %s"),
		*AudioDataAsset->GetName()
	);
}

void UChessAudioManagerSubsystem::ApplyMusicVolume()
{
	if (!MusicAudioComponent)
	{
		return;
	}

	const float FinalVolume =
		bIsMuted ? 0.0f : MasterVolume * MusicVolume;

	MusicAudioComponent->SetVolumeMultiplier(FinalVolume);
}