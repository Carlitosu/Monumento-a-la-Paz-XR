using UnrealBuildTool;

public class MonumentoGestos : ModuleRules
{
    public MonumentoGestos(ReadOnlyTargetRules Target) : base(Target)
    {
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "AugmentedReality", "Slate", "SlateCore" });
    }
}
