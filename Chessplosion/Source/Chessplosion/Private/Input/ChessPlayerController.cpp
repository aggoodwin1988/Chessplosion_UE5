// Fill out your copyright notice in the Description page of Project Settings.


#include "Input/ChessPlayerController.h"
#include "Board/BoardTileActor.h"
#include "Gameplay/ChessGameMode.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

// ***********************
// CONSTRUCTOR / LIFECYCLE
// ***********************

AChessPlayerController::AChessPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	DefaultMouseCursor = EMouseCursor::Default;

	AssignedPlayerColor = EPlayerColor::None;
}

void AChessPlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	SetInputMode(InputMode);

	UE_LOG(LogTemp, Display, TEXT("ChessPlayerController: BeginPlay complete. Mouse cursor enabled."));
}

EPlayerColor AChessPlayerController::GetAssignedPlayerColor() const
{
	return AssignedPlayerColor;
}

bool AChessPlayerController::SetAssignedPlayerColor(EPlayerColor NewPlayerColor)
{
	if (NewPlayerColor != EPlayerColor::White && NewPlayerColor != EPlayerColor::Black)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessPlayerController: Rejected invalid assigned player color=%d."),
			static_cast<int32>(NewPlayerColor)
		);

		return false;
	}

	AssignedPlayerColor = NewPlayerColor;
	return true;
}

bool AChessPlayerController::RequestResignation()
{
	if (AssignedPlayerColor != EPlayerColor::White && AssignedPlayerColor != EPlayerColor::Black)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessPlayerController: RequestResignation failed. No valid player color assigned.")
		);

		return false;
	}

	AChessGameMode* ChessGameMode = GetChessGameMode();

	if (!IsValid(ChessGameMode))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessPlayerController: RequestResignation failed. ChessGameMode unavailable.")
		);

		return false;
	}

	return ChessGameMode->Resign(AssignedPlayerColor);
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

	AChessGameMode* ChessGameMode = GetChessGameMode();

	if (!IsValid(ChessGameMode))
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessPlayerController: Could not route click. ChessGameMode unavailable."));
		return;
	}

	const bool bInteractionAccepted = ChessGameMode->RequestTileInteraction(ClickedCoordinate);

	if (bLogClickDebug)
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessPlayerController: Clicked coordinate X=%d Y=%d. Accepted=%s."),
			ClickedCoordinate.X,
			ClickedCoordinate.Y,
			bInteractionAccepted ? TEXT("true") : TEXT("false")
		);
	}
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
