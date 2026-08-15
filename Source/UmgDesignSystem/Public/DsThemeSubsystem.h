// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DsTypes.h"
#include "DsThemeSubsystem.generated.h"

class UDsTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsOnThemeChanged, const UDsTheme*, NewTheme);

/**
 * Owns the active theme for one game instance and broadcasts theme swaps.
 *
 * Every Ds widget re-resolves and re-applies its style when the theme
 * changes, so SetActiveThemePreset(EDsThemePreset::Light) at runtime
 * repaints the entire UI in one call.
 *
 * For split-screen, per-player overrides live in UDsPlayerThemeSubsystem and
 * are resolved ahead of this one.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsThemeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * The theme this game instance runs on, including any accessibility layer.
	 * Null until set = project default / built-in dark.
	 */
	UFUNCTION(BlueprintPure, Category = "Design System|Theme")
	const UDsTheme* GetActiveTheme() const { return ActiveTheme; }

	/** The theme before accessibility options were layered on top. */
	UFUNCTION(BlueprintPure, Category = "Design System|Theme")
	const UDsTheme* GetBaseTheme() const { return BaseTheme; }

	/** Swap the active theme asset. Null reverts to the project default. Repaints all Ds widgets. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Theme")
	void SetActiveTheme(UDsTheme* Theme);

	/** Swap to one of the built-in palettes (a transient theme object, no asset needed). */
	UFUNCTION(BlueprintCallable, Category = "Design System|Theme")
	void SetActiveThemePreset(EDsThemePreset Preset);

	// ---------- Accessibility ----------
	// These layer a transient child theme over the base, so they survive a
	// later palette swap instead of freezing a copy of today's colors.

	/** Collapse every animation in the system to an instant state change. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Accessibility")
	void SetReducedMotion(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Design System|Accessibility")
	bool IsReducedMotion() const { return bReducedMotion; }

	/** Scale every text role. 1.0 is as authored; 1.3 is a common accessibility step. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Accessibility")
	void SetTextScale(float Scale);

	UFUNCTION(BlueprintPure, Category = "Design System|Accessibility")
	float GetTextScale() const { return TextScale; }

	/** Scale control heights, spacing, and icon sizes together. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Accessibility")
	void SetDensity(EDsDensity InDensity);

	UFUNCTION(BlueprintPure, Category = "Design System|Accessibility")
	EDsDensity GetDensity() const { return Density; }

	/** Re-map the accents to a palette that stays separable under a dichromacy. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Accessibility")
	void SetColorVision(EDsColorVision InColorVision);

	UFUNCTION(BlueprintPure, Category = "Design System|Accessibility")
	EDsColorVision GetColorVision() const { return ColorVision; }

	/** Fired after the active theme changes. */
	UPROPERTY(BlueprintAssignable, Category = "Design System|Theme")
	FDsOnThemeChanged OnThemeChanged;

private:
	/** What ActiveTheme resolves to once accessibility options are applied. */
	UPROPERTY(Transient)
	TObjectPtr<UDsTheme> ActiveTheme;

	/** The theme as chosen, before the accessibility layer. */
	UPROPERTY(Transient)
	TObjectPtr<UDsTheme> BaseTheme;

	/** Lazily-built transient instances of the built-in palettes, one per preset. */
	UPROPERTY(Transient)
	TMap<EDsThemePreset, TObjectPtr<UDsTheme>> PresetThemes;

	UPROPERTY(Transient)
	bool bReducedMotion = false;

	UPROPERTY(Transient)
	float TextScale = 1.0f;

	UPROPERTY(Transient)
	EDsDensity Density = EDsDensity::Comfortable;

	UPROPERTY(Transient)
	EDsColorVision ColorVision = EDsColorVision::Normal;

	/** Rebuilds ActiveTheme from BaseTheme + the accessibility options, then broadcasts. */
	void RebuildActiveTheme();
};
