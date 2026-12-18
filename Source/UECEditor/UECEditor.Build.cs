using UnrealBuildTool;

public class UECEditor : ModuleRules
{
    public UECEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
            "AssetRegistry", "UnrealEd", "UEC"
        });
    }
}
