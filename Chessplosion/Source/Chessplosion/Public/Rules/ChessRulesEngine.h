#pragma once

#include "CoreMinimal.h"
#include "Core/ChessTypes.h"

class CHESSPLOSION_API FChessRulesEngine final
{
public:
	static bool GeneratePseudoLegalMovesForPiece(
		const FChessPosition& Position,
		int32 PieceID,
		TArray<FChessMove>& OutMoves
	);

	static bool GenerateLegalMovesForPiece(
		const FChessPosition& Position,
		int32 PieceID,
		TArray<FChessMove>& OutMoves
	);

	static bool GenerateAllLegalMovesForPlayer(
		const FChessPosition& Position,
		EPlayerColor PlayerColor,
		TArray<FChessMove>& OutMoves
	);

	// Applies Move to a copy of Position. Uses Chess-Plosion combat resolution
	// for attacks when Position.Ruleset is Chessplosion.
	static bool SimulateMove(
		const FChessPosition& Position,
		const FChessMove& Move,
		FChessPosition& OutPosition
	);

	static bool IsSquareAttacked(
		const FChessPosition& Position,
		const FBoardCoordinate& TargetCoordinate,
		EPlayerColor AttackingPlayerColor
	);

	static bool IsKingInCheck(
		const FChessPosition& Position,
		EPlayerColor KingColor
	);

	static bool IsCheckmate(
		const FChessPosition& Position,
		EPlayerColor PlayerColor
	);

	static bool IsStalemate(
		const FChessPosition& Position,
		EPlayerColor PlayerColor
	);



private:
	FChessRulesEngine() = delete;
};