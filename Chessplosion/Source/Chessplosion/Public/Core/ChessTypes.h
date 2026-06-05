#pragma once

#include "CoreMinimal.h"
#include "ChessEnums.h"
#include "ChessTypes.generated.h"

USTRUCT(BlueprintType)
struct FBoardCoordinate
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 X = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 Y = 0;

	FBoardCoordinate() = default;

	FBoardCoordinate(const int32 InX, const int32 InY)
		: X(InX), Y(InY)
	{
	}

	bool IsValidBoardCoordinate() const
	{
		return X >= 0 && X < 8 && Y >= 0 && Y < 8;
	}

	bool operator==(const FBoardCoordinate& Other) const
	{
		return X == Other.X && Y == Other.Y;
	}

	bool operator!=(const FBoardCoordinate& Other) const
	{
		return !(*this == Other);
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
	bool bIsAttack = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	bool bIsCapture = false;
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
struct FCombatResult
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 AttackerPieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 DefenderPieceID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	int32 DirectDamageDealt = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	bool bDefenderDefeated = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	bool bExplosionTriggered = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Result")
	TArray<int32> ExplosionAffectedPieceIDs;
};