#include "ChessAudioSetupCommandlet.h"
#include "Data/ChessAudioDataAsset.h"
#include "Audio/ChessAudioBlueprintLibrary.h"
#include "UI/ChessAudioControlsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "WidgetBlueprint.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/CheckBox.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Engine/Texture2D.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CallFunction.h"
#include "K2Node_ComponentBoundEvent.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"
#include "UObject/SavePackage.h"
#include "UObject/UnrealType.h"

namespace
{
 bool SaveAsset(UObject* Asset)
 {
  UPackage* Package = Asset->GetOutermost();
  FSavePackageArgs Args;
  Args.TopLevelFlags = RF_Public | RF_Standalone;
  return UPackage::SavePackage(Package, Asset, *FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension()), Args);
 }
 void RemoveAudioCalls(UBlueprint* BP, const TSet<FName>& Names)
 {
  TArray<UEdGraph*> Graphs;
  BP->GetAllGraphs(Graphs);
  for (UEdGraph* Graph : Graphs)
  {
   const auto Nodes = Graph->Nodes;
   for (UEdGraphNode* Node : Nodes)
   {
    auto* Call = Cast<UK2Node_CallFunction>(Node);
    if (!Call || !Names.Contains(Call->FunctionReference.GetMemberName())) continue;
    // Preserve the exec chain around removed legacy playback/load calls.
    auto* In = Call->FindPin(UEdGraphSchema_K2::PN_Execute);
    auto* Out = Call->FindPin(UEdGraphSchema_K2::PN_Then);
    TArray<UEdGraphPin*> Before = In ? In->LinkedTo : TArray<UEdGraphPin*>();
    TArray<UEdGraphPin*> After = Out ? Out->LinkedTo : TArray<UEdGraphPin*>();
    Call->BreakAllNodeLinks();
    for (auto* A : Before) for (auto* B : After) Graph->GetSchema()->TryCreateConnection(A, B);
    FBlueprintEditorUtils::RemoveNode(BP, Call, true);
   }
  }
 }
 template<class T> void SetStruct(UObject* Object, FName Name, const T& Value)
 {
  auto* Property = FindFProperty<FStructProperty>(Object->GetClass(), Name);
  check(Property);
  *Property->ContainerPtrToValuePtr<T>(Object) = Value;
 }
 USoundBase* Sound(const TCHAR* Path)
 {
  auto* Asset = LoadObject<USoundBase>(nullptr, Path);
  checkf(Asset, TEXT("Missing audio source %s"), Path);
  return Asset;
 }
}

int32 UChessAudioSetupCommandlet::Main(const FString& Params)
{
 auto* Settings = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/_Project/UI/Widgets/Menu/WBP_SettingsMenu.WBP_SettingsMenu"));
 auto* Global = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/_Project/UI/Widgets/Menu/WBP_GlobalControls.WBP_GlobalControls"));
 auto* MainMenu = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/_Project/UI/Widgets/Menu/WBP_MainMenu.WBP_MainMenu"));
 auto* Audio = LoadObject<UChessAudioDataAsset>(nullptr, TEXT("/Game/_Project/DataAssets/DA_ChessAudio_Runtime.DA_ChessAudio_Runtime"));
 if (!Settings || !Global || !MainMenu || !Audio) return 1;
 UWidgetTree* Tree = Settings->WidgetTree;
 auto* Content = Cast<UVerticalBox>(Tree->FindWidget(TEXT("VerticalBox_Content")));
 auto* OriginalSlider = Cast<USlider>(Tree->FindWidget(TEXT("SLD_Music")));
 if (!Content || !OriginalSlider) return 1;

 if (!Tree->FindWidget(TEXT("SLD_UI")))
 {
  auto* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_UIVolume"));
  Label->SetText(FText::FromString(TEXT("UI Volume")));
  auto* UI = Tree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("SLD_UI"));
  UI->SetWidgetStyle(OriginalSlider->GetWidgetStyle());
  auto* Mute = Tree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), TEXT("CheckBox_Mute"));
  auto* MuteLabel = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_MuteAudio"));
  MuteLabel->SetText(FText::FromString(TEXT("Mute All Audio")));
  Mute->AddChild(MuteLabel);
  auto* Reset = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Button_ResetAudio"));
  auto* ResetLabel = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_ResetAudio"));
  ResetLabel->SetText(FText::FromString(TEXT("Reset Audio")));
  Reset->AddChild(ResetLabel);
  const auto Children = Content->GetAllChildren();
  Content->ClearChildren();
  // Keep existing Visual/brightness/Back controls, inserting the new audio controls before them.
  for (UWidget* Child : Children)
  {
   Content->AddChildToVerticalBox(Child)->SetPadding(FMargin(0, 5));
   if (Child->GetFName() == TEXT("SLD_SFX"))
   {
    Content->AddChildToVerticalBox(Label)->SetPadding(FMargin(0, 5));
    Content->AddChildToVerticalBox(UI)->SetPadding(FMargin(0, 5));
    Content->AddChildToVerticalBox(Mute)->SetPadding(FMargin(0, 5));
    Content->AddChildToVerticalBox(Reset)->SetPadding(FMargin(0, 5));
   }
  }
 }
 for (const TCHAR* Name : {TEXT("SLD_Master"), TEXT("SLD_Music"), TEXT("SLD_SFX"), TEXT("SLD_UI")})
 {
  auto* Slider = CastChecked<USlider>(Tree->FindWidget(Name));
  Slider->SetMinValue(0.f); Slider->SetMaxValue(1.f); Slider->SetStepSize(.01f);
 }
 // Keep navigation outside the scrolling content so it remains visible at every viewport size.
 auto* Root = CastChecked<UVerticalBox>(Tree->FindWidget(TEXT("VerticalBox_MenuRoot")));
 auto* Footer = CastChecked<UVerticalBox>(Tree->FindWidget(TEXT("VerticalBox_Footer")));
 auto* Back = CastChecked<UButton>(Tree->FindWidget(TEXT("Button_Back")));
 if (Back->GetParent() != Footer)
 {
  Back->RemoveFromParent();
  Footer->AddChildToVerticalBox(Back)->SetPadding(FMargin(20, 8));
 }
 if (!Tree->FindWidget(TEXT("Scroll_Settings")))
 {
  const auto Children = Root->GetAllChildren();
  Root->ClearChildren();
  auto* Scroll = Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("Scroll_Settings"));
  Scroll->SetScrollBarVisibility(ESlateVisibility::Visible);
  Scroll->AddChild(Content);
  for (UWidget* Child : Children)
  {
   auto* Slot = Root->AddChildToVerticalBox(Child == Content ? static_cast<UWidget*>(Scroll) : Child);
   if (Child == Content)
   {
    Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Slot->SetPadding(FMargin(20, 8));
   }
  }
 }
 // The native class owns audio binding. Keep Back and brightness event graphs.
 for (UEdGraph* Graph : Settings->UbergraphPages)
 {
  const auto Nodes = Graph->Nodes;
  for (UEdGraphNode* Node : Nodes)
   if (auto* Event = Cast<UK2Node_ComponentBoundEvent>(Node))
    if (Event->ComponentPropertyName == TEXT("SLD_Master") || Event->ComponentPropertyName == TEXT("SLD_Music") || Event->ComponentPropertyName == TEXT("SLD_SFX"))
     FBlueprintEditorUtils::RemoveNode(Settings, Event, true);
 }
 RemoveAudioCalls(Settings, {TEXT("LoadAudioSettings")});
 Tree->ForEachWidget([Settings](UWidget* Widget)
 {
  if (!Settings->WidgetVariableNameToGuidMap.Contains(Widget->GetFName()))
   Settings->WidgetVariableNameToGuidMap.Add(Widget->GetFName(), FGuid::NewGuid());
 });
 Settings->ParentClass = UChessAudioControlsWidget::StaticClass();
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Settings);
 FKismetEditorUtilities::CompileBlueprint(Settings);

 // Global controls become a view of subsystem state, with no track-starting side effects.
 for (UEdGraph* Graph : Global->UbergraphPages)
 {
  const auto Nodes = Graph->Nodes;
  for (UEdGraphNode* Node : Nodes) FBlueprintEditorUtils::RemoveNode(Global, Node, true);
 }
 const auto Functions = Global->FunctionGraphs;
 for (UEdGraph* Graph : Functions) FBlueprintEditorUtils::RemoveGraph(Global, Graph);
 Global->ParentClass = UChessGlobalAudioControlsWidget::StaticClass();
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Global);
 FKismetEditorUtilities::CompileBlueprint(Global);
 auto SetIcon = [Global](FName Name, const TCHAR* Path)
 {
  auto* Property = FindFProperty<FObjectProperty>(Global->GeneratedClass, Name);
  check(Property);
  Property->SetObjectPropertyValue_InContainer(Global->GeneratedClass->GetDefaultObject(), LoadObject<UTexture2D>(nullptr, Path));
 };
 SetIcon(TEXT("MutedIcon"), TEXT("/Game/_Project/Art/Sprites/UI/icons8-mute-50.icons8-mute-50"));
 SetIcon(TEXT("UnmutedIcon"), TEXT("/Game/_Project/Art/Sprites/UI/icons8-speaker-50.icons8-speaker-50"));
 RemoveAudioCalls(MainMenu, {TEXT("PlayMusic"), TEXT("StopMusic")});
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(MainMenu);
 FKismetEditorUtilities::CompileBlueprint(MainMenu);

 // Existing sources provide a complete baseline; per-piece authored sets can override defaults later.
 auto* Click = Sound(TEXT("/Game/_Project/Audio/SFX/UI/click.click"));
 auto* Move = Sound(TEXT("/Game/_Project/Audio/SFX/UI/misc_sound.misc_sound"));
 auto* Positive = Sound(TEXT("/Game/_Project/Audio/SFX/UI/positive.positive"));
 auto* Negative = Sound(TEXT("/Game/_Project/Audio/SFX/UI/negative.negative"));
 auto* Small = Sound(TEXT("/Game/_Project/Audio/SFX/Explosions/bang_01.bang_01"));
 auto* Medium = Sound(TEXT("/Game/_Project/Audio/SFX/Explosions/MediumBoom.MediumBoom"));
 auto* Large = Sound(TEXT("/Game/_Project/Audio/SFX/Explosions/BigBoom_Hansjorg_Malthanter_attrib_.BigBoom_Hansjorg_Malthanter_attrib_"));
 auto* Music = Sound(TEXT("/Game/_Project/Audio/Music/ElectrovaniaRemux.ElectrovaniaRemux"));
 FChessEntityAudioCollection Entities;
 Entities.DefaultEntitySounds.SelectSounds = {Click};
 Entities.DefaultEntitySounds.MoveSounds = {Move};
 Entities.DefaultEntitySounds.AttackSounds = {Negative};
 Entities.DefaultEntitySounds.DeathSounds = {Small};
 SetStruct(Audio, TEXT("EntitySounds"), Entities);
 FChessMusicAudioSet Tracks; Tracks.MenuMusicOptions = {Music}; Tracks.GameplayMusicOptions = {Music};
 SetStruct(Audio, TEXT("MusicSounds"), Tracks);
 FChessExplosionAudioSet Explosions; Explosions.SmallExplosions = {Small}; Explosions.MediumExplosions = {Medium}; Explosions.LargeExplosions = {Large};
 SetStruct(Audio, TEXT("ExplosionSounds"), Explosions);
 FChessResultAudioSet Results; Results.VictorySounds = {Positive}; Results.FailureSounds = {Negative};
 SetStruct(Audio, TEXT("ResultSounds"), Results);
 if (!Audio->ValidateAudioDataAsset()) return 1;
 for (const TCHAR* Name : {TEXT("WBP_CompanySplash"), TEXT("WBP_TitleSplash")})
 {
  const FString Path = FString::Printf(TEXT("/Game/_Project/UI/Widgets/Startup/%s.%s"), Name, Name);
  auto* Splash = LoadObject<UWidgetBlueprint>(nullptr, *Path);
  if (!Splash) return 1;
  TArray<UEdGraph*> Graphs;
  Splash->GetAllGraphs(Graphs);
  for (auto* Graph : Graphs) for (UEdGraphNode* Node : Graph->Nodes)
   if (auto* Call = Cast<UK2Node_CallFunction>(Node))
    if (Call->FunctionReference.GetMemberName() == TEXT("PlaySound2D") ||
        Call->FunctionReference.GetMemberName() == TEXT("PlayUISound"))
    {
     // Preserve shared sound/execution pins, but discard obsolete engine-call inputs.
     for (UEdGraphPin* Pin : Call->Pins) Pin->SetSavePinIfOrphaned(false);
     Call->SetFromFunction(UChessAudioBlueprintLibrary::StaticClass()->FindFunctionByName(TEXT("PlayUISound")));
     Call->ReconstructNode();
    }
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Splash);
  FKismetEditorUtilities::CompileBlueprint(Splash);
  if (Splash->Status == BS_Error || !SaveAsset(Splash)) return 1;
 }
 if (Settings->Status == BS_Error || Global->Status == BS_Error || MainMenu->Status == BS_Error) return 1;
 for (UObject* Asset : {static_cast<UObject*>(Settings), static_cast<UObject*>(Global), static_cast<UObject*>(MainMenu), static_cast<UObject*>(Audio)})
  if (!SaveAsset(Asset)) return 1;
 UE_LOG(LogTemp, Display, TEXT("CHESS_AUDIO_SETUP PASS: controls compiled, audio content validated, four assets saved."));
 return 0;
}
