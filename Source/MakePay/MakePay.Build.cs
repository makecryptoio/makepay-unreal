using UnrealBuildTool;

public class MakePay : ModuleRules
{
    public MakePay(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "HTTP",
            "Json"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "JsonUtilities"
        });
    }
}
