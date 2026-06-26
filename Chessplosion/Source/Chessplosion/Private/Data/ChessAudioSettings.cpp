// ============================================================================
// ChessAudioSettings.cpp
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Implements project settings metadata for Chessplosion audio configuration.
// ============================================================================

#include "Data/ChessAudioSettings.h"

UChessAudioSettings::UChessAudioSettings()
{
	CategoryName = TEXT("Chessplosion");
	SectionName = TEXT("Audio");
}

FName UChessAudioSettings::GetCategoryName() const
{
	return TEXT("Chessplosion");
}