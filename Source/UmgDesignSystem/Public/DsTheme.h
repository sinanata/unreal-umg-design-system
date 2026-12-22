// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Fonts/SlateFontInfo.h"
#include "DsMetrics.h"
#include "DsTypes.h"
#include "DsTheme.generated.h"

class UFont;
class ULocalPlayer;

/**
 * Fired whenever the visual state of the design system may have changed:
 * the active theme was swapped at runtime, or a theme asset was edited in
 * the editor. Every Ds widget listens and re-resolves its style.
 *
 * The signal is deliberately global and payload-free: widgets re-resolve
 * *their own* theme through their own world, so multiple PIE instances with
 * different active themes each restyle correctly on a shared broadcast.
 *
 * Always signal through Broadcast() or RequestBroadcast() rather than
 * OnThemeChanged.Broadcast() directly - the revision counter that lets
 * widgets skip redundant work is bumped here, not by the delegate.
 */
struct UMGDESIGNSYSTEM_API FDsThemeEvents
{
	/** Subscribe here. Do not broadcast through it; call Broadcast() instead. */
	static FSimpleMulticastDelegate OnThemeChanged;

	/** Bump the revision and restyle every live Ds widget immediately. */
	static void Broadcast();

	/**
	 * Coalesced restyle: many token writes in one frame produce one broadcast
	 * at the end of it. This is what a color picker drag, a settings screen
	 * writing several tokens, or a preset swap should use.
	 */
	static void RequestBroadcast();

	/**
	 * Incremented on every broadcast. Widgets cache it alongside their resolved
	 * theme and skip re-resolving while it has not moved - which turns most
	 * SynchronizeProperties calls into an integer comparison.
	 */
	static uint32 GetRevision();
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

/** One entry of the type ramp: how a text role is set. */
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

	/** Set the role in capitals, however its text was written. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type")
	bool bAllCaps = false;

	/** Degrees the letters lean forward. Zero is upright; a heavy display face takes around nine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type", meta = (ClampMin = "-30", ClampMax = "30"))
	float Slant = 0.0f;

	/**
	 * A hard block of TextShadow behind the letters, down and to the right, as
	 * a share of the size. It is what gives a heavy face its weight over a
	 * picture. Zero for none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type", meta = (ClampMin = "0", ClampMax = "0.25"))
	float ShadowOffset = 0.0f;
};

/**
 * Everything a button variant is, as colors. The built-in five are seeded
 * from the accent ramps in ApplyPreset; a project adds its own by name
 * without touching the EDsButtonVariant enum - which is the difference
 * between extending the system and forking it.
 */
USTRUCT(BlueprintType)
struct UMGDESIGNSYSTEM_API FDsButtonVariantTokens
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill")
	FLinearColor Fill = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill")
	FLinearColor FillHover = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill")
	FLinearColor FillPress = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill")
	FLinearColor FillDisabled = FLinearColor::Transparent;

	/** Label and glyph color, carried per state through FButtonStyle's foregrounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink")
	FLinearColor Ink = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink")
	FLinearColor InkHover = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink")
	FLinearColor InkPress = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink")
	FLinearColor InkDisabled = FLinearColor::Gray;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline")
	FLinearColor Outline = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline")
	FLinearColor OutlineHover = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline")
	FLinearColor OutlinePress = FLinearColor::Transparent;
};

/** A badge variant in both its soft and solid forms. */
USTRUCT(BlueprintType)
struct UMGDESIGNSYSTEM_API FDsBadgeVariantTokens
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soft")
	FLinearColor SoftFill = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soft")
	FLinearColor SoftInk = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Solid")
	FLinearColor SolidFill = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Solid")
	FLinearColor SolidInk = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline")
	FLinearColor Outline = FLinearColor::Transparent;
};

/**
 * The design-token store. Every color, radius, spacing, metric, and motion
 * value the widgets consume lives here - widgets never carry literal values.
 *
 * The class defaults ARE the dark theme, so the system works with zero
 * content assets: no theme asset assigned anywhere still renders the full
 * dark design system (widgets fall back to this class's CDO).
 *
 * Tokens come in three tiers, which is what lets a project extend the system
 * instead of forking it:
 *
 *   1. Primitives  - raw named colors ("green.500"), the vocabulary a design
 *                    tool exports. Optional; import them with Ds.Tokens.Import.
 *   2. Semantics   - Primary, Surface, TextPrimary ... what the design system
 *                    means. These are what widgets read.
 *   3. Components  - Metrics, ButtonVariants, BadgeVariants: the numbers and
 *                    color sets that make a control a control.
 *
 * A theme may declare a Parent and override only what differs; everything
 * else is materialized from the chain, so upstream palette changes flow
 * through instead of silently drifting.
 *
 * To author one: Content Browser -> Miscellaneous -> Data Asset -> DsTheme,
 * then edit tokens (start from a preset via the Apply*Preset buttons).
 * Assign it project-wide in Project Settings -> Plugins -> UMG Design System,
 * or swap it at runtime through UDsThemeSubsystem.
 */
UCLASS(BlueprintType)
class UMGDESIGNSYSTEM_API UDsTheme : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UDsTheme();

	// ---------- Inheritance ----------

	/**
	 * Inherit every token from this theme, overriding only what you edit.
	 * Editing a property in the details panel marks it overridden; use
	 * "Clear Overrides" to fall back to the parent wholesale.
	 *
	 * Cycles are detected and broken (the chain is walked with a depth cap).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inheritance")
	TObjectPtr<UDsTheme> Parent;

	/**
	 * Properties this theme authors itself. Everything else is materialized
	 * from Parent. Maintained automatically in the editor; set it explicitly
	 * only if you are building themes from code.
	 */
	UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "Inheritance")
	TSet<FName> OverriddenTokens;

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

	/** The hard block behind the letters of any type role with a ShadowOffset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Text")
	FLinearColor TextShadow;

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

	// ---------- Colors: controls ----------

	/**
	 * The switch knob. White in both built-in palettes, because a knob is a
	 * physical object rather than a themed surface - but it is a token, so a
	 * palette with a near-white off-track can move it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Controls")
	FLinearColor KnobFill;

	/**
	 * A faint ring around the knob. Without it the knob vanishes against the
	 * light theme's near-white off-track - the exact bug this token exists to
	 * make impossible to reintroduce by accident.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Controls")
	FLinearColor KnobRing;

	// ---------- Colors: focus ----------

	/**
	 * The ring drawn around the keyboard- or gamepad-focused control. Kept
	 * separate from the accents on purpose: focus must stay visible against
	 * every surface and every accent-filled control, including Danger.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors|Focus")
	FLinearColor FocusRing;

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
	 * Resolved once per theme change (not per text widget), so this can be a
	 * soft reference without costing anything at style time.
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

	/**
	 * How a control's own label is set: a button, a tab, a badge, a stepper's
	 * value. Every control keeps its own label size, so Size here is a
	 * percentage of that one - 100 leaves it alone, and a face with tall
	 * capitals wants less. LetterSpacing is added to what the control asks for.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography")
	FDsTypeRole Label;

	/**
	 * Accessibility text scale, applied to every role. Layouts that use the
	 * spacing scale and let controls size to content survive 1.3x; fixed
	 * heights do not, which is why MinTouchTarget and density exist.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Typography",
		meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float TextScale;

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

	// ---------- Component metrics ----------

	/** Control heights, icon sizes, toggle geometry, focus ring - see FDsMetrics. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Components")
	FDsMetrics Metrics;

	/** Scales control heights, spacing, and icon sizes together. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Density")
	EDsDensity Density;

	/** An extra multiplier on top of Density, for per-platform tuning. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Density",
		meta = (ClampMin = "0.25", ClampMax = "4.0"))
	float ScaleMultiplier;

	/** Clamp control heights up to Metrics.MinTouchTarget. Turn on for touch builds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Density")
	bool bEnforceMinTouchTarget;

	// ---------- Motion ----------

	/** Micro-interaction duration in seconds (press scale, knob slide). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Motion")
	float MotionFast;

	/** Larger transition duration in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Motion")
	float MotionMedium;

	/**
	 * Collapse every animation in the system to an instant state change.
	 * Read through GetMotionFast/GetMotionMedium, so one flag covers every
	 * widget without any of them knowing about the setting.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics|Motion")
	bool bReducedMotion;

	// ---------- Token tiers 1 and 3: primitives and extensions ----------

	/**
	 * Tier 1. Raw named colors as a design tool exports them ("green.500").
	 * Nothing reads these directly; they are the source semantics are authored
	 * from, and what Ds.Tokens.Import writes.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tokens|Primitives")
	TMap<FName, FLinearColor> Primitives;

	/**
	 * Tier 3. Project color tokens the plugin knows nothing about
	 * ("hud.threat.high"). Read with GetColorToken; add as many as you like
	 * without editing plugin source.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tokens|Extensions")
	TMap<FName, FLinearColor> ExtraColors;

	/** Tier 3, numeric. Read with GetMetricToken. Scaled by density like the built-ins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tokens|Extensions")
	TMap<FName, float> ExtraMetrics;

	// ---------- Variant registries ----------

	/**
	 * Button variants by name. The five built-ins ("primary", "secondary",
	 * "tertiary", "ghost", "danger") are seeded by ApplyPreset; add entries to
	 * define new variants, and set UDsButton::CustomVariant to use them.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants")
	TMap<FName, FDsButtonVariantTokens> ButtonVariants;

	/** Badge variants by name, same idea. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants")
	TMap<FName, FDsBadgeVariantTokens> BadgeVariants;

	// ---------- Accessors ----------

	const FDsAccentRamp& GetAccent(EDsAccent Accent) const;
	const FDsTypeRole& GetTypeRole(EDsTextRole Role) const;
	FLinearColor GetRarityColor(EDsRarity Rarity) const;
	FLinearColor GetSeverityColor(EDsSeverity Severity) const;
	float GetRadius(EDsRadius Radius) const;

	/** Spacing, scaled by density and ScaleMultiplier. */
	float GetSpace(EDsSpace Space) const;

	/** The raw authored spacing value, unscaled. Rarely what you want. */
	float GetRawSpace(EDsSpace Space) const;

	/** Density x ScaleMultiplier. 1.0 means "exactly as authored". */
	float GetDensityScale() const;

	/** Control height for a size preset, density-scaled and touch-clamped. */
	float GetControlHeight(EDsControlSize Size) const;

	/** Icon size for a preset, density-scaled. */
	float GetIconSize(EDsIconSize Size) const;

	/** Any FDsMetrics float, density-scaled. Pass a member pointer. */
	float ScaleMetric(float RawValue) const;

	/** Zero when bReducedMotion is set, so no widget has to know about the flag. */
	float GetMotionFast() const;
	float GetMotionMedium() const;

	/** Tier 3 lookups. Return the default when the token is absent. */
	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	FLinearColor GetColorToken(FName TokenName, FLinearColor Fallback = FLinearColor::White) const;

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	float GetMetricToken(FName TokenName, float Fallback = 0.0f) const;

	/** Tier 1 lookup, unscaled and unstyled. */
	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	FLinearColor GetPrimitive(FName TokenName, FLinearColor Fallback = FLinearColor::White) const;

	/** The tokens for a named button variant, or the primary variant when unknown. */
	const FDsButtonVariantTokens& GetButtonVariant(FName VariantName) const;
	const FDsBadgeVariantTokens& GetBadgeVariant(FName VariantName) const;

	/** Canonical registry names for the built-in enum variants. */
	static FName VariantName(EDsButtonVariant Variant);
	static FName VariantName(EDsBadgeVariant Variant);

	/** Builds the Slate font for a text role, applying TextScale. */
	FSlateFontInfo MakeFontInfo(EDsTextRole Role) const;
	FSlateFontInfo MakeFontInfo(float Size, EDsFontWeight Weight, int32 LetterSpacing = 0) const;

	/** The font of a control's label (see Label), at the size the control asks for. */
	FSlateFontInfo MakeLabelFont(float ControlSize, int32 LetterSpacing = 0) const;

	// ---------- Presets ----------

	/** Overwrites every token with the built-in palette. */
	void ApplyPreset(EDsThemePreset Preset);

	/** Re-maps the accents for a color-vision type. Applied after a preset. */
	void ApplyColorVision(EDsColorVision Vision);

	/** Reset this asset to the built-in dark palette. */
	UFUNCTION(CallInEditor, Category = "Theme Presets")
	void ApplyDarkPreset();

	/** Reset this asset to the built-in light palette. */
	UFUNCTION(CallInEditor, Category = "Theme Presets")
	void ApplyLightPreset();

	/** Reset to dark, pushed to AAA text contrast. */
	UFUNCTION(CallInEditor, Category = "Theme Presets")
	void ApplyDarkHighContrastPreset();

	/** Reset to light, pushed to AAA text contrast. */
	UFUNCTION(CallInEditor, Category = "Theme Presets")
	void ApplyLightHighContrastPreset();

	/**
	 * Fill Hover / Press / Soft on every accent from its Base color, using the
	 * same curve the built-in palettes were authored with. The fast way to
	 * brand the system: set five Base colors, press this.
	 */
	UFUNCTION(CallInEditor, Category = "Theme Presets")
	void GenerateRampsFromBaseColors();

	/** Forget every override so this theme reads exactly like its Parent. */
	UFUNCTION(CallInEditor, Category = "Inheritance")
	void ClearOverrides();

	// ---------- Inheritance plumbing ----------

	/**
	 * Copies every non-overridden token from the (recursively materialized)
	 * parent onto this theme, then refreshes derived state. Called on load, on
	 * edit, and whenever Parent changes; safe to call by hand after building a
	 * theme from code.
	 */
	void MaterializeFromParent();

	/** True when this theme authors the named property rather than inheriting it. */
	bool IsTokenOverridden(FName PropertyName) const { return OverriddenTokens.Contains(PropertyName); }

	/**
	 * True when this theme or any theme it inherits from authors the named
	 * property. Derived state (the variant registries) is only re-derived when
	 * nothing in the chain authored it, or materializing a child would silently
	 * overwrite its parent's hand-authored tokens.
	 */
	bool IsTokenAuthoredInChain(FName PropertyName) const;

	/** Mark a property as authored here. Code-built themes should call this. */
	void MarkTokenOverridden(FName PropertyName);

	/**
	 * Re-resolves the font and re-derives the variant registries from the accent,
	 * surface, and text tokens. Call after mutating tokens from code - a raw
	 * write to Primary does not reach a button until this runs, because the
	 * button reads ButtonVariants rather than the accent.
	 *
	 * Entries a project added under its own names are never touched, and a
	 * registry this theme (or an ancestor) authors is left alone entirely -
	 * editing one entry in the details panel is the opt-out.
	 */
	void RefreshDerived();

	// ---------- Resolution ----------

	/**
	 * The theme every Ds widget uses, resolved for a context object:
	 * the context's local player override, then the game instance's
	 * UDsThemeSubsystem active theme, then the project default from
	 * UDsSettings, then this class's CDO (= built-in dark).
	 * Never returns null.
	 */
	static const UDsTheme* Resolve(const UObject* WorldContext);

	/** Resolution for one local player - split-screen with per-player themes. */
	static const UDsTheme* ResolveForPlayer(const ULocalPlayer* LocalPlayer);

	/**
	 * Builds a transient theme that overrides only the accessibility tokens and
	 * inherits everything else from Source. Because it is a child rather than a
	 * copy, changing the underlying palette later still flows through.
	 *
	 * Returns null when every option is at its default - there is nothing to
	 * layer, and resolving one fewer theme is strictly better.
	 */
	static UDsTheme* MakeAccessibilityLayer(UObject* Outer, const UDsTheme* Source,
		bool bReducedMotion, float TextScale, EDsDensity Density, EDsColorVision ColorVision);

	/** sRGB hex (0xRRGGBB) to linear color, the format the palettes are authored in. */
	static FLinearColor Hex(uint32 RGB, float Alpha = 1.0f);

	/**
	 * WCAG 2.1 relative-luminance contrast ratio between two colors, 1.0 to
	 * 21.0. AA body text wants >= 4.5, AA large text and UI edges >= 3.0,
	 * AAA >= 7.0. Used by the theme editor's contrast checker.
	 */
	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static float ContrastRatio(FLinearColor A, FLinearColor B);

	// ---------- UObject ----------

	virtual void PostLoad() override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	/**
	 * Re-derives the built-in entries of both registries from the current accent,
	 * surface, and text tokens. Existing keys are overwritten in place and
	 * unknown keys are left alone, so re-deriving never deletes a project's own
	 * variants.
	 */
	void SeedVariantRegistries();
	void SeedButtonVariants();
	void SeedBadgeVariants();

	/** Resolved FontFamily, refreshed on load and on every token change. */
	UPROPERTY(Transient)
	TObjectPtr<const UFont> ResolvedFont;
};
