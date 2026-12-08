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
enum class EMatchEndReason : uint8
{
	None			UMETA(DisplayName = "None"),
	Checkmate		UMETA(DisplayName = "Checkmate"),
	Stalemate		UMETA(DisplayName = "Stalemate"),
	Resignation		UMETA(DisplayName = "Resignation"),
	InternalError	UMETA(DisplayName = "Internal Error")
};

UENUM(BlueprintType)
enum class EChessMoveType : uint8
{
	None UMETA(DisplayName = "None"),
	Move UMETA(DisplayName = "Move"),
	Attack UMETA(DisplayName = "Attack"),
	CastleKingSide UMETA(DisplayName = "Castle Kingside"),
	CastleQueenSide UMETA(DisplayName = "Castle Queenside"),
	EnPassant UMETA(DisplayName = "En Passant"),
	Promotion UMETA(DisplayName = "Promotion"),
	PromotionAttack UMETA(DisplayName = "Promotion Attack")
};

UENUM(BlueprintType)
enum class EBoardHighlightType : uint8
{
	None				UMETA(DisplayName = "None"),
	TileHover			UMETA(DisplayName = "Tile Hover"),
	FriendlyHover		UMETA(DisplayName = "Friendly Hover"),
	OpponentHover		UMETA(DisplayName = "Opponent Hover"),
	SelectedFriendly	UMETA(DisplayName = "Selected Friendly"),
	SelectedOpponent	UMETA(DisplayName = "Selected Opponent"),
	LegalMove			UMETA(DisplayName = "Legal Move"),
	AttackTarget		UMETA(DisplayName = "Attack Target"),
	RicochetLanding		UMETA(DisplayName = "Ricochet Landing"),
	ThreatenedFriendly	UMETA(DisplayName = "Threatened Friendly")
};

// Selects how attacks resolve. Standard keeps classic capture rules; Chessplosion
// applies health, ricochets, Rook piercing, pawn columns, and explosions.
UENUM(BlueprintType)
enum class EChessRuleset : uint8
{
	Standard		UMETA(DisplayName = "Standard Chess"),
	Chessplosion	UMETA(DisplayName = "Chess-Plosion")
};

UENUM(BlueprintType)
enum class ECombatHitSource : uint8
{
	DirectAttack	UMETA(DisplayName = "Direct Attack"),
	RookPierce		UMETA(DisplayName = "Rook Pierce"),
	KnightLanding	UMETA(DisplayName = "Knight Landing"),
	Explosion		UMETA(DisplayName = "Explosion")
};

UENUM(BlueprintType)
enum class EDifficultyLevel : uint8
{
	None UMETA(DisplayName = "None"),
	Troop UMETA(DisplayName = "Troop"),
	Leader UMETA(DisplayName = "Leader"),
	General UMETA(DisplayName = "General"),
};