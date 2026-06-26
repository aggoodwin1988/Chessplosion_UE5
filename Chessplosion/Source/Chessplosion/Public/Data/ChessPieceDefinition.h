// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ChessEnums.h"
#include "ChessPieceDefinition.generated.h"

class UPaperFlipbook;
class UPaperFlipbookComponent;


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
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 MaxHealth = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 AttackDamage = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 ExplosionDamage = 1;

	// Animation Flipbooks
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> IdleFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> MoveFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> AttackFlipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UPaperFlipbook> DeathFlipbook = nullptr;
};
