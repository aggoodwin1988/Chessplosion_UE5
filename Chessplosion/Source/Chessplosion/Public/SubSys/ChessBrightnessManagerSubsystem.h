// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChessBrightnessManagerSubsystem.generated.h"

/*\
 * UChessBrightnessManagerSubsystem
 *
 * A subsystem that manages the brightness of the game.
 * It allows you to set and get the brightness value, which is applied to the game's display gamma.
 */
UCLASS()
class CHESSPLOSION_API UChessBrightnessManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	UChessBrightnessManagerSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "ChessBrightnessManagerSubsystem")
	void SetBrightness(float NewBrightness);

	UFUNCTION(BlueprintPure, Category = "ChessBrightnessManagerSubsystem")
	float GetBrightness() const;

private:

	void ApplyBrightness();

	float CurrentBrightness;
};