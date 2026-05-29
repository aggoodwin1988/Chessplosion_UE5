// Fill out your copyright notice in the Description page of Project Settings.
#include "Board/BoardManager.h"
#include "Board/BoardTileActor.h"

// Sets default values
ABoardManager::ABoardManager()
{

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
	for (FBoardTileData& Tile : Tiles)
	{
		Tile.OccupyingPieceID = INDEX_NONE;
		Tile.bIsOccupied = false;
	}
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

int32 ABoardManager::GetOccupyingPieceId(const FBoardCoordinate& Coordinate) const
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
	return false;
}

bool ABoardManager::GetPieceStateAtCoordinate(const FBoardCoordinate& Coordinate, FChessPieceState& OutPieceState) const
{
	return false;
}

AChessPieceActor* ABoardManager::GetPieceActor(int32 PieceID) const
{
	return nullptr;
}

UChessPieceDefinition* ABoardManager::GetPieceDefinition(int32 PieceID) const
{
	return nullptr;
}

// ************************
// PIECE SPAWNING / REMOVAL
// ************************

bool ABoardManager::SpawnPiece(UChessPieceDefinition* PieceDefinition, EPlayerColor PlayerColor, const FBoardCoordinate& Coordinate, int32& OutPieceId)
{
	return false;
}

bool ABoardManager::RemovePieceByID(int32 PieceID)
{
	return false;
}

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

bool ABoardManager::RemovePiece(const FBoardCoordinate& Coordinate)
{
	// Identify the piece to be removed
	FBoardTileData* Tile = GetMutableTile(Coordinate);

	if (Tile == nullptr || !Tile->bIsOccupied) return false;

	InternalSetOccupancy(Coordinate, INDEX_NONE);

	return true;
}

// **************
// MOVE EXECUTION
// **************

bool ABoardManager::MovePieceByID(int32 PieceID, const FBoardCoordinate& TargetCoordinate)
{
	return false;
}

// Move only to empty tile <--- Recheck for layer RuleSystem attack/move validation
bool ABoardManager::MovePiece(const FBoardCoordinate& From, const FBoardCoordinate& To)
{
	// Assign pointers to the origin and destination tiles based on passed values
	FBoardTileData* FromTile = GetMutableTile(From);
	FBoardTileData* ToTile = GetMutableTile(To);

	// Movement rules/checks
	if (FromTile == nullptr || ToTile == nullptr) return false;

	if (!FromTile->bIsOccupied) return false;

	if (ToTile->bIsOccupied) return false;

	// Assign that piece's ID to the tile
	const int32 MovingPieceID = FromTile->OccupyingPieceID;

	// Set internal occupancies of tiles
	InternalSetOccupancy(From, INDEX_NONE);
	InternalSetOccupancy(To, MovingPieceID);

	return true;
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

	TileActors.Empty();
	TileActors.Reserve(Tiles.Num());

	UWorld* World = GetWorld();

	if (!World) return;

	for (const FBoardTileData& TileData : Tiles)
	{
		// convert tile coordinate to world position
		const FVector SpawnLocation = BoardToWorld(TileData.Coordinate);
		const FRotator SpawnRotation = FRotator::ZeroRotator;

		// spawn ABoardTileActor at that position
		ABoardTileActor* SpawnedTile = World->SpawnActor<ABoardTileActor>(
			TileActorClass,
			SpawnLocation,
			SpawnRotation
		);

		if (!SpawnedTile)
		{
			UE_LOG(LogTemp, Warning, TEXT("BoardManager: Failed to spawn tile at coordinate X=%d Y=%d."),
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
	return int32();
}

bool ABoardManager::RegisterPieceState(const FChessPieceState& PieceState)
{
	return false;
}

bool ABoardManager::RegisterPieceActor(int32 PieceID, AChessPieceActor* PieceActor)
{
	return false;
}

bool ABoardManager::UnregisteredPiece(int32 PieceID)
{
	return false;
}

bool ABoardManager::SyncPieceActorToState(int32 PieceID)
{
	return false;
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
}

