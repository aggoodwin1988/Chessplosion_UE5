// Should store only what it needs to identify itself and present visuals
// Members like PieceID & FlipbookComponent are mirrors, not athoritative

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ChessTypes.h"
#include "Data/ChessPieceDefinition.h"
#include "ChessPieceActor.generated.h"

UCLASS()
class CHESSPLOSION_API AChessPieceActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AChessPieceActor();

	// DATA MIRRORED FROM UChessPieceDefinition
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece")
	int32 PieceID = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece")
	TObjectPtr<UChessPieceDefinition> PieceDefinition = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Piece|Visual")
	TObjectPtr<UPaperFlipbook> FlipbookComponent = nullptr;

	// FUNCTIONS FOR RECEIVING STATE DATA FROM AUTHORITIES

	void InitializePieceActor(
		int32 InPieceID,
		UChessPieceDefinition* InDefinition,
		const FChessPieceState& InitialState
	);

	void SyncFromPieceState(const FChessPieceState& State);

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
