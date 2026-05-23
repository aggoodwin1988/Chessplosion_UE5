// ABoardTileActor represents one visible tile on the board and displays its visual state based on data assigned by ABoardManager.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Board/BoardTypes.h"
#include "Core/ChessTypes.h"
#include "PaperSpriteComponent.h"
#include "BoardTileActor.generated.h"

UCLASS()
class CHESSPLOSION_API ABoardTileActor : public AActor
{
	GENERATED_BODY()
	
public: // Members

	// Sets default values for this actor's properties
	ABoardTileActor();

	UFUNCTION(BlueprintCallable, Category = "Tile")
	void InitializeTile(const FBoardCoordinate& InCoordinate, bool bInIsDarkTile);

	UFUNCTION(BlueprintPure, Category = "Tile")
	FBoardCoordinate GetBoardCoordinate() const;

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void SetSelectedHighlight();

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void SetLegalHighlight();

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void SetAttackHighlight();

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void ClearHighlight();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tile")
	TObjectPtr<UPaperSpriteComponent> SpriteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tile")
	FBoardCoordinate BoardCoordinate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tile")
	bool bIsDarkTile = true;

	// TILE COLORS / HIGHLIGHTS
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor DarkTileColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor LightTileColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor SelectedHighlightColor = FLinearColor::Yellow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor LegalHighlightColor = FLinearColor::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor AttackHighlightColor = FLinearColor::Red;

	void ApplyNormalVisual();

public:

};
