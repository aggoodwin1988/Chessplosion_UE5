// Fill out your copyright notice in the Description page of Project Settings.


#include "Input/ChessPlayerController.h"
#include "Board/BoardTileActor.h"
#include "Gameplay/ChessGameMode.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Gameplay/ChessNetworkState.h"
#include "Board/BoardManager.h"
#include "Net/UnrealNetwork.h"
#include "Engine/Engine.h"
#include "ChessAudioManagerSubsystem.h"
#if !UE_BUILD_SHIPPING
void TickChessNetworkSmoke(AChessPlayerController* Player, float DeltaTime);
#endif

// ***********************
// CONSTRUCTOR / LIFECYCLE
// ***********************

AChessPlayerController::AChessPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	DefaultMouseCursor = EMouseCursor::Default;

	AssignedPlayerColor = EPlayerColor::None;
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

void AChessPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
 if (!IsLocalController()) return;
 if (GetNetMode() != NM_Standalone)
 {
  UpdateNetworkPresentation();
#if !UE_BUILD_SHIPPING
  TickChessNetworkSmoke(this, DeltaTime);
#endif
  return;
 }

	UpdatePersistentHighlights();
	UpdateHoveredTileHighlight();
}

EPlayerColor AChessPlayerController::GetAssignedPlayerColor() const
{
	return AssignedPlayerColor;
}

bool AChessPlayerController::SetAssignedPlayerColor(EPlayerColor NewPlayerColor)
{
 if (!HasAuthority()) return false;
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

	ClearOpponentInspection();
	ClearPersistentHighlights();

	return true;
}

bool AChessPlayerController::RequestResignation()
{
 if (GetNetMode() != NM_Standalone)
 {
  if (AssignedPlayerColor == EPlayerColor::None) return false;
  ServerResign();
  return true; // Submitted; authoritative result arrives through GameState.
 }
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

	const bool bResignationAccepted = ChessGameMode->Resign(AssignedPlayerColor);

	if (bResignationAccepted)
	{
		ClearOpponentInspection();
		ClearPersistentHighlights();
	}

	return bResignationAccepted;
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

void AChessPlayerController::UpdateHoveredTileHighlight()
{
	AChessGameMode* ChessGameMode = GetChessGameMode();

	const bool bCanDisplayHover =
		IsValid(ChessGameMode)
		&& ChessGameMode->GetCurrentMatchState() != EMatchState::Booting
		&& ChessGameMode->GetCurrentMatchState() != EMatchState::Setup
		&& ChessGameMode->GetCurrentMatchState() != EMatchState::GameOver;

	if (!bCanDisplayHover)
	{
		if (HoveredTileActor.IsValid())
		{
			HoveredTileActor->ClearHoverHighlight();
		}

		HoveredTileActor.Reset();
		return;
	}

	ABoardTileActor* NewHoveredTile = nullptr;

	TryGetBoardTileUnderCursor(NewHoveredTile, false);

	if (HoveredTileActor.Get() != NewHoveredTile)
	{
		if (HoveredTileActor.IsValid()) HoveredTileActor->ClearHoverHighlight();

		HoveredTileActor = NewHoveredTile;
	}

	if (!IsValid(NewHoveredTile)) return;

	EBoardHighlightType HighlightType = EBoardHighlightType::TileHover;

	FChessPieceState HoveredPieceState;

	const bool bHoveredOccupiedTile = ChessGameMode->TryGetPieceStateAtCoordinate(
		NewHoveredTile->GetBoardCoordinate(),
		HoveredPieceState
	);

	const bool bHasPlayerPerspective =
		AssignedPlayerColor == EPlayerColor::White
		|| AssignedPlayerColor == EPlayerColor::Black;

	if (bHoveredOccupiedTile && bHasPlayerPerspective)
	{
		HighlightType = HoveredPieceState.PlayerColor == AssignedPlayerColor
			? EBoardHighlightType::FriendlyHover : EBoardHighlightType::OpponentHover;
	}

	NewHoveredTile->SetHoverHighlight(HighlightType);
}

bool AChessPlayerController::TryGetBoardTileUnderCursor(ABoardTileActor*& OutTileActor, bool bShouldLog) const
{
	OutTileActor = nullptr;

	FHitResult HitResult;

	const bool bHit = GetHitResultUnderCursor(BoardClickTraceChannel, false, HitResult);

	if (!bHit)
	{
		if (bShouldLog && bLogClickDebug)
		{
			UE_LOG(
				LogTemp,
				Display,
				TEXT("ChessPlayerController: Cursor trace found no hit.")
			);
		}

		return false;
	}

	AActor* HitActor = HitResult.GetActor();

	if (!IsValid(HitActor))
	{
		if (bShouldLog && bLogClickDebug)
		{
			UE_LOG(
				LogTemp,
				Display,
				TEXT("ChessPlayerController: Cursor trace hit no valid actor.")
			);
		}

		return false;
	}

	if (bShouldLog && bLogClickDebug)
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessPlayerController: Cursor trace hit actor: %s."),
			*HitActor->GetName()
		);
	}

	OutTileActor = Cast<ABoardTileActor>(HitActor);

	if (!IsValid(OutTileActor))
	{
		if (bShouldLog && bLogClickDebug)
		{
			UE_LOG(
				LogTemp,
				Display,
				TEXT("ChessPlayerController: Hit actor is not a board tile. Actor=%s Class=%s."),
				*HitActor->GetName(),
				*HitActor->GetClass()->GetName()
			);
		}

		OutTileActor = nullptr;
		return false;
	}

	return true;
}

void AChessPlayerController::UpdatePersistentHighlights()
{
	AChessGameMode* ChessGameMode = GetChessGameMode();

	if (!IsValid(ChessGameMode))
	{
		ClearOpponentInspection();
		ClearPersistentHighlights();
		return;
	}

	const EMatchState MatchState = ChessGameMode->GetCurrentMatchState();

	if (MatchState == EMatchState::Booting
		|| MatchState == EMatchState::Setup
		|| MatchState == EMatchState::GameOver)
	{
		ClearOpponentInspection();
		ClearPersistentHighlights();
		return;
	}

	// NOTE: Inspection highlights were deliberately composed with any
	// authoritative selection highlights. Preserve that display until
	// another click changes or clears the inspection.
	if (InspectedOpponentPieceID != INDEX_NONE) return;

	const bool bShouldDisplaySelection =
		(MatchState == EMatchState::PieceSelected || MatchState == EMatchState::ResolvingCombat)
		&& ChessGameMode->HasSelectedPiece();

	if (!bShouldDisplaySelection)
	{
		if (!PersistentHighlightedTiles.IsEmpty() || HighlightedSelectedPieceID != INDEX_NONE) ClearPersistentHighlights();
		return;
	}

	const int32 CurrentSelectedPieceID = ChessGameMode->GetSelectedPieceID();

	const bool bSelectionChanged = CurrentSelectedPieceID != HighlightedSelectedPieceID;

	const bool bPerspectiveChanged = AssignedPlayerColor != HighlightedPerspectiveColor;

	const bool bMatchStateChanged = MatchState != HighlightedMatchState;

	if (bSelectionChanged || bPerspectiveChanged || bMatchStateChanged) RefreshPersistentHighlights();
}

void AChessPlayerController::RefreshPersistentHighlights()
{
	ClearPersistentHighlights();

	AChessGameMode* ChessGameMode = GetChessGameMode();

	if (!IsValid(ChessGameMode)
		|| !ChessGameMode->HasSelectedPiece()
		|| (ChessGameMode->GetCurrentMatchState() != EMatchState::PieceSelected
			&& ChessGameMode->GetCurrentMatchState() != EMatchState::ResolvingCombat)) return;

	const bool bChoosingRicochet = ChessGameMode->GetCurrentMatchState() == EMatchState::ResolvingCombat;

	const bool bHasValidPerspective =
		AssignedPlayerColor == EPlayerColor::White
		|| AssignedPlayerColor == EPlayerColor::Black;

	if (!bHasValidPerspective) return;

	const FBoardCoordinate SelectedCoordinate = ChessGameMode->GetSelectedPieceCoordinate();

	FChessPieceState SelectedPieceState;

	if (!ChessGameMode->TryGetPieceStateAtCoordinate(SelectedCoordinate, SelectedPieceState)) return;

	ABoardTileActor* SelectedTile = ChessGameMode->GetBoardTileActorAtCoordinate(SelectedCoordinate);

	if (!IsValid(SelectedTile)) return;

	const EBoardHighlightType SelectedHighlightType =
		SelectedPieceState.PlayerColor == AssignedPlayerColor ? EBoardHighlightType::SelectedFriendly : EBoardHighlightType::SelectedOpponent;

	SelectedTile->SetPersistentHighlight(SelectedHighlightType);

	TrackPersistentHighlightedTile(SelectedTile);

	const TArray<FChessMove>& AvailableMoves = ChessGameMode->GetCurrentAvailableMoves();

	for (const FChessMove& Move : AvailableMoves)
	{
		ABoardTileActor* DestinationTile = ChessGameMode->GetBoardTileActorAtCoordinate(Move.To);

		if (!IsValid(DestinationTile)) continue;

		const EBoardHighlightType MoveHighlightType = bChoosingRicochet
			? EBoardHighlightType::RicochetLanding
			: (Move.IsAttack() ? EBoardHighlightType::AttackTarget : EBoardHighlightType::LegalMove);

		DestinationTile->SetPersistentHighlight(MoveHighlightType);

		TrackPersistentHighlightedTile(DestinationTile);
	}

	HighlightedSelectedPieceID = ChessGameMode->GetSelectedPieceID();

	HighlightedPerspectiveColor = AssignedPlayerColor;

	HighlightedMatchState = ChessGameMode->GetCurrentMatchState();
}

void AChessPlayerController::ClearPersistentHighlights()
{
	for (const TWeakObjectPtr<ABoardTileActor>& TileReference : PersistentHighlightedTiles)
	{
		if (TileReference.IsValid()) TileReference->ClearPersistentHighlight();
	}

	PersistentHighlightedTiles.Empty();

	HighlightedSelectedPieceID = INDEX_NONE;
	HighlightedPerspectiveColor = EPlayerColor::None;
	HighlightedMatchState = EMatchState::Booting;
}

void AChessPlayerController::TrackPersistentHighlightedTile(ABoardTileActor* TileActor)
{
	if (!IsValid(TileActor)) return;

	const bool bAlreadyTracked =
		PersistentHighlightedTiles.ContainsByPredicate(
			[TileActor](
				const TWeakObjectPtr<ABoardTileActor>&
				ExistingReference)
			{
				return ExistingReference.Get() == TileActor;
			}
		);

	if (!bAlreadyTracked) PersistentHighlightedTiles.Emplace(TileActor);
}

bool AChessPlayerController::TryHandleOpponentInspection(const FBoardCoordinate& Coordinate, AChessGameMode* ChessGameMode)
{
	if (!IsValid(ChessGameMode)) return false;

	FChessPieceState ClickedPieceState;

	if (!ChessGameMode->TryGetPieceStateAtCoordinate(Coordinate, ClickedPieceState)) return false;

	// NOTE: A legal destination must remain a normal move or capture request.
	if (ChessGameMode->HasSelectedPiece() && ChessGameMode->IsCoordinateInCurrentMoves(Coordinate)) return false;

	// Preserve the current development workflow in which the same mouse
	// controls both sides. Active-player pieces use normal selection.
	if (ClickedPieceState.PlayerColor == ChessGameMode->GetActivePlayerColor()) return false;

	// Only pieces hostile to the assigned local perspective are inspected.
	if (ClickedPieceState.PlayerColor == AssignedPlayerColor || ClickedPieceState.PlayerColor == EPlayerColor::None) return false;

	// Clicking the inspected piece again toggles inspection off.
	if (ClickedPieceState.PieceID == InspectedOpponentPieceID)
	{
		ClearOpponentInspection();
		RefreshPersistentHighlights();

		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessPlayerController: Opponent inspection cleared.")
		);

		return true;
	}

	InspectedOpponentPieceID = ClickedPieceState.PieceID;
	InspectedOpponentCoordinate = Coordinate;

	// Rebuild ordinary selection highlights first, then apply inspection
	// highlights over them w/o changing GameMode selection.
	RefreshPersistentHighlights();
	ApplyOpponentInspectionHighlights(ChessGameMode);

	return true;
}

void AChessPlayerController::ApplyOpponentInspectionHighlights(AChessGameMode* ChessGameMode)
{
	if (!IsValid(ChessGameMode) || InspectedOpponentPieceID == INDEX_NONE || !InspectedOpponentCoordinate.IsValidBoardCoordinate()) return;

	FChessPieceState InspectedPieceState;

	if (!ChessGameMode->TryGetPieceStateAtCoordinate(
		InspectedOpponentCoordinate, InspectedPieceState)
		|| InspectedPieceState.PieceID != InspectedOpponentPieceID
		|| InspectedPieceState.PlayerColor == AssignedPlayerColor)
	{
		ClearOpponentInspection();
		return;
	}

	ABoardTileActor* InspectedTile = ChessGameMode->GetBoardTileActorAtCoordinate(InspectedOpponentCoordinate);

	if(!IsValid(InspectedTile))
	{
		ClearOpponentInspection();
		return;
	}

	InspectedTile->SetPersistentHighlight(EBoardHighlightType::SelectedOpponent);

	TrackPersistentHighlightedTile(InspectedTile);

	TArray<FChessMove> InspectionAttacks;

	if (!ChessGameMode->GetInspectionAttackMoves(InspectedOpponentCoordinate, InspectionAttacks)) return;

	int32 ThreatenedPieceCount = 0;

	for (const FChessMove& AttackMove : InspectionAttacks)
	{
		FChessPieceState TargetPieceState;

		if (!ChessGameMode->TryGetPieceStateAtCoordinate(AttackMove.To, TargetPieceState)) continue;

		// Only emphasize pieces friendly to this local player.
		if (TargetPieceState.PlayerColor != AssignedPlayerColor) continue;

		ABoardTileActor* TargetTile = ChessGameMode->GetBoardTileActorAtCoordinate(AttackMove.To);

		if (!IsValid(TargetTile)) continue;

		TargetTile->SetPersistentHighlight(EBoardHighlightType::ThreatenedFriendly);

		TrackPersistentHighlightedTile(TargetTile);
		++ThreatenedPieceCount;
	}

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessPlayerController: Inspecting opponent PieceID=%d at (%d,%d). ThreatenedFriendlyPieces=%d."),
		InspectedOpponentPieceID,
		InspectedOpponentCoordinate.X,
		InspectedOpponentCoordinate.Y,
		ThreatenedPieceCount
	);
}

void AChessPlayerController::ClearOpponentInspection()
{
	InspectedOpponentPieceID = INDEX_NONE;
	InspectedOpponentCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
}

void AChessPlayerController::HandlePrimaryClick()
{
 if (GetNetMode() != NM_Standalone)
 {
  const AChessNetworkState* State = GetWorld()->GetGameState<AChessNetworkState>();
  FBoardCoordinate Coordinate;
  if (State && State->Snapshot.bReady && State->Snapshot.Position.ActivePlayer == AssignedPlayerColor &&
   TryGetClickedBoardCoordinate(Coordinate)) ServerInteract(Coordinate, State->Snapshot.Revision);
  return;
 }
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

	if (TryHandleOpponentInspection(ClickedCoordinate, ChessGameMode))
	{
		if (bLogClickDebug)
		{
			UE_LOG(
				LogTemp,
				Display,
				TEXT("ChessPlayerController: Clicked coordinate X=%d Y=%d. LocalInspection=true."),
				ClickedCoordinate.X,
				ClickedCoordinate.Y
			);
		}

		return;
	}

	const bool bHadOpponentInspection = InspectedOpponentPieceID != INDEX_NONE;

	ClearOpponentInspection();

	if (bHadOpponentInspection)
	{
		// Remove inspect overlays and restore any authoritative selection highlights
		// before routing the new interaction.
		RefreshPersistentHighlights();
	}

	const bool bInteractionAccepted = ChessGameMode->RequestTileInteraction(ClickedCoordinate);
	if (!bInteractionAccepted)
		if (auto* Audio = GetGameInstance()->GetSubsystem<UChessAudioManagerSubsystem>())
			Audio->PlayUISound(Audio->GetActionNotAllowedSound());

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

	ABoardTileActor* HitTileActor = nullptr;

	if (!TryGetBoardTileUnderCursor(HitTileActor, true)) return false;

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

void AChessPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AChessPlayerController, AssignedPlayerColor);
}

void AChessPlayerController::ServerInteract_Implementation(FBoardCoordinate Coordinate, int32 ExpectedRevision)
{
 if (AChessGameMode* Mode = GetChessGameMode()) Mode->RequestNetworkInteraction(this, Coordinate, ExpectedRevision);
}

void AChessPlayerController::ServerResign_Implementation()
{
 if (AChessGameMode* Mode = GetChessGameMode()) Mode->RequestNetworkResignation(this);
}

FString AChessPlayerController::GetNetworkStatus() const
{
 const AChessNetworkState* State = GetWorld()->GetGameState<AChessNetworkState>();
 if (!State || State->Snapshot.Revision == 0) return TEXT("Connecting / loading board...");
 if (State->Snapshot.bDisconnected) return TEXT("Opponent disconnected. Restart the session.");
 if (State->Snapshot.MatchState == EMatchState::GameOver) return TEXT("Match over");
 if (!State->Snapshot.bReady) return TEXT("Waiting for second player...");
 if (AssignedPlayerColor == EPlayerColor::None) return TEXT("Spectating: both player seats are taken.");
 return FString::Printf(TEXT("You: %s | Turn: %s"),
  AssignedPlayerColor == EPlayerColor::White ? TEXT("White") : TEXT("Black"),
  State->Snapshot.Position.ActivePlayer == EPlayerColor::White ? TEXT("White") : TEXT("Black"));
}

void AChessPlayerController::UpdateNetworkPresentation()
{
 const AChessNetworkState* State = GetWorld()->GetGameState<AChessNetworkState>();
 if (GEngine) GEngine->AddOnScreenDebugMessage(static_cast<uint64>(1000) + GetUniqueID(), 0.1f, FColor::Cyan, GetNetworkStatus());
 if (!State || State->Snapshot.Revision == 0 || State->Snapshot.Revision == AppliedNetworkRevision) return;
 ABoardManager* Board = Cast<ABoardManager>(UGameplayStatics::GetActorOfClass(this, ABoardManager::StaticClass()));
 if (!Board || !Board->HasActorBegunPlay()) return;
 const FChessNetworkSnapshot& Snapshot = State->Snapshot;
 if (GetNetMode() == NM_Client && !Board->ApplyNetworkPosition(Snapshot.Position)) return;
 if (auto* Audio = GetGameInstance()->GetSubsystem<UChessAudioManagerSubsystem>())
  Audio->PresentNetworkPosition(Snapshot.Position, Snapshot.SelectedPieceID, Snapshot.Result, AssignedPlayerColor);
 ClearPersistentHighlights();
 const bool bChoosingRicochet = Snapshot.MatchState == EMatchState::ResolvingCombat;
 if (Snapshot.bReady && (Snapshot.MatchState == EMatchState::PieceSelected || bChoosingRicochet))
 {
  if (const FChessPieceState* Selected = Snapshot.Position.FindPieceByID(Snapshot.SelectedPieceID))
  {
   if (ABoardTileActor* Tile = Board->GetTileActorAtCoordinate(Selected->Coordinate))
   {
    Tile->SetPersistentHighlight(Selected->PlayerColor == AssignedPlayerColor ? EBoardHighlightType::SelectedFriendly : EBoardHighlightType::SelectedOpponent);
    TrackPersistentHighlightedTile(Tile);
   }
   for (const FChessMove& Move : Snapshot.AvailableMoves)
   {
    if (ABoardTileActor* Tile = Board->GetTileActorAtCoordinate(Move.To))
    {
     Tile->SetPersistentHighlight(bChoosingRicochet ? EBoardHighlightType::RicochetLanding
      : (Move.IsAttack() ? EBoardHighlightType::AttackTarget : EBoardHighlightType::LegalMove));
     TrackPersistentHighlightedTile(Tile);
    }
   }
  }
 }
 AppliedNetworkRevision = Snapshot.Revision;
 UE_LOG(LogTemp, Display, TEXT("Chess network: applied revision=%d pieces=%d side=%d turn=%d ready=%d"),
  AppliedNetworkRevision, Snapshot.Position.Pieces.Num(), static_cast<int32>(AssignedPlayerColor),
  static_cast<int32>(Snapshot.Position.ActivePlayer), Snapshot.bReady);
}

