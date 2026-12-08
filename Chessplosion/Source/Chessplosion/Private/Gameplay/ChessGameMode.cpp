// Fill out your copyright notice in the Description page of Project Settings.


#include "Gameplay/ChessGameMode.h"
#include "Board/BoardManager.h"
#include "Input/ChessPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Board/BoardTileActor.h"
#include "Rules/ChessRulesEngine.h"
#include "Rules/ChessCombatResolver.h"
#include "AI/ChessAI.h"
#include "SubSys/ChessGameManagerSubsystem.h"
#include "Gameplay/ChessNetworkState.h"
#include "TimerManager.h"
#include "ChessAudioManagerSubsystem.h"
#include "Engine/GameInstance.h"

// ***********************
// CONSTRUCTOR / LIFECYCLE
// ***********************

AChessGameMode::AChessGameMode()
{
	GameStateClass = AChessNetworkState::StaticClass();
	CurrentMatchState = EMatchState::Booting;
	ActivePlayerColor = EPlayerColor::None;
	CurrentMatchResult.Reset();
	SelectedPieceID = INDEX_NONE;
	SelectedPieceCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
}

void AChessGameMode::PreInitializeComponents()
{
	if (GameStateClass == nullptr || !GameStateClass->IsChildOf(AChessNetworkState::StaticClass()))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: GameStateClass was %s; using ChessNetworkState. Set it on BP_ChessGameMode to silence this."),
			GameStateClass ? *GameStateClass->GetName() : TEXT("None")
		);

		GameStateClass = AChessNetworkState::StaticClass();
	}

	Super::PreInitializeComponents();
}

void AChessGameMode::BeginPlay()
{
	Super::BeginPlay();

	GetWorldTimerManager().SetTimerForNextTick(this, &AChessGameMode::StartDeferredMatch);
}

// *************
// MATCH FLOW
// *************

bool AChessGameMode::StartNewMatch()
{
	GetWorldTimerManager().ClearTimer(ComputerMoveTimerHandle);
	ComputerPlayerColor = EPlayerColor::None;
	ComputerDifficulty = EDifficultyLevel::None;
	CurrentMatchResult.Reset();
	SetMatchState(EMatchState::Setup);

	if (!CacheBoardManager())
	{
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: StartNewMatch failed. Could not cache BoardManager."));
		CompleteMatch(EMatchEndReason::InternalError, EPlayerColor::None, EPlayerColor::None);
		return false;
	}

	// NOTE: BoardManager currently handles InitializeBoard(), SpawnVisualBoard(),
	// and optional InitializeStandardStartingPieces() in its own BeginPlay().
	// For now, GameMode validates that a standard board exists by asking for an audit.
	if (!BoardManager->RunBoardStateAudit())
	{
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: StartNewMatch failed. Board audit failed."));
		CompleteMatch(EMatchEndReason::InternalError, EPlayerColor::None, EPlayerColor::None);
		return false;
	}

	// NOTE: Player assignment and opening turn are separate.
	// Assignment may be White or Black, but White always opens the match.
	if (!AssignPlayerColorsForCurrentMatch())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: Match will continue w/o local player-color assignment.")
		);
	}

	ActivePlayerColor = EPlayerColor::White;
	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
	ClearSelection();

	SetMatchState(EMatchState::WaitingForInput);
	PublishNetworkSnapshot();

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: New match started. ActivePlayer=%d."),
		static_cast<int32>(ActivePlayerColor)
	);

	ScheduleComputerMoveIfNeeded();

	return true;
}

bool AChessGameMode::RestartMatch()
{
 if (bNetworkDisconnected) return false;
	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Restart requested.")
	);

	// Enter Setup first so ClearSelection() does not transition the
	// match back to WaitingForInput while the board is being reset.
	CurrentMatchResult.Reset();
	SetMatchState(EMatchState::Setup);

	if (!CacheBoardManager())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("ChessGameMode: RestartMatch failed. BoardManager unavailable.")
		);

		ClearSelection();
		ActivePlayerColor = EPlayerColor::None;
		EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

		CompleteMatch(EMatchEndReason::InternalError, EPlayerColor::None, EPlayerColor::None);
		return false;
	}

	// Invalidate all references to the old match before its pieces
	// an PieceIDs are destroyed.
	ClearSelection();
	ActivePlayerColor = EPlayerColor::None;
	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	// This clears old pieces, occupancy, registries, and PieceIDs,
	// then creates the standard 32-piece starting position.
	// It preserves the existing logical and visual tile actors.
	if (!BoardManager->InitializeStandardStartingPieces())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("ChessGameMode: RestartMatch failed. Could not restore the standard starting position.")
		);

		CompleteMatch(EMatchEndReason::InternalError, EPlayerColor::None, EPlayerColor::None);
		return false;
	}

	// Reuse verified startup path to:
	// - audit restored board,
	// - assign player colors,
	// - set White as the opening side,
	// - clear en-passant and selection state,
	// - return to WaitingForInput.
	if (!StartNewMatch())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("ChessGameMode: RestartMatch failed during match initialization.")
		);

		return false;

	}

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Match restarted successfully. ActivePlayer=%d."),
		static_cast<int32>(ActivePlayerColor)
	);

	return true;
}

bool AChessGameMode::Resign(EPlayerColor ResigningPlayerColor)
{
	if (ResigningPlayerColor != EPlayerColor::Black && ResigningPlayerColor != EPlayerColor::White)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: Resignation rejected. Invalid player color=%d."),
			static_cast<int32>(ResigningPlayerColor)
		);

		return false;
	}

	const bool bCanResign =
		CurrentMatchState == EMatchState::WaitingForInput
		|| CurrentMatchState == EMatchState::PieceSelected
		|| CurrentMatchState == EMatchState::Paused;

	if (!bCanResign)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: Resignation rejected. CurrentMatchState=%d."),
			static_cast<int32>(CurrentMatchState)
		);

		return false;
	}

	const EPlayerColor WinningPlayerColor = GetOppositePlayerColor(ResigningPlayerColor);

	CompleteMatch(
		EMatchEndReason::Resignation,
		WinningPlayerColor,
		ResigningPlayerColor
	);

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Player resigned. ResigningPlayer=%d WinningPlayer=%d."),
		static_cast<int32>(ResigningPlayerColor),
		static_cast<int32>(WinningPlayerColor)
	);

	return true;
}

FChessMatchResult AChessGameMode::GetCurrentMatchResult() const
{
	return CurrentMatchResult;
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

FBoardCoordinate AChessGameMode::GetSelectedPieceCoordinate() const
{
	return SelectedPieceCoordinate;
}

ABoardTileActor* AChessGameMode::GetBoardTileActorAtCoordinate(const FBoardCoordinate& Coordinate) const
{
	if (!IsValid(BoardManager) || !Coordinate.IsValidBoardCoordinate()) return nullptr;

	return BoardManager->GetTileActorAtCoordinate(Coordinate);
}

void AChessGameMode::ClearSelection()
{
	SelectedPieceID = INDEX_NONE;
	SelectedPieceCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);
	CurrentAvailableMoves.Empty();
	PendingRicochetMoves.Empty();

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
 if (!IsNetworkReady()) return false;
	if (IsComputerTurn())
	{
		UE_LOG(LogTemp, Display, TEXT("ChessGameMode: RequestTileInteraction ignored. Computer is moving."));
		return false;
	}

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

	if (CurrentMatchState == EMatchState::ResolvingCombat)
	{
		return RequestRicochetLanding(Coordinate);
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
 if (!IsNetworkReady()) return false;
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
	if (GetNetMode() == NM_Standalone) PublishNetworkSnapshot();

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
 if (!IsNetworkReady()) return false;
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

	TArray<FChessMove> MatchingMoves;

	for (const FChessMove& CandidateMove : CurrentAvailableMoves)
	{
		if (CandidateMove.To == Coordinate) MatchingMoves.Add(CandidateMove);
	}

	if (MatchingMoves.Num() == 0)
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

	// Chess-Plosion: a nonlethal Knight attack with several landing squares
	// asks the player to pick one before anything happens.
	if (MatchingMoves.Num() > 1)
	{
		PendingRicochetMoves = MatchingMoves;

		// Display-only moves so existing highlight code marks the landing squares.
		CurrentAvailableMoves.Reset();

		for (const FChessMove& PendingMove : PendingRicochetMoves)
		{
			FChessMove DisplayMove;
			DisplayMove.MoveType = EChessMoveType::Move;
			DisplayMove.From = PendingMove.From;
			DisplayMove.To = PendingMove.RicochetLanding;
			DisplayMove.MovingPieceID = PendingMove.MovingPieceID;
			CurrentAvailableMoves.Add(DisplayMove);
		}

		SetMatchState(EMatchState::ResolvingCombat);
		PublishNetworkSnapshot();

		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessGameMode: Knight ricochet choice required. Options=%d."),
			PendingRicochetMoves.Num()
		);

		return true;
	}

	return ExecuteApprovedMove(MatchingMoves[0]);
}

bool AChessGameMode::RequestRicochetLanding(const FBoardCoordinate& Coordinate)
{
	if (CurrentMatchState != EMatchState::ResolvingCombat)
	{
		return false;
	}

	const FChessMove* ChosenMove = PendingRicochetMoves.FindByPredicate(
		[&Coordinate](const FChessMove& Move)
		{
			return Move.RicochetLanding == Coordinate;
		}
	);

	if (ChosenMove == nullptr)
	{
		// Any other square cancels the attack and returns to the piece selection.
		const FBoardCoordinate PieceCoordinate = SelectedPieceCoordinate;

		PendingRicochetMoves.Empty();
		ClearSelection();

		UE_LOG(LogTemp, Display, TEXT("ChessGameMode: Knight ricochet choice cancelled."));

		const bool bReselected = RequestSelectTile(PieceCoordinate);
		if (!bReselected) PublishNetworkSnapshot();
		return bReselected;
	}

	const FChessMove MoveToExecute = *ChosenMove;
	PendingRicochetMoves.Empty();

	return ExecuteApprovedMove(MoveToExecute);
}

bool AChessGameMode::ExecuteApprovedMove(const FChessMove& Move)
{
	const FChessMove* ApprovedMove = &Move;

	if (!CacheBoardManager())
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: ExecuteApprovedMove failed. BoardManager unavailable."));
		return false;
	}

	SetMatchState(EMatchState::ExecutingMove);

	FChessPosition PreMovePosition;
	const bool bHavePosition = BuildMatchPosition(ActivePlayerColor, EnPassantTarget, PreMovePosition);

	bool bMoveApplied = false;

	if (bHavePosition && FChessCombatResolver::IsCombatMove(PreMovePosition, *ApprovedMove))
	{
		SetMatchState(EMatchState::ResolvingCombat);

		FChessPosition ResolvedPosition;
		FCombatResult CombatResult;

		bMoveApplied = FChessCombatResolver::ResolveAction(PreMovePosition, *ApprovedMove, ResolvedPosition, CombatResult)
			&& BoardManager->CommitResolvedPosition(ResolvedPosition);

		if (bMoveApplied)
		{
			LastCombatResult = CombatResult;

			UE_LOG(
				LogTemp,
				Display,
				TEXT("ChessGameMode: Combat resolved. Hits=%d Defeated=%d Explosions=%d Ricochet=%s."),
				CombatResult.Hits.Num(),
				CombatResult.DefeatedPieceIDs.Num(),
				CombatResult.Explosions.Num(),
				CombatResult.bAttackerRicocheted ? TEXT("true") : TEXT("false")
			);

			OnCombatResolved.Broadcast(CombatResult);
		}
	}
	else
	{
		bMoveApplied = BoardManager->ApplyValidatedMove(*ApprovedMove);
	}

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

		// Regenerate real moves for the selection (the cached list may hold
		// display-only ricochet entries).
		const FBoardCoordinate PieceCoordinate = SelectedPieceCoordinate;
		ClearSelection();
		RequestSelectTile(PieceCoordinate);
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

	UpdateEnPassantTargetAfterMove(*ApprovedMove);

	ClearSelection();

	SetMatchState(EMatchState::TurnTransition);
	SwitchTurn();
	EvaluatePostMoveMatchState();
	PublishNetworkSnapshot();
	ScheduleComputerMoveIfNeeded();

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

bool AChessGameMode::TryGetPieceStateAtCoordinate(const FBoardCoordinate& Coordinate, FChessPieceState& OutPieceState) const
{
	OutPieceState = FChessPieceState();

	if (!IsValid(BoardManager) || !Coordinate.IsValidBoardCoordinate()) return false;

	return BoardManager->GetPieceStateAtCoordinate(Coordinate, OutPieceState);
}

bool AChessGameMode::GetInspectionAttackMoves(const FBoardCoordinate& Coordinate, TArray<FChessMove>& OutAttackMoves) const
{
	OutAttackMoves.Empty();

	if (!IsValid(BoardManager) || !Coordinate.IsValidBoardCoordinate()) return false;

	FChessPieceState InspectedPieceState;

	if (!BoardManager->GetPieceStateAtCoordinate(Coordinate, InspectedPieceState)) return false;

	FChessPosition InspectionPosition;

	// Inspection evaluates the selected piece as though its color
	// were active, w/o changing the real match turn.
	// En passant is intentionally excluded from this local preview.
	const bool bBuiltPosition = BuildMatchPosition(
		InspectedPieceState.PlayerColor,
		FBoardCoordinate(INDEX_NONE, INDEX_NONE),
		InspectionPosition
	);

	if (!bBuiltPosition) return false;

	TArray<FChessMove> LegalMoves;

	if (!FChessRulesEngine::GenerateLegalMovesForPiece(
		InspectionPosition,
		InspectedPieceState.PieceID,
		LegalMoves)) return false;

	for (const FChessMove& Move : LegalMoves)
	{
		if (Move.IsAttack()) OutAttackMoves.Add(Move);
	}

	return true;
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

bool AChessGameMode::AssignPlayerColorsForCurrentMatch()
{
 if (GetNetMode() != NM_Standalone) return true;
	AChessPlayerController* ChessPlayerController = Cast<AChessPlayerController>(UGameplayStatics::GetPlayerController(this, 0));

	if (!IsValid(ChessPlayerController))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: Could not assign player colors. ChessPlayerController unavailable.")
		);

		return false;
	}

	// NOTE: The current prototype has one local human controller.
	// Its opponent is implicitly assigned the opposite color.
	const EPlayerColor AssignedPlayerColor = FMath::RandBool() ? EPlayerColor::White : EPlayerColor::Black;

	if (!ChessPlayerController->SetAssignedPlayerColor(AssignedPlayerColor)) return false;

	const EPlayerColor OpponentPlayerColor = GetOppositePlayerColor(AssignedPlayerColor);

	if (bEnableComputerOpponent)
	{
		EDifficultyLevel Difficulty = DefaultComputerDifficulty;

		if (const UGameInstance* GameInstance = GetGameInstance())
		{
			if (const UChessGameManagerSubsystem* GameManager = GameInstance->GetSubsystem<UChessGameManagerSubsystem>())
			{
				if (GameManager->HasSelectedDifficulty()) Difficulty = GameManager->GetSelectedDifficulty();
			}
		}

		if (Difficulty != EDifficultyLevel::None)
		{
			ComputerPlayerColor = OpponentPlayerColor;
			ComputerDifficulty = Difficulty;

			UE_LOG(
				LogTemp,
				Display,
				TEXT("ChessGameMode: Computer opponent plays %s at difficulty %d."),
				ComputerPlayerColor == EPlayerColor::White ? TEXT("White") : TEXT("Black"),
				static_cast<int32>(ComputerDifficulty)
			);
		}
	}

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Player colors assigned. LocalPlayer=%s Opponent=%s."),
		AssignedPlayerColor == EPlayerColor::White ? TEXT("White") : TEXT("Black"),
		OpponentPlayerColor == EPlayerColor::White ? TEXT("White") : TEXT("Black")
	);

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

	const bool bSnapshotBuilt = BuildMatchPosition(
		ActivePlayerColor,
		EnPassantTarget,
		Position
	);

	if (!bSnapshotBuilt)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: GenerateMovesForPieceID failed. No position snapshot built."));
		return false;
	}

	const bool bGeneratedMoves = FChessRulesEngine::GenerateLegalMovesForPiece(
		Position,
		PieceID,
		OutMoves
	);

	if (!bGeneratedMoves)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ChessGameMode: GenerateLegalMovesForPiece failed for PieceID=%d."),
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

void AChessGameMode::UpdateEnPassantTargetAfterMove(const FChessMove& AppliedMove)
{
	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	if (!IsValid(BoardManager))
	{
		return;
	}

	if (AppliedMove.MoveType != EChessMoveType::Move)
	{
		return;
	}

	FChessPieceState MovedPieceState;

	if (!BoardManager->GetPieceState(AppliedMove.MovingPieceID, MovedPieceState))
	{
		return;
	}

	if (MovedPieceState.PieceType != EPieceType::Pawn)
	{
		return;
	}

	const int32 DeltaY = AppliedMove.To.Y - AppliedMove.From.Y;

	if (FMath::Abs(DeltaY) != 2)
	{
		return;
	}

	EnPassantTarget = FBoardCoordinate(
		AppliedMove.From.X,
		AppliedMove.From.Y + (DeltaY / 2)
	);

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: EnPassantTarget set to X=%d Y=%d after PieceID=%d moved two squares."),
		EnPassantTarget.X,
		EnPassantTarget.Y,
		AppliedMove.MovingPieceID
	);
}

void AChessGameMode::EvaluatePostMoveMatchState()
{
	if (!IsValid(BoardManager))
	{
		CompleteMatch(EMatchEndReason::InternalError, EPlayerColor::None, EPlayerColor::None);
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: Match ended because BoardManager is invalid during post-move evaluation."));
		return;
	}

	FChessPosition Position;

	const bool bSnapshotBuilt = BuildMatchPosition(
		ActivePlayerColor,
		EnPassantTarget,
		Position
	);

	if (!bSnapshotBuilt)
	{
		CompleteMatch(EMatchEndReason::InternalError, EPlayerColor::None, EPlayerColor::None);

		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: Match ended because post-move position snapshot failed."));
		return;
	}

	if (FChessRulesEngine::IsCheckmate(Position, ActivePlayerColor))
	{
		CompleteMatch(EMatchEndReason::Checkmate, GetOppositePlayerColor(ActivePlayerColor), ActivePlayerColor);

		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessGameMode: Checkmate. LosingPlayer=%d WinningPlayer=%d."),
			static_cast<int32>(ActivePlayerColor),
			static_cast<int32>(GetOppositePlayerColor(ActivePlayerColor))
		);

		return;
	}

	if (FChessRulesEngine::IsStalemate(Position, ActivePlayerColor))
	{
		CompleteMatch(EMatchEndReason::Stalemate, EPlayerColor::None, EPlayerColor::None);

		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessGameMode: Stalemate. ActivePlayer=%d has no legal moves and is not in check."),
			static_cast<int32>(ActivePlayerColor)
		);

		return;
	}

	if (FChessRulesEngine::IsKingInCheck(Position, ActivePlayerColor))
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("ChessGameMode: Check. ActivePlayer=%d is in check."),
			static_cast<int32>(ActivePlayerColor)
		);
	}

	SetMatchState(EMatchState::WaitingForInput);
}

void AChessGameMode::CompleteMatch(const EMatchEndReason EndReason, const EPlayerColor WinningPlayerColor, const EPlayerColor LosingPlayerColor)
{
	CurrentMatchResult.EndReason = EndReason;
	CurrentMatchResult.WinningPlayerColor = WinningPlayerColor;
	CurrentMatchResult.LosingPlayerColor = LosingPlayerColor;

	EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	// Set GameOver before clearing selection so ClearSelection()
	// cannot transition the match back for WaitingForInput.
	SetMatchState(EMatchState::GameOver);
	ClearSelection();
	PublishNetworkSnapshot();

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Match completed. EndReason=%d Winner=%d Loser=%d."),
		static_cast<int32>(CurrentMatchResult.EndReason),
		static_cast<int32>(CurrentMatchResult.WinningPlayerColor),
		static_cast<int32>(CurrentMatchResult.LosingPlayerColor)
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

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Turn switched. ActivePlayer=%d."),
		static_cast<int32>(ActivePlayerColor)
	);
}

// Private helper for switching player duplicated in ChessRulesEngine
// Black moved -> White to Move
// White moved -> Black to Move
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

bool AChessGameMode::IsNetworkReady() const
{
 return GetNetMode() == NM_Standalone || (NetworkPlayers.Num() == 2 && !bNetworkDisconnected);
}

void AChessGameMode::PublishNetworkSnapshot()
{
 if (!IsValid(BoardManager)) return;
 AChessNetworkState* State = GetGameState<AChessNetworkState>();
 if (!State)
 {
  UE_LOG(LogTemp, Error, TEXT("Chess network: GameState must inherit AChessNetworkState."));
  return;
 }
 FChessNetworkSnapshot Next;
 if (!BuildMatchPosition(ActivePlayerColor, EnPassantTarget, Next.Position)) return;
 Next.Revision = State->Snapshot.Revision + 1;
 Next.MatchState = CurrentMatchState;
 Next.Result = CurrentMatchResult;
 Next.bReady = IsNetworkReady() && CurrentMatchState != EMatchState::Booting && CurrentMatchState != EMatchState::Setup;
 Next.bDisconnected = bNetworkDisconnected;
 Next.SelectedPieceID = SelectedPieceID;
 Next.AvailableMoves = CurrentAvailableMoves;
 State->Snapshot = MoveTemp(Next);
 if (GetNetMode() == NM_Standalone)
 {
  const auto* Player = Cast<AChessPlayerController>(GetWorld()->GetFirstPlayerController());
  if (auto* Audio = GetGameInstance()->GetSubsystem<UChessAudioManagerSubsystem>())
   Audio->PresentNetworkPosition(State->Snapshot.Position, SelectedPieceID, CurrentMatchResult,
    Player ? Player->GetAssignedPlayerColor() : EPlayerColor::White);
 }
 State->ForceNetUpdate();
}

void AChessGameMode::PostLogin(APlayerController* NewPlayer)
{
 Super::PostLogin(NewPlayer);
 AChessPlayerController* Player = Cast<AChessPlayerController>(NewPlayer);
 if (!Player || GetNetMode() == NM_Standalone) return;
 if (NetworkPlayers.Num() < 2 && !bNetworkDisconnected)
 {
  Player->SetAssignedPlayerColor(NetworkPlayers.IsEmpty() ? EPlayerColor::White : EPlayerColor::Black);
  NetworkPlayers.Add(Player);
  Player->ForceNetUpdate();
 }
 PublishNetworkSnapshot();
}

void AChessGameMode::Logout(AController* Exiting)
{
 if (AChessPlayerController* Player = Cast<AChessPlayerController>(Exiting))
 {
  if (NetworkPlayers.Remove(Player) > 0)
  {
   bNetworkDisconnected = true;
   SetMatchState(EMatchState::GameOver);
   ClearSelection();
   PublishNetworkSnapshot();
  }
 }
 Super::Logout(Exiting);
}

bool AChessGameMode::RequestNetworkInteraction(AChessPlayerController* Player, const FBoardCoordinate& Coordinate, int32 ExpectedRevision)
{
 const AChessNetworkState* State = GetGameState<AChessNetworkState>();
 if (!Player || !State || !State->Snapshot.bReady || !IsNetworkReady() ||
  !NetworkPlayers.Contains(Player) || Player->GetAssignedPlayerColor() != ActivePlayerColor ||
  ExpectedRevision != State->Snapshot.Revision || !Coordinate.IsValidBoardCoordinate()) return false;
 const bool bAccepted = RequestTileInteraction(Coordinate);
 PublishNetworkSnapshot();
 return bAccepted;
}

bool AChessGameMode::RequestNetworkResignation(AChessPlayerController* Player)
{
 return Player && IsNetworkReady() && NetworkPlayers.Contains(Player) && Resign(Player->GetAssignedPlayerColor());
}

// *************
// MATCH RULESET
// *************

bool AChessGameMode::BuildMatchPosition(
	const EPlayerColor PositionActivePlayer,
	const FBoardCoordinate& PositionEnPassantTarget,
	FChessPosition& OutPosition) const
{
	if (!IsValid(BoardManager)
		|| !BoardManager->BuildPositionSnapshot(PositionActivePlayer, PositionEnPassantTarget, OutPosition))
	{
		return false;
	}

	OutPosition.Ruleset = MatchRuleset;
	OutPosition.bFriendlyFire = bFriendlyFire;

	return true;
}

void AChessGameMode::SetMatchRuleset(const EChessRuleset NewRuleset)
{
	MatchRuleset = NewRuleset;
}

EChessRuleset AChessGameMode::GetMatchRuleset() const
{
	return MatchRuleset;
}

void AChessGameMode::SetFriendlyFireEnabled(const bool bEnabled)
{
	bFriendlyFire = bEnabled;
}

bool AChessGameMode::IsFriendlyFireEnabled() const
{
	return bFriendlyFire;
}

const FCombatResult& AChessGameMode::GetLastCombatResult() const
{
	return LastCombatResult;
}

// *****************
// COMPUTER OPPONENT
// *****************

bool AChessGameMode::IsComputerTurn() const
{
	return ComputerPlayerColor != EPlayerColor::None
		&& ActivePlayerColor == ComputerPlayerColor
		&& CurrentMatchState != EMatchState::GameOver;
}

EPlayerColor AChessGameMode::GetComputerPlayerColor() const
{
	return ComputerPlayerColor;
}

void AChessGameMode::ScheduleComputerMoveIfNeeded()
{
	if (!IsComputerTurn() || CurrentMatchState != EMatchState::WaitingForInput) return;

	GetWorldTimerManager().SetTimer(
		ComputerMoveTimerHandle,
		this,
		&AChessGameMode::PerformComputerMove,
		FMath::Max(0.01f, ComputerMoveDelaySeconds),
		false
	);
}

void AChessGameMode::PerformComputerMove()
{
	if (!IsComputerTurn() || CurrentMatchState != EMatchState::WaitingForInput || !CacheBoardManager()) return;

	FChessPosition Position;

	if (!BuildMatchPosition(ActivePlayerColor, EnPassantTarget, Position))
	{
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: Computer move failed. No position snapshot."));
		return;
	}

	FChessMove ChosenMove;

	if (!FChessAI::ChooseMove(Position, ComputerDifficulty, FMath::Rand(), ChosenMove))
	{
		// No legal move: checkmate/stalemate is already handled by post-move evaluation.
		UE_LOG(LogTemp, Warning, TEXT("ChessGameMode: Computer found no legal move."));
		return;
	}

	// Mirror a human selection so ExecuteApprovedMove's bookkeeping is identical.
	SelectedPieceID = ChosenMove.MovingPieceID;
	SelectedPieceCoordinate = ChosenMove.From;
	SetMatchState(EMatchState::PieceSelected);

	UE_LOG(
		LogTemp,
		Display,
		TEXT("ChessGameMode: Computer plays PieceID=%d (%d,%d)->(%d,%d)."),
		ChosenMove.MovingPieceID,
		ChosenMove.From.X,
		ChosenMove.From.Y,
		ChosenMove.To.X,
		ChosenMove.To.Y
	);

	if (!ExecuteApprovedMove(ChosenMove))
	{
		UE_LOG(LogTemp, Error, TEXT("ChessGameMode: Computer move was rejected by the board."));
		ClearSelection();
		CompleteMatch(EMatchEndReason::InternalError, EPlayerColor::None, EPlayerColor::None);
		PublishNetworkSnapshot();
	}
}
