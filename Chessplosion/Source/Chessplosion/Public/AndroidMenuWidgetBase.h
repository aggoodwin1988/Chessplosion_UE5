// ============================================================================
// AndroidMenuWidgetBase.h
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Base widget class for Android/mobile menu screens. This class centralizes
// shared menu behavior such as UI audio playback, forward/backward navigation,
// delayed menu transitions, touch-focused input setup, and reusable widget/button
// visual state helpers.
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AndroidMenuWidgetBase.generated.h"

class UButton;
class UChessAudioManagerSubsystem;
class USoundBase;
class UWidget;
class UUserWidget;

UCLASS()
class CHESSPLOSION_API UAndroidMenuWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UAndroidMenuWidgetBase(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Audio")
	float PlayUiSound(USoundBase* SoundFile);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Audio")
	void ToggleMute();

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Android Menu|Audio")
	bool IsAudioMuted() const;

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Navigation")
	void MenuTransition(TSubclassOf<UUserWidget> NextMenuWidgetClass);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Navigation")
	void NavigateForward(TSubclassOf<UUserWidget> NextMenuWidgetClass);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Navigation")
	void NavigateBackward(TSubclassOf<UUserWidget> NextMenuWidgetClass);

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Android Menu|Navigation")
	bool IsTransitionLocked() const;

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Input")
	void ApplyTouchMenuInputMode();

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetWidgetOpacity(UWidget* TargetWidget, float Opacity);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetWidgetsOpacity(const TArray<UWidget*>& TargetWidgets, float Opacity);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetButtonTint(UButton* TargetButton, FLinearColor Tint);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetButtonsTint(const TArray<UButton*>& TargetButtons, FLinearColor Tint);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightWidget(UWidget* TargetWidget);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueWidget(UWidget* TargetWidget);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightWidgets(const TArray<UWidget*>& TargetWidgets);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueWidgets(const TArray<UWidget*>& TargetWidgets);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightButton(UButton* TargetButton);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueButton(UButton* TargetButton);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightButtons(const TArray<UButton*>& TargetButtons);

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueButtons(const TArray<UButton*>& TargetButtons);

protected:
	virtual void NativeConstruct() override;

	void LockTransition();

	void UnlockTransition();

	UChessAudioManagerSubsystem* GetAudioManager() const;

private:
	UPROPERTY()
	TSubclassOf<UUserWidget> CurrentMenuWidgetClass;

	FTimerHandle TransitionTimerHandle;

	float HighlightOpacity;

	float SubduedOpacity;

	FLinearColor HighlightButtonTint;

	FLinearColor SubduedButtonTint;

	bool bIsTransitionLocked;
};