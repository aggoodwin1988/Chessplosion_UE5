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
class UChessPieceVisualsDefinition;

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
	bool InitializeStandardStartingPieces();

	// Reset board state
	UFUNCTION(BlueprintCallable, Category = "Board|Setup")
	void ClearBoard();

	// Reconstruct the board itself
	UFUNCTION(BlueprintCallable, Category = "Board|Setup")
	void RebuildBoard();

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

	// **************
	// MOVE EXECUTION
	// **************

	// Low-level empty-tile relocation. Callers are responsible for approval;
	// this function validates board-state consistency, not legality.
	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool MovePieceByID(int32 PieceID, const FBoardCoordinate& TargetCoordinate);

	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool MovePiece(const FBoardCoordinate& From, const FBoardCoordinate& To);

	// Atomically resolves an ordinary move or attack using standard-chess
	// capture behavior. The move must already be approved by rules layer.
	// Chess-Plosion combat will use a separate resolution path in v2B.
	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool CommitStandardChessMove(const FChessMove& Move);

	// ************
	// VISUAL BOARD
	// ************

	UFUNCTION(BlueprintCallable, Category = "Board|Visuals")
	void SpawnVisualBoard();

	UFUNCTION(BlueprintPure, Category = "Board|Visuals")
	ABoardTileActor* GetTileActorAtCoordinate(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintCallable, Category = "Board|Debug")
	bool RunBoardStateAudit() const;


protected:
	virtual void BeginPlay() override;

	// ************
	// BOARD CONFIG
	// ************

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	int32 BoardWidth = ChessBoardConstants::Width;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	int32 BoardHeight = ChessBoardConstants::Height;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	float TileSize = 100.0f;

	// NOTE: Enable after 6 standard piece definition assets are assigned below.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Setup")
	bool bSpawnStandardPiecesOnBeginPlay = false;

	// Logical coordinates always use a1=(0,0). Enable this only to preserve a
	// horizontally mirrored board presentation; rules and saved state are never
	// mirrored.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Setup")
	bool bMirrorBoardXForPresentation = true;

	// *************
	// VISUAL CONFIG
	// *************

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TSubclassOf<ABoardTileActor> TileActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TSubclassOf<AChessPieceActor> PieceActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TObjectPtr<UChessPieceVisualsDefinition> DefaultPieceVisualsDefinition = nullptr;

	// *****************
	// PIECE DEFINITIONS
	// *****************

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Piece Definitions")
	TObjectPtr<UChessPieceDefinition> QueenDefinition = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Piece Definitions")
	TObjectPtr<UChessPieceDefinition> KingDefinition = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Piece Definitions")
	TObjectPtr<UChessPieceDefinition> BishopDefinition = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Piece Definitions")
	TObjectPtr<UChessPieceDefinition> KnightDefinition = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Piece Definitions")
	TObjectPtr<UChessPieceDefinition> RookDefinition = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Piece Definitions")
	TObjectPtr<UChessPieceDefinition> PawnDefinition = nullptr;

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

	bool PlacePiece(int32 PieceID, const FBoardCoordinate& Coordinate);

	FVector BoardToTileActorWorld(const FBoardCoordinate& Coordinate) const;

	// **********************
	// PIECE INTERNAL HELPERS
	// **********************

	int32 GeneratePieceID();

	bool SyncPieceActorToState(int32 PieceID);

	// *******************
	// PIECE SETUP HELPERS
	// *******************

	UChessPieceDefinition* GetDefinitionForPieceType(EPieceType PieceType) const;

	EPieceType GetBackRankPieceTypeForX(int32 X) const;

	bool SpawnStartingPiece(EPieceType PieceType, EPlayerColor PlayerColor, const FBoardCoordinate& Coordinate);

	bool AreStandardPieceDefinitionsReady() const;

	// ******************
	// VALIDATION / DEBUG
	// ******************

	void ValidateBoardState() const;

};