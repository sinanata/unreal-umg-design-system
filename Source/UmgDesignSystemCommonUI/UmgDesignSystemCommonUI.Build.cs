// Copyright (c) 2026 Sinan Ata. MIT License.

using System.IO;
using System.Text.RegularExpressions;
using UnrealBuildTool;

/**
 * The optional CommonUI bridge.
 *
 * CommonUI is never a dependency of the design system - that promise is what
 * lets an indie project clone the repo into Plugins/ and build with nothing
 * else enabled. So this module always compiles, and compiles to nothing unless
 * the host project has CommonUI switched on, in which case WITH_DS_COMMONUI
 * turns the bridge on.
 */
public class UmgDesignSystemCommonUI : ModuleRules
{
	public UmgDesignSystemCommonUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"UMG",
			"UmgDesignSystem",
		});

		bool bCommonUIEnabled = IsPluginEnabled(Target, "CommonUI");
		if (bCommonUIEnabled)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"CommonUI",
				"CommonInput",
			});
		}

		PublicDefinitions.Add("WITH_DS_COMMONUI=" + (bCommonUIEnabled ? "1" : "0"));
	}

	/**
	 * Reads the host .uproject rather than asking UBT, because a module's
	 * rules object has no view of the resolved plugin set. Crude, but the
	 * failure mode is safe in both directions: a false negative compiles the
	 * bridge out, and a false positive fails loudly at link time rather than
	 * silently shipping half a feature.
	 */
	private static bool IsPluginEnabled(ReadOnlyTargetRules Target, string PluginName)
	{
		if (Target.ProjectFile == null || !File.Exists(Target.ProjectFile.FullName))
		{
			return false;
		}

		string Text = File.ReadAllText(Target.ProjectFile.FullName);
		string Pattern = "\"Name\"\\s*:\\s*\"" + Regex.Escape(PluginName) + "\"";
		Match NameMatch = Regex.Match(Text, Pattern);
		if (!NameMatch.Success)
		{
			return false;
		}

		// Look at the rest of this JSON object for an explicit "Enabled": false.
		int End = Text.IndexOf('}', NameMatch.Index);
		string Entry = End > NameMatch.Index
			? Text.Substring(NameMatch.Index, End - NameMatch.Index)
			: Text.Substring(NameMatch.Index);
		return !Regex.IsMatch(Entry, "\"Enabled\"\\s*:\\s*false", RegexOptions.IgnoreCase);
	}
}
