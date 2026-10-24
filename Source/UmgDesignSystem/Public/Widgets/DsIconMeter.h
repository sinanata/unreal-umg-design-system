// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsIconMeter.generated.h"

class SDsIconMeter;

/**
 * An icon that fills: a heart that drains, a magazine that empties, a row of
 * bubbles running out.
 *
 * The shape says what is being measured and the level says how much, so the
 * meter needs neither a label nor a number. The level eases to its target,
 * what was just lost lingers for a beat in a paler tone, and under
 * LowThreshold the glyph takes the danger tone and - if asked - beats.
 *
 * Use it wherever a bar would need a caption to say what it is a bar of. Pair
 * it with a DsProgressBar when the exact amount matters too.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsIconMeter : public UWidget
{
	GENERATED_BODY()

public:
	/** The glyph that fills. Solid shapes read best; an outline has very little to fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon = TEXT("heart");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconSize Size = EDsIconSize::LG;

	/** Overrides the Size preset when greater than zero. Still density-scaled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float CustomSize = 0.0f;

	/** The colour of the filled part. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsAccent Accent = EDsAccent::Danger;

	/** How full, 0 to 1. Set it through SetPercent at runtime so the change animates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Percent = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsFillDirection Direction = EDsFillDirection::BottomToTop;

	/**
	 * Where the artwork begins along the fill axis, as a fraction of the
	 * glyph's box. An icon rarely touches its edges; without this a heart reads
	 * a third full at "half".
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float GlyphStart = 0.08f;

	/** Where the artwork ends along the fill axis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float GlyphEnd = 0.92f;

	/** At or under this level the fill takes the danger tone. Zero for never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float LowThreshold = 0.0f;

	/** Beat like a pulse while low. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bPulseWhenLow = true;

	/** A motion the glyph carries all the time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconMotion Motion = EDsIconMotion::None;

	/**
	 * Set a soft copy of the glyph just under it. Turn it on for a meter drawn
	 * straight over a game's picture, where no single tone reads against both a
	 * bright floor and a dark wall.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bShadow = false;

	/**
	 * What a screen reader announces. Empty means decorative, which is right
	 * only when a labelled bar beside it carries the value.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	/** Moves the level, easing to it. Pass bAnimate false to place it at once. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetPercent(float InPercent, bool bAnimate = true);

	UFUNCTION(BlueprintPure, Category = "Design System")
	float GetPercent() const { return Percent; }

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIcon(FName InIcon);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetAccent(EDsAccent InAccent);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetMotion(EDsIconMotion InMotion);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetLowThreshold(float InThreshold);

	/** One swell, now. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void PlayPop();

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	TSharedPtr<SDsIconMeter> MyMeter;
	FDsThemeBinding ThemeBinding;
};
