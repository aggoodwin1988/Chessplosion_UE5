#include "Rules/ChessRulesEngine.h"

namespace ChessRulesPrivate
{

	// **************
	// KNIGHT OFFSETS
	// **************

	static constexpr int32 KnightOffsets[][2] =
	{
		/**
		* Knight Offsets:
		* Two squares along one axis.
		* One square along the other axis.
		*/

		{ 1, 2 },
		{ 2, 1 },
		{ 2, -1 },
		{ 1, -2 },
		{ -1, -2 },
		{ -2, -1 },
		{ -2, 1 },
		{ -1, 2 }
	};

	/**
	* constexpr:
	* Says these values are constant and can be established at compile time.
	* They do not change during play.
	*/
	static constexpr int32 KnightOffsetCount = UE_ARRAY_COUNT(KnightOffsets);

	// ***************
	// MOVE GENERATION
	// ***************


	/**
	* Validates the requested piece.
	*/

	bool IsPieceReadyForMoveGeneration(
		const FChessPosition& Position,
		const FChessPieceState& PieceState)
	{
		return PieceState.PieceID != INDEX_NONE
			&& PieceState.PieceType != EPieceType::None
			&& PieceState.PlayerColor != EPlayerColor::None
			&& PieceState.Coordinate.IsValidBoardCoordinate()
			&& PieceState.CurrentHealth > 0
			&& PieceState.bIsAlive
			&& Position.GetPieceIDAt(PieceState.Coordinate)
			== PieceState.PieceID;
	}


	// ******************
	// DESTINATION HELPER
	// ******************

	void TryAddMoveToDestination(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		const FBoardCoordinate& Destination,
		TArray<FChessMove>& OutMoves)
	{
		// Case 1: Move is outside Board edge
		if (!Destination.IsValidBoardCoordinate()) return;

		const int32 TargetPieceID = Position.GetPieceIDAt(Destination);

		FChessMove CandidateMove;
		CandidateMove.From = MovingPiece.Coordinate;
		CandidateMove.To = Destination;
		CandidateMove.MovingPieceID = MovingPiece.PieceID;

		// Case 2: Empty tile
		if (TargetPieceID == INDEX_NONE)
		{
			CandidateMove.MoveType = EChessMoveType::Move;
			OutMoves.Add(CandidateMove);

			return;
		}

		const FChessPieceState* TargetPiece = Position.FindPieceByID(TargetPieceID);

		// Case 3: Occupied tile
		if (TargetPiece == nullptr
			|| !TargetPiece->bIsAlive
			|| TargetPiece->CurrentHealth <= 0
			|| TargetPiece->PlayerColor == EPlayerColor::None
			|| TargetPiece->Coordinate != Destination) return;

		if (TargetPiece->PlayerColor == MovingPiece.PlayerColor) return;

		// Case 4: King exclusion
		// Executable chess moves never capture the King.
		// A separate attack-map and check system will determine whether
		// the King is threatened and whether the position is checkmate.
		if (TargetPiece->PieceType == EPieceType::King) return;

		CandidateMove.TargetPieceID = TargetPieceID;
		CandidateMove.MoveType = EChessMoveType::Attack;

		OutMoves.Add(CandidateMove);
	}

	// ***************
	// MOVE GENERATION
	// ***************

	void GenerateKnightMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		TArray<FChessMove>& OutMoves)
	{

		/** 
		* Reserve ensures enough arracy capacity is available without adding elements.
		* Prevents repeated memory allocation as moves are appended.
		*/
		OutMoves.Reserve(OutMoves.Num() + KnightOffsetCount);

		for (int32 OffsetIndex = 0; OffsetIndex < KnightOffsetCount; ++OffsetIndex)
		{
			const int32 DeltaX = KnightOffsets[OffsetIndex][0];

			const int32 DeltaY = KnightOffsets[OffsetIndex][1];

			const FBoardCoordinate Destination(MovingPiece.Coordinate.X + DeltaX, MovingPiece.Coordinate.Y + DeltaY);

			TryAddMoveToDestination(Position, MovingPiece, Destination, OutMoves);
		}
	}
} 

	// ******************
	// PUBLIC ENTRY POINT
	// ******************

bool FChessRulesEngine::GeneratePseudoLegalMovesForPiece(
	const FChessPosition& Position,
	int32 PieceID,
	TArray<FChessMove>& OutMoves)
{
	OutMoves.Reset();

	if (!Position.HasValidOccupancySize() || PieceID == INDEX_NONE) return false;

	const FChessPieceState* MovingPiece = Position.FindPieceByID(PieceID);

	if (MovingPiece == nullptr || !ChessRulesPrivate::IsPieceReadyForMoveGeneration(Position, *MovingPiece)) return false;

	switch (MovingPiece->PieceType)
	{
	case EPieceType::Knight:
			ChessRulesPrivate::GenerateKnightMoves(Position, *MovingPiece, OutMoves);
			return true;

		default:
			return false;
	}
}

// END