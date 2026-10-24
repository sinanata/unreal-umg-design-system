// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsStyles.h"
#include "DsTypes.h"
#include "Widgets/SLeafWidget.h"

/**
 * A ring that fills clockwise from twelve o'clock, with a glyph in its middle.
 *
 * The radial counterpart of the icon meter: where a thing has a shape of its
 * own, fill the shape; where it is *time* - a hold, a cooldown, a countdown, a
 * task under way - draw the ring, because a clock face is the one picture of
 * time everybody already reads. The glyph in the middle says what the time is
 * for.
 *
 * With no known length it turns instead (indeterminate), which is the spinner.
 *
 * The stroke is drawn as an anti-aliased polyline, so there is no texture, no
 * material and nothing to cook; a dot at each end of the arc rounds its caps.
 *
 * A leaf. It never takes focus or input.
 */
class UMGDESIGNSYSTEM_API SDsRing : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDsRing)
		: _Percent(0.0f)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
		SLATE_ARGUMENT(float, Percent)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetStyleParams(const FDsRingStyleParams& InParams);

	/** Moves the arc. Animated unless told otherwise, or unless motion is reduced. */
	void SetPercent(float InPercent, bool bAnimate = true);

	/** A turning quarter instead of a level: the length of the wait is not known. */
	void SetIndeterminate(bool bInIndeterminate);

	/** At or under this level the arc takes the low tone. Zero for never. */
	void SetLowThreshold(float InThreshold);

	/** Drain anticlockwise instead: for a countdown that reads as something running out. */
	void SetCounterClockwise(bool bInCounterClockwise);

	/** A motion for the glyph in the middle. */
	void SetGlyphMotion(EDsIconMotion InMotion);

	/** One swell of the whole ring, now. */
	void PlayPop();

	float GetShownPercent() const { return Shown; }
	bool IsAnimating() const;

	/** One step of the animation, for a test or a widget that drives the clock itself. */
	void Advance(float DeltaTime);

	// SWidget interface
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	// End SWidget interface

private:
	void EnsureTimer();
	EActiveTimerReturnType TickAnim(double InCurrentTime, float InDeltaTime);

	FDsRingStyleParams Style;

	float Target = 0.0f;
	float Shown = 0.0f;
	float ShownVelocity = 0.0f;
	float LowThreshold = 0.0f;
	bool bIndeterminate = false;
	bool bCounterClockwise = false;
	EDsIconMotion GlyphMotion = EDsIconMotion::None;

	float Pop = 0.0f;
	float Clock = 0.0f;

	TSharedPtr<FActiveTimerHandle> AnimTimer;
};
