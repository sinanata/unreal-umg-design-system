// Copyright (c) 2026 Sinan Ata. MIT License.

using System.IO;
using UnrealBuildTool;

public class UmgDesignSystem : ModuleRules
{
	public UmgDesignSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"Slate",
			"SlateCore",
			"UMG",
			"DeveloperSettings",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Projects",       // IPluginManager - resolving the plugin's Resources/Icons directory
			"Json",           // the W3C design-token pipeline (Ds.Tokens.Import / Export)
			"JsonUtilities",
			"ApplicationCore", // input-device detection for DsInputPrompt
		});

		// The icon set ships as loose SVG files (not UAssets) so the same artwork feeds
		// Slate's runtime SVG rasterizer at any DPI. NonUFS keeps them plain files in
		// packaged builds, which FSlateSVGRasterizer can always read on every platform.
		RuntimeDependencies.Add(
			Path.Combine(PluginDirectory, "Resources", "Icons", "*.svg"),
			StagedFileType.NonUFS);
	}
}
