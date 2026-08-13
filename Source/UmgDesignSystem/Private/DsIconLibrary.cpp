// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsIconLibrary.h"

#include "Brushes/SlateImageBrush.h"
#include "DsSettings.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogDsIcons, Log, All);

namespace
{
	bool GIconCacheBuilt = false;
	TMap<FName, FString> GIconPaths;
	TArray<FName> GIconNames;

	void ScanDirectory(const FString& Directory)
	{
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Directory / TEXT("*.svg")), /*Files*/ true, /*Dirs*/ false);
		Files.Sort();
		for (const FString& File : Files)
		{
			const FName IconName(*FPaths::GetBaseFilename(File));
			// Later directories win, letting projects shadow built-in icons.
			GIconPaths.Add(IconName, FPaths::ConvertRelativePathToFull(Directory / File));
		}
	}

	void EnsureCache()
	{
		if (GIconCacheBuilt)
		{
			return;
		}
		GIconCacheBuilt = true;
		GIconPaths.Reset();
		GIconNames.Reset();

		if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("UmgDesignSystem")))
		{
			ScanDirectory(Plugin->GetBaseDir() / TEXT("Resources") / TEXT("Icons"));
		}

		if (const UDsSettings* Settings = GetDefault<UDsSettings>())
		{
			for (const FString& RelativeDir : Settings->AdditionalIconDirectories)
			{
				if (!RelativeDir.IsEmpty())
				{
					ScanDirectory(FPaths::ProjectDir() / RelativeDir);
				}
			}
		}

		GIconPaths.GenerateKeyArray(GIconNames);
		GIconNames.Sort(FNameLexicalLess());

		UE_LOG(LogDsIcons, Verbose, TEXT("Icon cache built: %d icons."), GIconNames.Num());
	}
}

TArray<FName> UDsIconLibrary::GetIconNames()
{
	EnsureCache();
	return GIconNames;
}

bool UDsIconLibrary::HasIcon(FName IconName)
{
	EnsureCache();
	return GIconPaths.Contains(IconName);
}

FString UDsIconLibrary::ResolveIconPath(FName IconName)
{
	EnsureCache();
	if (const FString* Path = GIconPaths.Find(IconName))
	{
		return *Path;
	}
	return FString();
}

FSlateBrush UDsIconLibrary::MakeIconBrush(FName IconName, float Size, FLinearColor Tint)
{
	const FString Path = ResolveIconPath(IconName);
	if (Path.IsEmpty())
	{
		if (!IconName.IsNone())
		{
			UE_LOG(LogDsIcons, Warning, TEXT("Unknown icon '%s'."), *IconName.ToString());
		}
		FSlateBrush Empty;
		Empty.DrawAs = ESlateBrushDrawType::NoDrawType;
		Empty.ImageSize = FVector2f(Size, Size);
		return Empty;
	}

	// ESlateBrushImageType::Vector routes the brush through Slate's SVG
	// rasterizer cache, which re-rasterizes per size and DPI scale.
	return FSlateVectorImageBrush(Path, FVector2f(Size, Size), FSlateColor(Tint));
}

void UDsIconLibrary::InvalidateCache()
{
	GIconCacheBuilt = false;
}

TArray<FString> UDsIconLibrary::GetIconNameOptions()
{
	EnsureCache();
	TArray<FString> Options;
	Options.Reserve(GIconNames.Num() + 1);
	Options.Add(TEXT("None"));
	for (const FName& Name : GIconNames)
	{
		Options.Add(Name.ToString());
	}
	return Options;
}
