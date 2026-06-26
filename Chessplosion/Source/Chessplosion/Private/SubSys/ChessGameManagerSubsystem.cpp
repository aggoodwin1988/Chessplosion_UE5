#include "SubSys/ChessGameManagerSubsystem.h"

UChessGameManagerSubsystem::UChessGameManagerSubsystem()
{
	SelectedDifficulty = EDifficultyLevel::None;
}

void UChessGameManagerSubsystem::SetSelectedDifficulty(EDifficultyLevel NewDifficulty)
{
	SelectedDifficulty = NewDifficulty;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("ChessGameManagerSubsystem selected difficulty set to %d."),
		static_cast<uint8>(SelectedDifficulty)
	);
}

EDifficultyLevel UChessGameManagerSubsystem::GetSelectedDifficulty() const
{
	return SelectedDifficulty;
}

void UChessGameManagerSubsystem::ResetSelectedDifficulty()
{
	SelectedDifficulty = EDifficultyLevel::None;

	UE_LOG(LogTemp, Log, TEXT("ChessGameManagerSubsystem selected difficulty reset to None."));
}

bool UChessGameManagerSubsystem::HasSelectedDifficulty() const
{
	return SelectedDifficulty != EDifficultyLevel::None;
}