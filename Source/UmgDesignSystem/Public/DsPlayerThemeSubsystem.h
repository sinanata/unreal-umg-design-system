// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "DsTypes.h"
#include "DsPlayerThemeSubsystem.generated.h"

class UDsTheme;

/**
 * A theme override for one local player, resolved ahead of the game-instance
 * theme.
 *
 * This exists for split-screen: two players on one game instance share a
 * UDsThemeSubsystem, so without this layer a colorblind palette or a larger
 * text scale for player one would also change player two's screen.
 *
 * Widgets pick it up automatically - UDsTheme::Resolve walks from the widget
 * to its owning user widget to its local player before anything else.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsPlayerThemeSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** This player's theme override, or null to follow the game instance. */
	UFUNCTION(BlueprintPure, Category = "Design System|Theme")
	const UDsTheme* GetPlayerTheme() const { return PlayerTheme; }

	/** Override this player's theme. Null clears it. Repaints this player's UI. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Theme")
	void SetPlayerTheme(UDsTheme* Theme);

	/** Override with a built-in palette (a transient theme, no asset needed). */
	UFUNCTION(BlueprintCallable, Category = "Design System|Theme")
	void SetPlayerThemePreset(EDsThemePreset Preset);

	/**
	 * Apply per-player accessibility on top of whatever theme this player would
	 * otherwise resolve. Builds a transient child theme that inherits every
	 * other token, so the palette keeps tracking its source.
	 */
	UFUNCTION(BlueprintCallable, Category = "Design System|Accessibility")
	void SetPlayerAccessibility(bool bReducedMotion, float TextScale, EDsDensity Density,
		EDsColorVision ColorVision);

	/** Drop the accessibility layer and any theme override. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Theme")
	void ClearPlayerTheme();

private:
	UPROPERTY(Transient)
	TObjectPtr<UDsTheme> PlayerTheme;

	/** Lazily-built transient instances of the built-in palettes, one per preset. */
	UPROPERTY(Transient)
	TMap<EDsThemePreset, TObjectPtr<UDsTheme>> PresetThemes;
};
