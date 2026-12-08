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
 UFUNCTION(Server, Reliable)
 void ServerInteract(FBoardCoordinate Coordinate, int32 ExpectedRevision);
 UFUNCTION(Server, Reliable)
 void ServerResign();
 UFUNCTION(BlueprintPure, Category="Chess|Network")
 FString GetNetworkStatus() const;
private:
 int32 AppliedNetworkRevision = 0;
 void UpdateNetworkPresentation();
public:

	UFUNCTION(BlueprintPure, Category = "Chess|Player")
	EPlayerColor GetAssignedPlayerColor() const;

	// Called by match setup. Kept as C++-only setter so normal
	// player input and Blueprint representation cannot assign ownership
	// for development purposes.
	bool SetAssignedPlayerColor(EPlayerColor NewPlayerColor);

	UFUNCTION(BlueprintCallable, Category = "Chess|Match")
	bool RequestResignation();

protected:

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	// The board tile actors should block this trace channel.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chess|Input")
	TEnumAsByte<ECollisionChannel> BoardClickTraceChannel = ECC_Visibility;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chess|Debug")
	bool bLogClickDebug = true;

	// The color assigned to this local human player for the current match.
	// Currently presentation context and does not restrict dev control
	// of either side.
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Player")
	EPlayerColor AssignedPlayerColor = EPlayerColor::None;

private:

	TWeakObjectPtr<ABoardTileActor> HoveredTileActor;

	TArray<TWeakObjectPtr<ABoardTileActor>> PersistentHighlightedTiles;

	int32 HighlightedSelectedPieceID = INDEX_NONE;

	EPlayerColor HighlightedPerspectiveColor = EPlayerColor::None;

	EMatchState HighlightedMatchState = EMatchState::Booting;

	int32 InspectedOpponentPieceID = INDEX_NONE;

	FBoardCoordinate InspectedOpponentCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	void UpdateHoveredTileHighlight();

	bool TryGetBoardTileUnderCursor(ABoardTileActor*& OutTileActor, bool bShouldLog) const;

	void UpdatePersistentHighlights();

	void RefreshPersistentHighlights();

	void ClearPersistentHighlights();

	void TrackPersistentHighlightedTile(ABoardTileActor* TileActor);

	bool TryHandleOpponentInspection(const FBoardCoordinate& Coordinate, AChessGameMode* ChessGameMode);

	void ApplyOpponentInspectionHighlights(AChessGameMode* ChessGameMode);

	void ClearOpponentInspection();

	void HandlePrimaryClick();

	bool TryGetClickedBoardCoordinate(FBoardCoordinate& OutCoordinate) const;

	AChessGameMode* GetChessGameMode() const;

};
