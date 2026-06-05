// Owns the authoritative board model, coordinate mapping, occupancy tracking, and approved board-state changes.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Board/BoardTypes.h"
#include "BoardManager.generated.h"

// Class dependencies
class ABoardTileActor;
class AChessPieceActor;
class UChessPieceDefinition;

UCLASS()
class CHESSPLOSION_API ABoardManager : public AActor
{
	GENERATED_BODY()

public:
	ABoardManager();

	// ***********
	// BOARD SETUP
	// ***********

	UFUNCTION(BlueprintCallable, Category = "Board")
	void InitializeBoard();

	UFUNCTION(BlueprintCallable, Category = "Board|Setup")
	void ClearBoard();

	// *************
	// BOARD QUERIES
	// *************

	UFUNCTION(BlueprintPure, Category = "Board|Queries")
	bool IsInBounds(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintPure, Category = "Board|Queries")
	bool GetTileData(const FBoardCoordinate& Coordinate, FBoardTileData& OutTileData) const;

	UFUNCTION(BlueprintPure, Category = "Board|Queries")
	bool IsTileOccupied(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintPure, Category = "Board|Queries")
	int32 GetOccupyingPieceID(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintPure, Category = "Board|Queries")
	FVector BoardToWorld(const FBoardCoordinate& Coordinate) const;

	// *************
	// PIECE QUERIES
	// *************

	UFUNCTION(BlueprintPure, Category = "Board|Pieces")
	bool GetPieceState(int32 PieceID, FChessPieceState& OutPieceState) const;

	UFUNCTION(BlueprintPure, Category = "Board|Pieces")
	bool GetPieceStateAtCoordinate(const FBoardCoordinate& Coordinate, FChessPieceState& OutPieceState) const;

	UFUNCTION(BlueprintPure, Category = "Board|Pieces")
	AChessPieceActor* GetPieceActor(int32 PieceID) const;

	UFUNCTION(BlueprintPure, Category = "Board|Pieces")
	UChessPieceDefinition* GetPieceDefinition(int32 PieceID) const;

	// ************************
	// PIECE SPAWNING / REMOVAL
	// ************************

	UFUNCTION(BlueprintCallable, Category = "Board|Pieces")
	bool SpawnPiece(
		UChessPieceDefinition* PieceDefinition,
		EPlayerColor PlayerColor,
		const FBoardCoordinate& Coordinate,
		int32& OutPieceID
	);

	UFUNCTION(BlueprintCallable, Category = "Board|Pieces")
	bool RemovePieceByID(int32 PieceID);

	UFUNCTION(BlueprintCallable, Category = "Board|Pieces")
	bool PlacePiece(int32 PieceID, const FBoardCoordinate& Coordinate);

	UFUNCTION(BlueprintCallable, Category = "Board|Pieces")
	bool RemovePiece(const FBoardCoordinate& Coordinate);

	// **************
	// MOVE EXECUTION
	// **************

	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool MovePieceByID(int32 PieceID, const FBoardCoordinate& TargetCoordinate);

	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool MovePiece(const FBoardCoordinate& From, const FBoardCoordinate& To);

	// ************
	// VISUAL BOARD
	// ************

	UFUNCTION(BlueprintCallable, Category = "Board|Visuals")
	void SpawnVisualBoard();


protected:
	virtual void BeginPlay() override;

	// ************
	// BOARD CONFIG
	// ************

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	int32 BoardWidth = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	int32 BoardHeight = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	float TileSize = 100.0f;

	// *************
	// VISUAL CONFIG
	// *************

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TSubclassOf<ABoardTileActor> TileActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TSubclassOf<AChessPieceActor> PieceActorClass;

	// *******************
	// RUNTIME BOARD STATE
	// *******************

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Runtime")
	TArray<FBoardTileData> Tiles;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Runtime")
	bool bBoardInitialized = false;

	// ********************
	// RUNTIME VISUAL STATE
	// ********************

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Visuals")
	TArray<TObjectPtr<ABoardTileActor>> TileActors;

	// **********************
	// RUNTIME PIECE REGISTRY
	// **********************

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Pieces")
	TMap<int32, FChessPieceState> PieceStatesByID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Pieces")
	TMap<int32, TObjectPtr<AChessPieceActor>> PieceActorsByID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Pieces")
	TMap<int32, TObjectPtr<UChessPieceDefinition>> PieceDefinitionsByID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Pieces")
	int32 NextPieceID = 1;


private:

	// **********************
	// BOARD INTERNAL HELPERS
	// **********************

	int32 GetTileIndex(const FBoardCoordinate& Coordinate) const;

	const FBoardTileData* GetTile(const FBoardCoordinate& Coordinate) const;

	FBoardTileData* GetMutableTile(const FBoardCoordinate& Coordinate);

	void InternalSetOccupancy(const FBoardCoordinate& Coordinate, int32 PieceID);

	// **********************
	// PIECE INTERNAL HELPERS
	// **********************

	int32 GeneratePieceID();

	bool RegisterPieceState(const FChessPieceState& PieceState);

	bool RegisterPieceActor(int32 PieceID, AChessPieceActor* PieceActor);

	bool UnregisteredPiece(int32 PieceID);

	bool SyncPieceActorToState(int32 PieceID);

	// ******************
	// VALIDATION / DEBUG
	// ******************

	void ValidateBoardState() const;

};