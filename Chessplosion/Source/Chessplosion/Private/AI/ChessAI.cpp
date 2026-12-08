#include "AI/ChessAI.h"
#include "Rules/ChessRulesEngine.h"

namespace ChessAIPrivate
{
	constexpr int32 MateScore = 1000000;

	// Small deterministic PRNG so behaviour is reproducible and engine-independent.
	struct FSimpleRandom
	{
		uint32 State;

		explicit FSimpleRandom(const int32 Seed) : State(static_cast<uint32>(Seed) * 2654435761u + 1u) {}

		uint32 Next()
		{
			State ^= State << 13;
			State ^= State >> 17;
			State ^= State << 5;
			return State;
		}

		int32 Range(const int32 MaxExclusive)
		{
			return MaxExclusive > 0 ? static_cast<int32>(Next() % static_cast<uint32>(MaxExclusive)) : 0;
		}
	};

	int32 GetPieceValue(const EPieceType PieceType)
	{
		switch (PieceType)
		{
		case EPieceType::Pawn:		return 100;
		case EPieceType::Knight:	return 320;
		case EPieceType::Bishop:	return 330;
		case EPieceType::Rook:		return 500;
		case EPieceType::Queen:		return 900;
		case EPieceType::King:		return 0;
		case EPieceType::None:
		default:					return 0;
		}
	}

	EPlayerColor Opposite(const EPlayerColor Color)
	{
		return Color == EPlayerColor::White ? EPlayerColor::Black
			: (Color == EPlayerColor::Black ? EPlayerColor::White : EPlayerColor::None);
	}

	// Score from the side-to-move's perspective.
	int32 EvaluateForSide(const FChessPosition& Position, const EPlayerColor Side)
	{
		const int32 WhiteScore = FChessAI::EvaluatePosition(Position);
		return Side == EPlayerColor::White ? WhiteScore : -WhiteScore;
	}

	bool ApplyAndPass(const FChessPosition& Position, const FChessMove& Move, FChessPosition& OutPosition)
	{
		if (!FChessRulesEngine::SimulateMove(Position, Move, OutPosition)) return false;

		OutPosition.ActivePlayer = Opposite(Position.ActivePlayer);

		// En passant becomes available only right after a two-square pawn push.
		OutPosition.EnPassantTarget = FBoardCoordinate();

		if (Move.MoveType == EChessMoveType::Move && FMath::Abs(Move.To.Y - Move.From.Y) == 2)
		{
			const FChessPieceState* Mover = OutPosition.FindPieceByID(Move.MovingPieceID);

			if (Mover != nullptr && Mover->PieceType == EPieceType::Pawn)
			{
				OutPosition.EnPassantTarget = FBoardCoordinate(Move.From.X, (Move.From.Y + Move.To.Y) / 2);
			}
		}

		return true;
	}

	// Attacks first, so alpha-beta prunes more.
	void OrderMoves(TArray<FChessMove>& Moves)
	{
		TArray<FChessMove> Ordered;
		Ordered.Reserve(Moves.Num());

		for (const FChessMove& Move : Moves) if (Move.IsAttack()) Ordered.Add(Move);
		for (const FChessMove& Move : Moves) if (!Move.IsAttack()) Ordered.Add(Move);

		Moves = MoveTemp(Ordered);
	}

	int32 Search(const FChessPosition& Position, const int32 Depth, int32 Alpha, const int32 Beta, const int32 Ply)
	{
		TArray<FChessMove> Moves;
		FChessRulesEngine::GenerateAllLegalMovesForPlayer(Position, Position.ActivePlayer, Moves);

		if (Moves.Num() == 0)
		{
			// Mated (prefer slower losses / faster wins) or stalemate.
			return FChessRulesEngine::IsKingInCheck(Position, Position.ActivePlayer) ? -MateScore + Ply : 0;
		}

		if (Depth <= 0)
		{
			return EvaluateForSide(Position, Position.ActivePlayer);
		}

		OrderMoves(Moves);

		int32 Best = -MateScore - 1;

		for (const FChessMove& Move : Moves)
		{
			FChessPosition Next;
			if (!ApplyAndPass(Position, Move, Next)) continue;

			const int32 Score = -Search(Next, Depth - 1, -Beta, -Alpha, Ply + 1);

			Best = FMath::Max(Best, Score);
			Alpha = FMath::Max(Alpha, Score);

			if (Alpha >= Beta) break;
		}

		return Best;
	}
}

int32 FChessAI::EvaluatePosition(const FChessPosition& Position)
{
	using namespace ChessAIPrivate;

	int32 Score = 0;

	for (const FChessPieceState& Piece : Position.Pieces)
	{
		if (!Piece.bIsAlive) continue;

		int32 PieceScore = GetPieceValue(Piece.PieceType);

		// Chess-Plosion: remaining health matters (each half-point ~ 15).
		if (Position.IsChessplosion() && ChessCombat::UsesCombatHealth(Piece.PieceType))
		{
			PieceScore += Piece.CurrentHealth * 15;
		}

		// Mild centralisation and pawn advancement.
		const int32 CenterDistance = FMath::Abs(2 * Piece.Coordinate.X - 7) + FMath::Abs(2 * Piece.Coordinate.Y - 7);
		if (Piece.PieceType == EPieceType::Knight || Piece.PieceType == EPieceType::Bishop)
		{
			PieceScore += (14 - CenterDistance) * 2;
		}

		if (Piece.PieceType == EPieceType::Pawn)
		{
			const int32 Advance = Piece.PlayerColor == EPlayerColor::White ? 6 - Piece.Coordinate.Y : Piece.Coordinate.Y - 1;
			PieceScore += Advance * 5;
		}

		Score += Piece.PlayerColor == EPlayerColor::White ? PieceScore : -PieceScore;
	}

	return Score;
}

bool FChessAI::ChooseMove(
	const FChessPosition& Position,
	const EDifficultyLevel Difficulty,
	const int32 Seed,
	FChessMove& OutMove)
{
	using namespace ChessAIPrivate;

	OutMove = FChessMove();

	TArray<FChessMove> Moves;
	FChessRulesEngine::GenerateAllLegalMovesForPlayer(Position, Position.ActivePlayer, Moves);

	if (Moves.Num() == 0) return false;

	FSimpleRandom Random(Seed);

	int32 SearchDepth = 0;
	int32 Noise = 0;

	switch (Difficulty)
	{
	case EDifficultyLevel::General:
		SearchDepth = 2;	// plus the root move = 3 plies
		Noise = 0;
		break;

	case EDifficultyLevel::Leader:
		SearchDepth = 1;
		Noise = 30;
		break;

	case EDifficultyLevel::Troop:
	case EDifficultyLevel::None:
	default:
		SearchDepth = 0;
		Noise = 250;
		break;
	}

	OrderMoves(Moves);

	int32 BestScore = MIN_int32;
	TArray<int32> BestIndices;

	for (int32 Index = 0; Index < Moves.Num(); ++Index)
	{
		FChessPosition Next;
		if (!ApplyAndPass(Position, Moves[Index], Next)) continue;

		int32 Score = -Search(Next, SearchDepth, -MateScore - 1, MateScore + 1, 1);

		if (Noise > 0) Score += Random.Range(Noise);

		if (Score > BestScore)
		{
			BestScore = Score;
			BestIndices.Reset();
			BestIndices.Add(Index);
		}
		else if (Score == BestScore)
		{
			BestIndices.Add(Index);
		}
	}

	if (BestIndices.Num() == 0) return false;

	OutMove = Moves[BestIndices[Random.Range(BestIndices.Num())]];
	return true;
}
