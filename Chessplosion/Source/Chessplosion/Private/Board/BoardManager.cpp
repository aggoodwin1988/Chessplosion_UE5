

#include "Board/BoardManager.h"
#include "Board/BoardTileActor.h"
#include "ChessPieceActor.h"
#include "Data/ChessPieceDefinition.h"
#include "Data/ChessPieceVisualsDefinition.h"
#include "Rules/ChessRulesEngine.h"

#include "Engine/World.h"

// ***********************
// CONSTRUCTOR / LIFECYCLE
// ***********************

// Sets default values
ABoardManager::ABoardManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

// Called when the game starts or when spawned
void ABoardManager::BeginPlay()
{
	Super::BeginPlay();

	// Initialize board
	if (!bBoardInitialized) InitializeBoard();

	SpawnVisualBoard();

	if (GetNetMode() == NM_Client) return;

	bool bStartingPiecesInitialized = true;

	if (bSpawnStandardPiecesOnBeginPlay)
	{
		bStartingPiecesInitialized = InitializeStandardStartingPieces();
	}

	// TEST: TEMPORARY KNIGHT
#if !UE_BUILD_SHIPPING
	if (bSpawnStandardPiecesOnBeginPlay && bStartingPiecesInitialized)
	{
		FChessPosition DebugPosition;

		const bool bBuiltPosition = BuildPositionSnapshot(
			EPlayerColor::Black,
			FBoardCoordinate(),
			DebugPosition
		);

		const FBoardCoordinate BlackKnightCoordinate(1, 0);
		const int32 BlackKnightID =
			DebugPosition.GetPieceIDAt(BlackKnightCoordinate);

		TArray<FChessMove> KnightMoves;

		const bool bGeneratedKnightMoves =
			bBuiltPosition
			&& FChessRulesEngine::GeneratePseudoLegalMovesForPiece(
				DebugPosition,
				BlackKnightID,
				KnightMoves
			);

		const bool bHasH6Move =
			KnightMoves.ContainsByPredicate(
				[](const FChessMove& Move)
				{
					return Move.To == FBoardCoordinate(0, 2);
				}
			);

		const bool bHasF6Move =
			KnightMoves.ContainsByPredicate(
				[](const FChessMove& Move)
				{
					return Move.To == FBoardCoordinate(2, 2);
				}
			);

		ensureAlwaysMsgf(
			bGeneratedKnightMoves,
			TEXT("Stage 2B: Failed to generate moves for the Black Knight at g8.")
		);

		ensureAlwaysMsgf(
			KnightMoves.Num() == 2,
			TEXT("Stage 2B: Starting Black Knight should have 2 candidates; found %d."),
			KnightMoves.Num()
		);

		ensureAlwaysMsgf(
			bHasH6Move && bHasF6Move,
			TEXT("Stage 2B: Starting Black Knight should be able to move to h6 and f6.")
		);

		UE_LOG(
			LogTemp,
			Display,
			TEXT("Stage 2B Knight test: Generated=%s, PieceID=%d, Moves=%d, H6=%s, F6=%s"),
			bGeneratedKnightMoves ? TEXT("true") : TEXT("false"),
			BlackKnightID,
			KnightMoves.Num(),
			bHasH6Move ? TEXT("true") : TEXT("false"),
			bHasF6Move ? TEXT("true") : TEXT("false")
		);
	}
#endif

}

// ***********
// BOARD SETUP
// ***********

void ABoardManager::InitializeBoard()
{

	Tiles.Empty();
	Tiles.Reserve(BoardWidth * BoardHeight);

	// For height and width
	for (int32 Y = 0; Y < BoardHeight; ++Y)
	{
		for (int32 X = 0; X < BoardWidth; ++X)
		{
			// Fill each tile w/ base data
			FBoardTileData TileData;
			TileData.Coordinate = FBoardCoordinate(X, Y);
			TileData.OccupyingPieceID = INDEX_NONE;
			TileData.bIsOccupied = false;
			TileData.bIsDarkTile = ((X + Y) % 2 == 0);

			// Add tile to board
			Tiles.Add(TileData);
		}
	}

	// Set board initialized to true
	bBoardInitialized = true;

	ValidateBoardState();
}

bool ABoardManager::InitializeStandardStartingPieces()
{
	if (!bBoardInitialized) InitializeBoard();

	if (BoardWidth != ChessBoardConstants::Width || BoardHeight != ChessBoardConstants::Height)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: InitializeStandardStartingPieces failed. Standard board requires 8x8.")
		);

		return false;
	}

	if (!AreStandardPieceDefinitionsReady())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: InitializeStandardStartingPieces failed. One or more piece definitions missing or invalid.")
		);

		return false;
	}

	// Remove any existing pieces before placing standard chess setup.
	// Preserves already-built logical board and visual tile actors.
	ClearBoard();

	bool bAllPiecesSpawned = true;

	// Current board convention:
	// Black back rank: Y = 0
	// Black pawns: Y = 1
	// White pawns: Y = 6
	// White back rank: Y = 7

	for (int32 X = 0; X < BoardWidth; ++X)
	{
		const EPieceType BackRankPieceType = GetBackRankPieceTypeForX(X);

		bAllPiecesSpawned &= SpawnStartingPiece(
			BackRankPieceType,
			EPlayerColor::Black,
			FBoardCoordinate(X, 0)
		);

		bAllPiecesSpawned &= SpawnStartingPiece(
			EPieceType::Pawn,
			EPlayerColor::Black,
			FBoardCoordinate(X, 1)
		);

		bAllPiecesSpawned &= SpawnStartingPiece(
			EPieceType::Pawn,
			EPlayerColor::White,
			FBoardCoordinate(X, 6)
		);

		bAllPiecesSpawned &= SpawnStartingPiece(
			BackRankPieceType,
			EPlayerColor::White,
			FBoardCoordinate(X, 7)
		);
	}

	ValidateBoardState();

	if (!bAllPiecesSpawned)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: InitializeStandardStartingPieces completed with one or more failed piece spawns.")
		);
	}

	return bAllPiecesSpawned;
}

void ABoardManager::ClearBoard()
{
	// Destroy piece actors current registered to board.
	for (TPair<int32, TObjectPtr<AChessPieceActor>>& PieceActorPair : PieceActorsByID)
	{
		AChessPieceActor* PieceActor = PieceActorPair.Value.Get();

		if (IsValid(PieceActor))
		{
			PieceActor->Destroy();
		}
	}

	// Clear all piece runtime registries.
	PieceStatesByID.Empty();
	PieceActorsByID.Empty();
	PieceDefinitionsByID.Empty();

	// Clear tile occupancy, preserve logical tile array itself.
	for (FBoardTileData& Tile : Tiles)
	{
		Tile.OccupyingPieceID = INDEX_NONE;
		Tile.bIsOccupied = false;
	}

	// Reset piece ID generation for fresh board state.
	NextPieceID = 1;

	ValidateBoardState();
}

void ABoardManager::RebuildBoard()
{
	// Clear gameplay board contents first:
	// piece actors, piece registries, occupancy, & piece ID state.
	ClearBoard();

	// Destroy all visual tile actors.
	for (TObjectPtr<ABoardTileActor>& TileActor : TileActors)
	{
		if (IsValid(TileActor.Get()))
		{
			TileActor->Destroy();
		}
	}

	TileActors.Empty();

	// Clear logical board data itself.
	Tiles.Empty();
	bBoardInitialized = false;

	// Recreate logical board data.
	InitializeBoard();

	// Recreate visual board actors.
	SpawnVisualBoard();

	ValidateBoardState();
}

// *************
// BOARD QUERIES
// *************

bool ABoardManager::IsInBounds(const FBoardCoordinate& Coordinate) const
{
	return Coordinate.IsValidBoardCoordinate();
}

// Cannot expose struct as pointers, so this:
bool ABoardManager::GetTileData(const FBoardCoordinate& Coordinate, FBoardTileData& OutTileData) const
{
	const FBoardTileData* Tile = GetTile(Coordinate);

	if (Tile == nullptr) return false;

	OutTileData = *Tile;

	return true;
}

bool ABoardManager::IsTileOccupied(const FBoardCoordinate& Coordinate) const
{
	// Identify the tile via pointer to current coordinate
	const FBoardTileData* Tile = GetTile(Coordinate);

	// Return the status of the occupied bool so long as the tile isn't null
	return Tile != nullptr && Tile->bIsOccupied;
}

int32 ABoardManager::GetOccupyingPieceID(const FBoardCoordinate& Coordinate) const
{
	// Identify the tile via pointer to current coordinate
	const FBoardTileData* Tile = GetTile(Coordinate);

	// if there isn't one, mark it index none
	if (Tile == nullptr) return INDEX_NONE;

	// Return the PieceID of the occupying piece
	return Tile->OccupyingPieceID;
}

FVector ABoardManager::BoardToTileActorWorld(const FBoardCoordinate& Coordinate) const
{
	// Presentation may mirror X without changing logical coordinates.

	const int32 VisualX = bMirrorBoardXForPresentation
		? BoardWidth - 1 - Coordinate.X
		: Coordinate.X;

	return GetActorLocation() + FVector(
		VisualX * TileSize,
		0.0f,
		Coordinate.Y * TileSize
	);
}

ABoardTileActor* ABoardManager::GetTileActorAtCoordinate(const FBoardCoordinate& Coordinate) const
{
	const int32 TileIndex = GetTileIndex(Coordinate);

	if (!TileActors.IsValidIndex(TileIndex)) return nullptr;

	return TileActors[TileIndex].Get();
}

FVector ABoardManager::BoardToWorld(const FBoardCoordinate& Coordinate) const
{
	// Public logical board-to-world conversion.
	// For gameplay pieces, this should resolve to the tile's piece anchor point.
	if (const ABoardTileActor* TileActor = GetTileActorAtCoordinate(Coordinate))
	{
		return TileActor->GetPieceAnchorWorldLocation();
	}

	// Fallback: When visual tile actor does not exist yet.
	return BoardToTileActorWorld(Coordinate);
}

bool ABoardManager::BuildPositionSnapshot(
	EPlayerColor ActivePlayer,
	const FBoardCoordinate& EnPassantTarget,
	FChessPosition& OutPosition) const
{
	if (!bBoardInitialized)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: BuildPositionSnapshot failed. Board is not initialized.")
		);

		return false;
	}

	if (ActivePlayer == EPlayerColor::None)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: BuildPositionSnapshot failed. ActivePlayer is None.")
		);

		return false;
	}

	const bool bEnPassantTargetIsUnset =
		EnPassantTarget.X == INDEX_NONE
		&& EnPassantTarget.Y == INDEX_NONE;

	if (!bEnPassantTargetIsUnset && !EnPassantTarget.IsValidBoardCoordinate())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: BuildPositionSnapshot failed. EnPassantTarget is malformed: X=%d Y=%d."),
			EnPassantTarget.X,
			EnPassantTarget.Y
		);

		return false;
	}

	if (Tiles.Num() != ChessBoardConstants::SquareCount)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: BuildPositionSnapshot failed. Expected %d tiles, found %d."),
			ChessBoardConstants::SquareCount,
			Tiles.Num()
		);

		return false;
	}

	FChessPosition Snapshot;
	Snapshot.ActivePlayer = ActivePlayer;
	Snapshot.EnPassantTarget = EnPassantTarget;
	Snapshot.Pieces.Reserve(PieceStatesByID.Num());

	// Kay-Value Map for piece registry
	for (const TPair<int32, FChessPieceState>& PiecePair : PieceStatesByID)
	{
		const int32 RegisteredPieceID = PiecePair.Key;
		const FChessPieceState& PieceState = PiecePair.Value;
		
		const bool bUsesCombatHealth = ChessCombat::UsesCombatHealth(PieceState.PieceType);

		const bool bValidAttackDamage = bUsesCombatHealth
			? PieceState.BaseAttackDamage > 0
			: PieceState.BaseAttackDamage == 0;

		const bool bCombatStateIsValid = PieceState.CurrentHealth > 0 && bValidAttackDamage;

		const bool bPieceStateIsValid =
			RegisteredPieceID != INDEX_NONE
			&& PieceState.PieceID == RegisteredPieceID
			&& PieceState.PieceType != EPieceType::None
			&& PieceState.PlayerColor != EPlayerColor::None
			&& PieceState.Coordinate.IsValidBoardCoordinate()
			&& bCombatStateIsValid
			&& PieceState.bIsAlive;

		if (!bPieceStateIsValid)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: BuildPositionSnapshot failed. PieceID=%d has invalid runtime state."),
				RegisteredPieceID
			);

			return false;
		}

		Snapshot.Pieces.Add(PieceState);
	}

	Snapshot.Pieces.Sort(
		[](const FChessPieceState& A, const FChessPieceState& B)
		{
			return A.PieceID < B.PieceID;
		}
	);

	int32 OccupiedSquareCount = 0;

	for (int32 TileIndex = 0; TileIndex < Tiles.Num(); ++TileIndex)
	{
		const FBoardTileData& Tile = Tiles[TileIndex];
		const int32 SquareIndex = Tile.Coordinate.ToSquareIndex();

		if (SquareIndex == INDEX_NONE || SquareIndex != TileIndex)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: BuildPositionSnapshot failed. Tile index %d has mismatched coordinate (%d,%d)."),
				TileIndex,
				Tile.Coordinate.X,
				Tile.Coordinate.Y
			);

			return false;
		}

		const bool bHasOccupyingPieceID = Tile.OccupyingPieceID != INDEX_NONE;

		if (Tile.bIsOccupied != bHasOccupyingPieceID)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: BuildPositionSnapshot failed. Tile (%d,%d) has inconsistent occupancy."),
				Tile.Coordinate.X,
				Tile.Coordinate.Y
			);

			return false;
		}

		if (!Tile.bIsOccupied) continue;

		const FChessPieceState* OccupyingPieceState = PieceStatesByID.Find(Tile.OccupyingPieceID);

		if (OccupyingPieceState == nullptr
			|| !OccupyingPieceState->bIsAlive
			|| OccupyingPieceState->Coordinate != Tile.Coordinate)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: BuildPositionSnapshot failed. Tile (%d,%d) does not match PieceID=%d."),
				Tile.Coordinate.X,
				Tile.Coordinate.Y,
				Tile.OccupyingPieceID
			);

			return false;
		}

		Snapshot.OccupancyBySquare[SquareIndex] = Tile.OccupyingPieceID;

		++OccupiedSquareCount;
	}

	if (OccupiedSquareCount != Snapshot.Pieces.Num())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: BuildPositionSnapshot failed. Occupied squares=%d but living pieces=%d."),
			OccupiedSquareCount,
			Snapshot.Pieces.Num()
		);

		return false;
	}

	for (const FChessPieceState& PieceState : Snapshot.Pieces)
	{
		if (Snapshot.GetPieceIDAt(PieceState.Coordinate) != PieceState.PieceID)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: BuildPositionSnapshot failed. PieceID=%d does not occupy its recorded coordinate."),
				PieceState.PieceID
			);

			return false;
		}
	}

	OutPosition = MoveTemp(Snapshot);
	return true;
}

// *************
// PIECE QUERIES
// *************

bool ABoardManager::GetPieceState(int32 PieceID, FChessPieceState& OutPieceState) const
{
	const FChessPieceState* FoundState = PieceStatesByID.Find(PieceID);

	if (FoundState == nullptr) return false;

	OutPieceState = *FoundState;
	return true;
}

bool ABoardManager::GetPieceStateAtCoordinate(const FBoardCoordinate& Coordinate, FChessPieceState& OutPieceState) const
{
	const int32 PieceID = GetOccupyingPieceID(Coordinate);

	if (PieceID == INDEX_NONE) return false;

	return GetPieceState(PieceID, OutPieceState);
}

AChessPieceActor* ABoardManager::GetPieceActor(int32 PieceID) const
{
	const TObjectPtr<AChessPieceActor>* FoundActor = PieceActorsByID.Find(PieceID);

	if (FoundActor == nullptr) return nullptr;

	return FoundActor->Get();
}

UChessPieceDefinition* ABoardManager::GetPieceDefinition(int32 PieceID) const
{
	const TObjectPtr<UChessPieceDefinition>* FoundDefinition = PieceDefinitionsByID.Find(PieceID);

	if (FoundDefinition == nullptr) return nullptr;

	return FoundDefinition->Get();
}

// ************************
// PIECE SPAWNING / REMOVAL
// ************************

bool ABoardManager::SpawnPiece(
	UChessPieceDefinition* PieceDefinition,
	EPlayerColor PlayerColor,
	const FBoardCoordinate& Coordinate,
	int32& OutPieceID)
{
	OutPieceID = INDEX_NONE;

	if (!bBoardInitialized) InitializeBoard();

	// CHECKS: Definitions
	if (PieceDefinition == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. PieceDefinition is null."));
		return false;
	}

	if (!PieceDefinition->IsValidDefinition())
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. PieceDefinition is invalid."));
		return false;
	}

	if (DefaultPieceVisualsDefinition == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. DefaultPieceVisualsDefinition is invalid."));
		return false;
	}

	if (!DefaultPieceVisualsDefinition->IsValidVisualsDefinition())
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. DefaultPieceVisualsDefinition is invalid."));
		return false;
	}

	if (PlayerColor == EPlayerColor::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. PlayerColor is None."));
		return false;
	}

	const FChessPieceAnimationSet* InitialAnimationSet =
		DefaultPieceVisualsDefinition->FindAnimationSet(
			PieceDefinition->PieceType,
			PlayerColor
		);

	if (InitialAnimationSet == nullptr || InitialAnimationSet->IdleFlipbook == nullptr)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnPiece failed. Missing idle visual for PieceType=%d PlayerColor=%d."),
			static_cast<int32>(PieceDefinition->PieceType),
			static_cast<int32>(PlayerColor)
		);

		return false;
	}

	if (!IsInBounds(Coordinate))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnPiece failed. Coordinate is out of bounds. X=%d Y=%d."),
			Coordinate.X, Coordinate.Y
		);
		return false;
	}

	if (!PieceActorClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. PieceActorClass is not assigned."));
		return false;
	}

	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. World is null."));
		return false;
	}

	const int32 NewPieceID = GeneratePieceID();

	FChessPieceState NewPieceState;
	NewPieceState.PieceID = NewPieceID;
	NewPieceState.PieceType = PieceDefinition->PieceType;
	NewPieceState.PlayerColor = PlayerColor;
	NewPieceState.Coordinate = Coordinate;
	NewPieceState.CurrentHealth = PieceDefinition->GetClampedStartingHealth();
	NewPieceState.BaseAttackDamage = PieceDefinition->AttackDamage;
	NewPieceState.ExplosionDamage = PieceDefinition->ExplosionDamage;
	NewPieceState.bHasMoved = false;
	NewPieceState.bIsAlive = true;

	// First claim the board tile
	if (!PlacePiece(NewPieceID, Coordinate))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnPiece failed. Could not place PieceID=%d at X=%d Y=%d."),
			NewPieceID,
			Coordinate.X,
			Coordinate.Y
		);

		return false;
	}


	const FVector SpawnLocation = BoardToWorld(Coordinate);
	const FRotator SpawnRotation = FRotator::ZeroRotator;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	AChessPieceActor* SpawnedPieceActor = World->SpawnActor<AChessPieceActor>(
		PieceActorClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (!IsValid(SpawnedPieceActor))
	{
		// Roll back occupancy if visual spawn failed.
		InternalSetOccupancy(Coordinate, INDEX_NONE);

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnPiece failed. Could not spawn visual actor for PieceID=%d."),
			NewPieceID
		);

		return false;
	}

	PieceStatesByID.Add(NewPieceID, NewPieceState);
	PieceActorsByID.Add(NewPieceID, SpawnedPieceActor);
	PieceDefinitionsByID.Add(NewPieceID, PieceDefinition);

	// Using AChessPieceActor's InitiallizePieceActor fxn, call it here:
	SpawnedPieceActor->InitializePieceActor(NewPieceID, PieceDefinition, DefaultPieceVisualsDefinition, NewPieceState);

	OutPieceID = NewPieceID;

	ValidateBoardState();

	return true;
}


bool ABoardManager::RemovePieceByID(int32 PieceID)
{
	FChessPieceState* PieceState = PieceStatesByID.Find(PieceID);

	if (PieceState == nullptr || !IsInBounds(PieceState->Coordinate))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: RemovePieceByID failed. PieceID=%d has no valid registred state."),
			PieceID
		);
		return false;
	}

	const FBoardCoordinate Coordinate = PieceState->Coordinate;

	FBoardTileData* Tile = GetMutableTile(Coordinate);

	if (Tile == nullptr
		|| !Tile->bIsOccupied
		|| Tile->OccupyingPieceID != PieceID)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: RemovePieceByID failed. Tile occupany does not match PieceID=%d."),
			PieceID
		);
		return false;
	}

	InternalSetOccupancy(Coordinate, INDEX_NONE);

	AChessPieceActor* PieceActor = GetPieceActor(PieceID);

	if (IsValid(PieceActor)) PieceActor->Destroy();

	PieceStatesByID.Remove(PieceID);
	PieceActorsByID.Remove(PieceID);
	PieceDefinitionsByID.Remove(PieceID);

	ValidateBoardState();

	return true;
}

// **************
// MOVE EXECUTION
// **************

bool ABoardManager::PlacePiece(int32 PieceID, const FBoardCoordinate& Coordinate)
{
	if (PieceID == INDEX_NONE) return false;

	// Identify tile to write via writeable helper, store
	FBoardTileData* TargetTile = GetMutableTile(Coordinate);

	// If tile is empty or occupied, mark can't place here
	if (TargetTile == nullptr || TargetTile->bIsOccupied) return false;

	// If tile can accept piece, set occupancy & return true
	InternalSetOccupancy(Coordinate, PieceID);

	return true;
}

/**
* MovePieceByID: Low-level empty-tile relocation only.
* For captures, use BoardManager::ApplyValidatedMove().
*/
bool ABoardManager::MovePieceByID(int32 PieceID, const FBoardCoordinate& TargetCoordinate)
{
	FChessPieceState* MovingPieceState = PieceStatesByID.Find(PieceID);

	if (MovingPieceState == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: MovePieceByID failed. Unknown PieceID=%d."), PieceID);
		return false;
	}

	if (!MovingPieceState->bIsAlive)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: MovePieceByID failed. PieceID=%d is not alive."), PieceID);
		return false;
	}

	if (!IsInBounds(TargetCoordinate))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: MovePieceByID failed. Target is out of bounds. X=%d Y=%d."),
			TargetCoordinate.X,
			TargetCoordinate.Y
		);

		return false;
	}

	if (IsTileOccupied(TargetCoordinate))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: MovePieceByID failed. Target tile is occupied. X=%d Y=%d."),
			TargetCoordinate.X,
			TargetCoordinate.Y
		);

		return false;
	}

	const FBoardCoordinate SourceCoordinate = MovingPieceState->Coordinate;

	FBoardTileData* SourceTile = GetMutableTile(SourceCoordinate);
	FBoardTileData* TargetTile = GetMutableTile(TargetCoordinate);

	if (SourceTile == nullptr || !SourceTile->bIsOccupied || SourceTile->OccupyingPieceID != PieceID)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: MovePieceByID failed. Piece registry and board registry are out of sync for PieceID=%d."),
			PieceID
		);

		return false;
	}

	if (TargetTile == nullptr)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: MovePieceByID failed. Target tile is invalid for PieceID=%d."),
			PieceID
		);

		return false;
	}

	InternalSetOccupancy(SourceCoordinate, INDEX_NONE);
	InternalSetOccupancy(TargetCoordinate, PieceID);

	MovingPieceState->Coordinate = TargetCoordinate;
	MovingPieceState->bHasMoved = true;

	SyncPieceActorToState(PieceID);

	ValidateBoardState();

	return true;
}


/**
* ApplyValidatedMove: Public dispatcher for approved move execution.
*/
bool ABoardManager::ApplyValidatedMove(const FChessMove& Move)
{
	switch (Move.MoveType)
	{
	case EChessMoveType::Move:
	case EChessMoveType::Attack:
		return CommitStandardChessMove(Move);

	case EChessMoveType::Promotion:
	case EChessMoveType::PromotionAttack:
		return CommitPromotionMove(Move);

	case EChessMoveType::EnPassant:
		return CommitEnPassantMove(Move);

	case EChessMoveType::CastleKingSide:
	case EChessMoveType::CastleQueenSide:
		return CommitCastlingMove(Move);

	case EChessMoveType::None:
	default:
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: ApplyValidatedMove failed. MoveType=%d is unsupported."),
			static_cast<int32>(Move.MoveType)
		);

		return false;
	}
}

/** Legacy convenience wrapper for empty - tile movement.
*	Does not support captures. Prefer ApplyValidatedMove() for rules-approved moves.
*/

bool ABoardManager::MovePiece(const FBoardCoordinate& From, const FBoardCoordinate& To)
{
	const int32 MovingPieceID = GetOccupyingPieceID(From);

	if (MovingPieceID == INDEX_NONE) return false;

	return MovePieceByID(MovingPieceID, To);
}

/**
* CommitStandardChessMove: Applies already-approved ordinary move or attack.
* Currently rejects king captures (standard chess).
* For play-testing, may implement temp allowing king capture for prototyping loss conditions.
*/

bool ABoardManager::CommitStandardChessMove(const FChessMove& Move)
{
	if (Move.MoveType != EChessMoveType::Move
		&& Move.MoveType != EChessMoveType::Attack)
	{
		UE_LOG(LogTemp,
			Warning,
			TEXT("BoardManager: CommitStandardChessMove failed. MoveType=%d is not supported by the ordinary-move resolver."),
			static_cast<int32>(Move.MoveType)
		);
		return false;
	}

	if (Move.MovingPieceID == INDEX_NONE
		|| !IsInBounds(Move.From)
		|| !IsInBounds(Move.To)
		|| Move.From == Move.To
		|| Move.PromotionPieceType != EPieceType::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitStandardChessMove failed. Move identity or coordinates are invalid."));
		return false;
	}

	FChessPieceState* MovingPieceState = PieceStatesByID.Find(Move.MovingPieceID);

	if (MovingPieceState == nullptr
		|| !MovingPieceState->bIsAlive
		|| MovingPieceState->Coordinate != Move.From)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitStandardChessMove failed. Moving piece state does not match PieceID=%d at X=%d Y=%d."),
			Move.MovingPieceID,
			Move.From.X,
			Move.From.Y
		);
		return false;
	}

	FBoardTileData* SourceTile = GetMutableTile(Move.From);
	FBoardTileData* TargetTile = GetMutableTile(Move.To);

	if (SourceTile == nullptr
		|| TargetTile == nullptr
		|| !SourceTile->bIsOccupied
		|| SourceTile->OccupyingPieceID != Move.MovingPieceID)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitStandardChessMove failed. Source or target tile state is invalid."));
		return false;
	}

	const bool bIsAttack = Move.MoveType == EChessMoveType::Attack;
	FChessPieceState* CapturedPieceState = nullptr;

	if (bIsAttack)
	{
		if (Move.TargetPieceID == INDEX_NONE
			|| !TargetTile->bIsOccupied
			|| TargetTile->OccupyingPieceID != Move.TargetPieceID)
		{
			UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitStandardChessMove failed. Attack target does not match the target tile."));
			return false;
		}

		CapturedPieceState = PieceStatesByID.Find(Move.TargetPieceID);

		if (CapturedPieceState == nullptr
			|| !CapturedPieceState->bIsAlive
			|| CapturedPieceState->Coordinate != Move.To
			|| CapturedPieceState->PlayerColor == MovingPieceState->PlayerColor
			|| CapturedPieceState->PieceType == EPieceType::King)
		{
			UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitStandardChessMove failed. Attack target state is invalid."));
			return false;
		}
	}
	else if (TargetTile->bIsOccupied || Move.TargetPieceID != INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitStandardChessMove failed. Move destination is not empty."));
		return false;
	}

	AChessPieceActor* CapturedPieceActor = bIsAttack
		? GetPieceActor(Move.TargetPieceID)
		: nullptr;

	// All validation is complete. Apply the logical mutation as one transaction.
	InternalSetOccupancy(Move.From, INDEX_NONE);
	InternalSetOccupancy(Move.To, Move.MovingPieceID);

	MovingPieceState->Coordinate = Move.To;
	MovingPieceState->bHasMoved = true;

	if (bIsAttack)
	{
		CapturedPieceState->bIsAlive = false;

		if (IsValid(CapturedPieceActor))
		{
			CapturedPieceActor->Destroy();
		}

		PieceStatesByID.Remove(Move.TargetPieceID);
		PieceActorsByID.Remove(Move.TargetPieceID);
		PieceDefinitionsByID.Remove(Move.TargetPieceID);
	}

	if (!SyncPieceActorToState(Move.MovingPieceID))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitStandardChessMove completed logically, but failed to sync PieceID=%d's visual actor."),
			Move.MovingPieceID
		);
	}

	ValidateBoardState();
	return true;
}

bool ABoardManager::CommitPromotionMove(const FChessMove& Move)
{
	if (Move.MoveType != EChessMoveType::Promotion
		&& Move.MoveType != EChessMoveType::PromotionAttack)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitPromotionMove failed. MoveType=%d is not a promotion move."),
			static_cast<int32>(Move.MoveType)
		);
		return false;
	}

	if (Move.MovingPieceID == INDEX_NONE
		|| !IsInBounds(Move.From)
		|| !IsInBounds(Move.To)
		|| Move.From == Move.To
		|| !IsValidPromotionPieceType(Move.PromotionPieceType))
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitPromotionMove failed. Move identity or promotion type is invalid."));
		return false;
	}

	UChessPieceDefinition* PromotionDefinition = GetDefinitionForPieceType(Move.PromotionPieceType);

	if (PromotionDefinition == nullptr || !PromotionDefinition->IsValidDefinition())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitPromotionMove failed. Missing or invalid promotion definition for PieceType=%d."),
			static_cast<int32>(Move.PromotionPieceType)
		);
		return false;

	}

	FChessPieceState* MovingPieceState = PieceStatesByID.Find(Move.MovingPieceID);

	if (MovingPieceState == nullptr
		|| !MovingPieceState->bIsAlive
		|| MovingPieceState->PieceType != EPieceType::Pawn
		|| MovingPieceState->Coordinate != Move.From)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitPromotionMove failed. Moving piece state is invalid for PieceID=%d."),
			Move.MovingPieceID
			);
		return false;
	}

	FBoardTileData* SourceTile = GetMutableTile(Move.From);
	FBoardTileData* TargetTile = GetMutableTile(Move.To);

	if (SourceTile == nullptr
		|| TargetTile == nullptr
		|| !SourceTile->bIsOccupied
		|| SourceTile->OccupyingPieceID != Move.MovingPieceID)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitPromotionMove failed. Source or target tile state invalid."));
		return false;
	}

	const bool bIsPromotionAttack = Move.MoveType == EChessMoveType::PromotionAttack;
	FChessPieceState* CapturedPieceState = nullptr;
	AChessPieceActor* CapturedPieceActor = nullptr;

	if (bIsPromotionAttack)
	{
		if (Move.TargetPieceID == INDEX_NONE
			|| !TargetTile->bIsOccupied
			|| TargetTile->OccupyingPieceID != Move.TargetPieceID)
		{
			UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitPromotionMove failed. Promotion attack target does not match tile target."));
			return false;
		}

		CapturedPieceState = PieceStatesByID.Find(Move.TargetPieceID);

		if (CapturedPieceState == nullptr
			|| !CapturedPieceState->bIsAlive
			|| CapturedPieceState->Coordinate != Move.To
			|| CapturedPieceState->PlayerColor == MovingPieceState->PlayerColor
			|| CapturedPieceState->PieceType == EPieceType::King)
		{
			UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitPromotionMove failed. Promotion attack target state invalid."));
			return false;
		}

		CapturedPieceActor = GetPieceActor(Move.TargetPieceID);
	}
	else
	{
		if (TargetTile->bIsOccupied || Move.TargetPieceID != INDEX_NONE)
		{
			UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitPromotionMove failed. Promotion destination invalid."));
			return false;
		}
	}

	// All validation complete. Apply promotion transaction.
	InternalSetOccupancy(Move.From, INDEX_NONE);

	// Remove original promoted piece
	if (bIsPromotionAttack)
	{
		if (IsValid(CapturedPieceActor)) CapturedPieceActor->Destroy();

		if (CapturedPieceState != nullptr) CapturedPieceState->bIsAlive = false;

		PieceStatesByID.Remove(Move.TargetPieceID);
		PieceActorsByID.Remove(Move.TargetPieceID);
		PieceDefinitionsByID.Remove(Move.TargetPieceID);
	}

	
	InternalSetOccupancy(Move.To, Move.MovingPieceID);

	// Initialize newly promoted piece
	MovingPieceState->Coordinate = Move.To;
	MovingPieceState->PieceType = Move.PromotionPieceType;
	MovingPieceState->CurrentHealth = PromotionDefinition->GetClampedStartingHealth();
	MovingPieceState->BaseAttackDamage = PromotionDefinition->AttackDamage;
	MovingPieceState->ExplosionDamage = PromotionDefinition->ExplosionDamage;
	MovingPieceState->bHasMoved = true;

	PieceDefinitionsByID.Add(Move.MovingPieceID, PromotionDefinition);

	if (!SyncPieceActorToState(Move.MovingPieceID))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitPromotionMove completed logically, but failed to sync PieceID=%d's visual actor."),
			Move.MovingPieceID
		);
	}

	ValidateBoardState();

	UE_LOG(
		LogTemp,
		Display,
		TEXT("BoardManager: Promotion committed. PieceID=%d promoted to PieceType=%d at X=%d Y=%d."),
		Move.MovingPieceID,
		static_cast<int32>(Move.PromotionPieceType),
		Move.To.X,
		Move.To.Y
	);

	return true;
}

bool ABoardManager::CommitEnPassantMove(const FChessMove& Move)
{
	if (Move.MoveType != EChessMoveType::EnPassant)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitEnPassantMove failed. MoveType=%d is not EnPassant."),
			static_cast<int32>(Move.MoveType)
		);
		return false;
	}

	if (Move.MovingPieceID == INDEX_NONE
		|| Move.TargetPieceID == INDEX_NONE
		|| !IsInBounds(Move.From)
		|| !IsInBounds(Move.To)
		|| Move.From == Move.To
		|| Move.PromotionPieceType != EPieceType::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitEnPassant failed. Move identity invalid."));
		return false;
	}

	FChessPieceState* MovingPieceState = PieceStatesByID.Find(Move.MovingPieceID);

	if (MovingPieceState == nullptr
		|| !MovingPieceState->bIsAlive
		|| MovingPieceState->PieceType != EPieceType::Pawn
		|| MovingPieceState->Coordinate != Move.From)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitEnPassantMove failed. Moving pawn state is invalid for PieceID=%d."),
			Move.MovingPieceID
		);
		return false;
	}

	const FBoardCoordinate CapturedPawnCoordinate(Move.To.X, Move.From.Y);

	if (!IsInBounds(CapturedPawnCoordinate))
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitEnPassant failed. Captured pawn coordinate invalid."));
		return false;
	}

	FBoardTileData* SourceTile = GetMutableTile(Move.From);
	FBoardTileData* TargetTile = GetMutableTile(Move.To);
	FBoardTileData* CapturedPawnTile = GetMutableTile(CapturedPawnCoordinate);

	if (SourceTile == nullptr
		|| TargetTile == nullptr
		|| CapturedPawnTile == nullptr
		|| !SourceTile->bIsOccupied
		|| SourceTile->OccupyingPieceID != Move.MovingPieceID
		|| TargetTile->bIsOccupied
		|| !CapturedPawnTile->bIsOccupied
		|| CapturedPawnTile->OccupyingPieceID != Move.TargetPieceID)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitEnPassantMove failed. Source, target, or captured pawn tile state invalid."));
		return false;
	}

	FChessPieceState* CapturedPawnState = PieceStatesByID.Find(Move.TargetPieceID);

	if (CapturedPawnState == nullptr
		|| !CapturedPawnState->bIsAlive
		|| CapturedPawnState->PieceType != EPieceType::Pawn
		|| CapturedPawnState->Coordinate != CapturedPawnCoordinate
		|| CapturedPawnState->PlayerColor == MovingPieceState->PlayerColor)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitEnPassantMove failed. Captured pawn state invalid."));
		return false;
	}

	AChessPieceActor* CapturedPawnActor = GetPieceActor(Move.TargetPieceID);

	// All validation complete. Apply en passant transaction.

	InternalSetOccupancy(Move.From, INDEX_NONE);
	InternalSetOccupancy(CapturedPawnCoordinate, INDEX_NONE);
	InternalSetOccupancy(Move.To, Move.MovingPieceID);

	MovingPieceState->Coordinate = Move.To;
	MovingPieceState->bHasMoved = true;

	CapturedPawnState->bIsAlive = false;

	if (IsValid(CapturedPawnActor)) CapturedPawnActor->Destroy();

	PieceStatesByID.Remove(Move.TargetPieceID);
	PieceActorsByID.Remove(Move.TargetPieceID);
	PieceDefinitionsByID.Remove(Move.TargetPieceID);

	if (!SyncPieceActorToState(Move.MovingPieceID))
	{
		UE_LOG(LogTemp,
			Warning,
			TEXT("BoardManager: CommitEnPassantMove completed logically, but failed to sync PieceID=%d's visual actor."),
			Move.MovingPieceID
			);
	}

	ValidateBoardState();

	UE_LOG(
		LogTemp,
		Display,
		TEXT("BoardManager: En Passant committed. PieceID=%d From=(%d,%d) To=(%d,%d) CapturedPieceID=%d."),
		Move.MovingPieceID,
		Move.From.X,
		Move.From.Y,
		Move.To.X,
		Move.To.Y,
		Move.TargetPieceID
	);
	
	return true;
}

bool ABoardManager::CommitCastlingMove(const FChessMove& Move)
{
	if (Move.MoveType != EChessMoveType::CastleKingSide
		&& Move.MoveType != EChessMoveType::CastleQueenSide)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitCastlingMove failed. MoveType=%d is not a castling move."),
			static_cast<int32>(Move.MoveType)
		);
		return false;
	}

	if (Move.MovingPieceID == INDEX_NONE
		|| Move.TargetPieceID == INDEX_NONE
		|| !IsInBounds(Move.From)
		|| !IsInBounds(Move.To)
		|| Move.PromotionPieceType != EPieceType::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitCastlingMove failed. Move identity invalid."));
		return false;
	}

	FChessPieceState* KingState = PieceStatesByID.Find(Move.MovingPieceID);

	if (KingState == nullptr
		|| !KingState->bIsAlive
		|| KingState->PieceType != EPieceType::King
		|| KingState->bHasMoved
		|| KingState->Coordinate != Move.From)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitCastlingMove failed. King state invalid."));
		return false;
	}

	FChessPieceState* RookState = PieceStatesByID.Find(Move.TargetPieceID);

	if (RookState == nullptr
		|| !RookState->bIsAlive
		|| RookState->PieceType != EPieceType::Rook
		|| RookState->bHasMoved
		|| RookState->PlayerColor != KingState->PlayerColor)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitCastlingMove failed. Rook state invalid."));
		return false;
	}

	const int32 BackRankY = KingState->Coordinate.Y;

	const bool bIsKingSide = Move.MoveType == EChessMoveType::CastleKingSide;

	const FBoardCoordinate ExpectedKingFrom(3, BackRankY);
	const FBoardCoordinate ExpectedKingTo(bIsKingSide ? 1 : 5, BackRankY);
	const FBoardCoordinate ExpectedRookFrom(bIsKingSide ? 0 : 7, BackRankY);
	const FBoardCoordinate ExpectedRookTo(bIsKingSide ? 2 : 4, BackRankY);

	if (Move.From != ExpectedKingFrom
		|| Move.To != ExpectedKingTo
		|| RookState->Coordinate != ExpectedRookFrom)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitCastlingMove failed. Castling coordiantes invalid. KingFrom=(%d,%d), KingTo=(%d,%d), RookFrom=(%d,%d)."),
			Move.From.X,
			Move.From.Y,
			Move.To.X,
			Move.To.Y,
			RookState->Coordinate.X,
			RookState->Coordinate.Y
		);
		return false;
	}

	FBoardTileData* KingSourceTile = GetMutableTile(ExpectedKingFrom);
	FBoardTileData* KingTargetTile = GetMutableTile(ExpectedKingTo);
	FBoardTileData* RookSourceTile = GetMutableTile(ExpectedRookFrom);
	FBoardTileData* RookTargetTile = GetMutableTile(ExpectedRookTo);

	if (KingSourceTile == nullptr
		|| KingTargetTile == nullptr
		|| RookSourceTile == nullptr
		|| RookTargetTile == nullptr
		|| !KingSourceTile->bIsOccupied
		|| KingSourceTile->OccupyingPieceID != Move.MovingPieceID
		|| !RookSourceTile->bIsOccupied
		|| RookSourceTile->OccupyingPieceID != Move.TargetPieceID
		|| KingTargetTile->bIsOccupied
		|| RookTargetTile->bIsOccupied)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitCastlingMove failed. Tile occupancy invalid."));
		return false;
	}

	const int32 MinBetweenX = FMath::Min(ExpectedKingFrom.X, ExpectedRookFrom.X) + 1;
	const int32 MaxBetweenX = FMath::Max(ExpectedKingFrom.X, ExpectedRookFrom.X) - 1;

	for (int32 X = MinBetweenX; X <= MaxBetweenX; ++X)
	{
		const FBoardCoordinate BetweenCoordinate(X, BackRankY);

		if (BetweenCoordinate == ExpectedKingTo || BetweenCoordinate == ExpectedRookTo)
		{
			// These must already be empty, checked above.
		}

		const int32 OccupyingPieceID = GetOccupyingPieceID(BetweenCoordinate);

		if (OccupyingPieceID != INDEX_NONE)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: CommitCastlingMove failed. PieceID=%d blocks castling path at X=%d Y=%d."),
				OccupyingPieceID,
				BetweenCoordinate.X,
				BetweenCoordinate.Y
			);
			return false;
		}
	}

	// All validation complete. Apply castling transaction.
	InternalSetOccupancy(ExpectedKingFrom, INDEX_NONE);
	InternalSetOccupancy(ExpectedRookFrom, INDEX_NONE);
	InternalSetOccupancy(ExpectedKingTo, Move.MovingPieceID);
	InternalSetOccupancy(ExpectedRookTo, Move.TargetPieceID);

	KingState->Coordinate = ExpectedKingTo;
	KingState->bHasMoved = true;

	RookState->Coordinate = ExpectedRookTo;
	RookState->bHasMoved = true;

	if (!SyncPieceActorToState(Move.MovingPieceID))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitCastlingMove completed logically, but failed to sync King PieceID=%d."),
			Move.MovingPieceID
		);
	}

	if (!SyncPieceActorToState(Move.TargetPieceID))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: CommitCastlingMove completed logically, but failed to sync Rook PieceID=%d."),
			Move.TargetPieceID
		);
	}

	ValidateBoardState();

	UE_LOG(
		LogTemp,
		Display,
		TEXT("BoardManager: Castling committed. KingID=%d RookID=%d KingTo=(%d,%d) RookTo=(%d,%d) MoveType=%d."),
		Move.MovingPieceID,
		Move.TargetPieceID,
		ExpectedKingTo.X,
		ExpectedKingTo.Y,
		ExpectedRookTo.X,
		ExpectedRookTo.Y,
		static_cast<int32>(Move.MoveType)
	);

	return true;
}

// -----------
// SMOKE TESTS
// -----------
// 1.
bool ABoardManager::RunApplyValidatedMoveSmokeTest()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	UE_LOG(LogTemp, Display, TEXT("BoardManager SmokeTest: Starting ApplyValidatedMove Smoke Test."));

	if (!bBoardInitialized) InitializeBoard();

	if (TileActors.Num() != Tiles.Num()) SpawnVisualBoard();

	if (PawnDefinition == nullptr || !PawnDefinition->IsValidDefinition())
	{
		UE_LOG(LogTemp, Error, TEXT("BoardManager SmokeTest: Failed. PawnDefinition is missing or invalid."));
		return false;
	}

	bool bAllTestsPassed = true;

	auto ReportStep = [&bAllTestsPassed](const FString& StepName, const bool bPassed)
		{
			if (bPassed)
			{
				UE_LOG(LogTemp, Display, TEXT("BoardManager SmokeTest PASS: %s"), *StepName);
			}
			else
			{
				bAllTestsPassed = false;
				UE_LOG(LogTemp, Error, TEXT("BoardManager SmokeTest FAIL: %s"), *StepName);
			}
		};

	auto ResetToEmptyBoard = [this]() -> bool
		{
			if (!bBoardInitialized)
			{
				InitializeBoard();
			}

			ClearBoard();

			if (TileActors.Num() != Tiles.Num())
			{
				SpawnVisualBoard();
			}

			return RunBoardStateAudit();
		};

	auto SpawnPawnForTest = [this](const EPlayerColor PlayerColor, const FBoardCoordinate& Coordinate, int32& OutPieceID) -> bool
		{
			OutPieceID = INDEX_NONE;

			if (PawnDefinition == nullptr)
			{
				return false;
			}

			return SpawnPiece(
				PawnDefinition,
				PlayerColor,
				Coordinate,
				OutPieceID
			);
		};

	// ------------------------------------------------------------
	// TEST 1: ordinary empty-tile move succeeds.
	// ------------------------------------------------------------

	{
		const bool bResetSucceeded = ResetToEmptyBoard();
		ReportStep(TEXT("Test 1 setup: reset to empty board"), bResetSucceeded);

		int32 WhitePawnID = INDEX_NONE;

		const FBoardCoordinate StartCoordinate(3, 4);
		const FBoardCoordinate TargetCoordinate(3, 3);

		const bool bSpawnSucceeded =
			bResetSucceeded
			&& SpawnPawnForTest(EPlayerColor::White, StartCoordinate, WhitePawnID);

		ReportStep(TEXT("Test 1 setup: spawn white pawn"), bSpawnSucceeded);

		FChessMove Move;
		Move.MoveType = EChessMoveType::Move;
		Move.From = StartCoordinate;
		Move.To = TargetCoordinate;
		Move.MovingPieceID = WhitePawnID;
		Move.TargetPieceID = INDEX_NONE;
		Move.PromotionPieceType = EPieceType::None;

		const bool bMoveSucceeded =
			bSpawnSucceeded
			&& ApplyValidatedMove(Move);

		FChessPieceState MovedPieceState;
		const bool bStateMatches =
			bMoveSucceeded
			&& GetPieceState(WhitePawnID, MovedPieceState)
			&& MovedPieceState.Coordinate == TargetCoordinate
			&& GetOccupyingPieceID(StartCoordinate) == INDEX_NONE
			&& GetOccupyingPieceID(TargetCoordinate) == WhitePawnID
			&& MovedPieceState.bHasMoved;

		ReportStep(TEXT("Test 1: ordinary empty-tile move succeeds and board state updates"), bStateMatches);
	}

	// ------------------------------------------------------------
	// TEST 2: enemy capture succeeds.
	// ------------------------------------------------------------

	{
		const bool bResetSucceeded = ResetToEmptyBoard();
		ReportStep(TEXT("Test 2 setup: reset to empty board"), bResetSucceeded);

		int32 WhitePawnID = INDEX_NONE;
		int32 BlackPawnID = INDEX_NONE;

		const FBoardCoordinate WhiteStartCoordinate(3, 4);
		const FBoardCoordinate BlackTargetCoordinate(4, 3);

		const bool bWhiteSpawnSucceeded =
			bResetSucceeded
			&& SpawnPawnForTest(EPlayerColor::White, WhiteStartCoordinate, WhitePawnID);

		const bool bBlackSpawnSucceeded =
			bWhiteSpawnSucceeded
			&& SpawnPawnForTest(EPlayerColor::Black, BlackTargetCoordinate, BlackPawnID);

		ReportStep(TEXT("Test 2 setup: spawn opposing pawns"), bBlackSpawnSucceeded);

		FChessMove Move;
		Move.MoveType = EChessMoveType::Attack;
		Move.From = WhiteStartCoordinate;
		Move.To = BlackTargetCoordinate;
		Move.MovingPieceID = WhitePawnID;
		Move.TargetPieceID = BlackPawnID;
		Move.PromotionPieceType = EPieceType::None;

		const bool bCaptureSucceeded =
			bBlackSpawnSucceeded
			&& ApplyValidatedMove(Move);

		FChessPieceState WhitePieceState;
		FChessPieceState BlackPieceState;

		const bool bWhiteStateMatches =
			bCaptureSucceeded
			&& GetPieceState(WhitePawnID, WhitePieceState)
			&& WhitePieceState.Coordinate == BlackTargetCoordinate
			&& WhitePieceState.bHasMoved
			&& GetOccupyingPieceID(WhiteStartCoordinate) == INDEX_NONE
			&& GetOccupyingPieceID(BlackTargetCoordinate) == WhitePawnID;

		const bool bBlackWasRemoved =
			bCaptureSucceeded
			&& !GetPieceState(BlackPawnID, BlackPieceState)
			&& GetPieceActor(BlackPawnID) == nullptr
			&& GetPieceDefinition(BlackPawnID) == nullptr;

		ReportStep(TEXT("Test 2: enemy capture succeeds and captured piece is removed"), bWhiteStateMatches && bBlackWasRemoved);
	}

	// ------------------------------------------------------------
	// TEST 3: friendly attack fails.
	// ------------------------------------------------------------

	{
		const bool bResetSucceeded = ResetToEmptyBoard();
		ReportStep(TEXT("Test 3 setup: reset to empty board"), bResetSucceeded);

		int32 FirstWhitePawnID = INDEX_NONE;
		int32 SecondWhitePawnID = INDEX_NONE;

		const FBoardCoordinate FirstWhiteCoordinate(2, 4);
		const FBoardCoordinate SecondWhiteCoordinate(3, 3);

		const bool bFirstSpawnSucceeded =
			bResetSucceeded
			&& SpawnPawnForTest(EPlayerColor::White, FirstWhiteCoordinate, FirstWhitePawnID);

		const bool bSecondSpawnSucceeded =
			bFirstSpawnSucceeded
			&& SpawnPawnForTest(EPlayerColor::White, SecondWhiteCoordinate, SecondWhitePawnID);

		ReportStep(TEXT("Test 3 setup: spawn friendly pawns"), bSecondSpawnSucceeded);

		FChessMove Move;
		Move.MoveType = EChessMoveType::Attack;
		Move.From = FirstWhiteCoordinate;
		Move.To = SecondWhiteCoordinate;
		Move.MovingPieceID = FirstWhitePawnID;
		Move.TargetPieceID = SecondWhitePawnID;
		Move.PromotionPieceType = EPieceType::None;

		const bool bFriendlyAttackFailed =
			bSecondSpawnSucceeded
			&& !ApplyValidatedMove(Move);

		const bool bBoardStatePreserved =
			bFriendlyAttackFailed
			&& GetOccupyingPieceID(FirstWhiteCoordinate) == FirstWhitePawnID
			&& GetOccupyingPieceID(SecondWhiteCoordinate) == SecondWhitePawnID
			&& RunBoardStateAudit();

		ReportStep(TEXT("Test 3: friendly occupied attack fails and board state is preserved"), bBoardStatePreserved);
	}

	// ------------------------------------------------------------
	// TEST 4: move into occupied tile fails if MoveType is Move.
	// ------------------------------------------------------------

	{
		const bool bResetSucceeded = ResetToEmptyBoard();
		ReportStep(TEXT("Test 4 setup: reset to empty board"), bResetSucceeded);

		int32 WhitePawnID = INDEX_NONE;
		int32 BlackPawnID = INDEX_NONE;

		const FBoardCoordinate WhiteCoordinate(4, 4);
		const FBoardCoordinate OccupiedTargetCoordinate(4, 3);

		const bool bWhiteSpawnSucceeded =
			bResetSucceeded
			&& SpawnPawnForTest(EPlayerColor::White, WhiteCoordinate, WhitePawnID);

		const bool bBlackSpawnSucceeded =
			bWhiteSpawnSucceeded
			&& SpawnPawnForTest(EPlayerColor::Black, OccupiedTargetCoordinate, BlackPawnID);

		ReportStep(TEXT("Test 4 setup: spawn pawn and occupied target"), bBlackSpawnSucceeded);

		FChessMove Move;
		Move.MoveType = EChessMoveType::Move;
		Move.From = WhiteCoordinate;
		Move.To = OccupiedTargetCoordinate;
		Move.MovingPieceID = WhitePawnID;
		Move.TargetPieceID = INDEX_NONE;
		Move.PromotionPieceType = EPieceType::None;

		const bool bOccupiedMoveFailed =
			bBlackSpawnSucceeded
			&& !ApplyValidatedMove(Move);

		const bool bBoardStatePreserved =
			bOccupiedMoveFailed
			&& GetOccupyingPieceID(WhiteCoordinate) == WhitePawnID
			&& GetOccupyingPieceID(OccupiedTargetCoordinate) == BlackPawnID
			&& RunBoardStateAudit();

		ReportStep(TEXT("Test 4: non-attack move into occupied tile fails and board state is preserved"), bBoardStatePreserved);
	}

	// ------------------------------------------------------------
	// TEST 5: malformed source fails.
	// ------------------------------------------------------------

	{
		const bool bResetSucceeded = ResetToEmptyBoard();
		ReportStep(TEXT("Test 5 setup: reset to empty board"), bResetSucceeded);

		int32 WhitePawnID = INDEX_NONE;

		const FBoardCoordinate RealCoordinate(5, 4);
		const FBoardCoordinate WrongFromCoordinate(6, 4);
		const FBoardCoordinate TargetCoordinate(5, 3);

		const bool bSpawnSucceeded =
			bResetSucceeded
			&& SpawnPawnForTest(EPlayerColor::White, RealCoordinate, WhitePawnID);

		ReportStep(TEXT("Test 5 setup: spawn white pawn"), bSpawnSucceeded);

		FChessMove Move;
		Move.MoveType = EChessMoveType::Move;
		Move.From = WrongFromCoordinate;
		Move.To = TargetCoordinate;
		Move.MovingPieceID = WhitePawnID;
		Move.TargetPieceID = INDEX_NONE;
		Move.PromotionPieceType = EPieceType::None;

		const bool bMalformedMoveFailed =
			bSpawnSucceeded
			&& !ApplyValidatedMove(Move);

		const bool bBoardStatePreserved =
			bMalformedMoveFailed
			&& GetOccupyingPieceID(RealCoordinate) == WhitePawnID
			&& GetOccupyingPieceID(TargetCoordinate) == INDEX_NONE
			&& RunBoardStateAudit();

		ReportStep(TEXT("Test 5: mismatched source coordinate fails and board state is preserved"), bBoardStatePreserved);
	}

	// Leave the board in normal standard-starting state after the smoke test,
	// so the level is useful after the test runs.
	const bool bRestoredStandardBoard =
		InitializeStandardStartingPieces()
		&& RunBoardStateAudit();

	ReportStep(TEXT("Final cleanup: restore standard starting board"), bRestoredStandardBoard);

	UE_LOG(
		LogTemp,
		Display,
		TEXT("BoardManager SmokeTest: ApplyValidatedMove smoke test complete. Result=%s"),
		bAllTestsPassed ? TEXT("PASS") : TEXT("FAIL")
	);

	return bAllTestsPassed;
#endif
}

// ************
// VISUAL BOARD
// ************

void ABoardManager::SpawnVisualBoard()
{
	if (!TileActorClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: TileActorClass not assigned."));
		return;
	}

	if (Tiles.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: Cannot spawn visual board because Tiles array is empty."));
		return;
	}

	// Destroy old visual tiles before respawning.
	for (TObjectPtr<ABoardTileActor>& TileActor : TileActors)
	{
		if (IsValid(TileActor.Get())) TileActor->Destroy();
	}

	TileActors.Empty();
	TileActors.SetNum(Tiles.Num());

	UWorld* World = GetWorld();

	if (World == nullptr) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	for (const FBoardTileData& TileData : Tiles)
	{
		// convert tile coordinate to world position
		const FVector SpawnLocation = BoardToTileActorWorld(TileData.Coordinate);
		const FRotator SpawnRotation = FRotator::ZeroRotator;

		// spawn ABoardTileActor at that position
		ABoardTileActor* SpawnedTile = World->SpawnActor<ABoardTileActor>(
			TileActorClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams
		);

		if (!IsValid(SpawnedTile))
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: Failed to spawn tile at coordinate X=%d Y=%d."),
				TileData.Coordinate.X,
				TileData.Coordinate.Y
			);

			continue;
		}

		// initialize tile actor using coordinate & dark/light
		SpawnedTile->InitializeTile(
			TileData.Coordinate,
			TileData.bIsDarkTile
		);

		// add tile actor to TileActors
		const int32 TileIndex = GetTileIndex(TileData.Coordinate);

		if (TileActors.IsValidIndex(TileIndex))
		{
			TileActors[TileIndex] = SpawnedTile;
		}
	}

	ValidateBoardState();
}

// **********************
// BOARD INTERNAL HELPERS
// **********************

int32 ABoardManager::GetTileIndex(const FBoardCoordinate& Coordinate) const
{
	if (!IsInBounds(Coordinate)) return INDEX_NONE;

	return Coordinate.Y * BoardWidth + Coordinate.X;
}

// Read-Only GetTile
const FBoardTileData* ABoardManager::GetTile(const FBoardCoordinate& Coordinate) const
{
	const int32 TileIndex = GetTileIndex(Coordinate);

	if (!Tiles.IsValidIndex(TileIndex)) return nullptr;

	return &Tiles[TileIndex];
}

// Writeable GetTile
FBoardTileData* ABoardManager::GetMutableTile(const FBoardCoordinate& Coordinate)
{
	const int32 TileIndex = GetTileIndex(Coordinate);

	if (!Tiles.IsValidIndex(TileIndex)) return nullptr;

	return &Tiles[TileIndex];
}

void ABoardManager::InternalSetOccupancy(const FBoardCoordinate& Coordinate, int32 PieceID)
{
	FBoardTileData* Tile = GetMutableTile(Coordinate);

	if (Tile == nullptr) return;

	Tile->OccupyingPieceID = PieceID;
	Tile->bIsOccupied = PieceID != INDEX_NONE;
}

// **********************
// PIECE INTERNAL HELPERS
// **********************

int32 ABoardManager::GeneratePieceID()
{
	int32 CandidateID = NextPieceID;

	while (CandidateID == INDEX_NONE || PieceStatesByID.Contains(CandidateID)) ++CandidateID;

	NextPieceID = CandidateID + 1;

	return CandidateID;
}

bool ABoardManager::SyncPieceActorToState(int32 PieceID)
{
	const FChessPieceState* PieceState = PieceStatesByID.Find(PieceID);

	if (PieceState == nullptr) return false;

	AChessPieceActor* PieceActor = GetPieceActor(PieceID);

	if (!IsValid(PieceActor)) return false;

	PieceActor->SetActorLocation(BoardToWorld(PieceState->Coordinate));

	// Using AChessPieceActor visual sync fxns,
	// board can push display state into actor here:

	PieceActor->SyncFromPieceState(*PieceState);

	return true;
}

bool ABoardManager::DestroyAndUnregisterPieceOnly(int32 PieceID)
{
	if (PieceID == INDEX_NONE) return false;

	FChessPieceState* PieceState = PieceStatesByID.Find(PieceID);

	if (PieceState == nullptr) return false;

	PieceState->bIsAlive = false;

	AChessPieceActor* PieceActor = GetPieceActor(PieceID);

	if (IsValid(PieceActor)) PieceActor->Destroy();

	PieceStatesByID.Remove(PieceID);
	PieceActorsByID.Remove(PieceID);
	PieceDefinitionsByID.Remove(PieceID);

	return true;
}

bool ABoardManager::IsValidPromotionPieceType(EPieceType PieceType)
{
	return PieceType == EPieceType::Queen
		|| PieceType == EPieceType::Rook
		|| PieceType == EPieceType::Bishop
		|| PieceType == EPieceType::Knight;
}

UChessPieceDefinition* ABoardManager::GetDefinitionForPieceType(EPieceType PieceType) const
{
	switch (PieceType)
	{
	case EPieceType::Queen:
		return QueenDefinition.Get();

	case EPieceType::King:
		return KingDefinition.Get();

	case EPieceType::Bishop:
		return BishopDefinition.Get();

	case EPieceType::Knight:
		return KnightDefinition.Get();

	case EPieceType::Rook:
		return RookDefinition.Get();

	case EPieceType::Pawn:
		return PawnDefinition.Get();

	case EPieceType::None:
	default:
		return nullptr;
	}
}

EPieceType ABoardManager::GetBackRankPieceTypeForX(int32 X) const
{
	// Black-oriented h-file-to-a-file order. Presentation mirroring is handled only by
	// BoardToTileActorWorld().

	switch (X)
	{
	case 0:
		return EPieceType::Rook;

	case 1:
		return EPieceType::Knight;

	case 2:
		return EPieceType::Bishop;

	case 3:
		return EPieceType::King; // Black default: e8

	case 4:
		return EPieceType::Queen; // Black default: d8

	case 5:
		return EPieceType::Bishop;

	case 6:
		return EPieceType::Knight;

	case 7:
		return EPieceType::Rook;

	default:
		return EPieceType::None;
	}
}

bool ABoardManager::SpawnStartingPiece(const EPieceType PieceType, const EPlayerColor PlayerColor, const FBoardCoordinate& Coordinate)
{
	UChessPieceDefinition* PieceDefinition = GetDefinitionForPieceType(PieceType);

	if (PieceDefinition == nullptr)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnStartingPiece failed. No PieceDefinition assigned for PieceType=%d."),
			static_cast<int32>(PieceType)
		);

		return false;
	}

	if (!PieceDefinition->IsValidDefinition())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnStartingPiece failed. PieceDefinition for PieceType=%d is invalid."),
			static_cast<int32>(PieceType)
		);

		return false;
	}

	if (PieceDefinition->PieceType != PieceType)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnStartingPiece failed. Requested PieceType=%d, but assigned definition has PieceType=%d."),
			static_cast<int32>(PieceType),
			static_cast<int32>(PieceDefinition->PieceType)
		);

		return false;
	}

	int32 SpawnedPieceID = INDEX_NONE;

	const bool bSpawnSucceeded = SpawnPiece(
		PieceDefinition,
		PlayerColor,
		Coordinate,
		SpawnedPieceID
	);

	if (!bSpawnSucceeded)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: SpawnStartingPiece failed. PieceType=%d PlayerColor=%d Coordinate=(%d,%d)."),
			static_cast<int32>(PieceType),
			static_cast<int32>(PlayerColor),
			Coordinate.X,
			Coordinate.Y
		);

		return false;
	}

	return true;
}

bool ABoardManager::AreStandardPieceDefinitionsReady() const
{
	const UChessPieceDefinition* RequiredDefinitions[] =
	{
		QueenDefinition.Get(),
		KingDefinition.Get(),
		RookDefinition.Get(),
		BishopDefinition.Get(),
		KnightDefinition.Get(),
		PawnDefinition.Get()
	};

	for (const UChessPieceDefinition* Definition : RequiredDefinitions)
	{
		if (Definition == nullptr) return false;

		if (!Definition->IsValidDefinition()) return false;
	}

	return QueenDefinition->PieceType == EPieceType::Queen
		&& KingDefinition->PieceType == EPieceType::King
		&& RookDefinition->PieceType == EPieceType::Rook
		&& BishopDefinition->PieceType == EPieceType::Bishop
		&& KnightDefinition->PieceType == EPieceType::Knight
		&& PawnDefinition->PieceType == EPieceType::Pawn;
}

// ******************
// VALIDATION / DEBUG
// ******************

void ABoardManager::ValidateBoardState() const
{
#if !UE_BUILD_SHIPPING
	ensureAlwaysMsgf(
		RunBoardStateAudit(),
		TEXT("BoardManager full state audit failed. See output log for details.")
	);
#endif
}

bool ABoardManager::RunBoardStateAudit() const
{
	bool bIsValid = true;

	auto ReportFailure = [&bIsValid](const FString& Message)
		{
			bIsValid = false;
			UE_LOG(LogTemp, Error, TEXT("BoardManager audit: %s"), *Message);
		};

	if (!bBoardInitialized)
	{
		if (!Tiles.IsEmpty()
			|| !TileActors.IsEmpty()
			|| !PieceStatesByID.IsEmpty()
			|| !PieceActorsByID.IsEmpty()
			|| !PieceDefinitionsByID.IsEmpty())
		{
			ReportFailure(TEXT("Board is marked uninitialized but runtime board data is not empty."));
		}

		return bIsValid;
	}

	if (BoardWidth != ChessBoardConstants::Width
		|| BoardHeight != ChessBoardConstants::Height)
	{
		ReportFailure(FString::Printf(
			TEXT("Board dimensions must remain 8x8. Current dimensions are %dx%d."),
			BoardWidth,
			BoardHeight
		));
	}

	if (Tiles.Num() != ChessBoardConstants::SquareCount)
	{
		ReportFailure(FString::Printf(
			TEXT("Tile count mismatch. Expected %d, got %d."),
			ChessBoardConstants::SquareCount,
			Tiles.Num()
		));
	}

	TSet<int32> OccupiedPieceIDs;

	for (int32 TileIndex = 0; TileIndex < Tiles.Num(); ++TileIndex)
	{
		const FBoardTileData& Tile = Tiles[TileIndex];
		const FBoardCoordinate ExpectedCoordinate(
			TileIndex % BoardWidth,
			TileIndex / BoardWidth
		);

		if (!IsInBounds(Tile.Coordinate))
		{
			ReportFailure(FString::Printf(
				TEXT("Tile index %d has an out-of-bounds coordinate (%d,%d)."),
				TileIndex,
				Tile.Coordinate.X,
				Tile.Coordinate.Y
			));
			continue;
		}

		if (Tile.Coordinate != ExpectedCoordinate)
		{
			ReportFailure(FString::Printf(
				TEXT("Tile index %d stores coordinate (%d,%d), expected (%d,%d)."),
				TileIndex,
				Tile.Coordinate.X,
				Tile.Coordinate.Y,
				ExpectedCoordinate.X,
				ExpectedCoordinate.Y
			));
		}

		const bool bHasOccupantID = Tile.OccupyingPieceID != INDEX_NONE;

		if (Tile.bIsOccupied != bHasOccupantID)
		{
			ReportFailure(FString::Printf(
				TEXT("Tile (%d,%d) has inconsistent occupancy flags for PieceID=%d."),
				Tile.Coordinate.X,
				Tile.Coordinate.Y,
				Tile.OccupyingPieceID
			));
		}

		if (!bHasOccupantID)
		{
			continue;
		}

		if (OccupiedPieceIDs.Contains(Tile.OccupyingPieceID))
		{
			ReportFailure(FString::Printf(
				TEXT("PieceID=%d appears on more than one tile."),
				Tile.OccupyingPieceID
			));
		}
		else
		{
			OccupiedPieceIDs.Add(Tile.OccupyingPieceID);
		}

		const FChessPieceState* PieceState = PieceStatesByID.Find(Tile.OccupyingPieceID);

		if (PieceState == nullptr)
		{
			ReportFailure(FString::Printf(
				TEXT("Tile (%d,%d) references PieceID=%d, but no piece state exists."),
				Tile.Coordinate.X,
				Tile.Coordinate.Y,
				Tile.OccupyingPieceID
			));
			continue;
		}

		if (!PieceState->bIsAlive || PieceState->Coordinate != Tile.Coordinate)
		{
			ReportFailure(FString::Printf(
				TEXT("Tile (%d,%d) and PieceID=%d state disagree."),
				Tile.Coordinate.X,
				Tile.Coordinate.Y,
				Tile.OccupyingPieceID
			));
		}
	}

	for (const TPair<int32, FChessPieceState>& StatePair : PieceStatesByID)
	{
		const int32 RegisteredPieceID = StatePair.Key;
		const FChessPieceState& PieceState = StatePair.Value;

		if (RegisteredPieceID == INDEX_NONE || PieceState.PieceID != RegisteredPieceID)
		{
			ReportFailure(FString::Printf(
				TEXT("Piece-state registry key %d does not match stored PieceID=%d."),
				RegisteredPieceID,
				PieceState.PieceID
			));
		}

		if (!PieceState.bIsAlive)
		{
			ReportFailure(FString::Printf(
				TEXT("PieceID=%d remains registered but is marked dead."),
				RegisteredPieceID
			));
		}

		if (!IsInBounds(PieceState.Coordinate))
		{
			ReportFailure(FString::Printf(
				TEXT("PieceID=%d has out-of-bounds coordinate (%d,%d)."),
				RegisteredPieceID,
				PieceState.Coordinate.X,
				PieceState.Coordinate.Y
			));
		}
		else
		{
			const FBoardTileData* Tile = GetTile(PieceState.Coordinate);

			if (Tile == nullptr
				|| !Tile->bIsOccupied
				|| Tile->OccupyingPieceID != RegisteredPieceID)
			{
				ReportFailure(FString::Printf(
					TEXT("PieceID=%d does not own its recorded tile (%d,%d)."),
					RegisteredPieceID,
					PieceState.Coordinate.X,
					PieceState.Coordinate.Y
				));
			}
		}

		const TObjectPtr<AChessPieceActor>* ActorEntry = PieceActorsByID.Find(RegisteredPieceID);

		if (ActorEntry == nullptr || !IsValid(ActorEntry->Get()))
		{
			ReportFailure(FString::Printf(
				TEXT("PieceID=%d has no valid piece actor."),
				RegisteredPieceID
			));
		}
		else if (ActorEntry->Get()->PieceID != RegisteredPieceID)
		{
			ReportFailure(FString::Printf(
				TEXT("PieceID=%d actor stores mismatched PieceID=%d."),
				RegisteredPieceID,
				ActorEntry->Get()->PieceID
			));
		}

		const TObjectPtr<UChessPieceDefinition>* DefinitionEntry = PieceDefinitionsByID.Find(RegisteredPieceID);

		if (DefinitionEntry == nullptr || DefinitionEntry->Get() == nullptr)
		{
			ReportFailure(FString::Printf(
				TEXT("PieceID=%d has no piece definition."),
				RegisteredPieceID
			));
		}
		else if (!DefinitionEntry->Get()->IsValidDefinition()
			|| DefinitionEntry->Get()->PieceType != PieceState.PieceType)
		{
			ReportFailure(FString::Printf(
				TEXT("PieceID=%d definition type does not match its runtime state."),
				RegisteredPieceID
			));
		}
	}

	for (const TPair<int32, TObjectPtr<AChessPieceActor>>& ActorPair : PieceActorsByID)
	{
		if (!PieceStatesByID.Contains(ActorPair.Key) || !IsValid(ActorPair.Value.Get()))
		{
			ReportFailure(FString::Printf(
				TEXT("Piece-actor registry contains an orphaned or invalid PieceID=%d."),
				ActorPair.Key
			));
		}
	}

	for (const TPair<int32, TObjectPtr<UChessPieceDefinition>>& DefinitionPair : PieceDefinitionsByID)
	{
		if (!PieceStatesByID.Contains(DefinitionPair.Key) || DefinitionPair.Value == nullptr)
		{
			ReportFailure(FString::Printf(
				TEXT("Piece-definition registry contains an orphaned or invalid PieceID=%d."),
				DefinitionPair.Key
			));
		}
	}

	if (PieceStatesByID.Num() != OccupiedPieceIDs.Num()
		|| PieceActorsByID.Num() != PieceStatesByID.Num()
		|| PieceDefinitionsByID.Num() != PieceStatesByID.Num())
	{
		ReportFailure(FString::Printf(
			TEXT("Registry counts disagree. Occupied=%d States=%d Actors=%d Definitions=%d."),
			OccupiedPieceIDs.Num(),
			PieceStatesByID.Num(),
			PieceActorsByID.Num(),
			PieceDefinitionsByID.Num()
		));
	}

	if (!TileActors.IsEmpty() && TileActors.Num() != Tiles.Num())
	{
		ReportFailure(FString::Printf(
			TEXT("Tile actor count mismatch. Tiles=%d TileActors=%d."),
			Tiles.Num(),
			TileActors.Num()
		));
	}

	if (TileActors.Num() == Tiles.Num())
	{
		for (int32 TileIndex = 0; TileIndex < TileActors.Num(); ++TileIndex)
		{
			const ABoardTileActor* TileActor = TileActors[TileIndex].Get();

			if (!IsValid(TileActor))
			{
				ReportFailure(FString::Printf(
					TEXT("Tile actor index %d is invalid."),
					TileIndex
				));
				continue;
			}

			if (TileActor->GetBoardCoordinate() != Tiles[TileIndex].Coordinate)
			{
				ReportFailure(FString::Printf(
					TEXT("Tile actor index %d stores the wrong logical coordinate."),
					TileIndex
				));
			}
		}
	}

	return bIsValid;
}



bool ABoardManager::CommitResolvedPosition(const FChessPosition& Position)
{
	if (GetNetMode() == NM_Client || !bBoardInitialized || !Position.HasValidOccupancySize())
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitResolvedPosition failed. Board or position unavailable."));
		return false;
	}

	// Validate everything before mutating: every surviving piece must already
	// exist, appear once, and match the incoming occupancy.
	TSet<int32> IncomingIDs;

	for (const FChessPieceState& State : Position.Pieces)
	{
		if (!State.bIsAlive
			|| State.PieceID == INDEX_NONE
			|| !State.Coordinate.IsValidBoardCoordinate()
			|| IncomingIDs.Contains(State.PieceID)
			|| !PieceStatesByID.Contains(State.PieceID)
			|| Position.GetPieceIDAt(State.Coordinate) != State.PieceID
			|| GetDefinitionForPieceType(State.PieceType) == nullptr)
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("BoardManager: CommitResolvedPosition rejected. PieceID=%d is invalid or unknown."),
				State.PieceID
			);
			return false;
		}

		IncomingIDs.Add(State.PieceID);
	}

	for (int32 SquareIndex = 0; SquareIndex < Position.OccupancyBySquare.Num(); ++SquareIndex)
	{
		const int32 OccupantID = Position.OccupancyBySquare[SquareIndex];

		if (OccupantID != INDEX_NONE && !IncomingIDs.Contains(OccupantID))
		{
			UE_LOG(LogTemp, Warning, TEXT("BoardManager: CommitResolvedPosition rejected. Occupancy names a missing piece."));
			return false;
		}
	}

	// Remove defeated pieces.
	TArray<int32> ExistingIDs;
	PieceStatesByID.GetKeys(ExistingIDs);

	for (const int32 PieceID : ExistingIDs)
	{
		if (!IncomingIDs.Contains(PieceID))
		{
			DestroyAndUnregisterPieceOnly(PieceID);
		}
	}

	for (FBoardTileData& Tile : Tiles)
	{
		Tile.OccupyingPieceID = INDEX_NONE;
		Tile.bIsOccupied = false;
	}

	// Update survivors, applying definition stats to promoted pieces.
	for (const FChessPieceState& Incoming : Position.Pieces)
	{
		FChessPieceState& Current = PieceStatesByID.FindChecked(Incoming.PieceID);
		const bool bTypeChanged = Current.PieceType != Incoming.PieceType;

		Current = Incoming;

		if (bTypeChanged)
		{
			UChessPieceDefinition* NewDefinition = GetDefinitionForPieceType(Incoming.PieceType);

			Current.CurrentHealth = NewDefinition->GetClampedStartingHealth();
			Current.BaseAttackDamage = NewDefinition->AttackDamage;
			Current.ExplosionDamage = NewDefinition->ExplosionDamage;

			PieceDefinitionsByID.Add(Incoming.PieceID, NewDefinition);

			if (AChessPieceActor* Actor = GetPieceActor(Incoming.PieceID))
			{
				Actor->InitializePieceActor(Incoming.PieceID, NewDefinition, DefaultPieceVisualsDefinition, Current);
			}
		}

		InternalSetOccupancy(Current.Coordinate, Current.PieceID);
	}

	for (const FChessPieceState& Incoming : Position.Pieces)
	{
		SyncPieceActorToState(Incoming.PieceID);
	}

	ValidateBoardState();

	return RunBoardStateAudit();
}

bool ABoardManager::ApplyNetworkPosition(const FChessPosition& Position)
{
 if (GetNetMode() != NM_Client || !HasActorBegunPlay() || !bBoardInitialized) return false;
 if (!Position.HasValidOccupancySize() || !PieceActorClass || !DefaultPieceVisualsDefinition) return false;
 TSet<int32> IncomingIDs;
 for (const FChessPieceState& State : Position.Pieces)
 {
  if (!State.bIsAlive || !State.Coordinate.IsValidBoardCoordinate() ||
   State.PieceID == INDEX_NONE || IncomingIDs.Contains(State.PieceID) ||
   Position.GetPieceIDAt(State.Coordinate) != State.PieceID || !GetDefinitionForPieceType(State.PieceType)) return false;
  IncomingIDs.Add(State.PieceID);
 }
 TArray<int32> ExistingIDs;
 PieceActorsByID.GetKeys(ExistingIDs);
 for (int32 ID : ExistingIDs)
 {
  if (!IncomingIDs.Contains(ID))
  {
   if (AChessPieceActor* Actor = GetPieceActor(ID)) Actor->Destroy();
   PieceActorsByID.Remove(ID);
  }
 }
 PieceStatesByID.Reset();
 PieceDefinitionsByID.Reset();
 for (FBoardTileData& Tile : Tiles)
 {
  Tile.OccupyingPieceID = INDEX_NONE;
  Tile.bIsOccupied = false;
 }
 for (const FChessPieceState& State : Position.Pieces)
 {
  UChessPieceDefinition* Definition = GetDefinitionForPieceType(State.PieceType);
  PieceStatesByID.Add(State.PieceID, State);
  PieceDefinitionsByID.Add(State.PieceID, Definition);
  InternalSetOccupancy(State.Coordinate, State.PieceID);
  AChessPieceActor* Actor = GetPieceActor(State.PieceID);
  if (!IsValid(Actor))
  {
   FActorSpawnParameters Params;
   Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
   Actor = GetWorld()->SpawnActor<AChessPieceActor>(PieceActorClass, BoardToWorld(State.Coordinate), FRotator::ZeroRotator, Params);
   if (!Actor) return false;
   Actor->SetReplicates(false);
   PieceActorsByID.Add(State.PieceID, Actor);
   Actor->InitializePieceActor(State.PieceID, Definition, DefaultPieceVisualsDefinition, State);
  }
  else if (Actor->PieceDefinition != Definition)
  {
   // Promotion keeps the piece ID but changes its definition and visuals.
   Actor->InitializePieceActor(State.PieceID, Definition, DefaultPieceVisualsDefinition, State);
  }
  SyncPieceActorToState(State.PieceID);
 }
 return RunBoardStateAudit();
}
