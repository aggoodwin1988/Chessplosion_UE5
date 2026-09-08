#include "Rules/ChessRulesEngine.h"

namespace ChessRulesPrivate
{

	constexpr int32 BoardMin = 0;
	constexpr int32 BoardMax = 7;

	bool IsCoordinateInBounds(const FBoardCoordinate& Coordinate)
	{
		return Coordinate.IsValidBoardCoordinate();
	}

	const FChessPieceState* FindPieceStateByID(
		const FChessPosition& Position,
		const int32 PieceID
	)
	{
		if (PieceID == INDEX_NONE) return nullptr;

		for (const FChessPieceState& PieceState : Position.Pieces)
		{
			if (PieceState.PieceID == PieceID) return &PieceState;
		}

		return nullptr;
	}

	bool IsEnemyPieceAtCoordinate(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		const FBoardCoordinate& Coordinate,
		int32& OutTargetPieceID
	)
	{
		OutTargetPieceID = INDEX_NONE;

		if (!IsCoordinateInBounds(Coordinate)) return false;

		const int32 TargetPieceID = Position.GetPieceIDAt(Coordinate);

		if (TargetPieceID == INDEX_NONE) return false;

		const FChessPieceState* TargetPiece = FindPieceStateByID(Position, TargetPieceID);

		if (TargetPiece == nullptr
			|| !TargetPiece->bIsAlive
			|| TargetPiece->PlayerColor == EPlayerColor::None
			|| TargetPiece->PlayerColor == MovingPiece.PlayerColor
			|| TargetPiece->PieceType == EPieceType::King)
		{
			return false;
		}

		OutTargetPieceID = TargetPieceID;
		return true;
	}

	void AddQuietMove(
		const FChessPieceState& MovingPiece,
		const FBoardCoordinate& TargetCoordinate,
		TArray<FChessMove>& OutMoves
	)
	{
		FChessMove Move;
		Move.MoveType = EChessMoveType::Move;
		Move.From = MovingPiece.Coordinate;
		Move.To = TargetCoordinate;
		Move.MovingPieceID = MovingPiece.PieceID;
		Move.TargetPieceID = INDEX_NONE;
		Move.PromotionPieceType = EPieceType::None;

		OutMoves.Add(Move);
	}

	void AddAttackMove(
		const FChessPieceState& MovingPiece,
		const FBoardCoordinate& TargetCoordinate,
		const int32 TargetPieceID,
		TArray<FChessMove>& OutMoves
	)
	{
		FChessMove Move;
		Move.MoveType = EChessMoveType::Attack;
		Move.From = MovingPiece.Coordinate;
		Move.To = TargetCoordinate;
		Move.MovingPieceID = MovingPiece.PieceID;
		Move.TargetPieceID = TargetPieceID;
		Move.PromotionPieceType = EPieceType::None;

		OutMoves.Add(Move);
	}

	int32 GetPawnForwardDirection(const EPlayerColor PlayerColor)
	{
		switch (PlayerColor)
		{
		case EPlayerColor::White:
			return -1;

		case EPlayerColor::Black:
			return 1;

		case EPlayerColor::None:
		default:
			return 0;
		}
	}

	int32 GetPawnStartingY(const EPlayerColor PlayerColor)
	{
		switch (PlayerColor)
		{
		case EPlayerColor::White:
			return 6;

		case EPlayerColor::Black:
			return 1;

		case EPlayerColor::None:
		default:
			return INDEX_NONE;
		}
	}

	// ****
	// PAWN
	// ****

	void GeneratePawnMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		TArray<FChessMove>& OutMoves)
	{
		const int32 ForwardDirection = GetPawnForwardDirection(MovingPiece.PlayerColor);

		if (ForwardDirection == 0) return;

		const FBoardCoordinate OneStepForward(
			MovingPiece.Coordinate.X,
			MovingPiece.Coordinate.Y + ForwardDirection
		);

		if (OneStepForward.IsValidBoardCoordinate()
			&& Position.GetPieceIDAt(OneStepForward) == INDEX_NONE)
		{
			AddQuietMove(MovingPiece, OneStepForward, OutMoves);

			const int32 StartingY = GetPawnStartingY(MovingPiece.PlayerColor);

			const FBoardCoordinate TwoStepsForward(
				MovingPiece.Coordinate.X,
				MovingPiece.Coordinate.Y + ForwardDirection * 2
			);

			if (!MovingPiece.bHasMoved
				&& MovingPiece.Coordinate.Y == StartingY
				&& TwoStepsForward.IsValidBoardCoordinate()
				&& Position.GetPieceIDAt(TwoStepsForward) == INDEX_NONE)
			{
				AddQuietMove(MovingPiece, TwoStepsForward, OutMoves);
			}
		}

		for (const int32 DeltaX : { -1, 1 })
		{
			const FBoardCoordinate CaptureCoordinate(
				MovingPiece.Coordinate.X + DeltaX,
				MovingPiece.Coordinate.Y + ForwardDirection
			);

			int32 TargetPieceID = INDEX_NONE;

			if (IsEnemyPieceAtCoordinate(
				Position,
				MovingPiece,
				CaptureCoordinate,
				TargetPieceID
			))
			{
				AddAttackMove(
					MovingPiece,
					CaptureCoordinate,
					TargetPieceID,
					OutMoves
				);
			}
		}

		// Promotion and En Passant are intentionally deferred.
	}

	// ******
	// KNIGHT
	// ******

	void GenerateKnightMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		TArray<FChessMove>& OutMoves)
	{
		const FIntPoint KnightOffsets[] =
		{
		FIntPoint(1, 2),
		FIntPoint(2, 1),
		FIntPoint(2, -1),
		FIntPoint(1, -2),
		FIntPoint(-1, -2),
		FIntPoint(-2, -1),
		FIntPoint(-2, 1),
		FIntPoint(-1, 2)
		};

		for (const FIntPoint& Offset : KnightOffsets)
		{
			const FBoardCoordinate CandidateCoordinate(
				MovingPiece.Coordinate.X + Offset.X,
				MovingPiece.Coordinate.Y + Offset.Y
			);

			if (!CandidateCoordinate.IsValidBoardCoordinate()) continue;

			const int32 OccupyingPieceID = Position.GetPieceIDAt(CandidateCoordinate);

			if (OccupyingPieceID == INDEX_NONE)
			{
				AddQuietMove(MovingPiece, CandidateCoordinate, OutMoves);
				continue;
			}

			int32 TargetPieceID = INDEX_NONE;

			if (IsEnemyPieceAtCoordinate(
				Position,
				MovingPiece,
				CandidateCoordinate,
				TargetPieceID
			))
			{
				AddAttackMove(
					MovingPiece,
					CandidateCoordinate,
					TargetPieceID,
					OutMoves
				);
			}
		}
	}

	// *******
	// SLIDING
	// *******

	void GenerateSlidingMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		const TArray<FIntPoint>& Directions,
		TArray<FChessMove>& OutMoves)
	{
		for (const FIntPoint& Direction : Directions)
		{
			FBoardCoordinate CandidateCoordinate(
				MovingPiece.Coordinate.X + Direction.X,
				MovingPiece.Coordinate.Y + Direction.Y
			);

			while (CandidateCoordinate.IsValidBoardCoordinate())
			{
				const int32 OccupyingPieceID = Position.GetPieceIDAt(CandidateCoordinate);

				if (OccupyingPieceID == INDEX_NONE)
				{
					AddQuietMove(MovingPiece, CandidateCoordinate, OutMoves);

					CandidateCoordinate.X += Direction.X;
					CandidateCoordinate.Y += Direction.Y;
					continue;
				}

				int32 TargetPieceID = INDEX_NONE;

				if (IsEnemyPieceAtCoordinate(
					Position,
					MovingPiece,
					CandidateCoordinate,
					TargetPieceID
				))
				{
					AddAttackMove(
						MovingPiece,
						CandidateCoordinate,
						TargetPieceID,
						OutMoves
					);
				}

				// Any occupied square blocks further sliding, friendly or enemy
				break;
			}
		}
	}

	// ****
	// ROOK
	// ****

	void GenerateRookMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		TArray<FChessMove>& OutMoves)
	{
		const TArray<FIntPoint> Directions =
		{
			FIntPoint(1,0),
			FIntPoint(-1,0),
			FIntPoint(0,1),
			FIntPoint(0,-1)
		};

		GenerateSlidingMoves(Position, MovingPiece, Directions, OutMoves);
	}

	// ******
	// BISHOP
	// ******

	void GenerateBishopMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		TArray<FChessMove>& OutMoves)
	{
		const TArray<FIntPoint> Directions =
		{
			FIntPoint(1,1),
			FIntPoint(1,-1),
			FIntPoint(-1,1),
			FIntPoint(-1,-1)
		};

		GenerateSlidingMoves(Position, MovingPiece, Directions, OutMoves);
	}

	// ****
	// KING
	// ****

	void GenerateKingMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		TArray<FChessMove>& OutMoves)
	{
		const FIntPoint KingOffsets[] =
		{
			FIntPoint(1, 0),
			FIntPoint(-1, 0),
			FIntPoint(0, 1),
			FIntPoint(0, -1),
			FIntPoint(1, 1),
			FIntPoint(1, -1),
			FIntPoint(-1, 1),
			FIntPoint(-1, -1)
		};

		for (const FIntPoint& Offset : KingOffsets)
		{
			const FBoardCoordinate CandidateCoordinate(
				MovingPiece.Coordinate.X + Offset.X,
				MovingPiece.Coordinate.Y + Offset.Y
			);

			if (!CandidateCoordinate.IsValidBoardCoordinate()) continue;

			const int32 OccupyingPieceID = Position.GetPieceIDAt(CandidateCoordinate);

			if (OccupyingPieceID == INDEX_NONE)
			{
				AddQuietMove(MovingPiece, CandidateCoordinate, OutMoves);
				continue;
			}

			int32 TargetPieceID = INDEX_NONE;

			if (IsEnemyPieceAtCoordinate(
				Position,
				MovingPiece,
				CandidateCoordinate,
				TargetPieceID
			))
			{
				AddAttackMove(
					MovingPiece,
					CandidateCoordinate,
					TargetPieceID,
					OutMoves
				);
			}
		}

		// Castling is intentionally deferred.
	}

	// *****
	// QUEEN
	// *****

	void GenerateQueenMoves(
		const FChessPosition& Position,
		const FChessPieceState& MovingPiece,
		TArray<FChessMove>& OutMoves)
	{
		const TArray<FIntPoint> Directions =
		{
			FIntPoint(1, 0),
			FIntPoint(-1, 0),
			FIntPoint(0, 1),
			FIntPoint(0, -1),
			FIntPoint(1, 1),
			FIntPoint(1, -1),
			FIntPoint(-1, 1),
			FIntPoint(-1, -1)
		};

		GenerateSlidingMoves(Position, MovingPiece, Directions, OutMoves);
	}
}

bool FChessRulesEngine::GeneratePseudoLegalMovesForPiece(
	const FChessPosition& Position,
	int32 PieceID,
	TArray<FChessMove>& OutMoves)
{
	OutMoves.Empty();

	if (PieceID == INDEX_NONE) return false;

	const FChessPieceState* MovingPiece =
		ChessRulesPrivate::FindPieceStateByID(Position, PieceID);

	if (MovingPiece == nullptr
		|| !MovingPiece->bIsAlive
		|| MovingPiece->PieceType == EPieceType::None
		|| MovingPiece->PlayerColor == EPlayerColor::None
		|| MovingPiece->PlayerColor != Position.ActivePlayer)
	{
		return false;
	}

	switch (MovingPiece->PieceType)
	{
	case EPieceType::Pawn:
		ChessRulesPrivate::GeneratePawnMoves(Position, *MovingPiece, OutMoves);
		return true;

	case EPieceType::Knight:
		ChessRulesPrivate::GenerateKnightMoves(Position, *MovingPiece, OutMoves);
		return true;

	case EPieceType::Bishop:
		ChessRulesPrivate::GenerateBishopMoves(Position, *MovingPiece, OutMoves);
		return true;

	case EPieceType::Rook:
		ChessRulesPrivate::GenerateRookMoves(Position, *MovingPiece, OutMoves);
		return true;

	case EPieceType::Queen:
		ChessRulesPrivate::GenerateQueenMoves(Position, *MovingPiece, OutMoves);
		return true;

	case EPieceType::King:
		ChessRulesPrivate::GenerateKingMoves(Position, *MovingPiece, OutMoves);
		return true;

	case EPieceType::None:
	default:
		return false;
	}
}

// END