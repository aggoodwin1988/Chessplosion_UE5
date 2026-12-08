// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Board/BoardTypes.h"
#include "ChessGameMode.generated.h"

// Forward Declarations
class ABoardManager;
class ABoardTileActor;
class AChessPlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChessCombatResolved, const FCombatResult&, CombatResult);

/**
 * Owns match flow, turn sequencing, selected-piece state, and high-level
 * requests b/w input, rules, and the board manager.
 */

UCLASS()
class CHESSPLOSION_API AChessGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AChessGameMode();
 virtual void PostLogin(APlayerController* NewPlayer) override;
 virtual void Logout(AController* Exiting) override;
 bool RequestNetworkInteraction(AChessPlayerController* Player, const FBoardCoordinate& Coordinate, int32 ExpectedRevision);
 bool RequestNetworkResignation(AChessPlayerController* Player);
private:
 UPROPERTY() TArray<TObjectPtr<AChessPlayerController>> NetworkPlayers;
 bool bNetworkDisconnected = false;
 bool IsNetworkReady() const;
 void PublishNetworkSnapshot();
 void StartDeferredMatch();
public:

	// ***********************
	// CONSTRUCTOR / LIFECYCLE
	// ***********************

protected:

	// Ensures the GameState is AChessNetworkState even if a Blueprint subclass
	// cleared or replaced GameStateClass, before the GameState is spawned.
	virtual void PreInitializeComponents() override;

	virtual void BeginPlay() override;

public:

	// **********
	// MATCH FLOW
	// **********

	UFUNCTION(BlueprintCallable, Category = "Chess|Match")
	bool StartNewMatch();

	UFUNCTION(BlueprintCallable, Category = "Chess|Match")
	bool RestartMatch();

	UFUNCTION(BlueprintCallable, Category = "Chess|Match")
	bool Resign(EPlayerColor ResigningPlayerColor);

	UFUNCTION(BlueprintCallable, Category = "Chess|Match")
	FChessMatchResult GetCurrentMatchResult() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Match")
	EPlayerColor GetActivePlayerColor() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Match")
	EMatchState GetCurrentMatchState() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Selection")
	int32 GetSelectedPieceID() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Selection")
	bool HasSelectedPiece() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Selection")
	FBoardCoordinate GetSelectedPieceCoordinate() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Selection")
	ABoardTileActor* GetBoardTileActorAtCoordinate(const FBoardCoordinate& Coordinate) const;

	UFUNCTION(BlueprintCallable, Category = "Chess|Selection")
	void ClearSelection();

	// Main title interaction entry point.
	// First click selects an active player piece.
	// Second click attempts to move to the clicked tile.

	UFUNCTION(BlueprintCallable, Category = "Chess|Input")
	bool RequestTileInteraction(const FBoardCoordinate& Coordinate);

	UFUNCTION(BlueprintCallable, Category = "Chess|Input")
	bool RequestSelectTile(const FBoardCoordinate& Coordinate);

	UFUNCTION(BlueprintCallable, Category = "Chess|Input")
	bool RequestMoveToTile(const FBoardCoordinate& Coordinate);

	// Chess-Plosion: picks the landing square while a Knight ricochet choice is
	// pending (match state ResolvingCombat). Any other square cancels the attack.
	UFUNCTION(BlueprintCallable, Category = "Chess|Input")
	bool RequestRicochetLanding(const FBoardCoordinate& Coordinate);

	// *******
	// RULESET
	// *******

	// Takes effect from the next move generated.
	UFUNCTION(BlueprintCallable, Category = "Chess|Rules")
	void SetMatchRuleset(EChessRuleset NewRuleset);

	UFUNCTION(BlueprintPure, Category = "Chess|Rules")
	EChessRuleset GetMatchRuleset() const;

	// Testing toggle: Rook piercing and explosions also hit the acting player's pieces.
	UFUNCTION(BlueprintCallable, Category = "Chess|Rules")
	void SetFriendlyFireEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Chess|Rules")
	bool IsFriendlyFireEnabled() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Combat")
	const FCombatResult& GetLastCombatResult() const;

	// Fires after a Chess-Plosion attack has been committed to the board, before
	// the turn switches. Presentation (VFX, audio, UI) should listen here.
	UPROPERTY(BlueprintAssignable, Category = "Chess|Combat")
	FOnChessCombatResolved OnCombatResolved;

	// *****************
	// COMPUTER OPPONENT
	// *****************

	// True while the computer is to move; human board input is ignored then.
	UFUNCTION(BlueprintPure, Category = "Chess|AI")
	bool IsComputerTurn() const;

	// None when both sides are human (hot-seat) or in network play.
	UFUNCTION(BlueprintPure, Category = "Chess|AI")
	EPlayerColor GetComputerPlayerColor() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Rules")
	const TArray<FChessMove>& GetCurrentAvailableMoves() const;

	UFUNCTION(BlueprintPure, Category = "Chess|Rules")
	bool IsCoordinateInCurrentMoves(const FBoardCoordinate& Coordinate) const;

	// NOTE: Provides presentation data w/o giving controller direct access to BoardManager
	UFUNCTION(BlueprintPure, Category = "Chess|Board")
	bool TryGetPieceStateAtCoordinate(const FBoardCoordinate& Coordinate, FChessPieceState& OutPieceState) const;

	// NOTE: Read-only temp position calculating legal attacks,
	// never modifies GameMode, BoardManager, selection or turn state.
	UFUNCTION(BlueprintPure, Category = "Chess|Inspection")
	bool GetInspectionAttackMoves(const FBoardCoordinate& Coordinate, TArray<FChessMove>& OutAttackMoves) const;

protected:

	// ****************
	// MATCH REFERENCES
	// ****************

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|References")
	TObjectPtr<ABoardManager> BoardManager = nullptr;

	// ***********
	// MATCH STATE
	// ***********

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Match")
	EMatchState CurrentMatchState = EMatchState::Booting;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Match")
	EPlayerColor ActivePlayerColor = EPlayerColor::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Match")
	FChessMatchResult CurrentMatchResult;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Selection")
	int32 SelectedPieceID = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Selection")
	FBoardCoordinate SelectedPieceCoordinate = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Rules")
	TArray<FChessMove> CurrentAvailableMoves;

	// INDEX_NONE/INDEX_NONE means no en-passant target is available.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Moves")
	FBoardCoordinate EnPassantTarget = FBoardCoordinate(INDEX_NONE, INDEX_NONE);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chess|Rules")
	EChessRuleset MatchRuleset = EChessRuleset::Chessplosion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chess|Rules")
	bool bFriendlyFire = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Combat")
	FCombatResult LastCombatResult;

	// Standalone only: when a difficulty is selected (difficulty menu, or the
	// default below), the side not assigned to the local player is the computer.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chess|AI")
	bool bEnableComputerOpponent = true;

	// Used when the difficulty menu has not chosen one. None = hot-seat play.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chess|AI")
	EDifficultyLevel DefaultComputerDifficulty = EDifficultyLevel::None;

	// Pause before the computer moves, so the human can follow the game.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chess|AI", meta = (ClampMin = "0.0"))
	float ComputerMoveDelaySeconds = 0.6f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|AI")
	EPlayerColor ComputerPlayerColor = EPlayerColor::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|AI")
	EDifficultyLevel ComputerDifficulty = EDifficultyLevel::None;

	FTimerHandle ComputerMoveTimerHandle;

	// Knight attack variants waiting for the player's landing choice.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess|Combat")
	TArray<FChessMove> PendingRicochetMoves;


private:
	
	// **********************
	// MATCH INTERNAL HELPERS
	// **********************

	bool CacheBoardManager();
	bool ExecuteApprovedMove(const FChessMove& Move);
	void ScheduleComputerMoveIfNeeded();
	void PerformComputerMove();
	bool BuildMatchPosition(EPlayerColor PositionActivePlayer, const FBoardCoordinate& PositionEnPassantTarget, FChessPosition& OutPosition) const;

	bool AssignPlayerColorsForCurrentMatch();

	bool GenerateMovesForPieceID(int32 PieceID, TArray<FChessMove>& OutMoves) const;

	const FChessMove* FindCurrentMoveToCoordinate(const FBoardCoordinate& Coordinate) const;

	void UpdateEnPassantTargetAfterMove(const FChessMove& AppliedMove);

	void EvaluatePostMoveMatchState();

	void SetMatchState(EMatchState NewMatchState);

	void CompleteMatch(EMatchEndReason EndReason, EPlayerColor WinningPlayerColor, EPlayerColor LosingPlayerColor);

	void SwitchTurn();

	static EPlayerColor GetOppositePlayerColor(EPlayerColor PlayerColor);

	static bool IsUnsetCoordinate(const FBoardCoordinate& Coordinate);

};
