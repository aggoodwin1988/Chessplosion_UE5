#pragma once

#include "CoreMinimal.h"
#include "ChessEnums.generated.h"

UENUM(BlueprintType)
enum class EPieceType : uint8
{
	None	UMETA(DisplayName = "None"),
	King	UMETA(DisplayName = "King"),
	Queen	UMETA(DisplayName = "Queen"),
	Rook	UMETA(DisplayName = "Rook"),
	Bishop	UMETA(DisplayName = "Bishop"),
	Knight	UMETA(DisplayName = "Knight"),
	Pawn	UMETA(DisplayName = "Pawn")
};

UENUM(BlueprintType)
enum class EPlayerColor : uint8
{
	None	UMETA(DisplayName = "None"),
	Black	UMETA(DisplayName = "Black"),
	White	UMETA(DisplayName = "White")
};

UENUM(BlueprintType)
enum class EMatchState : uint8
{
	Booting				UMETA(DisplayName = "Booting"),
	Setup				UMETA(DisplayName = "Setup"),
	WaitingForInput		UMETA(DisplayName = "Waiting For Input"),
	PieceSelected		UMETA(DisplayName = "Piece Selected"),
	ExecutingMove		UMETA(DisplayName = "Executing Move"),
	ResolvingCombat		UMETA(DisplayName = "Resolving Combat"),
	ResolvingPromotion	UMETA(DisplayName = "Resolving Promotion"),
	CheckingEndState	UMETA(DisplayName = "Checking End State"),
	TurnTransition		UMETA(DisplayName = "Turn Transition"),
	Paused				UMETA(DisplayName = "Paused"),
	GameOver			UMETA(DisplayName = "Game Over")
};

UENUM(BlueprintType)
enum class EDifficultyLevel : uint8
{
	None UMETA(DisplayName = "None"),
	Troop UMETA(DisplayName = "Troop"),
	Leader UMETA(DisplayName = "Leader"),
	General UMETA(DisplayName = "General"),
};