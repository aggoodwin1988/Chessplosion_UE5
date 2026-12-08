#pragma once

#include "CoreMinimal.h"
#include "Core/ChessTypes.h"

/**
 * Stateless computer opponent. Works on FChessPosition data only, so it uses the
 * same legal moves and Chess-Plosion combat simulation as human players.
 *
 * Difficulty:
 * - Troop:   one-move lookahead with a lot of randomness (makes mistakes).
 * - Leader:  two-ply search (considers the opponent's best reply), small randomness.
 * - General: three-ply alpha-beta search, picks the best move found.
 */
class CHESSPLOSION_API FChessAI final
{
public:

	// Picks a move for Position.ActivePlayer. Returns false when there is no legal move.
	// Seed makes choices reproducible (tests); pass any value in play.
	static bool ChooseMove(
		const FChessPosition& Position,
		EDifficultyLevel Difficulty,
		int32 Seed,
		FChessMove& OutMove
	);

	// Static evaluation from White's point of view, in centipawn-like units.
	static int32 EvaluatePosition(const FChessPosition& Position);

private:

	FChessAI() = delete;
};
