#pragma once
#include "CoreMinimal.h"
#include "AndroidMenuWidgetBase.h"
#include "ChessAudioControlsWidget.generated.h"
class USlider;
class UCheckBox;
class UButton;
class UImage;
class UTexture2D;

/** Native binding keeps slider state and the global mute button synchronized. */
UCLASS()
class CHESSPLOSION_API UChessAudioControlsWidget : public UAndroidMenuWidgetBase
{
 GENERATED_BODY()
protected:
 virtual void NativeConstruct() override;
 virtual void NativeDestruct() override;
 UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category="Audio") TObjectPtr<USlider> SLD_Master;
 UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category="Audio") TObjectPtr<USlider> SLD_Music;
 UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category="Audio") TObjectPtr<USlider> SLD_SFX;
 UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category="Audio") TObjectPtr<USlider> SLD_UI;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UCheckBox> CheckBox_Mute;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> Button_ResetAudio;
private:
 bool bRefreshing = false;
 UFUNCTION() void RefreshAudioControls();
 UFUNCTION() void MasterChanged(float Value);
 UFUNCTION() void MusicChanged(float Value);
 UFUNCTION() void SFXChanged(float Value);
 UFUNCTION() void UIChanged(float Value);
 UFUNCTION() void MuteChanged(bool Value);
 UFUNCTION() void ResetAudio();
 UFUNCTION() void CommitAudio();
};

UCLASS()
class CHESSPLOSION_API UChessGlobalAudioControlsWidget : public UUserWidget
{
 GENERATED_BODY()
protected:
 virtual void NativeConstruct() override;
 virtual void NativeDestruct() override;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> Button_64;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UImage> GlobalMuteIcon;
 UPROPERTY(EditDefaultsOnly, Category="Audio") TObjectPtr<UTexture2D> MutedIcon;
 UPROPERTY(EditDefaultsOnly, Category="Audio") TObjectPtr<UTexture2D> UnmutedIcon;
private:
 UFUNCTION() void RefreshAudioControls();
 UFUNCTION() void ToggleAudioMute();
};
