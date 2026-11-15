using UnrealBuildTool;
public class ChessplosionEditor : ModuleRules
{
 public ChessplosionEditor(ReadOnlyTargetRules Target) : base(Target)
 {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "Chessplosion", "UnrealEd", "UMG", "UMGEditor", "BlueprintGraph", "SlateCore" });
 }
}
