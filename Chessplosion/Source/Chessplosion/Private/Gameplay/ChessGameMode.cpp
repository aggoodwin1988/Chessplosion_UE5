// Fill out your copyright notice in the Description page of Project Settings.


#include "Gameplay/ChessGameMode.h"
#include "Board/BoardManager.h"
#include "Kismet/GameplayStatics.h"
#include "Rules/ChessRulesEngine.h"
#include "Input/ChessPlayerController.h"
#include "TimerManager.h"

// ***********************
// CONSTRUCTOR / LIFECYCLE
// ***********************

AChessGameMode::AChessGameMode()
{
	CurrentMatchState = EMatchState::Booting;
	StartingPlayerColor = EPlayerColor::White;
	ActivePlayerColor = EPlayerColor::None;
	SelectedPieceID = INDEX_NONE;
	SelectedPieceCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
}

void AChessGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Wait until level actors have completed their BeginPlay initialization.
 GetWorldTimerManager().SetTimerForNextTick(this, &AChessGameMode::StartDeferredMatch);
}

// *************
// MATCH FLOW
// *************

bool AChessGameMode::StartNewMatch()
{
	SetMatchState(EMatchState::Setup);

	if (!CacheBoardManager())
	{
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: StartNewMatch failed. Could not cache BoardManager."));
		SetMatchState(EMatchState::GameOver);
		return false;
	}

	// BoardManager currently handles InitializeBoard(), SpawnVisualBoard(),
	// and optional InitializeStandardStartingPieces() in its own BeginPlay().
	// For now, GameMode validates that a standard board exists by asking for an audit.
	if (!BoardManager->RunBoardStateAudit())
	{
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: StartNewMatch failed. Board audit failed."));
		SetMatchState(EMatchState::GameOver);
		return false;
	}

	ActivePlayerColor = GetNetMode() == NM_Standalone ? StartingPlayerColor : EPlayerColor::White;
	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
	ClearSelection();

	SetMatchState(EMatchState::WaitingForInput);
 PublishMatch();

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: New match started. ActivePlayer=%d."),
		static_cast<int32>(ActivePlayerColor)
	);

	return true;
}

EPlayerColor AChessGameMode::GetActivePlayerColor() const
{
	return ActivePlayerColor;
}

EMatchState AChessGameMode::GetCurrentMatchState() const
{
	return CurrentMatchState;
}

int32 AChessGameMode::GetSelectedPieceID() const
{
	return SelectedPieceID;
}

bool AChessGameMode::HasSelectedPiece() const
{
	return SelectedPieceID != INDEX_NONE;
}

void AChessGameMode::ClearSelection()
{
	SelectedPieceID = INDEX_NONE;
	SelectedPieceCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
	CurrentAvailableMoves.Empty();

	if (CurrentMatchState != EMatchState::GameOver
		&& CurrentMatchState != EMatchState::Setup
		&& CurrentMatchState != EMatchState::Booting)
	{
		SetMatchState(EMatchState::WaitingForInput);
	}
}

// **************
// INPUT REQUESTS
// **************

bool AChessGameMode::RequestTileInteraction(const FBoardCoordinate& Coordinate)
{
	if (!IsNetworkMatchReady()) return false;
	if (CurrentMatchState == EMatchState::GameOver)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: RequestTileInteraction ignored. Match is over."));
		return false;
	}

	if (!CacheBoardManager())
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: RequestTileInteraction failed. BoardManager unavailable."));
		return false;
	}

	if (!BoardManager->IsInBounds(Coordinate))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: RequestTileInteraction failed. Coordinate out of bounds: X=%d, Y=%d."),
			Coordinate.X,
			Coordinate.Y
		);
		return false;
	}

	if (HasSelectedPiece())
	{
		// If selected tile is clicked again, deselect it.
		if (Coordinate == SelectedPieceCoordinate)
		{
			ClearSelection();
			UE_LOG(LogTemp, Display, TEXT("ChessGameMode: Selection cleared."));
			return true;
		}

		// If another active-player piece is clicked, change selection.
		FChessPieceState ClickedPieceState;
		if (BoardManager->GetPieceStateAtCoordinate(Coordinate, ClickedPieceState)
			&& ClickedPieceState.PlayerColor == ActivePlayerColor)
		{
			return RequestSelectTile(Coordinate);
		}

		// Otherwise, treat click as destination request.
		return RequestMoveToTile(Coordinate);

	}
	return RequestSelectTile(Coordinate);
}

bool AChessGameMode::RequestSelectTile(const FBoardCoordinate& Coordinate)
{
 if (!IsNetworkMatchReady()) return false;
	if (CurrentMatchState != EMatchState::WaitingForInput
		&& CurrentMatchState != EMatchState::PieceSelected)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: RequestSelectTile failed. CurrentMatchState=%d."),
			static_cast<int32>(CurrentMatchState)
			);
		return false;
	}

	if (!CacheBoardManager())
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: RequestSelectTile failed. BoardManager unavailable."));
		return false;
	}

	FChessPieceState PieceState;

	if (!BoardManager->GetPieceStateAtCoordinate(Coordinate, PieceState))
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessGameMode: RequestSelectTile found no piece at X=%d Y=%d."),
			Coordinate.X,
			Coordinate.Y
		);

		ClearSelection();
		return false;
	}

	if (PieceState.PlayerColor != ActivePlayerColor)
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessGameMode: RequestSelectTile rejected PieceID=%d. PieceColor=%d ActivePlayer=%d."),
			PieceState.PieceID,
			static_cast<int32>(PieceState.PlayerColor),
			static_cast<int32>(ActivePlayerColor)
		);

		ClearSelection();
		return false;
	}

	TArray<FChessMove> GeneratedMoves;

	if (!GenerateMovesForPieceID(PieceState.PieceID, GeneratedMoves))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: RequestSelectTile failed to generate moves for PieceID=%d."),
			PieceState.PieceID
		);

		ClearSelection();
		return false;
	}

	SelectedPieceID = PieceState.PieceID;
	SelectedPieceCoordinate = PieceState.Coordinate;
	CurrentAvailableMoves = MoveTemp(GeneratedMoves);

	SetMatchState(EMatchState::PieceSelected);

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Selected PieceID=%d Type=%d Color=%d Coordinate=(%d,%d). GeneratedMoves=%d."),
		SelectedPieceID,
		static_cast<int32>(PieceState.PieceType),
		static_cast<int32>(PieceState.PlayerColor),
		SelectedPieceCoordinate.X,
		SelectedPieceCoordinate.Y,
		CurrentAvailableMoves.Num()
	);

	return true;
}

bool AChessGameMode::RequestMoveToTile(const FBoardCoordinate& Coordinate)
{
 if (!IsNetworkMatchReady()) return false;
	if (CurrentMatchState != EMatchState::PieceSelected)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: RequestMoveToTile failed. No piece currently selected.")
		);
		return false;
	}

	if (!CacheBoardManager())
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: RequestMoveToTile failed. BoardManager unavailable."));
		return false;
	}

	const FChessMove* ApprovedMove = FindCurrentMoveToCoordinate(Coordinate);

	if (ApprovedMove == nullptr)
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessGameMode: Move rejected. PieceID=%d cannot move to X=%d Y=%d."),
			SelectedPieceID,
			Coordinate.X,
			Coordinate.Y
		);
		return false;
	}

	SetMatchState(EMatchState::ExecutingMove);

	const bool bMoveApplied = BoardManager->ApplyValidatedMove(*ApprovedMove);

	if (!bMoveApplied)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: BoardManager failed to apply approved move. PieceID=%d Target=(%d,%d)."),
			ApprovedMove->MovingPieceID,
			ApprovedMove->To.X,
			ApprovedMove->To.Y
		);

		SetMatchState(EMatchState::PieceSelected);
		return false;
	}

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Move applied. PieceID=%d From=(%d,%d) To=(%d,%d) MoveType=%d."),
		ApprovedMove->MovingPieceID,
		ApprovedMove->From.X,
		ApprovedMove->From.Y,
		ApprovedMove->To.X,
		ApprovedMove->To.Y,
		static_cast<int32>(ApprovedMove->MoveType)
	);

	ClearSelection();

	// Promotion, check/mate, stalemate, and Chess-Plosion combat are deferred.
	SetMatchState(EMatchState::TurnTransition);
	SwitchTurn();
	SetMatchState(EMatchState::WaitingForInput);
 PublishMatch();

	return true;
}

const TArray<FChessMove>& AChessGameMode::GetCurrentAvailableMoves() const
{
	return CurrentAvailableMoves;
}

bool AChessGameMode::IsCoordinateInCurrentMoves(const FBoardCoordinate& Coordinate) const
{
	return FindCurrentMoveToCoordinate(Coordinate) != nullptr;
}

// **********************
// MATCH INTERNAL HELPERS
// **********************

bool AChessGameMode::CacheBoardManager()
{
	if (IsValid(BoardManager))
	{
		return true;
	}

	AActor* FoundActor = UGameplayStatics::GetActorOfClass(
		this,
		ABoardManager::StaticClass()
	);

	BoardManager = Cast<ABoardManager>(FoundActor);

	if (!IsValid(BoardManager))
	{
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: Could not find ABoardManager in the level."));
		return false;
	}

	return true;
}

bool AChessGameMode::GenerateMovesForPieceID(int32 PieceID, TArray<FChessMove>& OutMoves) const
{
	OutMoves.Empty();

	if (!IsValid(BoardManager))
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: GenerateMovesForPieceID failed. BoardManager is invalid."));
		return false;
	}

	if (PieceID == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: GenerateMovesForPeiceID failed. PieceID is INDEX_NONE."));
		return false;
	}

	FChessPieceState PieceState;

	if (!BoardManager->GetPieceState(PieceID, PieceState))
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: GenerateMovesForPieceID failed. Unknown PieceID=%d."),
			PieceID);
		return false;
	}

	if (PieceState.PlayerColor != ActivePlayerColor)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: GenerateMovesForPieceID failed. PieceID=%d does not belong to active player color."),
			PieceID
		);
		return false;
	}

	FChessPosition Position;

	const bool bSnapshotBuilt = BoardManager->BuildPositionSnapshot(
		ActivePlayerColor,
		EnPassantTarget,
		Position
	);

	if (!bSnapshotBuilt)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: GenerateMovesForPieceID failed. No position snapshot built."));
		return false;
	}

	const bool bGeneratedMoves = FChessRulesEngine::GeneratePseudoLegalMovesForPiece(
		Position,
		PieceID,
		OutMoves
	);

	if (!bGeneratedMoves)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: GeneratePseudoLegalMovesForPiece failed for PieceID=%d."),
			PieceID
		);
		return false;
	}

	return true;
}

const FChessMove* AChessGameMode::FindCurrentMoveToCoordinate(const FBoardCoordinate& Coordinate) const
{
	return CurrentAvailableMoves.FindByPredicate(
		[&Coordinate](const FChessMove& CandidateMove)
		{
			return CandidateMove.To == Coordinate;
		}
	);
}

void AChessGameMode::SetMatchState(EMatchState NewMatchState)
{
	if (CurrentMatchState == NewMatchState) return;

	CurrentMatchState = NewMatchState;

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: MatchState changed to %d."),
		static_cast<int32>(CurrentMatchState)
	);
}

void AChessGameMode::SwitchTurn()
{
	ActivePlayerColor = GetOppositePlayerColor(ActivePlayerColor);
	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Turn switched. ActivePlayer=%d."),
		static_cast<int32>(ActivePlayerColor)
	);
}

EPlayerColor AChessGameMode::GetOppositePlayerColor(EPlayerColor PlayerColor)
{
	switch (PlayerColor)
	{
	case EPlayerColor::Black:
		return EPlayerColor::White;

	case EPlayerColor::White:
		return EPlayerColor::Black;

	case EPlayerColor::None:
	default:
		return EPlayerColor::None;
	}
}

bool AChessGameMode::IsUnsetCoordinate(const FBoardCoordinate& Coordinate)
{
	return Coordinate.X == INDEX_NONE && Coordinate.Y == INDEX_NONE;
}



void AChessGameMode::StartDeferredMatch() { StartNewMatch(); }

bool AChessGameMode::IsNetworkMatchReady() const
{
 return GetNetMode() == NM_Standalone || (NetworkPlayers.Num() == 2 && !bNetworkMatchEnded);
}

void AChessGameMode::PublishMatch()
{
 if (IsValid(BoardManager)) BoardManager->PublishNetworkState(ActivePlayerColor, IsNetworkMatchReady() && CurrentMatchState != EMatchState::GameOver);
}

void AChessGameMode::PostLogin(APlayerController* NewPlayer)
{
 Super::PostLogin(NewPlayer);
 AChessPlayerController* Player = Cast<AChessPlayerController>(NewPlayer);
 if (!Player || GetNetMode() == NM_Standalone) return;
 // Additional connections are spectators, never replacement players mid-match.
 if (NetworkPlayers.Num() < 2 && !bNetworkMatchEnded)
 {
  Player->AssignedColor = NetworkPlayers.IsEmpty() ? EPlayerColor::White : EPlayerColor::Black;
  NetworkPlayers.Add(Player);
  Player->ForceNetUpdate();
 }
 PublishMatch();
}

void AChessGameMode::Logout(AController* Exiting)
{
 if (AChessPlayerController* Player = Cast<AChessPlayerController>(Exiting))
 {
  if (NetworkPlayers.Remove(Player) > 0)
  {
   bNetworkMatchEnded = true;
   ClearSelection();
   SetMatchState(EMatchState::GameOver);
   PublishMatch();
  }
 }
 Super::Logout(Exiting);
}

bool AChessGameMode::RequestPlayerInteraction(AChessPlayerController* Player, const FBoardCoordinate& Coordinate, int32 ExpectedRevision)
{
 if (!Player || !CacheBoardManager() || !Coordinate.IsValidBoardCoordinate()) return false;
 if (GetNetMode() != NM_Standalone &&
  (!IsNetworkMatchReady() || !NetworkPlayers.Contains(Player) || Player->AssignedColor != ActivePlayerColor || ExpectedRevision != BoardManager->NetworkRevision))
 {
  UE_LOG(LogTemp, Display, TEXT("Chess network: rejected input (waiting, wrong side, or stale board)."));
  return false;
 }
 return RequestTileInteraction(Coordinate);
}
