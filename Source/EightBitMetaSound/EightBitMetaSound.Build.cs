using UnrealBuildTool;

public class EightBitMetaSound : ModuleRules
{
	public EightBitMetaSound(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"AudioExtensions",
			"Core",
			"CoreUObject",
			"Engine",
			"MetasoundEngine",
			"MetasoundFrontend",
			"MetasoundGraphCore",
			"MetasoundStandardNodes",
			"SignalProcessing"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AudioMixer",
			"Json",
			"JsonUtilities",
			"MetasoundGenerator",
			"Projects"
		});

		PrivateDefinitions.AddRange(new string[]
		{
			"METASOUND_PLUGIN=EightBitMetaSound",
			"METASOUND_MODULE=EightBitMetaSound"
		});

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"MetasoundEditor",
				"UnrealEd"
			});
		}
	}
}
