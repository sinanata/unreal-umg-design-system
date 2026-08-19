// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"

class UDsTheme;

/**
 * A preset palette shelf: twelve Codigrate IDE palettes (codigrate.com)
 * ported from the editor's bundled themes.
 *
 * The design system core still knows nothing about them - nothing inside the
 * plugin reads one except the gallery, and the built-in presets on UDsTheme
 * remain the defaults. They are public because the gallery's whole claim is
 * that re-theming is one call, and a claim a consuming game cannot make is a
 * demo rather than an API:
 *
 *     UDsTheme* Theme = NewObject<UDsTheme>(Outer);
 *     DsGalleryPalettes::ApplyToTheme(*DsGalleryPalettes::Find(TEXT("Tokyo")), *Theme);
 *     GetGameInstance()->GetSubsystem<UDsThemeSubsystem>()->SetActiveTheme(Theme);
 */
struct FDsGalleryPalette
{
	const TCHAR* Name;
	bool bLight;
	// Codigrate interface tokens, sRGB hex.
	uint32 EditorBackground;   // -> Background (deepest pit, page bg)
	uint32 WindowBackground;   // -> Surface (body / cards / sections)
	uint32 SurfaceRaised;      // -> SurfaceElevated (raised chrome)
	uint32 Accent;             // -> Primary
	uint32 Info;               // -> Secondary
	uint32 Alternate;          // -> Tertiary
	uint32 Warning;            // -> Warning
	uint32 WarningFocused;     // -> Warning hover
	uint32 Error;              // -> Danger
	uint32 PrimaryForeground;  // -> TextPrimary
	uint32 SecondaryForeground;// -> TextSecondary
};

namespace DsGalleryPalettes
{
	UMGDESIGNSYSTEM_API TArrayView<const FDsGalleryPalette> Get();

	/**
	 * The palette with this name, or null. Case-insensitive.
	 *
	 * By name rather than by index because the shelf is ordered alphabetically
	 * and a game that picked entry three would silently change colour the day a
	 * thirteenth palette lands ahead of it.
	 */
	UMGDESIGNSYSTEM_API const FDsGalleryPalette* Find(const TCHAR* Name);

	/**
	 * Projects a palette onto a theme (surface layering confirmed with the
	 * palette author; borders/hover/disabled synthesized in sRGB space;
	 * rarity kept at design-system defaults because rarity carries meaning).
	 *
	 * Starts from the matching built-in mood, so metrics, typography and
	 * component geometry stay at design-system values and only the colour story
	 * flows in - which means a theme built this way is a starting point a
	 * project can then override token by token.
	 */
	UMGDESIGNSYSTEM_API void ApplyToTheme(const FDsGalleryPalette& Palette, UDsTheme& Theme);
}
