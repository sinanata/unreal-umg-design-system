// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DsTypes.h"
#include "DsSettings.generated.h"

class UDsTheme;

/**
 * Project-wide configuration, surfaced under
 * Project Settings -> Plugins -> UMG Design System.
 *
 * Everything is optional: with no settings touched the system runs on the
 * built-in dark palette and the plugin's 125-icon set.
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
	 * UDsTheme is a UPrimaryDataAsset, so adding it to an Asset Manager
	 * primary asset type (or a PrimaryAssetLabel) is enough to cook it. If the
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

	// ---------- Accessibility defaults ----------
	// Applied at game-instance startup as a layer over the project theme, so a
	// build can ship with these on without any gameplay code. Players change
	// them at runtime through UDsThemeSubsystem or UDsPlayerThemeSubsystem.

	/** Collapse every animation in the system to an instant state change. */
	UPROPERTY(EditAnywhere, config, Category = "Accessibility")
	bool bReducedMotion = false;

	/** Multiplier on every text role. 1.0 is as authored. */
	UPROPERTY(EditAnywhere, config, Category = "Accessibility",
		meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float TextScale = 1.0f;

	/** Scales control heights, spacing, and icon sizes together. */
	UPROPERTY(EditAnywhere, config, Category = "Accessibility")
	EDsDensity Density = EDsDensity::Comfortable;

	/** Re-maps the accents to a palette that stays separable under a dichromacy. */
	UPROPERTY(EditAnywhere, config, Category = "Accessibility")
	EDsColorVision ColorVision = EDsColorVision::Normal;

	/**
	 * Populate USlateAccessibleWidgetData on Ds widgets so screen readers can
	 * announce them. Costs a little memory per widget; on by default because a
	 * design system that cannot be read aloud is not finished.
	 */
	UPROPERTY(EditAnywhere, config, Category = "Accessibility")
	bool bScreenReaderSupport = true;

	virtual FName GetCategoryName() const override { return FName(TEXT("Plugins")); }

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
