// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TP_STEAMSS_TEST : ModuleRules
{
	public TP_STEAMSS_TEST(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "OnlineSubsystem","OnlineSubsystemSteam" });
	}
}
