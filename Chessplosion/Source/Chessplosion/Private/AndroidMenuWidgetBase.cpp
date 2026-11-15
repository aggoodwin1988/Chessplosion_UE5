// ============================================================================
// AndroidMenuWidgetBase.cpp
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Implements shared Android/mobile menu behavior for Chessplosion UI widgets.
// This keeps Blueprint menu graphs clean by centralizing audio playback,
// delayed transitions, touch-focused input setup, and reusable visual state
// helpers.
// ============================================================================

#include "AndroidMenuWidgetBase.h"

#include "ChessAudioManagerSubsystem.h"
#include "Components/Button.h"
#include "Components/Widget.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

UAndroidMenuWidgetBase::UAndroidMenuWidgetBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	HighlightOpacity = 1.0f;
	SubduedOpacity = 0.4f;

	HighlightButtonTint = FLinearColor::White;
	SubduedButtonTint = FLinearColor(0.4f, 0.4f, 0.4f, 1.0f);

	CurrentMenuWidgetClass = nullptr;
	bIsTransitionLocked = false;
	SetIsFocusable(true);
}

void UAndroidMenuWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyTouchMenuInputMode();
}

UChessAudioManagerSubsystem* UAndroidMenuWidgetBase::GetAudioManager() const
{
	const UGameInstance* GameInstance = GetGameInstance();

	if (!GameInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("GameInstance is null in GetAudioManager."));
		return nullptr;
	}

	UChessAudioManagerSubsystem* AudioManager = GameInstance->GetSubsystem<UChessAudioManagerSubsystem>();

	if (!AudioManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("ChessAudioManagerSubsystem is null in GetAudioManager."));
		return nullptr;
	}

	return AudioManager;
}

float UAndroidMenuWidgetBase::PlayUiSound(USoundBase* SoundFile)
{
	if (!SoundFile)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayUiSound called with null SoundFile on widget '%s'."), *GetName());
		return 0.0f;
	}

	UChessAudioManagerSubsystem* AudioManager = GetAudioManager();

	if (!AudioManager)
	{
		return 0.0f;
	}

	AudioManager->PlayUISound(SoundFile);
	return AudioManager->IsMuted() || AudioManager->GetMasterVolume() <= 0.f || AudioManager->GetUIVolume() <= 0.f
		? 0.f : FMath::Clamp(SoundFile->GetDuration(), 0.f, 0.35f);
}

void UAndroidMenuWidgetBase::ToggleMute()
{
	UChessAudioManagerSubsystem* AudioManager = GetAudioManager();

	if (!AudioManager)
	{
		return;
	}

	AudioManager->ToggleMute();
}

bool UAndroidMenuWidgetBase::IsAudioMuted() const
{
	const UChessAudioManagerSubsystem* AudioManager = GetAudioManager();

	if (!AudioManager)
	{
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

		UnlockTransition();
		return;
	}

	CurrentMenuWidgetClass = NextMenuWidgetClass;

	RemoveFromParent();

	UUserWidget* NewMenuWidget = CreateWidget<UUserWidget>(OwningPlayer, NextMenuWidgetClass);

	if (!NewMenuWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create new menu widget in MenuTransition."));
		UnlockTransition();
		return;
	}

	NewMenuWidget->AddToViewport();

	UnlockTransition();
}

void UAndroidMenuWidgetBase::NavigateForward(TSubclassOf<UUserWidget> NextMenuWidgetClass)
{
	if (IsTransitionLocked())
	{
		UE_LOG(LogTemp, Warning, TEXT("NavigateForward ignored because transition is already locked on widget '%s'."), *GetName());
		return;
	}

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

	LockTransition();

	USoundBase* NavigationSound = nullptr;

	if (UChessAudioManagerSubsystem* AudioManager = GetAudioManager())
	{
		NavigationSound = AudioManager->GetForwardNavigationSound();
	}

	const float Duration = FMath::Max(PlayUiSound(NavigationSound), 0.01f);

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
	if (IsTransitionLocked())
	{
		UE_LOG(LogTemp, Warning, TEXT("NavigateBackward ignored because transition is already locked on widget '%s'."), *GetName());
		return;
	}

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

	LockTransition();

	USoundBase* NavigationSound = nullptr;

	if (UChessAudioManagerSubsystem* AudioManager = GetAudioManager())
	{
		NavigationSound = AudioManager->GetBackwardNavigationSound();
	}

	const float Duration = FMath::Max(PlayUiSound(NavigationSound), 0.01f);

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

bool UAndroidMenuWidgetBase::IsTransitionLocked() const
{
	return bIsTransitionLocked;
}

void UAndroidMenuWidgetBase::ApplyTouchMenuInputMode()
{
	APlayerController* OwningPlayer = GetOwningPlayer();

	if (!OwningPlayer)
	{
		UE_LOG(LogTemp, Warning, TEXT("OwningPlayer is null in ApplyTouchMenuInputMode."));
		return;
	}

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	OwningPlayer->SetInputMode(InputMode);
	OwningPlayer->bShowMouseCursor = false;
}

void UAndroidMenuWidgetBase::LockTransition()
{
	bIsTransitionLocked = true;
}

void UAndroidMenuWidgetBase::UnlockTransition()
{
	bIsTransitionLocked = false;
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
	SetButtonTint(TargetButton, HighlightButtonTint);
}

void UAndroidMenuWidgetBase::SubdueButton(UButton* TargetButton)
{
	if (!TargetButton)
	{
		return;
	}

	SubdueWidget(TargetButton);
	SetButtonTint(TargetButton, SubduedButtonTint);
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

	// NOTE: Do not disable buttons while subduing them.
	// In a touch-only menu, disabling buttons can interfere with navigation flow
	// and cause unintended focus or state jumps.
}
