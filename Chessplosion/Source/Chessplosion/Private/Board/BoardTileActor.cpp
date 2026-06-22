// Fill out your copyright notice in the Description page of Project Settings.


#include "Board/BoardTileActor.h"
#include "Components/SceneComponent.h"

// Sets default values
ABoardTileActor::ABoardTileActor()
{
	// Create paper SpriteComponent
	SpriteComponent = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("SpriteComponent"));

	// Set SpriteComponent as RootComponent
	SetRootComponent(SpriteComponent);

}

void ABoardTileActor::InitializeTile(const FBoardCoordinate& InCoordinate, bool bInIsDarkTile)
{
	BoardCoordinate = InCoordinate;
	bIsDarkTile = bInIsDarkTile;

	// Apply normal visual
	ApplyNormalVisual();
}

FBoardCoordinate ABoardTileActor::GetBoardCoordinate() const
{
	// Return coordinate
	return BoardCoordinate;
}

const USceneComponent* ABoardTileActor::FindPieceAnchorComponent() const
{
	TArray<USceneComponent*> SceneComponents;
	GetComponents <USceneComponent>(SceneComponents);

	for (const USceneComponent* SceneComponent : SceneComponents)
	{
		if (!IsValid(SceneComponent))
		{
			continue;
		}

		// Accept either a matching Component Tag or Component Name.
		// This makes Blueprint setup more forgiving.
		if (SceneComponent->ComponentHasTag(PieceAnchorComponentTag)
			|| SceneComponent->GetFName() == PieceAnchorComponentTag)
		{
			return SceneComponent;
		}
	}

	return nullptr;
}

FVector ABoardTileActor::GetPieceAnchorWorldLocation() const
{
	const USceneComponent* PieceAnchorComponent = FindPieceAnchorComponent();

	if (PieceAnchorComponent != nullptr) return PieceAnchorComponent->GetComponentLocation();

	// Fallback: If Blueprint anchor is missing, return the tile actor location.
	return GetActorLocation();
}

FTransform ABoardTileActor::GetPieceAnchorWorldTransform() const
{
	const USceneComponent* PieceAnchorComponent = FindPieceAnchorComponent();

	if (PieceAnchorComponent != nullptr) return PieceAnchorComponent->GetComponentTransform();

	// Fallback: If Blueprint anchor is missing, return the tile actor transform.
	return GetActorTransform();
}

void ABoardTileActor::SetSelectedHighlight()
{
	// if sprite component exists
	if (!SpriteComponent) return;

	// set sprite color to specific highlight color
	SpriteComponent->SetSpriteColor(SelectedHighlightColor);
}

void ABoardTileActor::SetLegalHighlight()
{
	if (!SpriteComponent) return;

	SpriteComponent->SetSpriteColor(LegalHighlightColor);
}

void ABoardTileActor::SetAttackHighlight()
{
	if (!SpriteComponent) return;

	SpriteComponent->SetSpriteColor(AttackHighlightColor);
}




// Called when the game starts or when spawned
void ABoardTileActor::BeginPlay()
{
	Super::BeginPlay();
}

void ABoardTileActor::ApplyNormalVisual()
{
	// Verify SpriteComponent
	if (!SpriteComponent) return;

	// Select bw colors based on parameters
	const FLinearColor TargetColor = bIsDarkTile ? DarkTileColor : LightTileColor;

	// Set sprite color
	SpriteComponent->SetSpriteColor(TargetColor);
}

void ABoardTileActor::ClearHighlight()
{
	// Restore normal visual
	ApplyNormalVisual();
}