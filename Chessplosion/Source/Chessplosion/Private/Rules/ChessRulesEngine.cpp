#include "Rules/ChessRulesEngine.h"
#include "Rules/ChessCombatResolver.h"

namespace ChessRulesPrivate
{

	constexpr int32 BoardMin = 0;
	constexpr int32 BoardMax = 7;

	bool IsCoordinateInBounds(const FBoardCoordinate& Coordinate)
	{
		return Coordinate.IsValidBoardCoordinate();
	}

	bool IsUnsetCoordinate(const FBoardCoordinate& Coordinate)
	{
		return Coordinate.X == INDEX_NONE && Coordinate.Y == INDEX_NONE;
	}

	// Private helper for switching player duplicated from ChessGameMode
	// Black moved -> White to Move
	// White moved -> Black to Move
	EPlayerColor GetOppositePlayerColor(EPlayerColor PlayerColor)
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

	int32 FindPieceIndexByID(
		const FChessPosition& Position,
		const int32 PieceID
	)
	{
		if (PieceID == INDEX_NONE) return INDEX_NONE;

		for (int32 PieceIndex = 0; PieceIndex < Position.Pieces.Num(); ++PieceIndex)
		{
			if (Position.Pieces[PieceIndex].PieceID == PieceID) return PieceIndex;
		}

		return INDEX_NONE;
	}

	const FChessPieceState* FindKingForPlayer(
		const FChessPosition& Position,
		const EPlayerColor PlayerColor
	)
	{
		if (PlayerColor == EPlayerColor::None) return nullptr;

		for (const FChessPieceState& PieceState : Position.Pieces)
		{
			if (PieceState.bIsAlive
				&& PieceState.PlayerColor == PlayerColor
				&& PieceState.PieceType == EPieceType::King
				) return &PieceState;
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

	// *******
	// HELPERS
	// *******

	bool IsValidPromotionPieceType(const EPieceType PieceType)
	{
		return PieceType == EPieceType::Queen
			|| PieceType == EPieceType::Rook
			|| PieceType == EPieceType::Bishop
			|| PieceType == EPieceType::Knight;
	}

	bool IsPawnPromotionRank(const EPlayerColor PlayerColor, const int32 TargetY)
	{
		switch (PlayerColor)
		{
		case EPlayerColor::White:
			return TargetY == 0;

		case EPlayerColor::Black:
			return TargetY == ChessBoardConstants::Height - 1;

		case EPlayerColor::None:
		default:
			return false;
		}
	}

	const FChessPieceState* FindPieceStateAtCoordinate(
		const FChessPosition& Position,
		const FBoardCoordinate& Coordinate
	)
	{
		if (!Coordinate.IsValidBoardCoordinate())
		{
			return nullptr;
		}

		const int32 PieceID = Position.GetPieceIDAt(Coordinate);

		if (PieceID == INDEX_NONE)
		{
			return nullptr;
		}

		return FindPieceStateByID(Position, PieceID);
	}

	void AddPromotionMove(
		const FChessPieceState& MovingPiece,
		const FBoardCoordinate& TargetCoordinate,
		const EChessMoveType MoveType,
		const int32 TargetPieceID,
		const EPieceType PromotionPieceType,
		TArray<FChessMove>& OutMoves
	)
	{
		if (!IsValidPromotionPieceType(PromotionPieceType))
		{
			return;
		}

		if (MoveType != EChessMoveType::Promotion
			&& MoveType != EChessMoveType::PromotionAttack)
		{
			return;
		}

		FChessMove Move;
		Move.MoveType = MoveType;
		Move.From = MovingPiece.Coordinate;
		Move.To = TargetCoordinate;
		Move.MovingPieceID = MovingPiece.PieceID;
		Move.TargetPieceID = TargetPieceID;
		Move.PromotionPieceType = PromotionPieceType;

		OutMoves.Add(Move);
	}

	void AddEnPassantMove(
		const FChessPieceState& MovingPiece,
		const FBoardCoordinate& TargetCoordinate,
		const int32 CapturedPawnID,
		TArray<FChessMove>& OutMoves
	)
	{
		FChessMove Move;
		Move.MoveType = EChessMoveType::EnPassant;
		Move.From = MovingPiece.Coordinate;
		Move.To = TargetCoordinate;
		Move.MovingPieceID = MovingPiece.PieceID;
		Move.TargetPieceID = CapturedPawnID;
		Move.PromotionPieceType = EPieceType::None;

		OutMoves.Add(Move);
	}

	void AddCastlingMove(
		const FChessPieceState& KingPiece,
		const FBoardCoordinate& KingTargetCoordinate,
		const int32 RookPieceID,
		const EChessMoveType MoveType,
		TArray<FChessMove>& OutMoves
	)
	{
		if (MoveType != EChessMoveType::CastleKingSide
			&& MoveType != EChessMoveType::CastleQueenSide)
		{
			return;
		}

		FChessMove Move;
		Move.MoveType = MoveType;
		Move.From = KingPiece.Coordinate;
		Move.To = KingTargetCoordinate;
		Move.MovingPieceID = KingPiece.PieceID;
		Move.TargetPieceID = RookPieceID;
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

		if (ForwardDirection == 0)
		{
			return;
		}

		const FBoardCoordinate OneStepForward(
			MovingPiece.Coordinate.X,
			MovingPiece.Coordinate.Y + ForwardDirection
		);

		if (OneStepForward.IsValidBoardCoordinate()
			&& Position.GetPieceIDAt(OneStepForward) == INDEX_NONE)
		{
			if (IsPawnPromotionRank(MovingPiece.PlayerColor, OneStepForward.Y))
			{
				// First implementation: auto-promote to Queen.
				// UI-driven underpromotion can be added later.
				AddPromotionMove(
					MovingPiece,
					OneStepForward,
					EChessMoveType::Promotion,
					INDEX_NONE,
					EPieceType::Queen,
					OutMoves
				);
			}
			else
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
		}

		// Chess-Plosion: pawns may also attack the enemy piece directly ahead.
		// Damage scales with column size; Kings are never attacked this way.
		if (Position.IsChessplosion())
		{
			int32 ForwardTargetID = INDEX_NONE;

			if (IsEnemyPieceAtCoordinate(Position, MovingPiece, OneStepForward, ForwardTargetID))
			{
				if (IsPawnPromotionRank(MovingPiece.PlayerColor, OneStepForward.Y))
				{
					AddPromotionMove(
						MovingPiece,
						OneStepForward,
						EChessMoveType::PromotionAttack,
						ForwardTargetID,
						EPieceType::Queen,
						OutMoves
					);
				}
				else
				{
					AddAttackMove(MovingPiece, OneStepForward, ForwardTargetID, OutMoves);
				}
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
				if (IsPawnPromotionRank(MovingPiece.PlayerColor, CaptureCoordinate.Y))
				{
					AddPromotionMove(
						MovingPiece,
						CaptureCoordinate,
						EChessMoveType::PromotionAttack,
						TargetPieceID,
						EPieceType::Queen,
						OutMoves
					);
				}
				else
				{
					AddAttackMove(
						MovingPiece,
						CaptureCoordinate,
						TargetPieceID,
						OutMoves
					);
				}
			}

			// En passant: pawn moves diagonally into the temporary en-passant target,
			// capturing the pawn beside it rather than a piece on the target square.
			if (!IsUnsetCoordinate(Position.EnPassantTarget)
				&& Position.EnPassantTarget.IsValidBoardCoordinate()
				&& CaptureCoordinate == Position.EnPassantTarget
				&& Position.GetPieceIDAt(Position.EnPassantTarget) == INDEX_NONE)
			{
				const FBoardCoordinate CapturedPawnCoordinate(
					Position.EnPassantTarget.X,
					MovingPiece.Coordinate.Y
				);

				const FChessPieceState* CapturedPawn =
					FindPieceStateAtCoordinate(Position, CapturedPawnCoordinate);

				if (CapturedPawn != nullptr
					&& CapturedPawn->bIsAlive
					&& CapturedPawn->PieceType == EPieceType::Pawn
					&& CapturedPawn->PlayerColor != EPlayerColor::None
					&& CapturedPawn->PlayerColor != MovingPiece.PlayerColor)
				{
					AddEnPassantMove(
						MovingPiece,
						Position.EnPassantTarget,
						CapturedPawn->PieceID,
						OutMoves
					);
				}
			}
		}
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

	// ****
	// KING
	// ****

	bool IsClearBetweenCoordinatesOnRank(
		const FChessPosition& Position,
		const FBoardCoordinate& A,
		const FBoardCoordinate& B
	)
	{
		if (!A.IsValidBoardCoordinate()
			|| !B.IsValidBoardCoordinate()
			|| A.Y != B.Y)
		{
			return false;
		}

		const int32 MinX = FMath::Min(A.X, B.X) + 1;
		const int32 MaxX = FMath::Max(A.X, B.X) - 1;

		for (int32 X = MinX; X <= MaxX; ++X)
		{
			if (Position.GetPieceIDAt(FBoardCoordinate(X, A.Y)) != INDEX_NONE)
			{
				return false;
			}
		}

		return true;
	}

	bool AreKingTravelSquaresSafeForCastling(
		const FChessPosition& Position,
		const FChessPieceState& KingPiece,
		const FBoardCoordinate& KingTargetCoordinate
	)
	{
		if (!KingPiece.Coordinate.IsValidBoardCoordinate()
			|| !KingTargetCoordinate.IsValidBoardCoordinate()
			|| KingPiece.Coordinate.Y != KingTargetCoordinate.Y)
		{
			return false;
		}

		const EPlayerColor EnemyColor = GetOppositePlayerColor(KingPiece.PlayerColor);

		if (EnemyColor == EPlayerColor::None)
		{
			return false;
		}

		const int32 StepX = KingTargetCoordinate.X > KingPiece.Coordinate.X
			? 1
			: -1;

		for (int32 X = KingPiece.Coordinate.X; ; X += StepX)
		{
			const FBoardCoordinate CheckCoordinate(X, KingPiece.Coordinate.Y);

			if (FChessRulesEngine::IsSquareAttacked(
				Position,
				CheckCoordinate,
				EnemyColor
			))
			{
				return false;
			}

			if (X == KingTargetCoordinate.X)
			{
				break;
			}
		}

		return true;
	}

	void TryAddCastlingMove(
		const FChessPosition& Position,
		const FChessPieceState& KingPiece,
		const EChessMoveType CastlingMoveType,
		const FBoardCoordinate& RookStartCoordinate,
		const FBoardCoordinate& KingTargetCoordinate,
		TArray<FChessMove>& OutMoves
	)
	{
		if (KingPiece.PieceType != EPieceType::King
			|| KingPiece.bHasMoved
			|| KingPiece.PlayerColor == EPlayerColor::None
			|| CastlingMoveType == EChessMoveType::None)
		{
			return;
		}

		const FChessPieceState* RookPiece =
			FindPieceStateAtCoordinate(Position, RookStartCoordinate);

		if (RookPiece == nullptr
			|| !RookPiece->bIsAlive
			|| RookPiece->PieceType != EPieceType::Rook
			|| RookPiece->PlayerColor != KingPiece.PlayerColor
			|| RookPiece->bHasMoved)
		{
			return;
		}

		if (!IsClearBetweenCoordinatesOnRank(
			Position,
			KingPiece.Coordinate,
			RookStartCoordinate
		))
		{
			return;
		}

		if (!AreKingTravelSquaresSafeForCastling(
			Position,
			KingPiece,
			KingTargetCoordinate
		))
		{
			return;
		}

		AddCastlingMove(
			KingPiece,
			KingTargetCoordinate,
			RookPiece->PieceID,
			CastlingMoveType,
			OutMoves
		);
	}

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

			if (!CandidateCoordinate.IsValidBoardCoordinate())
			{
				continue;
			}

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

		// Current logical convention:
		// King starts at X=3.
		// "Kingside" uses the rook at X=0, King 3 -> 1, Rook 0 -> 2.
		// "Queenside" uses the rook at X=7, King 3 -> 5, Rook 7 -> 4.
		if (MovingPiece.Coordinate.X == 3)
		{
			const int32 BackRankY = MovingPiece.Coordinate.Y;

			TryAddCastlingMove(
				Position,
				MovingPiece,
				EChessMoveType::CastleKingSide,
				FBoardCoordinate(0, BackRankY),
				FBoardCoordinate(1, BackRankY),
				OutMoves
			);

			TryAddCastlingMove(
				Position,
				MovingPiece,
				EChessMoveType::CastleQueenSide,
				FBoardCoordinate(7, BackRankY),
				FBoardCoordinate(5, BackRankY),
				OutMoves
			);
		}
	}

	bool ApplyMoveToPositionForSimulation(
		const FChessPosition& SourcePosition,
		const FChessMove& Move,
		FChessPosition& OutSimulatedPosition
	)
	{
		OutSimulatedPosition = SourcePosition;

		if (!OutSimulatedPosition.HasValidOccupancySize()
			|| Move.MovingPieceID == INDEX_NONE
			|| !Move.From.IsValidBoardCoordinate()
			|| !Move.To.IsValidBoardCoordinate()
			|| Move.From == Move.To)
		{
			return false;
		}

		if (OutSimulatedPosition.GetPieceIDAt(Move.From) != Move.MovingPieceID)
		{
			return false;
		}

		const int32 FromSquareIndex = Move.From.ToSquareIndex();
		const int32 ToSquareIndex = Move.To.ToSquareIndex();

		if (!OutSimulatedPosition.OccupancyBySquare.IsValidIndex(FromSquareIndex)
			|| !OutSimulatedPosition.OccupancyBySquare.IsValidIndex(ToSquareIndex))
		{
			return false;
		}

		auto RemovePieceFromSimulatedPosition =
			[&OutSimulatedPosition](const int32 PieceID) -> bool
			{
				if (PieceID == INDEX_NONE)
				{
					return false;
				}

				const int32 PieceIndex =
					ChessRulesPrivate::FindPieceIndexByID(OutSimulatedPosition, PieceID);

				if (PieceIndex == INDEX_NONE)
				{
					return false;
				}

				OutSimulatedPosition.Pieces.RemoveAt(PieceIndex);
				return true;
			};

		switch (Move.MoveType)
		{
		case EChessMoveType::Move:
		{
			if (OutSimulatedPosition.GetPieceIDAt(Move.To) != INDEX_NONE
				|| Move.TargetPieceID != INDEX_NONE
				|| Move.PromotionPieceType != EPieceType::None)
			{
				return false;
			}

			break;
		}

		case EChessMoveType::Attack:
		{
			if (Move.TargetPieceID == INDEX_NONE
				|| Move.PromotionPieceType != EPieceType::None
				|| OutSimulatedPosition.GetPieceIDAt(Move.To) != Move.TargetPieceID)
			{
				return false;
			}

			if (!RemovePieceFromSimulatedPosition(Move.TargetPieceID))
			{
				return false;
			}

			break;
		}

		case EChessMoveType::Promotion:
		{
			if (Move.TargetPieceID != INDEX_NONE
				|| OutSimulatedPosition.GetPieceIDAt(Move.To) != INDEX_NONE
				|| !ChessRulesPrivate::IsValidPromotionPieceType(Move.PromotionPieceType))
			{
				return false;
			}

			break;
		}

		case EChessMoveType::PromotionAttack:
		{
			if (Move.TargetPieceID == INDEX_NONE
				|| OutSimulatedPosition.GetPieceIDAt(Move.To) != Move.TargetPieceID
				|| !ChessRulesPrivate::IsValidPromotionPieceType(Move.PromotionPieceType))
			{
				return false;
			}

			if (!RemovePieceFromSimulatedPosition(Move.TargetPieceID))
			{
				return false;
			}

			break;
		}

		case EChessMoveType::EnPassant:
		{
			if (Move.TargetPieceID == INDEX_NONE
				|| Move.PromotionPieceType != EPieceType::None
				|| OutSimulatedPosition.GetPieceIDAt(Move.To) != INDEX_NONE)
			{
				return false;
			}

			const FBoardCoordinate CapturedPawnCoordinate(
				Move.To.X,
				Move.From.Y
			);

			if (!CapturedPawnCoordinate.IsValidBoardCoordinate()
				|| OutSimulatedPosition.GetPieceIDAt(CapturedPawnCoordinate) != Move.TargetPieceID)
			{
				return false;
			}

			const int32 CapturedPawnSquareIndex = CapturedPawnCoordinate.ToSquareIndex();

			if (!OutSimulatedPosition.OccupancyBySquare.IsValidIndex(CapturedPawnSquareIndex))
			{
				return false;
			}

			if (!RemovePieceFromSimulatedPosition(Move.TargetPieceID))
			{
				return false;
			}

			OutSimulatedPosition.OccupancyBySquare[CapturedPawnSquareIndex] = INDEX_NONE;
			break;
		}

		case EChessMoveType::CastleKingSide:
		case EChessMoveType::CastleQueenSide:
		{
			if (Move.TargetPieceID == INDEX_NONE
				|| Move.PromotionPieceType != EPieceType::None
				|| OutSimulatedPosition.GetPieceIDAt(Move.To) != INDEX_NONE)
			{
				return false;
			}

			const int32 RookPieceIndex =
				ChessRulesPrivate::FindPieceIndexByID(
					OutSimulatedPosition,
					Move.TargetPieceID
				);

			if (RookPieceIndex == INDEX_NONE)
			{
				return false;
			}

			FChessPieceState& RookPiece =
				OutSimulatedPosition.Pieces[RookPieceIndex];

			if (RookPiece.PieceType != EPieceType::Rook
				|| RookPiece.PlayerColor == EPlayerColor::None
				|| RookPiece.bHasMoved
				|| !RookPiece.Coordinate.IsValidBoardCoordinate())
			{
				return false;
			}

			const FBoardCoordinate RookFrom = RookPiece.Coordinate;
			const FBoardCoordinate RookTo(
				Move.MoveType == EChessMoveType::CastleKingSide ? 2 : 4,
				Move.From.Y
			);

			if (!RookTo.IsValidBoardCoordinate()
				|| OutSimulatedPosition.GetPieceIDAt(RookFrom) != Move.TargetPieceID
				|| OutSimulatedPosition.GetPieceIDAt(RookTo) != INDEX_NONE)
			{
				return false;
			}

			const int32 RookFromSquareIndex = RookFrom.ToSquareIndex();
			const int32 RookToSquareIndex = RookTo.ToSquareIndex();

			if (!OutSimulatedPosition.OccupancyBySquare.IsValidIndex(RookFromSquareIndex)
				|| !OutSimulatedPosition.OccupancyBySquare.IsValidIndex(RookToSquareIndex))
			{
				return false;
			}

			const int32 MovingPieceIndex =
				ChessRulesPrivate::FindPieceIndexByID(
					OutSimulatedPosition,
					Move.MovingPieceID
				);

			if (MovingPieceIndex == INDEX_NONE)
			{
				return false;
			}

			OutSimulatedPosition.OccupancyBySquare[FromSquareIndex] = INDEX_NONE;
			OutSimulatedPosition.OccupancyBySquare[RookFromSquareIndex] = INDEX_NONE;
			OutSimulatedPosition.OccupancyBySquare[ToSquareIndex] = Move.MovingPieceID;
			OutSimulatedPosition.OccupancyBySquare[RookToSquareIndex] = Move.TargetPieceID;

			FChessPieceState& KingPiece =
				OutSimulatedPosition.Pieces[MovingPieceIndex];

			KingPiece.Coordinate = Move.To;
			KingPiece.bHasMoved = true;

			RookPiece.Coordinate = RookTo;
			RookPiece.bHasMoved = true;

			return true;
		}

		case EChessMoveType::None:
		default:
			return false;
		}

		const int32 MovingPieceIndex =
			ChessRulesPrivate::FindPieceIndexByID(
				OutSimulatedPosition,
				Move.MovingPieceID
			);

		if (MovingPieceIndex == INDEX_NONE)
		{
			return false;
		}

		OutSimulatedPosition.OccupancyBySquare[FromSquareIndex] = INDEX_NONE;
		OutSimulatedPosition.OccupancyBySquare[ToSquareIndex] = Move.MovingPieceID;

		FChessPieceState& MovingPiece =
			OutSimulatedPosition.Pieces[MovingPieceIndex];

		MovingPiece.Coordinate = Move.To;
		MovingPiece.bHasMoved = true;

		if (Move.MoveType == EChessMoveType::Promotion
			|| Move.MoveType == EChessMoveType::PromotionAttack)
		{
			MovingPiece.PieceType = Move.PromotionPieceType;
		}

		return true;
	}

	bool DoesSlidingPieceAttackSquare(
		const FChessPosition& Position,
		const FChessPieceState& AttackingPiece,
		const FBoardCoordinate& TargetCoordinate,
		const TArray<FIntPoint>& Directions
	)
	{
		for (const FIntPoint& Direction : Directions)
		{
			FBoardCoordinate CandidateCoordinate(
				AttackingPiece.Coordinate.X + Direction.X,
				AttackingPiece.Coordinate.Y + Direction.Y
			);

			while (CandidateCoordinate.IsValidBoardCoordinate())
			{
				if (CandidateCoordinate == TargetCoordinate) return true;

				if (Position.GetPieceIDAt(CandidateCoordinate) != INDEX_NONE) break;

				CandidateCoordinate.X += Direction.X;
				CandidateCoordinate.Y += Direction.Y;
			}
		}

		return false;
	}

	bool DoesPieceAttackSquare(
		const FChessPosition& Position,
		const FChessPieceState& AttackingPiece,
		const FBoardCoordinate& TargetCoordinate
	)
	{
		if (!AttackingPiece.bIsAlive
			|| AttackingPiece.PlayerColor == EPlayerColor::None
			|| !AttackingPiece.Coordinate.IsValidBoardCoordinate()
			|| !TargetCoordinate.IsValidBoardCoordinate()
			) return false;

		const int32 DeltaX = TargetCoordinate.X - AttackingPiece.Coordinate.X;
		const int32 DeltaY = TargetCoordinate.Y - AttackingPiece.Coordinate.Y;

		switch (AttackingPiece.PieceType)
		{
		case EPieceType::Pawn:
		{
			const int32 ForwardDirection = ChessRulesPrivate::GetPawnForwardDirection(AttackingPiece.PlayerColor);

			return ForwardDirection != 0
				&& DeltaY == ForwardDirection
				&& FMath::Abs(DeltaX) == 1;
		}
		case EPieceType::Knight:
		{
			const int32 AbsDeltaX = FMath::Abs(DeltaX);
			const int32 AbsDeltaY = FMath::Abs(DeltaY);

			return (AbsDeltaX == 1 && AbsDeltaY == 2)
				|| (AbsDeltaX == 2 && AbsDeltaY == 1);
		}

		case EPieceType::Bishop:
		{
			const TArray<FIntPoint> BishopDirections =
			{
				FIntPoint(1, 1),
				FIntPoint(1, -1),
				FIntPoint(-1, 1),
				FIntPoint(-1, -1)
			};

			return DoesSlidingPieceAttackSquare(
				Position,
				AttackingPiece,
				TargetCoordinate,
				BishopDirections
			);
		}

		case EPieceType::Rook:
		{
			const TArray<FIntPoint> RookDirections =
			{
				FIntPoint(1, 0),
				FIntPoint(-1, 0),
				FIntPoint(0, 1),
				FIntPoint(0, -1)
			};

			return DoesSlidingPieceAttackSquare(
				Position,
				AttackingPiece,
				TargetCoordinate,
				RookDirections
			);
		}

		case EPieceType::Queen:
		{
			const TArray<FIntPoint> QueenDirections =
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

			return DoesSlidingPieceAttackSquare(
				Position,
				AttackingPiece,
				TargetCoordinate,
				QueenDirections
			);
		}

		case EPieceType::King:
			return FMath::Abs(DeltaX) <= 1
				&& FMath::Abs(DeltaY) <= 1
				&& !(DeltaX == 0 && DeltaY == 0);

		case EPieceType::None:
		default:
			return false;
		}
	}

} // END NAMESPACE ChessRulesPrivate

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

bool FChessRulesEngine::GenerateLegalMovesForPiece(
	const FChessPosition& Position,
	int32 PieceID,
	TArray<FChessMove>& OutMoves
)
{
	OutMoves.Empty();

	const FChessPieceState* MovingPiece = ChessRulesPrivate::FindPieceStateByID(Position, PieceID);

	if (MovingPiece == nullptr
		|| !MovingPiece->bIsAlive
		|| MovingPiece->PlayerColor == EPlayerColor::None
		|| MovingPiece->PlayerColor != Position.ActivePlayer
		) return false;

	TArray<FChessMove> PseudoLegalMoves;

	if (!GeneratePseudoLegalMovesForPiece(Position, PieceID, PseudoLegalMoves)) return false;

	// Chess-Plosion: a nonlethal Knight attack becomes one move per landing square.
	if (Position.IsChessplosion() && MovingPiece->PieceType == EPieceType::Knight)
	{
		TArray<FChessMove> ExpandedMoves;
		ExpandedMoves.Reserve(PseudoLegalMoves.Num());

		for (const FChessMove& CandidateMove : PseudoLegalMoves)
		{
			if (CandidateMove.MoveType != EChessMoveType::Attack
				|| FChessCombatResolver::WouldDefeatTarget(Position, CandidateMove))
			{
				ExpandedMoves.Add(CandidateMove);
				continue;
			}

			TArray<FKnightRicochetCandidate> Candidates;
			FChessCombatResolver::GetKnightRicochetCandidates(Position, CandidateMove, Candidates);

			for (const FKnightRicochetCandidate& Candidate : Candidates)
			{
				FChessMove LandingMove = CandidateMove;
				LandingMove.RicochetLanding = Candidate.Coordinate;
				LandingMove.RicochetTier = Candidate.Tier;
				ExpandedMoves.Add(LandingMove);
			}
		}

		PseudoLegalMoves = MoveTemp(ExpandedMoves);
	}

	for (const FChessMove& CandidateMove : PseudoLegalMoves)
	{
		FChessPosition SimulatedPosition;

		if (!SimulateMove(Position, CandidateMove, SimulatedPosition)) continue;

		if (!IsKingInCheck(SimulatedPosition, MovingPiece->PlayerColor))
		{
			OutMoves.Add(CandidateMove);
		}
	}

	// Knight landings: offer only the best (lowest) tier that is still King-safe,
	// separately for each attacked target.
	if (Position.IsChessplosion() && MovingPiece->PieceType == EPieceType::Knight)
	{
		TMap<int32, int32> BestTierByTarget;

		for (const FChessMove& Move : OutMoves)
		{
			if (!Move.HasRicochetLanding()) continue;

			int32& BestTier = BestTierByTarget.FindOrAdd(Move.TargetPieceID, MAX_int32);
			BestTier = FMath::Min(BestTier, Move.RicochetTier);
		}

		OutMoves.RemoveAll(
			[&BestTierByTarget](const FChessMove& Move)
			{
				if (!Move.HasRicochetLanding()) return false;

				const int32* BestTier = BestTierByTarget.Find(Move.TargetPieceID);
				return BestTier == nullptr || Move.RicochetTier != *BestTier;
			}
		);
	}

	return true;
}

bool FChessRulesEngine::SimulateMove(
	const FChessPosition& Position,
	const FChessMove& Move,
	FChessPosition& OutPosition
)
{
	if (FChessCombatResolver::IsCombatMove(Position, Move))
	{
		FCombatResult IgnoredResult;
		return FChessCombatResolver::ResolveAction(Position, Move, OutPosition, IgnoredResult);
	}

	return ChessRulesPrivate::ApplyMoveToPositionForSimulation(Position, Move, OutPosition);
}

bool FChessRulesEngine::GenerateAllLegalMovesForPlayer(const FChessPosition& Position, EPlayerColor PlayerColor, TArray<FChessMove>& OutMoves)
{
	OutMoves.Empty();

	if (PlayerColor == EPlayerColor::None) return false;

	FChessPosition PlayerPosition = Position;
	PlayerPosition.ActivePlayer = PlayerColor;

	bool bGeneratedAnyPiece = false;

	for (const FChessPieceState& PieceState : PlayerPosition.Pieces)
	{
		if (!PieceState.bIsAlive
			|| PieceState.PlayerColor != PlayerColor
			|| PieceState.PieceID == INDEX_NONE
			) continue;

		TArray<FChessMove> PieceMoves;

		if (GenerateLegalMovesForPiece(
			PlayerPosition,
			PieceState.PieceID,
			PieceMoves
		))
		{
			bGeneratedAnyPiece = true;
			OutMoves.Append(PieceMoves);
		}
	}

	return bGeneratedAnyPiece;
}

bool FChessRulesEngine::IsSquareAttacked(
	const FChessPosition& Position,
	const FBoardCoordinate& TargetCoordinate,
	EPlayerColor AttackingPlayerColor
)
{
	if (!TargetCoordinate.IsValidBoardCoordinate()
		|| AttackingPlayerColor == EPlayerColor::None
		) return false;

	for (const FChessPieceState& AttackingPiece : Position.Pieces)
	{
		if (!AttackingPiece.bIsAlive
			|| AttackingPiece.PlayerColor != AttackingPlayerColor
			|| AttackingPiece.PieceID == INDEX_NONE
			) continue;

		if (ChessRulesPrivate::DoesPieceAttackSquare(
			Position,
			AttackingPiece,
			TargetCoordinate
		)) return true;
	}

	return false;
}

bool FChessRulesEngine::IsKingInCheck(
	const FChessPosition& Position,
	EPlayerColor KingColor
)
{
	if (KingColor == EPlayerColor::None) return false;

	const FChessPieceState* King = ChessRulesPrivate::FindKingForPlayer(Position, KingColor);

	if (King == nullptr) return false;

	const EPlayerColor AttackingPlayerColor = ChessRulesPrivate::GetOppositePlayerColor(KingColor);

	return IsSquareAttacked(
		Position,
		King->Coordinate,
		AttackingPlayerColor
	);
}

bool FChessRulesEngine::IsCheckmate(
	const FChessPosition& Position,
	EPlayerColor PlayerColor
)
{
	if (PlayerColor == EPlayerColor::None) return false;

	if (!IsKingInCheck(Position, PlayerColor)) return false;

	TArray<FChessMove> LegalMoves;
	GenerateAllLegalMovesForPlayer(Position, PlayerColor, LegalMoves);

	return LegalMoves.Num() == 0;
}

bool FChessRulesEngine::IsStalemate(
	const FChessPosition& Position,
	EPlayerColor PlayerColor
)
{
	if (PlayerColor == EPlayerColor::None) return false;

	if (IsKingInCheck(Position, PlayerColor)) return false;

	TArray<FChessMove> LegalMoves;
	GenerateAllLegalMovesForPlayer(Position, PlayerColor, LegalMoves);

	return LegalMoves.Num() == 0;
}



// END