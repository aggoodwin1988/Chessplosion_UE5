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

	void Reset()
	{
		Pieces.Reset();
		OccupancyBySquare.Init(INDEX_NONE, ChessBoardConstants::SquareCount);
		ActivePlayer = EPlayerColor::White;
		EnPassantTarget = FBoardCoordinate();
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
};