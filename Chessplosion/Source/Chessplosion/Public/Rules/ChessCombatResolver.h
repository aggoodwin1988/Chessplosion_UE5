#pragma once

#include "CoreMinimal.h"
#include "Core/ChessTypes.h"

// A Knight landing square considered after a nonlethal Knight attack.
struct FKnightRicochetCandidate
{
	FBoardCoordinate Coordinate;

	// 1 = empty square, 2 = enemy defeated in one hit, 3 = Knight's origin.
	int32 Tier = 0;

	// Piece captured by landing here (Tier 2 only).
	int32 CapturedPieceID = INDEX_NONE;
};

/**
 * Stateless Chess-Plosion combat rules. Works only on FChessPosition data, never on
 * actors, so the rules engine can simulate outcomes for legality and AI, and the
 * GameMode can resolve the real action before handing the final position to the
 * BoardManager.
 *
 * Values are integer half-points (1 unit = 0.5 displayed).
 */
class CHESSPLOSION_API FChessCombatResolver final
{
public:

	// Direct hit only: damage to the defender of an ordinary Attack. Kept for the
	// original Stage 2C smoke checks; ResolveAction is the full resolution path.
	static bool ResolveDirectAttack(const FChessPosition& Position, const FChessMove& Move, FCombatResult& OutResult);

	// True for moves that go through Chess-Plosion combat when the ruleset is on.
	static bool IsCombatMove(const FChessPosition& Position, const FChessMove& Move);

	// Resolves a full Chess-Plosion attack: direct damage, ricochet, Rook piercing,
	// Knight landing capture, explosions, and chain reactions. OutPosition is the
	// complete resulting position (same ActivePlayer; the caller switches turns).
	// Knight attacks that do not defeat the target need Move.RicochetLanding set.
	static bool ResolveAction(
		const FChessPosition& Position,
		const FChessMove& Move,
		FChessPosition& OutPosition,
		FCombatResult& OutResult
	);

	// True when the direct hit of Move defeats its target.
	static bool WouldDefeatTarget(const FChessPosition& Position, const FChessMove& Move);

	// Every possible landing square for a nonlethal Knight attack, all tiers.
	// The rules engine keeps only the best tier that leaves the King safe.
	static void GetKnightRicochetCandidates(
		const FChessPosition& Position,
		const FChessMove& Move,
		TArray<FKnightRicochetCandidate>& OutCandidates
	);

	// Number of same-colour pawns in the unbroken vertical run containing PieceID
	// (1 for a lone pawn, 0 for non-pawns).
	static int32 GetPawnColumnSize(const FChessPosition& Position, int32 PieceID);

	// True for a pawn attacking straight ahead (Chess-Plosion only).
	static bool IsForwardPawnAttack(const FChessPieceState& Attacker, const FChessMove& Move);

private:

	FChessCombatResolver() = delete;
};
