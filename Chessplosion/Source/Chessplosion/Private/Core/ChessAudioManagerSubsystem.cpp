#include "ChessAudioManagerSubsystem.h"
#include "ChessSettingsSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"

const FString UChessAudioManagerSubsystem::SaveSlotName = TEXT("ChessplosionSaveSlot");
const int32 UChessAudioManagerSubsystem::UserIndex = 0;

UChessAudioManagerSubsystem::UChessAudioManagerSubsystem()
{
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
		return;
	}

	MasterVolume = CurrentSaveGame->MasterVolume;
	MusicVolume = CurrentSaveGame->MusicVolume;
	SFXVolume = CurrentSaveGame->SFXVolume;
	UIVolume = CurrentSaveGame->UIVolume;
	bIsMuted = CurrentSaveGame->bIsMuted;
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
		return;
	}

	CurrentSaveGame->MasterVolume = MasterVolume;
	CurrentSaveGame->MusicVolume = MusicVolume;
	CurrentSaveGame->SFXVolume = SFXVolume;
	CurrentSaveGame->UIVolume = UIVolume;
	CurrentSaveGame->bIsMuted = bIsMuted;

	UGameplayStatics::SaveGameToSlot(CurrentSaveGame, SaveSlotName, UserIndex);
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

void UChessAudioManagerSubsystem::PlayUISound(USoundBase* Sound)
{
	if (!Sound || bIsMuted)
	{
		return;
	}

	const float FinalVolume = MasterVolume * UIVolume;

	UGameplayStatics::PlaySound2D(this, Sound, FinalVolume);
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

void UChessAudioManagerSubsystem::PlayMusic(USoundBase* sound)
{
	if (!sound || bIsMuted)
	{
		return;
	}

	StopMusic();

	const float FinalVolume = MasterVolume * MusicVolume;
	MusicAudioComponent = UGameplayStatics::SpawnSound2D(this, sound, FinalVolume);
}

void UChessAudioManagerSubsystem::StopMusic()
{
	if (!MusicAudioComponent)
	{
		return;
	}

	MusicAudioComponent->Stop();
	MusicAudioComponent = nullptr;
}

void UChessAudioManagerSubsystem::PlaySFXSound(USoundBase* sound)
{
	if (!sound || bIsMuted)
	{
		return;
	}

	const float FinalVolume = MasterVolume * SFXVolume;

	UGameplayStatics::PlaySound2D(this, sound, FinalVolume);

}

void UChessAudioManagerSubsystem::ApplyMusicVolume()
{
	if(!MusicAudioComponent)
	{
		return;
	}

	const float FinalVolume = bIsMuted ? 0.0f : MasterVolume * MusicVolume;
	MusicAudioComponent->SetVolumeMultiplier(FinalVolume);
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
}

bool UChessAudioManagerSubsystem::IsMuted() const
{
	return bIsMuted;
}