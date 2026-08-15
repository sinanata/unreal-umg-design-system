// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styling/SlateTypes.h"
#include "DsTheme.h" // FDsButtonVariantTokens / FDsBadgeVariantTokens cross the Blueprint boundary
#include "DsTypes.h"
#include "DsStyleLibrary.generated.h"

/**
 * Blueprint access to the theme and the style builders, for styling STOCK
 * UMG widgets (or your own) with design-system looks - the escape hatch for
 * everything the Ds widgets don't cover.
 *
 * A rule that applies to every style produced here: if you push one into a
 * stock UEditableTextBox, keep it in a variable that outlives the call. UE
 * 5.8's UEditableTextBox::SetWidgetStyle points the live Slate widget at its
 * argument, so a temporary dangles and crashes the next prepass.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsStyleLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The theme Ds widgets resolve in this context. Never null. */
	UFUNCTION(BlueprintPure, Category = "Design System|Theme",
		meta = (WorldContext = "WorldContextObject"))
	static const UDsTheme* GetResolvedTheme(const UObject* WorldContextObject);

	// ---------- Tokens ----------

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static FLinearColor GetAccentColor(const UDsTheme* Theme, EDsAccent Accent);

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static FLinearColor GetTextColor(const UDsTheme* Theme, EDsTextRole Role,
		EDsTextTone Tone = EDsTextTone::Default);

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static FLinearColor GetSurfaceColor(const UDsTheme* Theme, EDsSurfaceTier Tier);

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static FLinearColor GetRarityColor(const UDsTheme* Theme, EDsRarity Rarity);

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static FLinearColor GetSeverityColor(const UDsTheme* Theme, EDsSeverity Severity);

	/** Spacing, scaled by the theme's density. */
	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static float GetSpace(const UDsTheme* Theme, EDsSpace Space);

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static float GetRadius(const UDsTheme* Theme, EDsRadius Radius);

	/** Control height for a size preset, density-scaled and touch-clamped. */
	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static float GetControlHeight(const UDsTheme* Theme, EDsControlSize Size);

	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static float GetIconSize(const UDsTheme* Theme, EDsIconSize Size);

	/** The font for a text role, with the theme's text scale applied. */
	UFUNCTION(BlueprintPure, Category = "Design System|Tokens")
	static FSlateFontInfo GetFont(const UDsTheme* Theme, EDsTextRole Role);

	// ---------- Styles ----------

	/** Design-system button style for a stock UMG Button. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FButtonStyle MakeButtonStyle(const UDsTheme* Theme, EDsButtonVariant Variant,
		bool bIconOnly = false);

	/** By registry name, including any variant a project registered itself. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FButtonStyle MakeButtonStyleByName(const UDsTheme* Theme, FName VariantName);

	/** Design-system text style for a role and tone. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FTextBlockStyle MakeTextStyle(const UDsTheme* Theme, EDsTextRole Role,
		EDsTextTone Tone = EDsTextTone::Default);

	/** Design-system editable-text-box style. Store it in a variable, not a temporary. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FEditableTextBoxStyle MakeTextBoxStyle(const UDsTheme* Theme);

	/** Design-system slider style. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FSliderStyle MakeSliderStyle(const UDsTheme* Theme);

	/** Design-system progress-bar style. BarHeight 0 takes the theme metric. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FProgressBarStyle MakeProgressBarStyle(const UDsTheme* Theme,
		EDsAccent Accent = EDsAccent::Primary, float BarHeight = 0.0f);

	/** Design-system scrollbar style: a pill thumb, no track, no buttons. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FScrollBarStyle MakeScrollBarStyle(const UDsTheme* Theme);

	/** Design-system combo-box style, for a stock ComboBoxString. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FComboBoxStyle MakeComboBoxStyle(const UDsTheme* Theme);

	/** Rounded surface brush (cards, panels). */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FSlateBrush MakeCardBrush(const UDsTheme* Theme, bool bElevated = false);

	/** Any rounded rectangle from tokens - the workhorse behind every surface. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FSlateBrush MakeRoundedBrush(FLinearColor Fill, float Radius,
		FLinearColor Outline, float OutlineWidth = 0.0f);

	// ---------- Variant registries ----------

	/** Every registered button variant name, for details-panel dropdowns. */
	UFUNCTION()
	static TArray<FString> GetButtonVariantOptions();

	UFUNCTION()
	static TArray<FString> GetBadgeVariantOptions();

	/**
	 * Register (or replace) a button variant on a theme at runtime. The way to
	 * add a sixth variant without editing the enum or forking the plugin.
	 *
	 * Registering marks the whole registry as authored by this theme - which is
	 * what makes it survive a materialize from a parent, and also pins the
	 * built-in entries: from here on they keep the colors they were derived from
	 * rather than following a later accent change. Re-derive them by hand with
	 * UDsTheme::RefreshDerived after clearing that override.
	 */
	UFUNCTION(BlueprintCallable, Category = "Design System|Variants")
	static void RegisterButtonVariant(UDsTheme* Theme, FName VariantName,
		FDsButtonVariantTokens Tokens);

	UFUNCTION(BlueprintCallable, Category = "Design System|Variants")
	static void RegisterBadgeVariant(UDsTheme* Theme, FName VariantName,
		FDsBadgeVariantTokens Tokens);

	// ---------- Contrast ----------

	/**
	 * WCAG 2.1 contrast ratio, 1.0 to 21.0. AA body text wants 4.5 or more, AA
	 * large text and UI edges 3.0, AAA 7.0.
	 */
	UFUNCTION(BlueprintPure, Category = "Design System|Accessibility")
	static float GetContrastRatio(FLinearColor Foreground, FLinearColor Background);

	/** True when the pair clears WCAG AA for the given text size. */
	UFUNCTION(BlueprintPure, Category = "Design System|Accessibility")
	static bool PassesContrastAA(FLinearColor Foreground, FLinearColor Background,
		bool bLargeText = false);
};
