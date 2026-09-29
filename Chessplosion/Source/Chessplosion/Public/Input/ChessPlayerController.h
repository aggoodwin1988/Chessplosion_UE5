// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Board/BoardTypes.h"
#include "ChessPlayerController.generated.h"

class ABoardTileActor;
class AChessGameMode;

/**
 * Owns player input for chess-board interaction.
 * Converts click input into board-coordinate requests.
 */

UCLASS()
class CHESSPLOSION_API AChessPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AChessPlayerController();
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
 UPROPERTY(Replicated, BlueprintReadOnly, Category="Chess|Network")
 EPlayerColor AssignedColor = EPlayerColor::None;
 UFUNCTION(Server, Reliable)
 void ServerRequestTileInteraction(FBoardCoordinate Coordinate, int32 ExpectedRevision);


protected:

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	// The board tile actors should block this trace channel.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chess|Input")
	TEnumAsByte<ECollisionChannel> BoardClickTraceChannel = ECC_Visibility;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chess|Debug")
	bool bLogClickDebug = true;

private:

	void HandlePrimaryClick();

	bool TryGetClickedBoardCoordinate(FBoardCoordinate& OutCoordinate) const;

	bool TryGetBoardCoordinateFromHitActor(
		AActor* HitActor,
		FBoardCoordinate& OutCoordinate
	) const;

	AChessGameMode* GetChessGameMode() const;
	
};
