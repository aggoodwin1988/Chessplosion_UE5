#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Board/BoardTypes.h"
#include "BoardManager.generated.h"

class ABoardTileActor;

UCLASS()
class CHESSPLOSION_API ABoardManager : public AActor
{
	GENERATED_BODY()

public:
	ABoardManager();

	// BOARD

	UFUNCTION(BlueprintCallable, Category = "Board")
	void InitializeBoard();

	UFUNCTION(BlueprintPure, Category = "Board")
	bool IsInBounds(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintPure, Category = "Board")
	bool GetTileData(const FBoardCoordinate& Coordinate, FBoardTileData& OutTileData) const;

	UFUNCTION(BlueprintPure, Category = "Board")
	bool IsTileOccupied(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintPure, Category = "Board")
	int32 GetOccupyingPieceId(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintCallable, Category = "Board")
	bool PlacePiece(int32 PieceID, const FBoardCoordinate& Coordinate);

	UFUNCTION(BlueprintCallable, Category = "Board")
	bool MovePiece(const FBoardCoordinate& From, const FBoardCoordinate& To);

	UFUNCTION(BlueprintCallable, Category = "Board")
	bool RemovePiece(const FBoardCoordinate& Coordinate);

	// BOARD | VISUALS

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	TSubclassOf<ABoardTileActor> TileActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board|Visuals")
	float TileSize = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board|Visuals")
	TArray<TObjectPtr<ABoardTileActor>> TileActors;

	UFUNCTION(BlueprintCallable, Category = "Board|Visuals")
	void SpawnVisualBoard();

	UFUNCTION(BlueprintPure, Category = "Board|Coordinates")
	FVector BoardToWorld(const FBoardCoordinate& Coordinate) const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board")
	int32 BoardWidth = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Board")
	int32 BoardHeight = 8;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board")
	TArray<FBoardTileData> Tiles;

	int32 GetTileIndex(const FBoardCoordinate& Coordinate) const;

	const FBoardTileData* GetTile(const FBoardCoordinate& Coordinate) const;

	FBoardTileData* GetMutableTile(const FBoardCoordinate& Coordinate);

	void ClearBoard();

	void ValidateBoardState() const;

private:
	void InternalSetOccupancy(const FBoardCoordinate& Coordinate, int32 PieceID);

	bool bBoardInitialized = false;
};