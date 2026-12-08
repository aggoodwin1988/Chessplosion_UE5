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
	bool ApplyNetworkPosition(const FChessPosition& Position);

	// Server/standalone: replaces piece state with the result of a resolved
	// Chess-Plosion action. Every surviving piece must already exist; missing
	// pieces are removed. Validated fully before anything changes.
	bool CommitResolvedPosition(const FChessPosition& Position);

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

	// Builds a presentation-free copy of the current logical position.
	// ActivePlayer and EnPassantTarget are match-owned state supplied by ChessGameMode.
	bool BuildPositionSnapshot(
		EPlayerColor ActivePlayer,
		const FBoardCoordinate& EnPassantTarget,
		FChessPosition& OutPosition
	) const;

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
	bool ApplyValidatedMove(const FChessMove& Move);

	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool MovePiece(const FBoardCoordinate& From, const FBoardCoordinate& To);

	// Atomically resolves an ordinary move or attack using standard-chess
	// capture behavior. The move must already be approved by rules layer.
	// Chess-Plosion combat will use a separate resolution path in v2B.
	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool CommitStandardChessMove(const FChessMove& Move);

	// Applies an already-approved pawn promotion or promotion attack.
	// First implementation auto-resolves based on Move.PromotionPieceType.
	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool CommitPromotionMove(const FChessMove& Move);

	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool CommitEnPassantMove(const FChessMove& Move);

	UFUNCTION(BlueprintCallable, Category = "Board|Movement")
	bool CommitCastlingMove(const FChessMove& Move);

	// ************
	// VISUAL BOARD
	// ************

	UFUNCTION(BlueprintCallable, Category = "Board|Visuals")
	void SpawnVisualBoard();

	UFUNCTION(BlueprintPure, Category = "Board|Visuals")
	ABoardTileActor* GetTileActorAtCoordinate(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintCallable, Category = "Board|Debug")
	bool RunBoardStateAudit() const;

	UFUNCTION(BlueprintCallable, Category = "Board|Debug")
	bool RunApplyValidatedMoveSmokeTest();

protected:
	virtual void BeginPlay() override;

	// ************
	// BOARD CONFIG
	// ************

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	int32 BoardWidth = ChessBoardConstants::Width;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	int32 BoardHeight = ChessBoardConstants::Height;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Config")
	float TileSize = 100.0f;

	// NOTE: Enable after 6 standard piece definition assets are assigned below.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Setup")
	bool bSpawnStandardPiecesOnBeginPlay = false;

	// *************
	// VISUAL CONFIG
	// *************

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TSubclassOf<ABoardTileActor> TileActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TSubclassOf<AChessPieceActor> PieceActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TObjectPtr<UChessPieceVisualsDefinition> DefaultPieceVisualsDefinition = nullptr;

	// Logical coordinates use h8=(0,0). X increases from the h-file
	// toward the a-file, and Y increases from rank 8 toward rank 1.
	// Presentation mirroring affects visuals only.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	bool bMirrorBoardXForPresentation = true;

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

	// For replacement due to promotion,
	// does not clear tile occupancy.
	bool DestroyAndUnregisterPieceOnly(int32 PieceID);

	static bool IsValidPromotionPieceType(EPieceType PieceType);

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