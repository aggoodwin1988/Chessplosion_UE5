// Keep light, stick w/ static, designer-authored data, avoid runtime logic here


#include "Data/ChessPieceDefinition.h"

bool UChessPieceDefinition::IsValidDefinition() const
{
	return PieceType != EPieceType::None
		&& MaxHealth > 0
		&& AttackDamage >= 0
		&& ExplosionDamage >= 0;
}

int32 UChessPieceDefinition::GetClampedStartingHealth() const
{
	return FMath::Max(1, MaxHealth);
}