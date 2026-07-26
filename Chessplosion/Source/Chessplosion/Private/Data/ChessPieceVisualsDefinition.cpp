#include "Data/ChessPieceVisualsDefinition.h"

const FChessPieceAnimationSet* FChessPieceColorVisualSet::GetAnimationSetForPlayerColor(
	const EPlayerColor PlayerColor
) const
{
	switch (PlayerColor)
	{
	case EPlayerColor::Black:
		return &BlackAnimations;

	case EPlayerColor::White:
		return &WhiteAnimations;

	case EPlayerColor::None:
	default:
		return nullptr;
	}
}

const FChessPieceAnimationSet* UChessPieceVisualsDefinition::FindAnimationSet(
	const EPieceType PieceType,
	const EPlayerColor PlayerColor
) const
{
	for (const FChessPieceColorVisualSet& VisualSet : PieceVisualSets)
	{
		if (VisualSet.PieceType != PieceType) continue;

		return VisualSet.GetAnimationSetForPlayerColor(PlayerColor);
	}

	return nullptr;
}

bool UChessPieceVisualsDefinition::IsValidVisualsDefinition() const
{
	return VisualsID != NAME_None && PieceVisualSets.Num() > 0;
}