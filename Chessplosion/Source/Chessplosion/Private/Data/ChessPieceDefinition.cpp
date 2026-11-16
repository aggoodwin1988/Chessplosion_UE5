// Keep light, stick w/ static, designer-authored data, avoid runtime logic here

#include "Data/ChessPieceDefinition.h"
#include "Core/ChessTypes.h"


bool UChessPieceDefinition::IsValidDefinition() const
{
	if (PieceType == EPieceType::None)
	{
		return false;
	}

	const bool bUsesCombatHealth = ChessCombat::UsesCombatHealth(PieceType);
	
	const bool bValidAttackDamage = bUsesCombatHealth ? AttackDamage > 0 : AttackDamage == 0;

	return MaxHealth > 0 && bValidAttackDamage && ExplosionDamage >= 0;
}

int32 UChessPieceDefinition::GetClampedStartingHealth() const
{
	return FMath::Max(1, MaxHealth);
}