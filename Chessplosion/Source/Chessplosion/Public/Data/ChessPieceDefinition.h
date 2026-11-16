// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ChessEnums.h"
#include "ChessPieceDefinition.generated.h"

// Remove class references after completing transition in editor
class UPaperFlipbook;
class UPaperFlipbookComponent;
// Remove class references after completing transition in editor

UCLASS(BlueprintType)
class CHESSPLOSION_API UChessPieceDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:

	// Piece type
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	EPieceType PieceType = EPieceType::None;

	// Piece Definition
	UFUNCTION(BlueprintPure, Category = "Piece Definition")
	bool IsValidDefinition() const;

	UFUNCTION(BlueprintPure, Category = "Piece Definition")
	int32 GetClampedStartingHealth() const;

	// Piece stats

	// Combat stats use integer half-points: 1 unit = 0.5 displayed points.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	int32 MaxHealth = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	int32 AttackDamage = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	int32 ExplosionDamage = 1;


};
