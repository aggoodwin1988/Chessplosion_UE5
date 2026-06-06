
#include "Board/BoardManager.h"
#include "Board/BoardTileActor.h"
#include "ChessPieceActor.h"
#include "Data/ChessPieceDefinition.h"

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

FVector ABoardManager::BoardToWorld(const FBoardCoordinate& Coordinate) const
{
	// Current convention:
	// BoardManager world location is bottom-left / origin tile.
	//
	// If we later want BoardManager actor to represent the CENTER
	// of the board, we replace this with centered coordinate maths.

	return GetActorLocation() + FVector(
		Coordinate.X * TileSize,
		0.0f,
		Coordinate.Y * TileSize
	);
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

	if (PlayerColor == EPlayerColor::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("BoardManager: SpawnPiece failed. PlayerColor is None."));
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
	SpawnedPieceActor->InitializePieceActor(NewPieceID, PieceDefinition, NewPieceState);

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
	for (ABoardTileActor* TileActor : TileActors)
	{
		if (IsValid(TileActor)) TileActor->Destroy();
	}

	TileActors.Empty();
	TileActors.Reserve(Tiles.Num());

	UWorld* World = GetWorld();

	if (World == nullptr) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	for (const FBoardTileData& TileData : Tiles)
	{
		// convert tile coordinate to world position
		const FVector SpawnLocation = BoardToWorld(TileData.Coordinate);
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
		TileActors.Add(SpawnedTile);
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
