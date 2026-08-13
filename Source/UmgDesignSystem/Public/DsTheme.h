// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Fonts/SlateFontInfo.h"
#include "DsTypes.h"
#include "DsTheme.generated.h"

class UFont;

/**
 * Fired whenever the visual state of the design system may have changed:
 * the active theme was swapped at runtime, or a theme asset was edited in
 * the editor. Every Ds widget listens and re-resolves its style.
 *
 * The signal is deliberately global and payload-free: widgets re-resolve
 * *their own* theme through their own world, so multiple PIE instances with
 * different active themes each restyle correctly on a shared broadcast.
 */
struct UMGDESIGNSYSTEM_API FDsThemeEvents
{
	static FSimpleMulticastDelegate OnThemeChanged;
};

/** One accent color ramp: rest / hover / press plus a 16%-alpha soft fill. */
USTRUCT(BlueprintType)
struct UMGDESIGNSYSTEM_API FDsAccentRamp
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accent")
	FLinearColor Base = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accent")
	FLinearColor Hover = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accent")
	FLinearColor Press = FLinearColor::White;

	/** Base at 16% alpha - chips, soft badges, selected rows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accent")
	FLinearColor Soft = FLinearColor::White;
};

/** One entry of the type ramp: size, weight, and tracking for a text role. */
USTRUCT(BlueprintType)
struct UMGDESIGNSYSTEM_API FDsTypeRole
{
	GENERATED_BODY()

	FDsTypeRole() = default;
	FDsTypeRole(float InSize, EDsFontWeight InWeight, int32 InLetterSpacing = 0)
		: Size(InSize), Weight(InWeight), LetterSpacing(InLetterSpacing) {}

	/** Font size in Slate units (points at 96 dpi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type", meta = (ClampMin = "1"))
	float Size = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type")
	EDsFontWeight Weight = EDsFontWeight::Regular;

	/** Tracking in 1/1000 em, applied via FSlateFontInfo::LetterSpacing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type")
	int32 LetterSpacing = 0;
};

/**
 * The design-token store. Every color, radius, spacing, and motion value the
 * widgets consume lives here - widgets never carry literal colors.
 *
 * The class defaults ARE the dark theme, so the system works with zero
 * content assets: no theme asset assigned anywhere still renders the full
 * dark design system (widgets fall back to this class's CDO).
 *
 * To author a custom theme: right-click in the Content Browser ->
 * Miscellaneous -> Data Asset -> DsTheme, then edit tokens (start from a
 * preset via the ApplyDarkPreset / ApplyLightPreset buttons in the details
 * panel). Assign it project-wide in Project Settings -> Plugins ->
 * UMG Design System, or swap it at runtime through UDsThemeSubsystem.
 */
UCLASS(BlueprintType)
class UMGDESIGNSYSTEM_API UDsTheme : public UDataAsset
{
	GENERATED_BODY()

public:
	UDsTheme();

	// ---------- Colors: brand and semantic accents ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Accents")
	FDsAccentRamp Primary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Accents")
	FDsAccentRamp Secondary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Accents")
	FDsAccentRamp Tertiary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Accents")
	FDsAccentRamp Warning;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Accents")
	FDsAccentRamp Danger;

	// ---------- Colors: text ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Text")
	FLinearColor TextPrimary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Text")
	FLinearColor TextSecondary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Text")
	FLinearColor TextDisabled;

	/** Ink used on accent-filled surfaces (e.g. the label of a primary button). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Text")
	FLinearColor TextOnAccent;

	// ---------- Colors: surfaces ----------

	/** The deepest layer - screen background, and the recessed fill of text inputs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Surfaces")
	FLinearColor Background;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Surfaces")
	FLinearColor Surface;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Surfaces")
	FLinearColor SurfaceElevated;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Surfaces")
	FLinearColor SurfaceHover;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Surfaces")
	FLinearColor BorderColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Surfaces")
	FLinearColor BorderStrong;

	/** Scrim behind modals. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Surfaces")
	FLinearColor Overlay;

	// ---------- Colors: rarity ----------
	// Deliberately identical in the built-in dark and light palettes:
	// rarity carries meaning, and meaning does not change with the lights.

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Rarity")
	FLinearColor RarityCommon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Rarity")
	FLinearColor RarityRare;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Rarity")
	FLinearColor RarityEpic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Rarity")
	FLinearColor RarityLegendary;

	// ---------- Typography ----------

	/**
	 * Composite font (UFont, "Offline"/composite type) for every text role.
	 * Unset = the engine's built-in Roboto composite, which ships Light /
	 * Regular / Medium / Bold / Black faces - so weights work out of the box.
	 *
	 * When assigning your own font, name its typeface entries after
	 * EDsFontWeight values ("Regular", "Medium", "SemiBold", "Bold", ...).
	 * A missing entry silently falls back to the font's first face.
	 *
	 * Cooking note: this is a soft reference. If your theme asset is only
	 * referenced from Project Settings, add the font (or the theme) to a
	 * PrimaryAssetLabel or DirectoriesToAlwaysCook so it gets packaged.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	TSoftObjectPtr<UFont> FontFamily;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	FDsTypeRole H1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	FDsTypeRole H2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	FDsTypeRole H3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	FDsTypeRole Body1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	FDsTypeRole Body2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	FDsTypeRole Caption;

	// ---------- Radii ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Radii")
	float RadiusXS;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Radii")
	float RadiusSM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Radii")
	float RadiusMD;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Radii")
	float RadiusLG;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Radii")
	float RadiusXL;

	// ---------- Spacing ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Spacing")
	float Space1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Spacing")
	float Space2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Spacing")
	float Space3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Spacing")
	float Space4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Spacing")
	float Space5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Spacing")
	float Space6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Spacing")
	float Space8;

	// ---------- Borders ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Borders")
	float BorderThin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Borders")
	float BorderRegular;

	// ---------- Motion ----------

	/** Micro-interaction duration in seconds (press scale, knob slide). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Motion")
	float MotionFast;

	/** Larger transition duration in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Motion")
	float MotionMedium;

	// ---------- Accessors ----------

	const FDsAccentRamp& GetAccent(EDsAccent Accent) const;
	const FDsTypeRole& GetTypeRole(EDsTextRole Role) const;
	FLinearColor GetRarityColor(EDsRarity Rarity) const;
	float GetRadius(EDsRadius Radius) const;
	float GetSpace(EDsSpace Space) const;

	/** Builds the Slate font for a text role, resolving FontFamily or the engine default. */
	FSlateFontInfo MakeFontInfo(EDsTextRole Role) const;
	FSlateFontInfo MakeFontInfo(float Size, EDsFontWeight Weight, int32 LetterSpacing = 0) const;

	// ---------- Presets ----------

	/** Overwrites every token with the built-in palette. */
	void ApplyPreset(EDsThemePreset Preset);

	/** Reset this asset to the built-in dark palette. */
	UFUNCTION(CallInEditor, Category = "Theme Presets")
	void ApplyDarkPreset();

	/** Reset this asset to the built-in light palette. */
	UFUNCTION(CallInEditor, Category = "Theme Presets")
	void ApplyLightPreset();

	/**
	 * The theme every Ds widget uses, resolved for a context object:
	 * the context's game instance's UDsThemeSubsystem active theme, else the
	 * project default from UDsSettings, else this class's CDO (= built-in dark).
	 * Never returns null.
	 */
	static const UDsTheme* Resolve(const UObject* WorldContext);

	/** sRGB hex (0xRRGGBB) to linear color, the format the palettes are authored in. */
	static FLinearColor Hex(uint32 RGB, float Alpha = 1.0f);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
