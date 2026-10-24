// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsRing.generated.h"

class SDsRing;

/**
 * A ring that fills clockwise, with an icon in its middle: a hold, a cooldown,
 * a countdown, a task under way.
 *
 * Reach for it wherever the thing being shown is *time*. A clock face is the
 * one picture of time everybody already reads, and the icon in the middle says
 * what the time is for - so "repacking, 40% done" is a parachute in a ring
 * nearly half closed, and needs no sentence.
 *
 * bIndeterminate turns it into the spinner. bCounterClockwise drains it
 * instead, for a countdown that should read as something running out.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsRing : public UWidget
{
	GENERATED_BODY()

public:
	/** The glyph in the middle. None for a bare ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon = NAME_None;

	/** The colour of the arc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsAccent Accent = EDsAccent::Primary;

	/** The glyph's tint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconTone IconTone = EDsIconTone::Primary;

	/** How far round, 0 to 1. Set it through SetPercent at runtime so the change animates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Percent = 0.0f;

	/** Outer diameter in px. Zero takes the theme metric. Density-scaled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float RingSize = 0.0f;

	/** Stroke width in px. Zero takes the theme metric. Density-scaled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float Thickness = 0.0f;

	/** A turning quarter instead of a level: the length of the wait is not known. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bIndeterminate = false;

	/** Drain anticlockwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bCounterClockwise = false;

	/** At or under this level the arc and the glyph take the danger tone. Zero for never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float LowThreshold = 0.0f;

	/** A motion for the glyph in the middle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconMotion IconMotion = EDsIconMotion::None;

	/** What a screen reader announces. Empty means decorative. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	/** Moves the arc, easing to it. Pass bAnimate false to place it at once. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetPercent(float InPercent, bool bAnimate = true);

	UFUNCTION(BlueprintPure, Category = "Design System")
	float GetPercent() const { return Percent; }

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIcon(FName InIcon);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetAccent(EDsAccent InAccent);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIconTone(EDsIconTone InTone);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIndeterminate(bool bInIndeterminate);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIconMotion(EDsIconMotion InMotion);

	/** One swell of the whole ring, now. */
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

	TSharedPtr<SDsRing> MyRing;
	FDsThemeBinding ThemeBinding;
};
