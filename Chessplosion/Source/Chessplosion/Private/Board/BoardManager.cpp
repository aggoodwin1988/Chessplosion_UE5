
#include "Board/BoardManager.h"
#include "Board/BoardTileActor.h"
#include "ChessPieceActor.h"
#include "Data/ChessPieceDefinition.h"
#include "Data/ChessPieceVisualsDefinition.h"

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

	if (bSpawnStandardPiecesOnBeginPlay) InitializeStandardStartingPieces();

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

	if (BoardWidth != 8 || BoardHeight != 8)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: InitializeStandardStartingPieces failed. Standard board requires 8x8. This board is %dx%d."),
			BoardWidth,
			BoardHeight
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
	// Black back rank: Y = 7
	// Black pawns: Y = 6
	// White panws: Y = 1
	// White back rank: Y = 0

	for (int32 X = 0; X < BoardWidth; ++X)
	{
		const EPieceType BackRankPieceType = GetBackRankPieceTypeForX(X);

		bAllPiecesSpawned &= SpawnStartingPiece(
			BackRankPieceType,
			EPlayerColor::Black,
			FBoardCoordinate(X, 7)
		);

		bAllPiecesSpawned &= SpawnStartingPiece(
			EPieceType::Pawn,
			EPlayerColor::Black,
			FBoardCoordinate(X, 6)
		);

		bAllPiecesSpawned &= SpawnStartingPiece(
			EPieceType::Pawn,
			EPlayerColor::White,
			FBoardCoordinate(X, 1)
		);

		bAllPiecesSpawned &= SpawnStartingPiece(
			BackRankPieceType,
			EPlayerColor::White,
			FBoardCoordinate(X, 0)
		);
	}

	ValidateBoardState();

	if (!bAllPiecesSpawned)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("BoardManager: InitializeStandardStartingPieces completed with <0 failed piece spawns.")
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
	return Coordinate.X >= 0
		&& Coordinate.X < BoardWidth
		&& Coordinate.Y >= 0
		&& Coordinate.Y < BoardHeight;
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
	// Raw visual tile actor placement.
	// Preserves board layout that is already working.

	return GetActorLocation() + FVector(
		Coordinate.X * TileSize,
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

<<<<<<< Updated upstream
=======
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

		const bool bPieceStateIsValid =
			RegisteredPieceID != INDEX_NONE
			&& PieceState.PieceID == RegisteredPieceID
			&& PieceState.PieceType != EPieceType::None
			&& PieceState.PlayerColor != EPlayerColor::None
			&& PieceState.Coordinate.IsValidBoardCoordinate()
			&& PieceState.CurrentHealth > 0
			&& PieceState.bIsAlive;

		// Fails if piece state is invalid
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

		// False if board coordinate is invalid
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

		// False if tile is occupied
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

		// False if Tile & Piece mismatch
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

>>>>>>> Stashed changes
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

	if (PieceState == nullptr) return false;

	const FBoardCoordinate Coordinate = PieceState->Coordinate;

	FBoardTileData* Tile = GetMutableTile(Coordinate);

	if (Tile != nullptr && Tile->OccupyingPieceID == PieceID)
	{
		InternalSetOccupancy(Coordinate, INDEX_NONE);
	}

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

// Move only to empty tile <--- Recheck for layer RuleSystem attack/move validation
bool ABoardManager::MovePiece(const FBoardCoordinate& From, const FBoardCoordinate& To)
{
	const int32 MovingPieceID = GetOccupyingPieceID(From);

	if (MovingPieceID == INDEX_NONE) return false;

	return MovePieceByID(MovingPieceID, To);
}

<<<<<<< Updated upstream
=======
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
			UE_LOG(LogTemp, Warning, 
				TEXT("BoardManager: CommitStandardChessMove failed. Attack target does not match the target tile."));
			return false;
		}

		CapturedPieceState = PieceStatesByID.Find(Move.TargetPieceID);

		if (CapturedPieceState == nullptr
			|| !CapturedPieceState->bIsAlive
			|| CapturedPieceState->Coordinate != Move.To
			|| CapturedPieceState->PlayerColor == MovingPieceState->PlayerColor
			|| CapturedPieceState->PieceType == EPieceType::King)
		{
			UE_LOG(LogTemp, Warning, 
				TEXT("BoardManager: CommitStandardChessMove failed. Attack target state is invalid."));
			return false;
		}
	}
	else if (TargetTile->bIsOccupied || Move.TargetPieceID != INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, 
			TEXT("BoardManager: CommitStandardChessMove failed. Move destination is not empty."));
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

>>>>>>> Stashed changes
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
	// Standard chess back rank from White's queen-side to king-side:
	// Rook, Knight, Bishop, Queen, King, Bishop, Knight, Rook
	//
	// Observed board convention placed (0,0) at bottom-right.
	// If bXZeroIsWhiteKingside is true, X=0 is treated as White's king-side rook.
	// That means the King & Queen are horizontally mirrored.

	if (bXZeroIsWhiteKingside)
	{
		switch (X)
		{
		case 0:
			return EPieceType::Rook;

		case 1:
			return EPieceType::Knight;

		case 2:
			return EPieceType::Bishop;

		case 3:
			return EPieceType::King;

		case 4:
			return EPieceType::Queen;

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

	// Normal X=0 queen-side convention.
	switch (X)
	{
	case 0:
		return EPieceType::Rook;

	case 1:
		return EPieceType::Knight;

	case 2:
		return EPieceType::Bishop;

	case 3:
		return EPieceType::Queen;

	case 4:
		return EPieceType::King;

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
	ensureMsgf(
		Tiles.Num() == BoardWidth * BoardHeight,
		TEXT("BoardManager tile count mismatch. Expected %d, got %d."),
		BoardWidth * BoardHeight,
		Tiles.Num()
	);

	TSet<int32> OccupiedPieceIDs;

	for (const FBoardTileData& Tile : Tiles)
	{
		if (!Tile.bIsOccupied)
		{
			ensureMsgf(
				Tile.OccupyingPieceID == INDEX_NONE,
				TEXT("BoardManager invalid tile state. Tile marked unoccupied but has PieceID=%d."),
				Tile.OccupyingPieceID
			);

			continue;
		}

		ensureMsgf(
			Tile.OccupyingPieceID != INDEX_NONE,
			TEXT("BoardManager invalid tile state. Tile marked occupied but PieceID is INDEX_NONE.")
		);

		ensureMsgf(
			!OccupiedPieceIDs.Contains(Tile.OccupyingPieceID),
			TEXT("BoardManager invalid state. PieceID=%d appears on more than one tile."),
			Tile.OccupyingPieceID
		);

		OccupiedPieceIDs.Add(Tile.OccupyingPieceID);

		ensureMsgf(
			PieceStatesByID.Contains(Tile.OccupyingPieceID),
			TEXT("BoardManager invalid state. Tile references PieceID=%d, but no runtime piece state exists."),
			Tile.OccupyingPieceID
		);
	}
}
