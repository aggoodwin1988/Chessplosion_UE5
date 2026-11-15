#include "UI/ChessAudioControlsWidget.h"
#include "ChessAudioManagerSubsystem.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Engine/GameInstance.h"

void UChessAudioControlsWidget::NativeConstruct()
{
 Super::NativeConstruct();
 const auto BindSlider = [this](USlider* Slider)
 {
  Slider->SetMinValue(0.f);
  Slider->SetMaxValue(1.f);
  Slider->SetStepSize(0.01f);
  Slider->OnValueChanged.Clear();
  Slider->OnMouseCaptureEnd.AddUniqueDynamic(this, &ThisClass::CommitAudio);
  Slider->OnControllerCaptureEnd.AddUniqueDynamic(this, &ThisClass::CommitAudio);
 };
 BindSlider(SLD_Master); BindSlider(SLD_Music); BindSlider(SLD_SFX); BindSlider(SLD_UI);
 SLD_Master->OnValueChanged.AddDynamic(this, &ThisClass::MasterChanged);
 SLD_Music->OnValueChanged.AddDynamic(this, &ThisClass::MusicChanged);
 SLD_SFX->OnValueChanged.AddDynamic(this, &ThisClass::SFXChanged);
 SLD_UI->OnValueChanged.AddDynamic(this, &ThisClass::UIChanged);
 CheckBox_Mute->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::MuteChanged);
 Button_ResetAudio->OnClicked.AddUniqueDynamic(this, &ThisClass::ResetAudio);
 if (auto* Audio = GetAudioManager()) Audio->OnAudioSettingsChanged.AddUniqueDynamic(this, &ThisClass::RefreshAudioControls);
 RefreshAudioControls();
}
void UChessAudioControlsWidget::NativeDestruct()
{
 if (auto* Audio = GetAudioManager())
 {
  Audio->OnAudioSettingsChanged.RemoveDynamic(this, &ThisClass::RefreshAudioControls);
  Audio->SaveAudioSettings();
 }
 Super::NativeDestruct();
}
void UChessAudioControlsWidget::RefreshAudioControls()
{
 auto* Audio = GetAudioManager();
 if (!Audio) return;
 TGuardValue<bool> Guard(bRefreshing, true);
 SLD_Master->SetValue(Audio->GetMasterVolume());
 SLD_Music->SetValue(Audio->GetMusicVolume());
 SLD_SFX->SetValue(Audio->GetSFXVolume());
 SLD_UI->SetValue(Audio->GetUIVolume());
 CheckBox_Mute->SetIsChecked(Audio->IsMuted());
}
void UChessAudioControlsWidget::MasterChanged(float Value) { if (!bRefreshing) if (auto* A = GetAudioManager()) A->SetMasterVolume(Value); }
void UChessAudioControlsWidget::MusicChanged(float Value) { if (!bRefreshing) if (auto* A = GetAudioManager()) A->SetMusicVolume(Value); }
void UChessAudioControlsWidget::SFXChanged(float Value) { if (!bRefreshing) if (auto* A = GetAudioManager()) A->SetSFXVolume(Value); }
void UChessAudioControlsWidget::UIChanged(float Value) { if (!bRefreshing) if (auto* A = GetAudioManager()) A->SetUIVolume(Value); }
void UChessAudioControlsWidget::MuteChanged(bool Value) { if (!bRefreshing) if (auto* A = GetAudioManager()) A->SetMuted(Value); }
void UChessAudioControlsWidget::ResetAudio() { if (auto* A = GetAudioManager()) A->ResetAudioSettings(); }
void UChessAudioControlsWidget::CommitAudio() { if (auto* A = GetAudioManager()) A->SaveAudioSettings(); }

void UChessGlobalAudioControlsWidget::NativeConstruct()
{
 Super::NativeConstruct();
 Button_64->OnPressed.Clear();
 Button_64->OnPressed.AddUniqueDynamic(this, &ThisClass::ToggleAudioMute);
 if (auto* GI = GetGameInstance())
  if (auto* Audio = GI->GetSubsystem<UChessAudioManagerSubsystem>())
   Audio->OnAudioSettingsChanged.AddUniqueDynamic(this, &ThisClass::RefreshAudioControls);
 RefreshAudioControls();
}
void UChessGlobalAudioControlsWidget::NativeDestruct()
{
 if (auto* GI = GetGameInstance())
  if (auto* Audio = GI->GetSubsystem<UChessAudioManagerSubsystem>())
   Audio->OnAudioSettingsChanged.RemoveDynamic(this, &ThisClass::RefreshAudioControls);
 Super::NativeDestruct();
}
void UChessGlobalAudioControlsWidget::ToggleAudioMute()
{
 if (auto* GI = GetGameInstance())
  if (auto* Audio = GI->GetSubsystem<UChessAudioManagerSubsystem>()) Audio->ToggleMute();
}
void UChessGlobalAudioControlsWidget::RefreshAudioControls()
{
 if (auto* GI = GetGameInstance())
  if (auto* Audio = GI->GetSubsystem<UChessAudioManagerSubsystem>())
  {
   GlobalMuteIcon->SetBrushFromTexture(Audio->IsMuted() ? MutedIcon : UnmutedIcon);
   Button_64->SetToolTipText(FText::FromString(Audio->IsMuted() ? TEXT("Unmute audio") : TEXT("Mute audio")));
  }
}
