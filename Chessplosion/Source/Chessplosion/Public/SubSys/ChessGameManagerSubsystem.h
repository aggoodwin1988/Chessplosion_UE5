#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ChessEnums.h"
#include "ChessGameManagerSubsystem.generated.h"

UCLASS()
class CHESSPLOSION_API UChessGameManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UChessGameManagerSubsystem();

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Game")
	void SetSelectedDifficulty(EDifficultyLevel NewDifficulty);

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Game")
	EDifficultyLevel GetSelectedDifficulty() const;

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Game")
	void ResetSelectedDifficulty();

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Game")
	bool HasSelectedDifficulty() const;

private:
	UPROPERTY()
	EDifficultyLevel SelectedDifficulty;
};