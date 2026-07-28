#include "SubSys/ChessSaveManagerSubsystem.h"

#include "ChessSettingsSaveGame.h"
#include "Kismet/GameplayStatics.h"

const FString UChessSaveManagerSubsystem::SaveSlotName = TEXT("ChessSettingsSaveSlot");
const int32 UChessSaveManagerSubsystem::UserIndex = 0;

UChessSaveManagerSubsystem::UChessSaveManagerSubsystem()
{
	CurrentSaveGame = nullptr;
}

void UChessSaveManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadOrCreateSettingsSaveGame();
}

UChessSettingsSaveGame* UChessSaveManagerSubsystem::GetSettingsSaveGame() const
{
	return CurrentSaveGame;
}

bool UChessSaveManagerSubsystem::SaveSettings()
{
	if (!CurrentSaveGame)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Cannot save settings because CurrentSaveGame is null.")
		);

		return false;
	}

	const bool bSaveSucceeded = UGameplayStatics::SaveGameToSlot(
		CurrentSaveGame,
		SaveSlotName,
		UserIndex
	);

	if (!bSaveSucceeded)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Failed to save settings to slot '%s'."),
			*SaveSlotName
		);

		return false;
	}

	return true;
}



void UChessSaveManagerSubsystem::LoadOrCreateSettingsSaveGame()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex))
	{
		CurrentSaveGame = Cast<UChessSettingsSaveGame>(
			UGameplayStatics::LoadGameFromSlot(SaveSlotName, UserIndex)
		);

		if (!CurrentSaveGame)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Failed to load settings save game from slot '%s'."),
				*SaveSlotName
			);

			CurrentSaveGame = Cast<UChessSettingsSaveGame>(
				UGameplayStatics::CreateSaveGameObject(
					UChessSettingsSaveGame::StaticClass()
				)
			);
		}
	}
	else
	{
		CurrentSaveGame = Cast<UChessSettingsSaveGame>(
			UGameplayStatics::CreateSaveGameObject(
				UChessSettingsSaveGame::StaticClass()
			)
		);

		if (!CurrentSaveGame)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Failed to create new settings save game object.")
			);

			return;
		}

		if (!UGameplayStatics::SaveGameToSlot(CurrentSaveGame, SaveSlotName, UserIndex))
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Failed to save new settings save game to slot '%s'."),
				*SaveSlotName
			);
		}
	}
}