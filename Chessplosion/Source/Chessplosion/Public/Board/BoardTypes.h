#pragma once

#include "CoreMinimal.h"
#include "Core/ChessTypes.h"
#include "BoardTypes.generated.h"

USTRUCT(BlueprintType)
struct FBoardTileData
{
	GENERATED_BODY()

	// Board properties
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	FBoardCoordinate Coordinate;

	// Space for ID of occupying piece
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 OccupyingPieceID = INDEX_NONE;

	// Check to see if tile is occupied
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	bool bIsOccupied = false;

	// Color of the tile
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	bool bIsDarkTile = false;

};