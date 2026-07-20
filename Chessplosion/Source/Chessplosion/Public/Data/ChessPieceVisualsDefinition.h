#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ChessEnums.h"
#include "ChessPieceVisualsDefinition.generated.h"

class UPaperFlipbook;

USTRUCT(BlueprintType)
struct FChessPieceAnimationSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> IdleFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> MoveFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> AttackFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> DeathFlipbook = nullptr;
};

USTRUCT(BlueprintType)
struct FChessPieceColorVisualSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	EPieceType PieceType = EPieceType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Black")
	FChessPieceAnimationSet BlackAnimations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|White")
	FChessPieceAnimationSet WhiteAnimations;

	const FChessPieceAnimationSet* GetAnimationSetForPlayerColor(EPlayerColor PlayerColor) const;
};

/**
 * GDD Ref: Chessplosion 0.2.1
 * 
 * Technical Design> Gameplay Data Model> Runtime Piece State
 */
UCLASS(BlueprintType)
class CHESSPLOSION_API UChessPieceVisualsDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FName VisualsID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TArray<FChessPieceColorVisualSet> PieceVisualSets;

	const FChessPieceAnimationSet* FindAnimationSet(
		EPieceType PieceType,
		EPlayerColor PlayerColor
	) const;

	UFUNCTION(BlueprintPure, Category = "Piece Visuals")
	bool IsValidVisualsDefinition() const;
	
};
