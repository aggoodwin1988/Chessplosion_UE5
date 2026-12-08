#pragma once

#include "CoreMinimal.h"
#include "ChessEnums.h"
#include "ChessTypes.generated.h"

namespace ChessBoardConstants
{
	inline constexpr int32 Width = 8;
	inline constexpr int32 Height = 8;
	inline constexpr int32 SquareCount = Width * Height;
}

namespace ChessCombat
{
	// Combat values use integer half-points: 1 unit = 0.5 displayed points.
	inline constexpr int32 UnitsPerPoint = 2;

	inline constexpr bool UsesCombatHealth(const EPieceType PieceType)
	{
		return PieceType != EPieceType::None && PieceType != EPieceType::King;
	}

	// Each pawn beyond the first in a contiguous column adds this much armor (0.5).
	inline constexpr int32 PawnColumnArmorUnitsPerPawn = 1;

}


USTRUCT(BlueprintType)
struct FBoardCoordinate
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 X = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 Y = INDEX_NONE;

	FBoardCoordinate() = default;

	FBoardCoordinate(const int32 InX, const int32 InY)
		: X(InX), Y(InY)
	{
	}

	bool IsValidBoardCoordinate() const
	{
		return X >= 0
			&& X < ChessBoardConstants::Width
			&& Y >= 0
			&& Y < ChessBoardConstants::Height;
	}

	int32 ToSquareIndex() const
	{
		return IsValidBoardCoordinate()
			? Y * ChessBoardConstants::Width + X
			: INDEX_NONE;
	}

	bool operator==(const FBoardCoordinate& Other) const
	{
		return X == Other.X && Y == Other.Y;
	}

	bool operator!=(const FBoardCoordinate& Other) const
	{
		return !(*this == Other);
	}
	
		friend uint32 GetTypeHash(const FBoardCoordinate& Coordinate)
	{
		return HashCombine(
			::GetTypeHash(Coordinate.X),
			::GetTypeHash(Coordinate.Y)
		);
	}
};

USTRUCT(BlueprintType)
struct FChessPieceState
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece")
	int32 PieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece")
	EPieceType PieceType = EPieceType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece")
	EPlayerColor PlayerColor = EPlayerColor::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece")
	FBoardCoordinate Coordinate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece")
	int32 CurrentHealth = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece|Combat")
	int32 BaseAttackDamage = 0;

	// Damage dealt to each neighbouring square when this piece is defeated.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece|Combat")
	int32 ExplosionDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece")
	bool bHasMoved = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece")
	bool bIsAlive = true;
};

USTRUCT(BlueprintType)
struct FChessMove
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	FBoardCoordinate From;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	FBoardCoordinate To;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	int32 MovingPieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	int32 TargetPieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	EChessMoveType MoveType = EChessMoveType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	EPieceType PromotionPieceType = EPieceType::None;

	// Chess-Plosion only: where a Knight lands after a nonlethal attack.
	// Unset (INDEX_NONE) for every other move.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	FBoardCoordinate RicochetLanding;

	// Chess-Plosion only: priority tier of RicochetLanding (1 empty, 2 one-hit
	// enemy, 3 origin). Used while filtering legal moves; not replicated.
	int32 RicochetTier = 0;

	bool HasRicochetLanding() const
	{
		return RicochetLanding.IsValidBoardCoordinate();
	}

	bool IsAttack() const
	{
		return MoveType == EChessMoveType::Attack
			|| MoveType == EChessMoveType::EnPassant
			|| MoveType == EChessMoveType::PromotionAttack;
	}

	bool IsPromotion() const
	{
		return MoveType == EChessMoveType::Promotion
			|| MoveType == EChessMoveType::PromotionAttack;
	}
};


// Lightweight, presentation-free logical position used by rules, simulation,
// AI, save/load, and future replay or multiplayer authority. BoardManager
// remains the live authoritative owner and builds this value on demand.
USTRUCT(BlueprintType)
struct FChessPosition
{
	GENERATED_BODY()

public:
	FChessPosition()
	{
		Reset();
	}

	UPROPERTY(BlueprintReadOnly, Category = "Position")
	TArray<FChessPieceState> Pieces;

	// Row-major logical occupancy: index = Y * 8 + X.
	UPROPERTY(BlueprintReadOnly, Category = "Position")
	TArray<int32> OccupancyBySquare;

	UPROPERTY(BlueprintReadOnly, Category = "Position")
	EPlayerColor ActivePlayer = EPlayerColor::White;

	// Invalid unless an immediately preceding two-square pawn move created an
	// en-passant opportunity.
	UPROPERTY(BlueprintReadOnly, Category = "Position")
	FBoardCoordinate EnPassantTarget;

	UPROPERTY(BlueprintReadOnly, Category = "Position|Rules")
	EChessRuleset Ruleset = EChessRuleset::Standard;

	// Testing toggle: when true, Rook piercing and explosions also damage the
	// acting player's own pieces. Kings are never damaged.
	UPROPERTY(BlueprintReadOnly, Category = "Position|Rules")
	bool bFriendlyFire = false;

	void Reset()
	{
		Pieces.Reset();
		OccupancyBySquare.Init(INDEX_NONE, ChessBoardConstants::SquareCount);
		ActivePlayer = EPlayerColor::White;
		EnPassantTarget = FBoardCoordinate();
		Ruleset = EChessRuleset::Standard;
		bFriendlyFire = false;
	}

	bool IsChessplosion() const
	{
		return Ruleset == EChessRuleset::Chessplosion;
	}

	bool HasValidOccupancySize() const
	{
		return OccupancyBySquare.Num() == ChessBoardConstants::SquareCount;
	}

	int32 GetPieceIDAt(const FBoardCoordinate& Coordinate) const
	{
		const int32 SquareIndex = Coordinate.ToSquareIndex();
		
		return OccupancyBySquare.IsValidIndex(SquareIndex)
			? OccupancyBySquare[SquareIndex]
			: INDEX_NONE;
	}

	const FChessPieceState* FindPieceByID(const int32 PieceID) const
	{
		return Pieces.FindByPredicate(
			[PieceID](const FChessPieceState& PieceState)
			{
				return PieceState.PieceID == PieceID;
			}
		);
	}
};

USTRUCT(BlueprintType)
struct FChessMatchResult
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadOnly, Category = "Match Result")
	EMatchEndReason EndReason = EMatchEndReason::None;

	UPROPERTY(BlueprintReadOnly, Category = "Match Result")
	EPlayerColor WinningPlayerColor = EPlayerColor::None;

	UPROPERTY(BlueprintReadOnly, Category = "Match Result")
	EPlayerColor LosingPlayerColor = EPlayerColor::None;

	bool HasResult() const
	{
		return EndReason != EMatchEndReason::None;
	}

	bool IsDraw() const
	{
		return EndReason == EMatchEndReason::Stalemate;
	}

	void Reset()
	{
		EndReason = EMatchEndReason::None;
		WinningPlayerColor = EPlayerColor::None;
		LosingPlayerColor = EPlayerColor::None;
	}
};

USTRUCT(BlueprintType)
struct FMoveResult
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move Result")
	bool bSucceeded = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move Result")
	FChessMove Move;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move Result")
	FText FailureReason;
};

USTRUCT(BlueprintType)
struct FCombatHitResult
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 TargetPieceID = INDEX_NONE;
	
	// Stored in half-point combat units.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 DamageDealt = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 RemainingHealth = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	bool bDefeated = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	bool bWasGuaranteedCapture = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	ECombatHitSource Source = ECombatHitSource::DirectAttack;

	// Attacker, or the exploding piece for explosion hits.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 SourcePieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	FBoardCoordinate TargetCoordinate;
};

USTRUCT(BlueprintType)
struct FCombatExplosion
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 ExplodingPieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	EPieceType ExplodingPieceType = EPieceType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	EPlayerColor ExplodingPieceColor = EPlayerColor::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	FBoardCoordinate Center;

	// Stored in half-point combat units.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 Damage = 0;

	// 0 = set off by the action itself, 1+ = set off by another explosion.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 ChainDepth = 0;
};

USTRUCT(BlueprintType)
struct FCombatResult
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 AttackerPieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	TArray<FCombatHitResult> Hits;

	// Filled by FChessCombatResolver::ResolveAction, in resolution order.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	TArray<FCombatExplosion> Explosions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	TArray<int32> DefeatedPieceIDs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	FBoardCoordinate AttackerStartCoordinate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	FBoardCoordinate AttackerFinalCoordinate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	bool bAttackerRicocheted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	bool bAttackerPromoted = false;
};