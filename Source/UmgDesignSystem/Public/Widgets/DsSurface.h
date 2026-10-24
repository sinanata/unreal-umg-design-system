// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Border.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "DsSurface.generated.h"

class SBackgroundBlur;
class SDsGlassPane;

/**
 * A painted container: one surface tier, one radius token, an optional
 * hairline, and padding from the spacing scale.
 *
 * DsCard is the opinionated version of this - surface tier, radius-lg,
 * hairline, comfortable padding - and is what most screens want. Reach for
 * DsSurface when you need a different tier or a squarer corner without
 * hand-building a brush.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSurface : public UBorder
{
	GENERATED_BODY()

public:
	UDsSurface();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSurfaceTier Tier = EDsSurfaceTier::Surface;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsRadius Radius = EDsRadius::LG;

	/** Hairline border in the theme's border color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bBorder = true;

	/** Inner padding, from the spacing scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace Inset = EDsSpace::S4;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTier(EDsSurfaceTier InTier);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetInset(EDsSpace InInset);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	virtual void ApplyDsStyle();
	void HandleThemeChanged();

	FDsThemeBinding ThemeBinding;
};

/**
 * The root of a screen: the deepest surface tier, no border, no corners.
 *
 * Exists so a full-screen menu does not start with a stock Border and a
 * hand-picked colour - the one place almost every project leaks the
 * background out of the design system.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsScreen : public UDsSurface
{
	GENERATED_BODY()

public:
	UDsScreen();

protected:
	/** Square corners: a rounded full-screen background reads as a bug. */
	virtual void ApplyDsStyle() override;
};

/**
 * A surface made of glass: what is behind it shows through, blurred, under a
 * wash of its tier's colour - and it is lit, which is what makes it glass.
 *
 * No outline. A pane's edge is the light on it: the sky on its upper part,
 * the shade at its foot and a line of light along its top (SDsGlassPane).
 * bBorder is off by default and still honoured, for a pane on a background of
 * its own colour.
 *
 * It is a DsSurface in every other respect - the same tiers, radius and inset
 * - so a panel becomes glass by changing its class and nothing else. Use it
 * for a panel laid over a moving picture (a game's world, a video, a map),
 * where an opaque card hides the thing the player is still in and a plain
 * translucent one turns the text on it to noise.
 *
 * The blur is a pass over everything under the pane, so a blurred pane is for
 * panels, not for chips: a dozen blurred badges are a dozen passes. A small
 * pane - a slot, a chip, a key - turns bBlurBackground off and is the same lit
 * glass for four quads. Where the background cannot be blurred - the platform
 * or the quality setting says no - a pane takes a little more of its colour
 * and stays see-through: it never becomes an opaque card.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsGlass : public UDsSurface
{
	GENERATED_BODY()

public:
	UDsGlass();

	/** How strongly the background is blurred. Zero takes the theme metric. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "100"))
	float BlurStrength = 0.0f;

	/** How much of the tier's colour is laid over the blur, 0 to 1. Zero takes the theme metric. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float TintOpacity = 0.0f;

	/** How strong the light on the pane is, 0 to 1. Negative takes the theme metric; zero is a flat wash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "-1", ClampMax = "1"))
	float Gloss = -1.0f;

	/**
	 * Whether what is behind the pane is blurred. Off, the pane is the same lit
	 * glass without the pass - what a small pane, or a dozen of them, wants.
	 * Read when the widget is built.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bBlurBackground = true;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetBlurStrength(float InStrength);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTintOpacity(float InOpacity);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetGloss(float InGloss);

	// UWidget interface
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ApplyDsStyle() override;

private:
	TSharedPtr<SBackgroundBlur> MyBlur;

	/** The pane's wash and the light on it, under the content. */
	TSharedPtr<SDsGlassPane> MyPane;

	/** What goes under the pane where it cannot blur. Slate keeps the pointer, so it lives here. */
	FSlateBrush FallbackBrush;
};
