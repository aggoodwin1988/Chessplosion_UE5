#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChessSaveManagerSubsystem.generated.h"

class UChessSettingsSaveGame;

UCLASS()
class CHESSPLOSION_API UChessSaveManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UChessSaveManagerSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Chess Save Manager")
	UChessSettingsSaveGame* GetSettingsSaveGame() const;

	UFUNCTION(BlueprintCallable, Category = "Chess Save Manager")
	bool SaveSettings();



private:
	void LoadOrCreateSettingsSaveGame();

	UPROPERTY()
	UChessSettingsSaveGame* CurrentSaveGame;

	static const FString SaveSlotName;
	static const int32 UserIndex;

};