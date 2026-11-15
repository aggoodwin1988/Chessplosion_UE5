#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "ChessAudioManagerSubsystem.h"
#include "ChessSettingsSaveGame.h"
#include "SubSys/ChessSaveManagerSubsystem.h"
#include "Data/ChessAudioDataAsset.h"
#include "Data/ChessAudioSettings.h"
#include "Components/AudioComponent.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"
#include "Gameplay/ChessGameMode.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChessAudioContentTest, "Chessplosion.Audio.Content",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FChessAudioContentTest::RunTest(const FString&)
{
 auto* Asset = GetDefault<UChessAudioSettings>()->DefaultAudioDataAsset.LoadSynchronous();
 if (!TestNotNull(TEXT("Configured runtime asset loads"), Asset)) return false;
 TestTrue(TEXT("All required sound groups are complete"), Asset->ValidateAudioDataAsset());
 auto* Copy = DuplicateObject<UChessAudioDataAsset>(Asset, GetTransientPackage());
 auto* Property = FindFProperty<FStructProperty>(Copy->GetClass(), TEXT("EntitySounds"));
 auto* Entities = Property->ContainerPtrToValuePtr<FChessEntityAudioCollection>(Copy);
 USoundBase* ValidSound = Asset->GetEntitySelectSound(NAME_None);
 Entities->DefaultEntitySounds.SelectSounds = {nullptr, ValidSound, nullptr};
 for (int32 Index = 0; Index < 32; ++Index)
  TestEqual(TEXT("Random selection skips null entries"), Copy->GetEntitySelectSound(TEXT("Pawn")), ValidSound);
 AddExpectedError(TEXT("Audio validation failed:"), EAutomationExpectedErrorFlags::Contains, 1);
 TestFalse(TEXT("Validation rejects null array entries"), Copy->ValidateAudioDataAsset());
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChessAudioRuntimeTest, "Chessplosion.Audio.RuntimeAndControls",
 EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FChessAudioRuntimeTest::RunTest(const FString&)
{
 UWorld* World = nullptr;
 for (const auto& Context : GEngine->GetWorldContexts())
  if (Context.World() && Context.World()->IsGameWorld()) { World = Context.World(); break; }
 if (!TestNotNull(TEXT("Run in a game world with an audio device"), World)) return false;
 auto* Audio = World->GetGameInstance()->GetSubsystem<UChessAudioManagerSubsystem>();
 auto* SaveManager = World->GetGameInstance()->GetSubsystem<UChessSaveManagerSubsystem>();
 auto* Save = SaveManager->GetSettingsSaveGame();
 const float Master = Audio->GetMasterVolume(), Music = Audio->GetMusicVolume(), SFX = Audio->GetSFXVolume(), UI = Audio->GetUIVolume();
 const bool Muted = Audio->IsMuted();
 const auto Context = Audio->GetMusicContext();
 ON_SCOPE_EXIT
 {
  Audio->StopOneShots();
  Audio->EnterForeground();
  Audio->RegainAudioFocus();
  Audio->SetMasterVolume(Master); Audio->SetMusicVolume(Music); Audio->SetSFXVolume(SFX); Audio->SetUIVolume(UI); Audio->SetMuted(Muted);
  Audio->SetMusicContext(Context);
  Audio->SaveAudioSettings();
 };
 Audio->ResetAudioSettings();
 Audio->SetMasterVolume(-2); TestEqual(TEXT("Negative clamps to zero"), Audio->GetMasterVolume(), 0.f);
 Audio->SetMasterVolume(2); TestEqual(TEXT("Overrange clamps to one"), Audio->GetMasterVolume(), 1.f);
 Audio->SetUIVolume(std::numeric_limits<float>::quiet_NaN()); TestEqual(TEXT("NaN becomes safe default"), Audio->GetUIVolume(), 1.f);
 Audio->SetSFXVolume(std::numeric_limits<float>::infinity()); TestEqual(TEXT("Infinity becomes safe default"), Audio->GetSFXVolume(), 1.f);

 Audio->SetMusicContext(EChessMusicContext::Gameplay);
 auto* Track = Audio->MusicAudioComponent.Get();
 if (!TestNotNull(TEXT("Real music component created"), Track)) return false;
 Audio->SetMuted(true);
 TestTrue(TEXT("Mute pauses music"), Track->bIsPaused != 0);
 Audio->SetMusicContext(EChessMusicContext::Menu);
 auto* MutedTrack = Audio->MusicAudioComponent.Get();
 Audio->SetMuted(false);
 TestEqual(TEXT("Unmute preserves chosen music component"), Audio->MusicAudioComponent.Get(), MutedTrack);
 TestEqual(TEXT("Unmute preserves menu context"), Audio->GetMusicContext(), EChessMusicContext::Menu);
 TestFalse(TEXT("Unmute resumes music"), MutedTrack->bIsPaused != 0);
 Audio->SetMusicContext(EChessMusicContext::Menu);
 TestEqual(TEXT("Repeated context is idempotent"), Audio->MusicAudioComponent.Get(), MutedTrack);

 // Sustained content makes changes during existing UI/SFX playback observable.
 USoundBase* Sustained = Audio->GetAudioDataAsset()->GetMenuMusic();
 Audio->PlayUISound(Sustained); Audio->PlaySFXSound(Sustained);
 if (!TestTrue(TEXT("Both one-shot categories are managed"), Audio->ActiveUISounds.Num() > 0 && Audio->ActiveSFXSounds.Num() > 0)) return false;
 auto* UISound = Audio->ActiveUISounds.Last().Get();
 auto* SFXSound = Audio->ActiveSFXSounds.Last().Get();
 Audio->SetMasterVolume(.5f); Audio->SetUIVolume(.4f); Audio->SetSFXVolume(.6f);
 TestEqual(TEXT("Active UI gain follows master and UI"), UISound->VolumeMultiplier, .2f);
 TestEqual(TEXT("Active SFX gain follows master and SFX"), SFXSound->VolumeMultiplier, .3f);
 Audio->SetMuted(true);
 TestEqual(TEXT("Active UI mutes"), UISound->VolumeMultiplier, 0.f);
 TestEqual(TEXT("Active SFX mutes"), SFXSound->VolumeMultiplier, 0.f);
 Audio->SetMuted(false);
 Audio->SaveAudioSettings();
 auto* Reloaded = Cast<UChessSettingsSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("ChessSettingsSaveSlot"), 0));
 TestNotNull(TEXT("Settings persisted to disk"), Reloaded);
 if (Reloaded)
 {
  TestEqual(TEXT("Disk master value"), Reloaded->MasterVolume, .5f);
  TestEqual(TEXT("Disk UI value"), Reloaded->UIVolume, .4f);
 }
 Save->MasterVolume = .75f; Save->MusicVolume = .25f; Save->UIVolume = 5.f;
 Audio->LoadAudioSettings();
 TestEqual(TEXT("Load clamps malformed saved volume"), Audio->GetUIVolume(), 1.f);
 TestEqual(TEXT("Load updates active music gain"), Audio->MusicAudioComponent->VolumeMultiplier, .1875f);
 Audio->EnterBackground(); TestTrue(TEXT("Background pauses music"), Audio->MusicAudioComponent->bIsPaused != 0);
 Audio->EnterForeground(); TestFalse(TEXT("Foreground resumes music"), Audio->MusicAudioComponent->bIsPaused != 0);
 Audio->LoseAudioFocus(); TestTrue(TEXT("Focus loss pauses music"), Audio->MusicAudioComponent->bIsPaused != 0);
 Audio->EnterBackground(); Audio->RegainAudioFocus();
 TestTrue(TEXT("Focus recovery does not override background suspension"), Audio->MusicAudioComponent->bIsPaused != 0);
 Audio->EnterForeground();

 auto* Class = LoadClass<UUserWidget>(nullptr, TEXT("/Game/_Project/UI/Widgets/Menu/WBP_SettingsMenu.WBP_SettingsMenu_C"));
 auto* Widget = CreateWidget<UUserWidget>(World->GetFirstPlayerController(), Class);
 if (!TestNotNull(TEXT("Settings widget creates"), Widget)) return false;
 Widget->AddToViewport();
 auto* UISlider = Cast<USlider>(Widget->GetWidgetFromName(TEXT("SLD_UI")));
 auto* MasterSlider = Cast<USlider>(Widget->GetWidgetFromName(TEXT("SLD_Master")));
 auto* Check = Cast<UCheckBox>(Widget->GetWidgetFromName(TEXT("CheckBox_Mute")));
 auto* Reset = Cast<UButton>(Widget->GetWidgetFromName(TEXT("Button_ResetAudio")));
 TestNotNull(TEXT("UI slider is present"), UISlider);
 if (!UISlider || !MasterSlider || !Check || !Reset) { Widget->RemoveFromParent(); return false; }
 TestEqual(TEXT("Slider initializes from loaded value"), MasterSlider->GetValue(), Audio->GetMasterVolume());
 UISlider->OnValueChanged.Broadcast(.32f);
 TestEqual(TEXT("UI slider drives service"), Audio->GetUIVolume(), .32f);
 MasterSlider->OnValueChanged.Broadcast(0.f);
 TestEqual(TEXT("Master slider reaches silence"), Audio->GetMasterVolume(), 0.f);
 Check->OnCheckStateChanged.Broadcast(true); TestTrue(TEXT("Mute checkbox drives service"), Audio->IsMuted());
 Audio->SetMuted(false); TestFalse(TEXT("Checkbox follows external changes"), Check->IsChecked());
 Reset->OnClicked.Broadcast();
 TestEqual(TEXT("Reset restores category volume"), UISlider->GetValue(), 1.f);
 TestFalse(TEXT("Reset clears mute"), Audio->IsMuted());

 auto* GlobalClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/_Project/UI/Widgets/Menu/WBP_GlobalControls.WBP_GlobalControls_C"));
 auto* Global = CreateWidget<UUserWidget>(World->GetFirstPlayerController(), GlobalClass);
 if (Global)
 {
  Global->AddToViewport();
  auto* Button = Cast<UButton>(Global->GetWidgetFromName(TEXT("Button_64")));
  auto* Icon = Cast<UImage>(Global->GetWidgetFromName(TEXT("GlobalMuteIcon")));
  if (Button && Icon)
  {
   auto* Before = Icon->GetBrush().GetResourceObject();
   Button->OnPressed.Broadcast();
   TestTrue(TEXT("Global control toggles mute"), Audio->IsMuted());
   TestTrue(TEXT("Settings checkbox follows global mute"), Check->IsChecked());
   TestTrue(TEXT("Global icon changes"), Icon->GetBrush().GetResourceObject() != Before);
  }
  else AddError(TEXT("Global audio widgets missing"));
  Global->RemoveFromParent();
 }
 else AddError(TEXT("Global audio widget could not be created"));
 Widget->RemoveFromParent();
 // Exercise the real standalone gameplay path, not just direct audio-service calls.
 if (World->GetNetMode() == NM_Standalone)
 {
  auto* Mode = World->GetAuthGameMode<AChessGameMode>();
  if (TestNotNull(TEXT("Gameplay mode is available"), Mode))
  {
   Audio->ResetAudioSettings();
   Audio->StopOneShots();
   TestTrue(TEXT("Fresh match starts"), Mode->RestartMatch());
   TestTrue(TEXT("Select actual white pawn"), Mode->RequestSelectTile(FBoardCoordinate(3,6)));
   TestTrue(TEXT("Selection creates an SFX component"), Audio->ActiveSFXSounds.Num() > 0);
   Audio->StopOneShots();
   TestTrue(TEXT("Move actual white pawn"), Mode->RequestMoveToTile(FBoardCoordinate(3,4)));
   TestTrue(TEXT("Move creates an SFX component"), Audio->ActiveSFXSounds.Num() > 0);
  }
 }
 Audio->StopMusic(); TestNull(TEXT("StopMusic clears owned component"), Audio->MusicAudioComponent.Get());
 return true;
}
#endif
