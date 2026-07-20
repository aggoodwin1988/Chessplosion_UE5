// Display and animate a piece actor based on authoritative state pushed from ABoardManager.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ChessTypes.h"
#include "Data/ChessPieceDefinition.h"
#include "Data/ChessPieceVisualsDefinition.h"
#include "ChessPieceActor.generated.h"

class UPaperFlipbookComponent;

UCLASS()
class CHESSPLOSION_API AChessPieceActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AChessPieceActor();

	// ***************
	// CORE REFERENCES
	// ***************

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece")
	int32 PieceID = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece")
	TObjectPtr<UChessPieceDefinition> PieceDefinition = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece")
	TObjectPtr<UChessPieceVisualsDefinition> PieceVisualsDefinition = nullptr;

	// *****************
	// VISUAL COMPONENTS
	// *****************

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece|Components")
	TObjectPtr<UPaperFlipbookComponent> FlipbookComponent = nullptr;

	// *********************
	// DISPLAY STATE MIRRORS
	// *********************
	// 
	// ABoardManager updates these thru sync fxns

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece|Display")
	EPlayerColor DisplayPlayerColor = EPlayerColor::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece|Display")
	FBoardCoordinate DisplayCoordinate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece|Display")
	int32 DisplayCurrentHealth = 0;


	// FUNCTIONS FOR RECEIVING STATE DATA FROM AUTHORITIES

	void InitializePieceActor(
		int32 InPieceID,
		UChessPieceDefinition* InPIeceDefinition,
		UChessPieceVisualsDefinition* InPieceVisualsDefinition,
		const FChessPieceState& InitialState
	);

	void SyncFromPieceState(const FChessPieceState& PieceState);

	void PlayIdleVisual();
	void PlayMoveVisual();
	void PlayAttackVisual();
	void PlayDeathVisual();

	void SetSelectedVisual(bool bIsSelected);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
