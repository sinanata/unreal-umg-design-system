// Copyright (c) 2026 Sinan Ata. MIT License.

using UnrealBuildTool;

public class UmgDesignSystemEditor : ModuleRules
{
	public UmgDesignSystemEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UmgDesignSystem",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"InputCore",
			"Slate",
			"SlateCore",
			"UMG",
			"UnrealEd",          // FAssetTypeActions, editor bootstrap
			"ToolMenus",         // the Window menu entry
			"PropertyEditor",    // the UDsTheme details customization
			"WorkspaceMenuStructure",
			"Projects",
			"DeveloperSettings",
			"Json",              // W3C design-token import / export
			"JsonUtilities",
			"DesktopPlatform",   // file pickers for the token pipeline
		});
	}
}
