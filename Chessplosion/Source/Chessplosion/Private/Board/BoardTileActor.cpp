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

	PersistentHighlightType = EBoardHighlightType::None;
	HoverHighlightType = EBoardHighlightType::None;

	RefreshHighlightVisual();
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

void ABoardTileActor::SetPersistentHighlight(EBoardHighlightType NewHighlightType)
{
	if (PersistentHighlightType == NewHighlightType) return;

	PersistentHighlightType = NewHighlightType;
	RefreshHighlightVisual();
}

void ABoardTileActor::SetHoverHighlight(EBoardHighlightType NewHighlightType)
{
	if (HoverHighlightType == NewHighlightType) return;

	HoverHighlightType = NewHighlightType;
	RefreshHighlightVisual();
}

void ABoardTileActor::ClearPersistentHighlight()
{
	SetPersistentHighlight(EBoardHighlightType::None);
}

void ABoardTileActor::ClearHoverHighlight()
{
	SetHoverHighlight(EBoardHighlightType::None);
}

void ABoardTileActor::ClearAllHighlights()
{
	PersistentHighlightType = EBoardHighlightType::None;
	HoverHighlightType = EBoardHighlightType::None;

	RefreshHighlightVisual();
}

// Compatability wrappers for original tile interface

void ABoardTileActor::SetSelectedHighlight()
{
	SetPersistentHighlight(EBoardHighlightType::SelectedFriendly);
}

void ABoardTileActor::SetLegalHighlight()
{
	SetPersistentHighlight(EBoardHighlightType::LegalMove);
}

void ABoardTileActor::SetAttackHighlight()
{
	SetPersistentHighlight(EBoardHighlightType::AttackTarget);
}

void ABoardTileActor::ClearHighlight()
{
	ClearAllHighlights();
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

void ABoardTileActor::RefreshHighlightVisual()
{
	// Hover temporarily takes visual priority. Clearing it reveals
	// the persistent selection, move, or attack highlight beneath.
	const EBoardHighlightType DisplayedHighlightType = HoverHighlightType != EBoardHighlightType::None ? HoverHighlightType : PersistentHighlightType;

	ApplyHighlightVisual(DisplayedHighlightType);
}

void ABoardTileActor::ApplyHighlightVisual(EBoardHighlightType HighlightType)
{
	if (!SpriteComponent) return;

	switch (HighlightType)
	{
	case EBoardHighlightType::TileHover:
		SpriteComponent->SetSpriteColor(TileHoverColor);
		break;

	case EBoardHighlightType::FriendlyHover:
		SpriteComponent->SetSpriteColor(FriendlyHoverColor);
		break;

	case EBoardHighlightType::OpponentHover:
		SpriteComponent->SetSpriteColor(OpponentHoverColor);
		break;

	case EBoardHighlightType::SelectedFriendly:
		SpriteComponent->SetSpriteColor(SelectedHighlightColor);
		break;

	case EBoardHighlightType::SelectedOpponent:
		SpriteComponent->SetSpriteColor(OpponentSelectedHighlightColor);
		break;

	case EBoardHighlightType::LegalMove:
		SpriteComponent->SetSpriteColor(LegalHighlightColor);
		break;

	case EBoardHighlightType::AttackTarget:
		SpriteComponent->SetSpriteColor(AttackHighlightColor);
		break;

	case EBoardHighlightType::ThreatenedFriendly:
		SpriteComponent->SetSpriteColor(ThreatenedFriendlyHighlightColor);
		break;

	case EBoardHighlightType::RicochetLanding:
		SpriteComponent->SetSpriteColor(RicochetLandingHighlightColor);
		break;

	case EBoardHighlightType::None:
	default:
		ApplyNormalVisual();
		break;
	}
}
