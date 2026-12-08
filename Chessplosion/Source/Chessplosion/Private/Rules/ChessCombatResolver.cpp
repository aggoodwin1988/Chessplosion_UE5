#include "Rules/ChessCombatResolver.h"

// Chess-Plosion combat rules (design: Aaron, Nov–Dec 2026):
// - Kings never take damage and capture any standard piece in one hit.
// - Queens and diagonal Pawn attacks always capture.
// - Other attacks deal BaseAttackDamage; pawns attacking forward deal
//   BaseAttackDamage x their column size. Pawns in a column get armor of
//   0.5 per extra pawn against ordinary (non-guaranteed) damage.
// - Nonlethal attacks ricochet: Pawns stay put, Bishops/Rooks stop one square
//   short of the target, Knights land on a chosen L-square from the target.
// - A Rook that captures also hits the piece directly behind its target.
// - Every defeated piece explodes into the 8 surrounding squares; explosions
//   can chain. By default only the acting player's enemies are damaged.

namespace ChessCombatPrivate
{
	struct FPendingExplosion
	{
		int32 PieceID = INDEX_NONE;
		FBoardCoordinate Coordinate;
		int32 ChainDepth = 0;
	};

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

	bool IsPawnPromotionRank(const EPlayerColor PlayerColor, const int32 Y)
	{
		switch (PlayerColor)
		{
		case EPlayerColor::White:
			return Y == 0;

		case EPlayerColor::Black:
			return Y == ChessBoardConstants::Height - 1;

		case EPlayerColor::None:
		default:
			return false;
		}
	}

	int32 FindPieceIndexByID(const FChessPosition& Position, const int32 PieceID)
	{
		if (PieceID == INDEX_NONE) return INDEX_NONE;

		for (int32 Index = 0; Index < Position.Pieces.Num(); ++Index)
		{
			if (Position.Pieces[Index].PieceID == PieceID) return Index;
		}

		return INDEX_NONE;
	}

	int32 Sign(const int32 Value)
	{
		return Value > 0 ? 1 : (Value < 0 ? -1 : 0);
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

	// Column sizes are measured once, at the start of an action.
	void BuildPawnColumnSizes(const FChessPosition& Position, TMap<int32, int32>& OutColumnSizes)
	{
		OutColumnSizes.Reset();

		for (const FChessPieceState& Piece : Position.Pieces)
		{
			if (Piece.bIsAlive && Piece.PieceType == EPieceType::Pawn)
			{
				OutColumnSizes.Add(Piece.PieceID, FChessCombatResolver::GetPawnColumnSize(Position, Piece.PieceID));
			}
		}
	}

	int32 GetColumnSize(const TMap<int32, int32>& ColumnSizes, const int32 PieceID)
	{
		const int32* Size = ColumnSizes.Find(PieceID);
		return Size != nullptr ? FMath::Max(1, *Size) : 1;
	}

	int32 GetArmor(const FChessPieceState& Target, const TMap<int32, int32>& ColumnSizes)
	{
		if (Target.PieceType != EPieceType::Pawn) return 0;

		return (GetColumnSize(ColumnSizes, Target.PieceID) - 1) * ChessCombat::PawnColumnArmorUnitsPerPawn;
	}

	int32 GetRawAttackDamage(
		const FChessPieceState& Attacker,
		const FChessMove& Move,
		const TMap<int32, int32>& ColumnSizes)
	{
		if (FChessCombatResolver::IsForwardPawnAttack(Attacker, Move))
		{
			return Attacker.BaseAttackDamage * GetColumnSize(ColumnSizes, Attacker.PieceID);
		}

		return Attacker.BaseAttackDamage;
	}

	int32 ApplyArmor(const int32 RawDamage, const FChessPieceState& Target, const TMap<int32, int32>& ColumnSizes)
	{
		return FMath::Max(0, RawDamage - GetArmor(Target, ColumnSizes));
	}

	bool CanBeDamaged(const FChessPieceState& Piece)
	{
		return Piece.bIsAlive
			&& ChessCombat::UsesCombatHealth(Piece.PieceType)
			&& Piece.PlayerColor != EPlayerColor::None
			&& Piece.CurrentHealth > 0;
	}

	// Secondary effects (piercing, explosions) hit only the acting player's
	// enemies unless friendly fire is on.
	bool IsSecondaryTargetAllowed(
		const FChessPosition& Position,
		const FChessPieceState& Target,
		const EPlayerColor ActingColor)
	{
		return CanBeDamaged(Target)
			&& (Position.bFriendlyFire || Target.PlayerColor != ActingColor);
	}

	// Applies damage to the piece at PieceIndex, records the hit, and queues an
	// explosion if the piece is defeated. Defeated pieces leave occupancy at once.
	void ApplyHit(
		FChessPosition& Position,
		const int32 PieceIndex,
		const int32 Damage,
		const bool bGuaranteed,
		const ECombatHitSource Source,
		const int32 SourcePieceID,
		const int32 ChainDepth,
		FCombatResult& OutResult,
		TArray<FPendingExplosion>& ExplosionQueue)
	{
		FChessPieceState& Target = Position.Pieces[PieceIndex];

		FCombatHitResult Hit;
		Hit.TargetPieceID = Target.PieceID;
		Hit.TargetCoordinate = Target.Coordinate;
		Hit.Source = Source;
		Hit.SourcePieceID = SourcePieceID;
		Hit.bWasGuaranteedCapture = bGuaranteed;
		Hit.DamageDealt = bGuaranteed ? Target.CurrentHealth : FMath::Min(Damage, Target.CurrentHealth);
		Hit.RemainingHealth = FMath::Max(0, Target.CurrentHealth - Hit.DamageDealt);
		Hit.bDefeated = Hit.RemainingHealth == 0;

		Target.CurrentHealth = Hit.RemainingHealth;

		if (Hit.bDefeated)
		{
			Target.bIsAlive = false;

			const int32 SquareIndex = Target.Coordinate.ToSquareIndex();

			if (Position.OccupancyBySquare.IsValidIndex(SquareIndex)
				&& Position.OccupancyBySquare[SquareIndex] == Target.PieceID)
			{
				Position.OccupancyBySquare[SquareIndex] = INDEX_NONE;
			}

			OutResult.DefeatedPieceIDs.Add(Target.PieceID);

			FPendingExplosion Pending;
			Pending.PieceID = Target.PieceID;
			Pending.Coordinate = Target.Coordinate;
			Pending.ChainDepth = ChainDepth;
			ExplosionQueue.Add(Pending);
		}

		OutResult.Hits.Add(Hit);
	}

	bool MovePiece(FChessPosition& Position, const int32 PieceIndex, const FBoardCoordinate& To)
	{
		FChessPieceState& Piece = Position.Pieces[PieceIndex];

		const int32 FromIndex = Piece.Coordinate.ToSquareIndex();
		const int32 ToIndex = To.ToSquareIndex();

		if (!Position.OccupancyBySquare.IsValidIndex(ToIndex)) return false;

		if (Position.OccupancyBySquare[ToIndex] != INDEX_NONE
			&& Position.OccupancyBySquare[ToIndex] != Piece.PieceID)
		{
			return false;
		}

		if (Position.OccupancyBySquare.IsValidIndex(FromIndex)
			&& Position.OccupancyBySquare[FromIndex] == Piece.PieceID)
		{
			Position.OccupancyBySquare[FromIndex] = INDEX_NONE;
		}

		Position.OccupancyBySquare[ToIndex] = Piece.PieceID;
		Piece.Coordinate = To;

		return true;
	}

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

	const FIntPoint NeighbourOffsets[] =
	{
		FIntPoint(-1, -1),
		FIntPoint(0, -1),
		FIntPoint(1, -1),
		FIntPoint(-1, 0),
		FIntPoint(1, 0),
		FIntPoint(-1, 1),
		FIntPoint(0, 1),
		FIntPoint(1, 1)
	};

	// Validates the attacker/defender pair and returns the defender's piece ID.
	bool ValidateAttack(
		const FChessPosition& Position,
		const FChessMove& Move,
		const FChessPieceState*& OutAttacker,
		const FChessPieceState*& OutDefender)
	{
		OutAttacker = nullptr;
		OutDefender = nullptr;

		if (!Position.HasValidOccupancySize()
			|| Move.MovingPieceID == INDEX_NONE
			|| Move.TargetPieceID == INDEX_NONE
			|| !Move.From.IsValidBoardCoordinate()
			|| !Move.To.IsValidBoardCoordinate()
			|| Move.From == Move.To)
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
			|| Attacker->PlayerColor == EPlayerColor::None
			|| Defender->PlayerColor == EPlayerColor::None
			|| Attacker->PlayerColor == Defender->PlayerColor
			|| Defender->PieceType == EPieceType::King
			|| Defender->CurrentHealth <= 0
			|| Position.GetPieceIDAt(Move.From) != Move.MovingPieceID)
		{
			return false;
		}

		if (Move.MoveType == EChessMoveType::EnPassant)
		{
			// The captured pawn sits beside the attacker, not on Move.To.
			const FBoardCoordinate CapturedCoordinate(Move.To.X, Move.From.Y);

			if (Defender->PieceType != EPieceType::Pawn
				|| Defender->Coordinate != CapturedCoordinate
				|| Position.GetPieceIDAt(CapturedCoordinate) != Move.TargetPieceID
				|| Position.GetPieceIDAt(Move.To) != INDEX_NONE)
			{
				return false;
			}
		}
		else if (Defender->Coordinate != Move.To
			|| Position.GetPieceIDAt(Move.To) != Move.TargetPieceID)
		{
			return false;
		}

		OutAttacker = Attacker;
		OutDefender = Defender;
		return true;
	}

	bool IsDirectHitLethal(
		const FChessPieceState& Attacker,
		const FChessPieceState& Defender,
		const FChessMove& Move,
		const TMap<int32, int32>& ColumnSizes)
	{
		if (Move.MoveType == EChessMoveType::EnPassant || IsGuaranteedCapture(Attacker, Move)) return true;

		const int32 Damage = ApplyArmor(GetRawAttackDamage(Attacker, Move, ColumnSizes), Defender, ColumnSizes);
		return Damage >= Defender.CurrentHealth;
	}

	void BuildKnightCandidates(
		const FChessPosition& Position,
		const FChessPieceState& Knight,
		const FChessMove& Move,
		const TMap<int32, int32>& ColumnSizes,
		TArray<FKnightRicochetCandidate>& OutCandidates)
	{
		OutCandidates.Reset();

		for (const FIntPoint& Offset : KnightOffsets)
		{
			const FBoardCoordinate Candidate(Move.To.X + Offset.X, Move.To.Y + Offset.Y);

			if (!Candidate.IsValidBoardCoordinate()) continue;

			FKnightRicochetCandidate Entry;
			Entry.Coordinate = Candidate;

			if (Candidate == Move.From)
			{
				Entry.Tier = 3;
				OutCandidates.Add(Entry);
				continue;
			}

			const int32 OccupantID = Position.GetPieceIDAt(Candidate);

			if (OccupantID == INDEX_NONE)
			{
				Entry.Tier = 1;
				OutCandidates.Add(Entry);
				continue;
			}

			const FChessPieceState* Occupant = Position.FindPieceByID(OccupantID);

			if (Occupant == nullptr
				|| !CanBeDamaged(*Occupant)
				|| Occupant->PlayerColor == Knight.PlayerColor)
			{
				continue;
			}

			const int32 Damage = ApplyArmor(Knight.BaseAttackDamage, *Occupant, ColumnSizes);

			if (Damage >= Occupant->CurrentHealth)
			{
				Entry.Tier = 2;
				Entry.CapturedPieceID = OccupantID;
				OutCandidates.Add(Entry);
			}
		}
	}
}

bool FChessCombatResolver::IsForwardPawnAttack(const FChessPieceState& Attacker, const FChessMove& Move)
{
	if (Attacker.PieceType != EPieceType::Pawn || Move.MoveType == EChessMoveType::EnPassant) return false;

	const int32 ForwardDirection = ChessCombatPrivate::GetPawnForwardDirection(Attacker.PlayerColor);

	return ForwardDirection != 0
		&& Move.To.X == Move.From.X
		&& Move.To.Y - Move.From.Y == ForwardDirection;
}

int32 FChessCombatResolver::GetPawnColumnSize(const FChessPosition& Position, const int32 PieceID)
{
	const FChessPieceState* Pawn = Position.FindPieceByID(PieceID);

	if (Pawn == nullptr || !Pawn->bIsAlive || Pawn->PieceType != EPieceType::Pawn) return 0;

	int32 Size = 1;

	for (const int32 Direction : { -1, 1 })
	{
		FBoardCoordinate Cursor(Pawn->Coordinate.X, Pawn->Coordinate.Y + Direction);

		while (Cursor.IsValidBoardCoordinate())
		{
			const FChessPieceState* Neighbour = Position.FindPieceByID(Position.GetPieceIDAt(Cursor));

			if (Neighbour == nullptr
				|| !Neighbour->bIsAlive
				|| Neighbour->PieceType != EPieceType::Pawn
				|| Neighbour->PlayerColor != Pawn->PlayerColor)
			{
				break;
			}

			++Size;
			Cursor.Y += Direction;
		}
	}

	return Size;
}

bool FChessCombatResolver::IsCombatMove(const FChessPosition& Position, const FChessMove& Move)
{
	return Position.IsChessplosion()
		&& (Move.MoveType == EChessMoveType::Attack
			|| Move.MoveType == EChessMoveType::PromotionAttack
			|| Move.MoveType == EChessMoveType::EnPassant);
}

bool FChessCombatResolver::ResolveDirectAttack(const FChessPosition& Position, const FChessMove& Move, FCombatResult& OutResult)
{
	OutResult = FCombatResult();

	if (Move.MoveType != EChessMoveType::Attack || Move.PromotionPieceType != EPieceType::None) return false;

	const FChessPieceState* Attacker = nullptr;
	const FChessPieceState* Defender = nullptr;

	if (!ChessCombatPrivate::ValidateAttack(Position, Move, Attacker, Defender)) return false;

	TMap<int32, int32> ColumnSizes;
	ChessCombatPrivate::BuildPawnColumnSizes(Position, ColumnSizes);

	const bool bGuaranteedCapture = ChessCombatPrivate::IsGuaranteedCapture(*Attacker, Move);

	if (!bGuaranteedCapture && Attacker->BaseAttackDamage <= 0) return false;

	const int32 Damage = ChessCombatPrivate::ApplyArmor(
		ChessCombatPrivate::GetRawAttackDamage(*Attacker, Move, ColumnSizes),
		*Defender,
		ColumnSizes
	);

	FCombatHitResult Hit;
	Hit.TargetPieceID = Defender->PieceID;
	Hit.TargetCoordinate = Defender->Coordinate;
	Hit.SourcePieceID = Attacker->PieceID;
	Hit.bWasGuaranteedCapture = bGuaranteedCapture;
	Hit.DamageDealt = bGuaranteedCapture ? Defender->CurrentHealth : FMath::Min(Damage, Defender->CurrentHealth);
	Hit.RemainingHealth = FMath::Max(0, Defender->CurrentHealth - Hit.DamageDealt);
	Hit.bDefeated = Hit.RemainingHealth == 0;

	OutResult.AttackerPieceID = Attacker->PieceID;
	OutResult.AttackerStartCoordinate = Attacker->Coordinate;
	OutResult.Hits.Add(Hit);

	return true;
}

bool FChessCombatResolver::WouldDefeatTarget(const FChessPosition& Position, const FChessMove& Move)
{
	const FChessPieceState* Attacker = nullptr;
	const FChessPieceState* Defender = nullptr;

	if (!ChessCombatPrivate::ValidateAttack(Position, Move, Attacker, Defender)) return false;

	TMap<int32, int32> ColumnSizes;
	ChessCombatPrivate::BuildPawnColumnSizes(Position, ColumnSizes);

	return ChessCombatPrivate::IsDirectHitLethal(*Attacker, *Defender, Move, ColumnSizes);
}

void FChessCombatResolver::GetKnightRicochetCandidates(
	const FChessPosition& Position,
	const FChessMove& Move,
	TArray<FKnightRicochetCandidate>& OutCandidates)
{
	OutCandidates.Reset();

	const FChessPieceState* Attacker = nullptr;
	const FChessPieceState* Defender = nullptr;

	if (Move.MoveType != EChessMoveType::Attack
		|| !ChessCombatPrivate::ValidateAttack(Position, Move, Attacker, Defender)
		|| Attacker->PieceType != EPieceType::Knight)
	{
		return;
	}

	TMap<int32, int32> ColumnSizes;
	ChessCombatPrivate::BuildPawnColumnSizes(Position, ColumnSizes);

	ChessCombatPrivate::BuildKnightCandidates(Position, *Attacker, Move, ColumnSizes, OutCandidates);
}

bool FChessCombatResolver::ResolveAction(
	const FChessPosition& Position,
	const FChessMove& Move,
	FChessPosition& OutPosition,
	FCombatResult& OutResult)
{
	using namespace ChessCombatPrivate;

	OutResult = FCombatResult();
	OutPosition = Position;

	if (Move.MoveType != EChessMoveType::Attack
		&& Move.MoveType != EChessMoveType::PromotionAttack
		&& Move.MoveType != EChessMoveType::EnPassant)
	{
		return false;
	}

	const FChessPieceState* SourceAttacker = nullptr;
	const FChessPieceState* SourceDefender = nullptr;

	if (!ValidateAttack(Position, Move, SourceAttacker, SourceDefender)) return false;

	const bool bGuaranteed = Move.MoveType == EChessMoveType::EnPassant || IsGuaranteedCapture(*SourceAttacker, Move);

	if (!bGuaranteed && SourceAttacker->BaseAttackDamage <= 0) return false;

	TMap<int32, int32> ColumnSizes;
	BuildPawnColumnSizes(Position, ColumnSizes);

	const int32 AttackerIndex = FindPieceIndexByID(OutPosition, Move.MovingPieceID);
	const int32 DefenderIndex = FindPieceIndexByID(OutPosition, Move.TargetPieceID);

	if (AttackerIndex == INDEX_NONE || DefenderIndex == INDEX_NONE) return false;

	// Copies: array entries stay put (dead pieces are only removed at the end),
	// but take values we need before any mutation.
	const FChessPieceState AttackerStart = OutPosition.Pieces[AttackerIndex];
	const EPlayerColor ActingColor = AttackerStart.PlayerColor;

	OutResult.AttackerPieceID = AttackerStart.PieceID;
	OutResult.AttackerStartCoordinate = AttackerStart.Coordinate;

	// Knight ricochet choices depend on the position before anything moves.
	TArray<FKnightRicochetCandidate> KnightCandidates;
	if (AttackerStart.PieceType == EPieceType::Knight)
	{
		BuildKnightCandidates(Position, AttackerStart, Move, ColumnSizes, KnightCandidates);
	}

	TArray<FPendingExplosion> ExplosionQueue;

	// 1. Direct hit.
	const int32 DirectDamage = ApplyArmor(
		GetRawAttackDamage(AttackerStart, Move, ColumnSizes),
		OutPosition.Pieces[DefenderIndex],
		ColumnSizes
	);

	ApplyHit(
		OutPosition,
		DefenderIndex,
		DirectDamage,
		bGuaranteed,
		ECombatHitSource::DirectAttack,
		AttackerStart.PieceID,
		0,
		OutResult,
		ExplosionQueue
	);

	const bool bDefenderDefeated = !OutPosition.Pieces[DefenderIndex].bIsAlive;

	// 2. Attacker movement: capture square, or ricochet.
	FBoardCoordinate AttackerDestination = AttackerStart.Coordinate;

	if (bDefenderDefeated)
	{
		AttackerDestination = Move.To;
	}
	else
	{
		OutResult.bAttackerRicocheted = true;

		switch (AttackerStart.PieceType)
		{
		case EPieceType::Bishop:
		case EPieceType::Rook:
		case EPieceType::Queen:
		{
			// Stop on the square just before the target along the attack line.
			AttackerDestination = FBoardCoordinate(
				Move.To.X - Sign(Move.To.X - Move.From.X),
				Move.To.Y - Sign(Move.To.Y - Move.From.Y)
			);
			break;
		}

		case EPieceType::Knight:
		{
			const FKnightRicochetCandidate* Chosen = KnightCandidates.FindByPredicate(
				[&Move](const FKnightRicochetCandidate& Candidate)
				{
					return Candidate.Coordinate == Move.RicochetLanding;
				}
			);

			if (Chosen == nullptr) return false;

			if (Chosen->Tier == 2)
			{
				const int32 VictimIndex = FindPieceIndexByID(OutPosition, Chosen->CapturedPieceID);

				if (VictimIndex == INDEX_NONE || !OutPosition.Pieces[VictimIndex].bIsAlive) return false;

				const int32 LandingDamage = ApplyArmor(
					AttackerStart.BaseAttackDamage,
					OutPosition.Pieces[VictimIndex],
					ColumnSizes
				);

				ApplyHit(
					OutPosition,
					VictimIndex,
					LandingDamage,
					false,
					ECombatHitSource::KnightLanding,
					AttackerStart.PieceID,
					0,
					OutResult,
					ExplosionQueue
				);

				if (OutPosition.Pieces[VictimIndex].bIsAlive) return false;
			}

			AttackerDestination = Chosen->Coordinate;
			break;
		}

		case EPieceType::Pawn:
		case EPieceType::King:
		case EPieceType::None:
		default:
			AttackerDestination = AttackerStart.Coordinate;
			break;
		}
	}

	if (AttackerDestination != AttackerStart.Coordinate
		&& !MovePiece(OutPosition, AttackerIndex, AttackerDestination))
	{
		return false;
	}

	{
		FChessPieceState& Attacker = OutPosition.Pieces[AttackerIndex];
		Attacker.bHasMoved = true;

		if (Attacker.PieceType == EPieceType::Pawn
			&& Attacker.Coordinate != AttackerStart.Coordinate
			&& IsPawnPromotionRank(Attacker.PlayerColor, Attacker.Coordinate.Y))
		{
			// Stats for the new type are applied by the BoardManager from its
			// piece definition; the simulation only needs the new movement type.
			Attacker.PieceType = Move.PromotionPieceType != EPieceType::None
				? Move.PromotionPieceType
				: EPieceType::Queen;

			OutResult.bAttackerPromoted = true;
		}
	}

	// 3. Rook piercing: a capturing Rook also hits the piece behind its target.
	if (AttackerStart.PieceType == EPieceType::Rook && bDefenderDefeated)
	{
		const FBoardCoordinate Behind(
			Move.To.X + Sign(Move.To.X - Move.From.X),
			Move.To.Y + Sign(Move.To.Y - Move.From.Y)
		);

		const int32 BehindIndex = FindPieceIndexByID(OutPosition, OutPosition.GetPieceIDAt(Behind));

		if (BehindIndex != INDEX_NONE
			&& IsSecondaryTargetAllowed(OutPosition, OutPosition.Pieces[BehindIndex], ActingColor))
		{
			const int32 PierceDamage = ApplyArmor(
				AttackerStart.BaseAttackDamage,
				OutPosition.Pieces[BehindIndex],
				ColumnSizes
			);

			if (PierceDamage > 0)
			{
				ApplyHit(
					OutPosition,
					BehindIndex,
					PierceDamage,
					false,
					ECombatHitSource::RookPierce,
					AttackerStart.PieceID,
					0,
					OutResult,
					ExplosionQueue
				);
			}
		}
	}

	// 4. Explosions and chain reactions, first-in first-out.
	for (int32 QueueIndex = 0; QueueIndex < ExplosionQueue.Num(); ++QueueIndex)
	{
		const FPendingExplosion Pending = ExplosionQueue[QueueIndex];
		const int32 ExplodingIndex = FindPieceIndexByID(OutPosition, Pending.PieceID);

		if (ExplodingIndex == INDEX_NONE) continue;

		const FChessPieceState& Exploding = OutPosition.Pieces[ExplodingIndex];

		FCombatExplosion Explosion;
		Explosion.ExplodingPieceID = Exploding.PieceID;
		Explosion.ExplodingPieceType = Exploding.PieceType;
		Explosion.ExplodingPieceColor = Exploding.PlayerColor;
		Explosion.Center = Pending.Coordinate;
		Explosion.Damage = FMath::Max(0, Exploding.ExplosionDamage);
		Explosion.ChainDepth = Pending.ChainDepth;
		OutResult.Explosions.Add(Explosion);

		if (Explosion.Damage <= 0) continue;

		for (const FIntPoint& Offset : NeighbourOffsets)
		{
			const FBoardCoordinate Square(Pending.Coordinate.X + Offset.X, Pending.Coordinate.Y + Offset.Y);

			if (!Square.IsValidBoardCoordinate()) continue;

			const int32 TargetIndex = FindPieceIndexByID(OutPosition, OutPosition.GetPieceIDAt(Square));

			if (TargetIndex == INDEX_NONE
				|| !IsSecondaryTargetAllowed(OutPosition, OutPosition.Pieces[TargetIndex], ActingColor))
			{
				continue;
			}

			const int32 BlastDamage = ApplyArmor(Explosion.Damage, OutPosition.Pieces[TargetIndex], ColumnSizes);

			if (BlastDamage <= 0) continue;

			ApplyHit(
				OutPosition,
				TargetIndex,
				BlastDamage,
				false,
				ECombatHitSource::Explosion,
				Explosion.ExplodingPieceID,
				Pending.ChainDepth + 1,
				OutResult,
				ExplosionQueue
			);
		}
	}

	// 5. Finalize: drop defeated pieces and record where the attacker ended up.
	OutResult.AttackerFinalCoordinate = OutPosition.Pieces[AttackerIndex].Coordinate;

	OutPosition.Pieces.RemoveAll(
		[](const FChessPieceState& Piece)
		{
			return !Piece.bIsAlive;
		}
	);

	OutPosition.EnPassantTarget = FBoardCoordinate();

	return true;
}
