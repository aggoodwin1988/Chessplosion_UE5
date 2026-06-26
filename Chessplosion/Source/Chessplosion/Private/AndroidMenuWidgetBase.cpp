// ============================================================================
// AndroidMenuWidgetBase.cpp
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Implements shared Android/mobile menu behavior for Chessplosion UI widgets.
// This keeps Blueprint menu graphs clean by centralizing audio playback,
// delayed transitions, and reusable visual state helpers.
// ============================================================================

#include "AndroidMenuWidgetBase.h"

#include "ChessAudioManagerSubsystem.h"
#include "Components/Button.h"
#include "Components/Widget.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

UAndroidMenuWidgetBase::UAndroidMenuWidgetBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ForwardNavigationSound = nullptr;
	BackwardNavigationSound = nullptr;

	HighlightOpacity = 1.0f;
	SubduedOpacity = 0.4f;

	HighlightButtonTint = FLinearColor::White;
	SubduedButtonTint = FLinearColor(0.4f, 0.4f, 0.4f, 1.0f);

	CurrentMenuWidgetClass = nullptr;
}

float UAndroidMenuWidgetBase::PlayUiSound(USoundBase* SoundFile)
{
	UGameInstance* GameInstance = GetGameInstance();

	if (!SoundFile || !GameInstance)
	{
		if (!SoundFile)
		{
			UE_LOG(LogTemp, Warning, TEXT("SoundFile is null in PlayUiSound."));
		}

		if (!GameInstance)
		{
			UE_LOG(LogTemp, Warning, TEXT("GameInstance is null in PlayUiSound."));
		}

		return 0.0f;
	}

	UChessAudioManagerSubsystem* AudioManager = GameInstance->GetSubsystem<UChessAudioManagerSubsystem>();

	if (!AudioManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("AudioManagerSubsystem is null in PlayUiSound."));
		return 0.0f;
	}

	AudioManager->PlayUISound(SoundFile);

	return SoundFile->GetDuration();
}


// Toggles the global audio mute state through the centralized audio subsystem.
void UAndroidMenuWidgetBase::ToggleMute()
{
	UGameInstance* GameInstance = GetGameInstance();

	if (!GameInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("GameInstance is null in ToggleMute."));
		return;
	}

	UChessAudioManagerSubsystem* AudioManager = GameInstance->GetSubsystem<UChessAudioManagerSubsystem>();

	if (!AudioManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("AudioManagerSubsystem is null in ToggleMute."));
		return;
	}

	AudioManager->ToggleMute();
}

bool UAndroidMenuWidgetBase::IsAudioMuted() const
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("GameInstance is null in IsMuted."));
		return false;
	}
	UChessAudioManagerSubsystem* AudioManager = GameInstance->GetSubsystem<UChessAudioManagerSubsystem>();
	if (!AudioManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("AudioManagerSubsystem is null in IsMuted."));
		return false;
	}
	return AudioManager->IsMuted();
}

void UAndroidMenuWidgetBase::MenuTransition(TSubclassOf<UUserWidget> NextMenuWidgetClass)
{
	APlayerController* OwningPlayer = GetOwningPlayer();

	if (!NextMenuWidgetClass || !OwningPlayer)
	{
		if (!NextMenuWidgetClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("NextMenuWidgetClass is null in MenuTransition."));
		}

		if (!OwningPlayer)
		{
			UE_LOG(LogTemp, Warning, TEXT("OwningPlayer is null in MenuTransition."));
		}

		return;
	}

	CurrentMenuWidgetClass = NextMenuWidgetClass;

	RemoveFromParent();

	UUserWidget* NewMenuWidget = CreateWidget<UUserWidget>(OwningPlayer, NextMenuWidgetClass);

	if (!NewMenuWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create new menu widget in MenuTransition."));
		return;
	}

	NewMenuWidget->AddToViewport();
}

void UAndroidMenuWidgetBase::NavigateForward(TSubclassOf<UUserWidget> NextMenuWidgetClass)
{
	if (!NextMenuWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("NextMenuWidgetClass is null in NavigateForward."));
		return;
	}

	UWorld* World = GetWorld();

	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("World is null in NavigateForward."));
		return;
	}

	const float Duration = PlayUiSound(ForwardNavigationSound);

	FTimerHandle TransitionTimerHandle;

	World->GetTimerManager().SetTimer(
		TransitionTimerHandle,
		FTimerDelegate::CreateUObject(
			this,
			&UAndroidMenuWidgetBase::MenuTransition,
			NextMenuWidgetClass
		),
		Duration,
		false
	);
}

void UAndroidMenuWidgetBase::NavigateBackward(TSubclassOf<UUserWidget> NextMenuWidgetClass)
{
	if (!NextMenuWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("NextMenuWidgetClass is null in NavigateBackward."));
		return;
	}

	UWorld* World = GetWorld();

	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("World is null in NavigateBackward."));
		return;
	}

	const float Duration = PlayUiSound(BackwardNavigationSound);

	FTimerHandle TransitionTimerHandle;

	World->GetTimerManager().SetTimer(
		TransitionTimerHandle,
		FTimerDelegate::CreateUObject(
			this,
			&UAndroidMenuWidgetBase::MenuTransition,
			NextMenuWidgetClass
		),
		Duration,
		false
	);
}

void UAndroidMenuWidgetBase::SetWidgetOpacity(UWidget* TargetWidget, float Opacity)
{
	if (!TargetWidget)
	{
		return;
	}

	TargetWidget->SetRenderOpacity(FMath::Clamp(Opacity, 0.0f, 1.0f));
}

void UAndroidMenuWidgetBase::SetWidgetsOpacity(const TArray<UWidget*>& TargetWidgets, float Opacity)
{
	for (UWidget* Widget : TargetWidgets)
	{
		SetWidgetOpacity(Widget, Opacity);
	}
}

void UAndroidMenuWidgetBase::SetButtonTint(UButton* TargetButton, FLinearColor Tint)
{
	if (!TargetButton)
	{
		return;
	}

	TargetButton->SetBackgroundColor(Tint);
}

void UAndroidMenuWidgetBase::SetButtonsTint(const TArray<UButton*>& TargetButtons, FLinearColor Tint)
{
	for (UButton* Button : TargetButtons)
	{
		SetButtonTint(Button, Tint);
	}
}

void UAndroidMenuWidgetBase::HighlightWidget(UWidget* TargetWidget)
{
	SetWidgetOpacity(TargetWidget, HighlightOpacity);
}

void UAndroidMenuWidgetBase::SubdueWidget(UWidget* TargetWidget)
{
	SetWidgetOpacity(TargetWidget, SubduedOpacity);
}

void UAndroidMenuWidgetBase::HighlightWidgets(const TArray<UWidget*>& TargetWidgets)
{
	for (UWidget* Widget : TargetWidgets)
	{
		HighlightWidget(Widget);
	}
}

void UAndroidMenuWidgetBase::SubdueWidgets(const TArray<UWidget*>& TargetWidgets)
{
	for (UWidget* Widget : TargetWidgets)
	{
		SubdueWidget(Widget);
	}
}

void UAndroidMenuWidgetBase::HighlightButton(UButton* TargetButton)
{
	if (!TargetButton)
	{
		return;
	}

	HighlightWidget(TargetButton);
}

void UAndroidMenuWidgetBase::SubdueButton(UButton* TargetButton)
{
	if (!TargetButton)
	{
		return;
	}

	SubdueWidget(TargetButton);
}

void UAndroidMenuWidgetBase::HighlightButtons(const TArray<UButton*>& TargetButtons)
{
	for (UButton* Button : TargetButtons)
	{
		HighlightButton(Button);
	}
}

void UAndroidMenuWidgetBase::SubdueButtons(const TArray<UButton*>& TargetButtons)
{
	for (UButton* Button : TargetButtons)
	{
		SubdueButton(Button);
	}

	// NOTE : DO NOT DISABLE BUTTONS DURING SUBDUING, AS THIS INTERFERES WITH NAVIGATION. 
	// WHICH CAN CAUSE UNINTENDED JUMPS IN THE FOCUS
	// SPECIFICALLY IN TOUCH BASED BUTTON SETUP 
}