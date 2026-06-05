// Fill out your copyright notice in the Description page of Project Settings.


#include "ChessPieceActor.h"

#include "PaperFlipbookComponent.h"

// ***********************
// CONSTRUCTOR / LIFECYCLE
// ***********************

// Sets default values
AChessPieceActor::AChessPieceActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	FlipbookComponent = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("FlipbookComponent"));
	RootComponent = FlipbookComponent;

	if (FlipbookComponent)
	{
		// FOR NOW: Board tiles handle input traces,
		// preventing piece visuals from blocking tile selection
		FlipbookComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FlipbookComponent->SetGenerateOverlapEvents(false);

		FlipbookComponent->SetLooping(true);
	}

}

// Called when the game starts or when spawned
void AChessPieceActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (PieceDefinition && PieceDefinition->IdleFlipbook) PlayIdleVisual();
}

// Called every frame
void AChessPieceActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// **********
// STATE SYNC
// **********

void AChessPieceActor::InitializePieceActor(
	const int32 InPieceID,
	UChessPieceDefinition* InPieceDefinition,
	const FChessPieceState& InitialState
)
{
	if (InPieceID == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessPieceActor: InitializePieceActor failed. InPieceID was INDEX_NONE."));
		return;
	}

	if (InPieceDefinition == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessPieceActor: InitializePieceActor failed. InPieceDefinition was null."));
		return;
	}

	if (!InPieceDefinition->IsValidDefinition())
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessPieceActor: InitializePieceActor warning. InPieceDefinition is invalid."));
		return;
	}

	PieceID = InPieceID;
	PieceDefinition = InPieceDefinition;

	SyncFromPieceState(InitialState);

	PlayIdleVisual();
}

void AChessPieceActor::SyncFromPieceState(const FChessPieceState& PieceState)
{
	if (PieceID != INDEX_NONE && PieceState.PieceID != PieceID)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessPieceActor: SyncFromPieceState received mismatched PieceID. Actor PieceID=%d, State PieceID=%d."),
			PieceID,
			PieceState.PieceID
		);

		return;
	}

	DisplayPlayerColor = PieceState.PlayerColor;
	DisplayCoordinate = PieceState.Coordinate;
	DisplayCurrentHealth = PieceState.CurrentHealth;

	if (!PieceState.bIsAlive) PlayDeathVisual();
}

// ***************
// VISUAL PLAYBACK
// ***************

void AChessPieceActor::PlayIdleVisual()
{
	if (!FlipbookComponent) return;

	if (!PieceDefinition) return;

	if (PieceDefinition->IdleFlipbook)
	{
		FlipbookComponent->SetLooping(true);
		FlipbookComponent->SetFlipbook(PieceDefinition->IdleFlipbook.Get());
		FlipbookComponent->PlayFromStart();
	}
}

void AChessPieceActor::PlayMoveVisual()
{
	if (!FlipbookComponent) return;

	if (!PieceDefinition) return;

	if (PieceDefinition->MoveFlipbook)
	{
		FlipbookComponent->SetLooping(false);
		FlipbookComponent->SetFlipbook(PieceDefinition->MoveFlipbook.Get());
		FlipbookComponent->PlayFromStart();
	}
	else
	{
		PlayIdleVisual();
	}
}

void AChessPieceActor::PlayAttackVisual()
{
	if (!FlipbookComponent) return;

	if (!PieceDefinition) return;

	if (PieceDefinition->AttackFlipbook)
	{
		FlipbookComponent->SetLooping(false);
		FlipbookComponent->SetFlipbook(PieceDefinition->AttackFlipbook.Get());
		FlipbookComponent->PlayFromStart();
	}
	else
	{
		PlayIdleVisual();
	}
}

void AChessPieceActor::PlayDeathVisual()
{
	if (!FlipbookComponent) return;

	if (!PieceDefinition) return;

	if (PieceDefinition->DeathFlipbook)
	{
		FlipbookComponent->SetLooping(false);
		FlipbookComponent->SetFlipbook(PieceDefinition->DeathFlipbook.Get());
		FlipbookComponent->PlayFromStart();
	}
	else
	{
		FlipbookComponent->Stop();
	}
}

void AChessPieceActor::SetSelectedVisual(const bool bIsSelected)
{
	if (!FlipbookComponent) return;

	// PLACEHOLDER: Selection Feedback
	// Will only become visibly useful if we later add a custom depth
	// outline material/post-process setup.
	FlipbookComponent->SetRenderCustomDepth(bIsSelected);
}