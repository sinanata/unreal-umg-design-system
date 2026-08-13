// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"

class UDsTheme;

/**
 * The gallery's preset palette shelf: twelve Codigrate IDE palettes
 * (codigrate.com) ported from the editor's bundled themes.
 * Showcase-only on purpose - the design system core knows nothing about
 * them; they exist to prove that re-theming is one call.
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
	TArrayView<const FDsGalleryPalette> Get();

	/**
	 * Projects a palette onto a theme (surface layering confirmed with the
	 * palette author; borders/hover/disabled synthesized in sRGB space;
	 * rarity kept at design-system defaults because rarity carries meaning).
	 */
	void ApplyToTheme(const FDsGalleryPalette& Palette, UDsTheme& Theme);
}
