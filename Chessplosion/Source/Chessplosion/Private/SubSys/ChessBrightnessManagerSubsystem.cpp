// Fill out your copyright notice in the Description page of Project Settings.

#include "SubSys/ChessBrightnessManagerSubsystem.h"

#include "Engine/Engine.h"

UChessBrightnessManagerSubsystem::UChessBrightnessManagerSubsystem()
{
	CurrentBrightness = 2.2f;
}

void UChessBrightnessManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	ApplyBrightness();
}

void UChessBrightnessManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UChessBrightnessManagerSubsystem::SetBrightness(float NewBrightness)
{
	CurrentBrightness = FMath::Clamp(NewBrightness, 1.5	, 3.0f);

	ApplyBrightness();
}

float UChessBrightnessManagerSubsystem::GetBrightness() const
{
	return CurrentBrightness;
}

void UChessBrightnessManagerSubsystem::ApplyBrightness()
{
	if (GEngine)
	{
		GEngine->DisplayGamma = CurrentBrightness;
	}
}