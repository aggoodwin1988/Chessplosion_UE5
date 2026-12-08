// ABoardTileActor represents one visible tile on the board and displays its visual state based on data assigned by ABoardManager.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Board/BoardTypes.h"
#include "Core/ChessTypes.h"
#include "PaperSpriteComponent.h"
#include "BoardTileActor.generated.h"

// Class Dependencies
class USceneComponent;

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

	UFUNCTION(BlueprintPure, Category = "Tile|Placement")
	FVector GetPieceAnchorWorldLocation() const;

	UFUNCTION(BlueprintPure, Category = "Tile|Placement")
	FTransform GetPieceAnchorWorldTransform() const;

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void SetPersistentHighlight(EBoardHighlightType NewHighlightType);

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void SetHoverHighlight(EBoardHighlightType NewHighlightType);

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void ClearPersistentHighlight();

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void ClearHoverHighlight();

	UFUNCTION(BlueprintCallable, Category = "Tile|Visual")
	void ClearAllHighlights();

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tile|Placement")
	FName PieceAnchorComponentTag = TEXT("PieceAnchor");

	const USceneComponent* FindPieceAnchorComponent() const;

	// TILE COLORS / HIGHLIGHTS

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor DarkTileColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor LightTileColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor SelectedHighlightColor = FLinearColor(0.35f, 0.78f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor LegalHighlightColor = FLinearColor::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor AttackHighlightColor = FLinearColor::Red;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tile|Visual")
	EBoardHighlightType PersistentHighlightType = EBoardHighlightType::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tile|Visual")
	EBoardHighlightType HoverHighlightType = EBoardHighlightType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual|Hover")
	FLinearColor TileHoverColor =
		FLinearColor(0.72f, 0.82f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual|Hover")
	FLinearColor FriendlyHoverColor =
		FLinearColor(0.58f, 0.92f, 0.85f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual|Hover")
	FLinearColor OpponentHoverColor =
		FLinearColor(1.0f, 0.68f, 0.78f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor OpponentSelectedHighlightColor =
		FLinearColor(1.0f, 0.42f, 0.62f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor ThreatenedFriendlyHighlightColor =
		FLinearColor(1.0f, 0.62f, 0.72f, 1.0f);

	// Chess-Plosion: squares a Knight can land on after a nonlethal attack.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile|Visual")
	FLinearColor RicochetLandingHighlightColor =
		FLinearColor(1.0f, 0.78f, 0.25f, 1.0f);

	void RefreshHighlightVisual();

	void ApplyHighlightVisual(EBoardHighlightType HighlightType);

	void ApplyNormalVisual();

public:

};
