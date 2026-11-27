using UnrealBuildTool;

public class PEPScienceHardDrives : ModuleRules
{
	public PEPScienceHardDrives(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"DummyHeaders",
			"FactoryGame",
			"SML"
		});
	}
}
