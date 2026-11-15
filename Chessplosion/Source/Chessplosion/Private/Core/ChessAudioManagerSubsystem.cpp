#include "ChessAudioManagerSubsystem.h"
#include "Board/BoardManager.h"
#include "ChessSettingsSaveGame.h"
#include "Components/AudioComponent.h"
#include "Data/ChessAudioDataAsset.h"
#include "Data/ChessAudioSettings.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreDelegates.h"
#include "Sound/SoundBase.h"
#include "SubSys/ChessSaveManagerSubsystem.h"

namespace
{
 float NormalizeVolume(float Value) { return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 1.f) : 1.f; }
 FName PieceAudioName(EPieceType Type)
 {
  return FName(*StaticEnum<EPieceType>()->GetNameStringByValue(static_cast<int64>(Type)));
 }
}
void UChessAudioManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
 Super::Initialize(Collection);
 Collection.InitializeDependency<UChessSaveManagerSubsystem>();
 LoadAudioSettings();
 InitializeAudioDataAsset();
 TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ThisClass::TickAudio), 0.1f);
 MapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandleMapLoaded);
 BackgroundHandle = FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &ThisClass::EnterBackground);
 ForegroundHandle = FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(this, &ThisClass::EnterForeground);
 FocusLostHandle = FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &ThisClass::LoseAudioFocus);
 FocusGainedHandle = FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(this, &ThisClass::RegainAudioFocus);
 TerminateHandle = FCoreDelegates::OnEnginePreExit.AddUObject(this, &ThisClass::EnterBackground);
}
void UChessAudioManagerSubsystem::Deinitialize()
{
 if (bSettingsDirty) SaveAudioSettings();
 FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
 FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(MapHandle);
 FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundHandle);
 FCoreDelegates::ApplicationHasEnteredForegroundDelegate.Remove(ForegroundHandle);
 FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(FocusLostHandle);
 FCoreDelegates::ApplicationHasReactivatedDelegate.Remove(FocusGainedHandle);
 FCoreDelegates::OnEnginePreExit.Remove(TerminateHandle);
 StopMusic();
 StopOneShots();
 OnAudioSettingsChanged.Clear();
 Super::Deinitialize();
}
UChessSaveManagerSubsystem* UChessAudioManagerSubsystem::GetSaveManager() const
{
 return GetGameInstance() ? GetGameInstance()->GetSubsystem<UChessSaveManagerSubsystem>() : nullptr;
}
void UChessAudioManagerSubsystem::SetAudioDataAsset(UChessAudioDataAsset* NewAudioDataAsset)
{
 if (AudioDataAsset == NewAudioDataAsset) return;
 const EChessMusicContext Context = MusicContext;
 StopMusic();
 AudioDataAsset = NewAudioDataAsset;
 ValidateAudioDataAsset();
 if (Context == EChessMusicContext::Menu || Context == EChessMusicContext::Gameplay) SetMusicContext(Context);
}
bool UChessAudioManagerSubsystem::ValidateAudioDataAsset() const
{
 return IsValid(AudioDataAsset) && AudioDataAsset->ValidateAudioDataAsset();
}
void UChessAudioManagerSubsystem::InitializeAudioDataAsset()
{
 const auto* Settings = GetDefault<UChessAudioSettings>();
 SetAudioDataAsset(Settings->DefaultAudioDataAsset.LoadSynchronous());
 if (!AudioDataAsset) UE_LOG(LogTemp, Error, TEXT("Chess audio: configure DefaultAudioDataAsset in Project Settings."));
}
void UChessAudioManagerSubsystem::LoadAudioSettings()
{
 auto* Manager = GetSaveManager();
 const auto* Save = Manager ? Manager->GetSettingsSaveGame() : nullptr;
 if (!Save) return;
 MasterVolume = NormalizeVolume(Save->MasterVolume);
 MusicVolume = NormalizeVolume(Save->MusicVolume);
 SFXVolume = NormalizeVolume(Save->SFXVolume);
 UIVolume = NormalizeVolume(Save->UIVolume);
 bIsMuted = Save->bIsMuted;
 if (MasterVolume != Save->MasterVolume || MusicVolume != Save->MusicVolume || SFXVolume != Save->SFXVolume || UIVolume != Save->UIVolume)
 {
  SettingsChanged(); // repair malformed preferences through the same debounced save path
  return;
 }
 ApplyVolumes();
 OnAudioSettingsChanged.Broadcast();
}
void UChessAudioManagerSubsystem::CopySettingsToSave()
{
 auto* Manager = GetSaveManager();
 auto* Save = Manager ? Manager->GetSettingsSaveGame() : nullptr;
 if (!Save) return;
 Save->MasterVolume = MasterVolume;
 Save->MusicVolume = MusicVolume;
 Save->SFXVolume = SFXVolume;
 Save->UIVolume = UIVolume;
 Save->bIsMuted = bIsMuted;
}
void UChessAudioManagerSubsystem::SaveAudioSettings()
{
 CopySettingsToSave();
 auto* Manager = GetSaveManager();
 bSettingsDirty = !Manager || !Manager->SaveSettings();
 SaveAfter = FPlatformTime::Seconds() + 2.0;
}
void UChessAudioManagerSubsystem::SettingsChanged()
{
 ApplyVolumes();
 CopySettingsToSave(); // menus reopened before debounce expires see current values
 bSettingsDirty = true;
 SaveAfter = FPlatformTime::Seconds() + 0.35;
 OnAudioSettingsChanged.Broadcast();
}
void UChessAudioManagerSubsystem::ResetAudioSettings()
{
 MasterVolume = MusicVolume = SFXVolume = UIVolume = 1.f;
 bIsMuted = false;
 SettingsChanged();
}
void UChessAudioManagerSubsystem::SetMasterVolume(float Value)
{
 Value = NormalizeVolume(Value);
 if (MasterVolume != Value) { MasterVolume = Value; SettingsChanged(); }
}
void UChessAudioManagerSubsystem::SetMusicVolume(float Value)
{
 Value = NormalizeVolume(Value);
 if (MusicVolume != Value) { MusicVolume = Value; SettingsChanged(); }
}
void UChessAudioManagerSubsystem::SetSFXVolume(float Value)
{
 Value = NormalizeVolume(Value);
 if (SFXVolume != Value) { SFXVolume = Value; SettingsChanged(); }
}
void UChessAudioManagerSubsystem::SetUIVolume(float Value)
{
 Value = NormalizeVolume(Value);
 if (UIVolume != Value) { UIVolume = Value; SettingsChanged(); }
}
void UChessAudioManagerSubsystem::SetMuted(bool Value)
{
 if (bIsMuted != Value) { bIsMuted = Value; SettingsChanged(); }
}
float UChessAudioManagerSubsystem::EffectiveGain(float CategoryVolume) const
{
 return bIsMuted || bInBackground || bFocusLost ? 0.f : MasterVolume * CategoryVolume;
}
void UChessAudioManagerSubsystem::ApplyVolumes()
{
 if (IsValid(MusicAudioComponent))
 {
  const float Gain = EffectiveGain(MusicVolume);
  // Pause at silence to retain the playhead even on assets that stop at zero gain.
  MusicAudioComponent->SetPaused(Gain <= 0.f);
  MusicAudioComponent->SetVolumeMultiplier(Gain > 0.f ? Gain : 1.f);
 }
 const auto Apply = [](TArray<TWeakObjectPtr<UAudioComponent>>& Sounds, float Gain)
 {
  Sounds.RemoveAll([](const auto& Sound) { return !Sound.IsValid() || !Sound->IsPlaying(); });
  for (const auto& Sound : Sounds) Sound->SetVolumeMultiplier(Gain);
 };
 Apply(ActiveUISounds, EffectiveGain(UIVolume));
 Apply(ActiveSFXSounds, EffectiveGain(SFXVolume));
}
void UChessAudioManagerSubsystem::SpawnOneShot(USoundBase* Sound, bool bUI)
{
 const float Gain = EffectiveGain(bUI ? UIVolume : SFXVolume);
 if (!IsValid(Sound) || Gain <= 0.f || !GetWorld() || GetWorld()->GetNetMode() == NM_DedicatedServer) return;
 if (auto* Component = UGameplayStatics::SpawnSound2D(this, Sound, Gain))
  (bUI ? ActiveUISounds : ActiveSFXSounds).Add(Component);
}
void UChessAudioManagerSubsystem::PlayUISound(USoundBase* Sound) { SpawnOneShot(Sound, true); }
void UChessAudioManagerSubsystem::PlaySFXSound(USoundBase* Sound) { SpawnOneShot(Sound, false); }
USoundBase* UChessAudioManagerSubsystem::GetForwardNavigationSound() const { return AudioDataAsset ? AudioDataAsset->GetForwardNavigationSound() : nullptr; }
USoundBase* UChessAudioManagerSubsystem::GetBackwardNavigationSound() const { return AudioDataAsset ? AudioDataAsset->GetBackwardNavigationSound() : nullptr; }
USoundBase* UChessAudioManagerSubsystem::GetActionNotAllowedSound() const { return AudioDataAsset ? AudioDataAsset->GetActionNotAllowedSound() : nullptr; }
void UChessAudioManagerSubsystem::PlayEntitySound(FName Name, EChessEntitySound Event)
{
 if (!AudioDataAsset) return;
 USoundBase* Sound = nullptr;
 switch (Event)
 {
 case EChessEntitySound::Select: Sound = AudioDataAsset->GetEntitySelectSound(Name); break;
 case EChessEntitySound::Move: Sound = AudioDataAsset->GetEntityMoveSound(Name); break;
 case EChessEntitySound::Attack: Sound = AudioDataAsset->GetEntityAttackSound(Name); break;
 case EChessEntitySound::Death: Sound = AudioDataAsset->GetEntityDeathSound(Name); break;
 }
 UE_LOG(LogTemp, Display, TEXT("Chess audio event: piece=%s event=%d sound=%s gain=%.2f"),
  *Name.ToString(), static_cast<int32>(Event), *GetNameSafe(Sound), EffectiveGain(SFXVolume));
 PlaySFXSound(Sound);
}
void UChessAudioManagerSubsystem::PlayMusic(USoundBase* Sound)
{
 if (!IsValid(Sound)) return;
 MusicContext = EChessMusicContext::Custom;
 StartMusic(Sound);
}
void UChessAudioManagerSubsystem::StartMusic(USoundBase* Sound)
{
 if (!IsValid(Sound) || !GetWorld() || GetWorld()->GetNetMode() == NM_DedicatedServer) return;
 if (CurrentMusic == Sound && IsValid(MusicAudioComponent) && MusicAudioComponent->IsPlaying()) return;
 if (IsValid(MusicAudioComponent))
 {
  MusicAudioComponent->OnAudioFinishedNative.RemoveAll(this);
  MusicAudioComponent->DestroyComponent();
 }
 CurrentMusic = Sound;
 MusicAudioComponent = UGameplayStatics::CreateSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, true, false);
 if (!MusicAudioComponent) return;
 MusicAudioComponent->OnAudioFinishedNative.AddUObject(this, &ThisClass::HandleMusicFinished);
 MusicAudioComponent->SetPaused(EffectiveGain(MusicVolume) <= 0.f);
 MusicAudioComponent->Play();
 ApplyVolumes();
}
void UChessAudioManagerSubsystem::HandleMusicFinished(UAudioComponent* Component)
{
 if (Component == MusicAudioComponent && CurrentMusic && MusicContext != EChessMusicContext::None)
 {
  Component->Play();
  ApplyVolumes();
 }
}
void UChessAudioManagerSubsystem::SetMusicContext(EChessMusicContext Context)
{
 if (Context == EChessMusicContext::None) { StopMusic(); return; }
 if (Context == EChessMusicContext::Custom) return;
 if (MusicContext == Context && IsValid(MusicAudioComponent)) return;
 MusicContext = Context;
 USoundBase* Sound = AudioDataAsset ? (Context == EChessMusicContext::Gameplay
  ? AudioDataAsset->GetRandomGameplayMusic() : AudioDataAsset->GetMenuMusic()) : nullptr;
 if (Sound) StartMusic(Sound);
 else StopMusic();
}
void UChessAudioManagerSubsystem::StopMusic()
{
 MusicContext = EChessMusicContext::None;
 CurrentMusic = nullptr;
 if (IsValid(MusicAudioComponent))
 {
  MusicAudioComponent->OnAudioFinishedNative.RemoveAll(this);
  MusicAudioComponent->DestroyComponent();
 }
 MusicAudioComponent = nullptr;
}
void UChessAudioManagerSubsystem::StopOneShots()
{
 for (const auto& Sound : ActiveUISounds) if (Sound.IsValid()) Sound->Stop();
 for (const auto& Sound : ActiveSFXSounds) if (Sound.IsValid()) Sound->Stop();
 ActiveUISounds.Reset();
 ActiveSFXSounds.Reset();
}
bool UChessAudioManagerSubsystem::TickAudio(float)
{
 if (bSettingsDirty && FPlatformTime::Seconds() >= SaveAfter) SaveAudioSettings();
 ApplyVolumes();
 return true;
}
void UChessAudioManagerSubsystem::EnterBackground()
{
 if (bSettingsDirty) SaveAudioSettings();
 bInBackground = true;
 StopOneShots();
 ApplyVolumes();
}
void UChessAudioManagerSubsystem::EnterForeground()
{
 bInBackground = false;
 ApplyVolumes();
}
void UChessAudioManagerSubsystem::LoseAudioFocus()
{
 if (bSettingsDirty) SaveAudioSettings();
 bFocusLost = true;
 StopOneShots();
 ApplyVolumes();
}
void UChessAudioManagerSubsystem::RegainAudioFocus()
{
 bFocusLost = false;
 ApplyVolumes();
}
void UChessAudioManagerSubsystem::HandleMapLoaded(UWorld* World)
{
 if (!World || !World->IsGameWorld() || World->GetGameInstance() != GetGameInstance()) return;
 // PostLoadMap runs after BeginPlay; stopping here cuts off newly started splash sounds.
 // Nonpersistent one-shots from the previous world are cleaned up by world travel.
 bHasPreviousPosition = false;
 bPresentedResult = false;
 const bool bGameplay = TActorIterator<ABoardManager>(World) ? true : false;
 SetMusicContext(bGameplay ? EChessMusicContext::Gameplay : EChessMusicContext::Menu);
}
void UChessAudioManagerSubsystem::PlayMatchResult(const FChessMatchResult& Result, EPlayerColor Perspective)
{
 if (!AudioDataAsset || !Result.HasResult() || Result.EndReason == EMatchEndReason::InternalError) return;
 if (Result.IsDraw()) PlayUISound(AudioDataAsset->GetConfirmSound());
 else PlaySFXSound(Perspective == Result.LosingPlayerColor ? AudioDataAsset->GetFailureSound() : AudioDataAsset->GetVictorySound());
}
void UChessAudioManagerSubsystem::PresentNetworkPosition(const FChessPosition& Position, int32 SelectedID,
 const FChessMatchResult& Result, EPlayerColor Perspective)
{
 if (bHasPreviousPosition)
 {
  for (const auto& Piece : Position.Pieces)
  {
   const auto* Old = PreviousPosition.FindPieceByID(Piece.PieceID);
   if (Old && Old->Coordinate != Piece.Coordinate)
    PlayEntitySound(PieceAudioName(Old->PieceType), Position.Pieces.Num() < PreviousPosition.Pieces.Num() ? EChessEntitySound::Attack : EChessEntitySound::Move);
  }
  for (const auto& Old : PreviousPosition.Pieces)
   if (!Position.FindPieceByID(Old.PieceID)) PlayEntitySound(PieceAudioName(Old.PieceType), EChessEntitySound::Death);
  if (SelectedID != PreviousSelectedID)
   if (const auto* Selected = Position.FindPieceByID(SelectedID)) PlayEntitySound(PieceAudioName(Selected->PieceType), EChessEntitySound::Select);
  if (!bPresentedResult && Result.HasResult()) PlayMatchResult(Result, Perspective);
 }
 bPresentedResult = Result.HasResult();
 PreviousPosition = Position;
 PreviousSelectedID = SelectedID;
 bHasPreviousPosition = true;
}
