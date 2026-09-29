// Fill out your copyright notice in the Description page of Project Settings.


#include "Input/ChessPlayerController.h"
#include "Board/BoardTileActor.h"
#include "Gameplay/ChessGameMode.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Board/BoardManager.h"
#include "Net/UnrealNetwork.h"

// ***********************
// CONSTRUCTOR / LIFECYCLE
// ***********************

AChessPlayerController::AChessPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	DefaultMouseCursor = EMouseCursor::Default;
}

void AChessPlayerController::BeginPlay()
{
	Super::BeginPlay();
 if (!IsLocalController()) return;

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	SetInputMode(InputMode);

	UE_LOG(LogTemp, Display, TEXT("ChessPlayerController: BeginPlay complete. Mouse cursor enabled."));
}

void AChessPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("ChessPlayerController: SetupInputComponent failed. InputComponent is null."));
		return;
	}

	InputComponent->BindKey(
		EKeys::LeftMouseButton,
		IE_Pressed,
		this,
		&AChessPlayerController::HandlePrimaryClick
	);
}

// **************
// INPUT HANDLERS
// **************

void AChessPlayerController::HandlePrimaryClick()
{
	FBoardCoordinate ClickedCoordinate;

	if (!TryGetClickedBoardCoordinate(ClickedCoordinate))
	{
		if (bLogClickDebug)
		{
			UE_LOG(LogTemp, Display, TEXT("ChessPlayerController: Click did not resolve to a board coordinate."));
		}

		return;
	}

 ABoardManager* Board = Cast<ABoardManager>(UGameplayStatics::GetActorOfClass(this, ABoardManager::StaticClass()));
 if (Board) ServerRequestTileInteraction(ClickedCoordinate, Board->NetworkRevision);
}

void AChessPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AChessPlayerController, AssignedColor);
}

void AChessPlayerController::ServerRequestTileInteraction_Implementation(FBoardCoordinate Coordinate, int32 ExpectedRevision)
{
 if (AChessGameMode* Mode = GetChessGameMode())
  Mode->RequestPlayerInteraction(this, Coordinate, ExpectedRevision);
}

bool AChessPlayerController::TryGetClickedBoardCoordinate(FBoardCoordinate& OutCoordinate) const
{
	OutCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	FHitResult HitResult;

	const bool bHit = GetHitResultUnderCursor(
		BoardClickTraceChannel,
		false,
		HitResult
	);

	if (!bHit)
	{
		if (bLogClickDebug)
		{
			UE_LOG(LogTemp, Display, TEXT("ChessPlayerController: Cursor trace found no hit."));
		}

		return false;
	}

	AActor* HitActor = HitResult.GetActor();

	if (!IsValid(HitActor))
	{
		if (bLogClickDebug)
		{
			UE_LOG(LogTemp, Display, TEXT("ChessPlayerController: Cursor trace hit no valid actor."));
		}

		return false;
	}

	if (bLogClickDebug)
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessPlayerController: Cursor trace hit actor: %s."),
			*HitActor->GetName()
		);
	}

	return TryGetBoardCoordinateFromHitActor(HitActor, OutCoordinate);
}

bool AChessPlayerController::TryGetBoardCoordinateFromHitActor(AActor* HitActor, FBoardCoordinate& OutCoordinate) const
{
	OutCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	if (!IsValid(HitActor)) return false;

	const ABoardTileActor* HitTileActor = Cast<ABoardTileActor>(HitActor);

	if (HitTileActor == nullptr)
	{
		if (bLogClickDebug)
		{
			UE_LOG(
				LogTemp,
				Display,
				TEXT("ChessPlayerController: Hit actor is not a board tile. Actor=%s Class=%s."),
				*HitActor->GetName(),
				*HitActor->GetClass()->GetName()
				);
		}

		return false;
	}

	OutCoordinate = HitTileActor->GetBoardCoordinate();

	if (!OutCoordinate.IsValidBoardCoordinate())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessPlayerController: Hit board tile has invalid coordinate X=%d Y=%d."),
			OutCoordinate.X,
			OutCoordinate.Y
		);

		return false;
	}

	return true;
}

AChessGameMode* AChessPlayerController::GetChessGameMode() const
{
	return Cast<AChessGameMode>(UGameplayStatics::GetGameMode(this));
}
