#include "ChessSettingsSaveGame.h"

UChessSettingsSaveGame::UChessSettingsSaveGame()
{
	MasterVolume = 1.0f;
	MusicVolume = 1.0f;
	SFXVolume = 1.0f;
	UIVolume = 1.0f;
	UIBrightness = 1.0f;
	bIsMuted = false;
	Brightness = 2.2f; // Default brightness value

	SelectedDifficulty = EDifficultyLevel::None; // Default difficulty level will be set when game mode is selected

	// player wins 

	// player losses 

	// Player Rating 

	
}