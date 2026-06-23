// ============================================================================
// AndroidMenuWidgetBase.h
// Chessplosion
//
// Author: Jesse Mercer
//
// Purpose:
// Base widget class for Android/mobile menu screens. This class centralizes
// shared menu behavior such as UI audio playback, forward/backward navigation,
// delayed menu transitions, and reusable widget/button visual state helpers.
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AndroidMenuWidgetBase.generated.h"

class UButton;
class USoundBase;
class UWidget;
class UUserWidget;

UCLASS()
class CHESSPLOSION_API UAndroidMenuWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UAndroidMenuWidgetBase(const FObjectInitializer& ObjectInitializer);

	// Plays a UI sound through the centralized audio subsystem and returns the sound duration.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Audio")
	float PlayUiSound(USoundBase* SoundFile);

	// Toggles Gloabal Audio Mute th4rough the centralized audio subsystem.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Audio")
	void ToggleMute();

	// Returns whether the global audio is muted through the centralized audio subsystem.
	UFUNCTION(BlueprintPure, Category = "Chessplosion|Android Menu|Audio")
	bool IsAudioMuted() const;

	// Immediately removes this menu and creates the next menu widget.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Navigation")
	void MenuTransition(TSubclassOf<UUserWidget> NextMenuWidgetClass);

	// Plays the forward navigation sound, waits for its duration, then transitions.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Navigation")
	void NavigateForward(TSubclassOf<UUserWidget> NextMenuWidgetClass);

	// Plays the backward navigation sound, waits for its duration, then transitions.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Navigation")
	void NavigateBackward(TSubclassOf<UUserWidget> NextMenuWidgetClass);

	// Sets opacity on a single widget.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetWidgetOpacity(UWidget* TargetWidget, float Opacity);

	// Sets opacity on multiple widgets.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetWidgetsOpacity(const TArray<UWidget*>& TargetWidgets, float Opacity);

	// Sets tint on a single button.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetButtonTint(UButton* TargetButton, FLinearColor Tint);

	// Sets tint on multiple buttons.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SetButtonsTint(const TArray<UButton*>& TargetButtons, FLinearColor Tint);

	// Highlights one widget and interaction.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightWidget(UWidget* TargetWidget);

	// Subdues one widget and  interaction.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueWidget(UWidget* TargetWidget);

	// Highlights multiple widgets  interactions.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightWidgets(const TArray<UWidget*>& TargetWidgets);

	// Subdues multiple widgets and  interactions.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueWidgets(const TArray<UWidget*>& TargetWidgets);

	// Highlights one button and interaction.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightButton(UButton* TargetButton);

	// Subdues one button and interaction.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueButton(UButton* TargetButton);

	// Highlights multiple buttons.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void HighlightButtons(const TArray<UButton*>& TargetButtons);

	// Subdues multiple buttons.
	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Android Menu|Visual")
	void SubdueButtons(const TArray<UButton*>& TargetButtons);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chessplosion|Android Menu|Audio")
	TObjectPtr<USoundBase> ForwardNavigationSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chessplosion|Android Menu|Audio")
	TObjectPtr<USoundBase> BackwardNavigationSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chessplosion|Android Menu|Visual")
	float HighlightOpacity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chessplosion|Android Menu|Visual")
	float SubduedOpacity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chessplosion|Android Menu|Visual")
	FLinearColor HighlightButtonTint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chessplosion|Android Menu|Visual")
	FLinearColor SubduedButtonTint;

private:
	UPROPERTY()
	TSubclassOf<UUserWidget> CurrentMenuWidgetClass;
};