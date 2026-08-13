// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DsSettings.generated.h"

class UDsTheme;

/**
 * Project-wide configuration, surfaced under
 * Project Settings -> Plugins -> UMG Design System.
 *
 * Everything is optional: with no settings touched the system runs on the
 * built-in dark palette and the plugin's 120-icon set.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "UMG Design System"))
class UMGDESIGNSYSTEM_API UDsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDsSettings();

	/**
	 * The theme used when no runtime theme has been set through
	 * UDsThemeSubsystem, and the theme shown in the UMG designer.
	 * Unset = the built-in dark palette.
	 *
	 * Cooking note: settings hold a soft reference, which on its own does not
	 * cook the asset. Reference the theme from gameplay, or add its folder to
	 * "Additional Asset Directories to Cook" / a PrimaryAssetLabel. If the
	 * asset is missing in a packaged build the system logs a warning and falls
	 * back to the built-in dark palette rather than breaking your UI.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Theme")
	TSoftObjectPtr<UDsTheme> DefaultTheme;

	/**
	 * Extra icon directories, relative to the project root (e.g. "UI/Icons").
	 * SVG files in these folders join the built-in set; a file with the same
	 * name as a built-in icon overrides it. Package them via the
	 * "Additional Non-Asset Directories To Copy" project packaging setting.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Icons")
	TArray<FString> AdditionalIconDirectories;

	virtual FName GetCategoryName() const override { return FName(TEXT("Plugins")); }

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
