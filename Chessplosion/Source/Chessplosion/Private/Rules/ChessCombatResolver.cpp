

#include "Rules/ChessCombatResolver.h"

namespace ChessCombatPrivate
{
	int32 GetPawnForwardDirection(const EPlayerColor PlayerColor)
	{
		switch (PlayerColor)
		{
		case EPlayerColor::Black:
			return 1;

		case EPlayerColor::White:
			return -1;

		case EPlayerColor::None:
		default:
			return 0;
		}
	}

	bool IsDiagonalPawnAttack(const FChessPieceState& Attacker, const FChessMove& Move)
	{
		if (Attacker.PieceType != EPieceType::Pawn) return false;

		const int32 ForwardDirection = GetPawnForwardDirection(Attacker.PlayerColor);

		return ForwardDirection != 0
			&& FMath::Abs(Move.To.X - Move.From.X) == 1
			&& Move.To.Y - Move.From.Y == ForwardDirection;
	}

	bool IsGuaranteedCapture(const FChessPieceState& Attacker, const FChessMove& Move)
	{
		return Attacker.PieceType == EPieceType::King
			|| Attacker.PieceType == EPieceType::Queen
			|| IsDiagonalPawnAttack(Attacker, Move);
	}
}

bool FChessCombatResolver::ResolveDirectAttack(const FChessPosition& Position, const FChessMove& Move, FCombatResult& OutResult)
{
	OutResult = FCombatResult();

	if (!Position.HasValidOccupancySize()
		|| Move.MoveType != EChessMoveType::Attack
		|| Move.MovingPieceID == INDEX_NONE
		|| Move.TargetPieceID == INDEX_NONE
		|| !Move.From.IsValidBoardCoordinate()
		|| !Move.To.IsValidBoardCoordinate()
		|| Move.From == Move.To
		|| Move.PromotionPieceType != EPieceType::None)
	{
		return false;
	}

	const FChessPieceState* Attacker = Position.FindPieceByID(Move.MovingPieceID);

	const FChessPieceState* Defender = Position.FindPieceByID(Move.TargetPieceID);

	if (Attacker == nullptr
		|| Defender == nullptr
		|| !Attacker->bIsAlive
		|| !Defender->bIsAlive
		|| Attacker->Coordinate != Move.From
		|| Defender->Coordinate != Move.To
		|| Attacker->PlayerColor == EPlayerColor::None
		|| Defender->PlayerColor == EPlayerColor::None
		|| Attacker->PlayerColor == Defender->PlayerColor
		|| Defender->PieceType == EPieceType::King
		|| Defender->CurrentHealth <= 0
		|| Position.GetPieceIDAt(Move.From) != Move.MovingPieceID
		|| Position.GetPieceIDAt(Move.To) != Move.TargetPieceID)
	{
		return false;
	}

	const bool bGuaranteedCapture = ChessCombatPrivate::IsGuaranteedCapture(*Attacker, Move);

	if (!bGuaranteedCapture && Attacker->BaseAttackDamage <= 0) return false;

	FCombatHitResult Hit;
	Hit.TargetPieceID = Defender->PieceID;
	Hit.bWasGuaranteedCapture = bGuaranteedCapture;

	if (bGuaranteedCapture)
	{
		Hit.DamageDealt = Defender->CurrentHealth;
		Hit.RemainingHealth = 0;
		Hit.bDefeated = true;
	}
	else
	{
		Hit.DamageDealt = FMath::Min(Attacker->BaseAttackDamage, Defender->CurrentHealth);

		Hit.RemainingHealth = FMath::Max(0, Defender->CurrentHealth - Hit.DamageDealt);

		Hit.bDefeated = Hit.RemainingHealth == 0;
	}

	OutResult.AttackerPieceID = Attacker->PieceID;
	OutResult.Hits.Add(Hit);

	return true;
}