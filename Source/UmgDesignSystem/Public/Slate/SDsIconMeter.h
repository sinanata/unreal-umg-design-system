// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsStyles.h"
#include "DsTypes.h"
#include "Widgets/SLeafWidget.h"

/**
 * An icon that fills.
 *
 * The glyph is drawn twice from the same vector file: once whole and dim, and
 * once in its accent, clipped to how full it is. A heart that drains, a row of
 * bubbles running out, a magazine emptying - the shape says *what* is being
 * measured and the level says *how much*, with no label and no number.
 *
 * Three things move, each for one reason:
 *
 *   - The level eases to its target instead of jumping, so a change is seen
 *     happening rather than noticed afterwards.
 *   - What was lost stays for a beat in a paler tone and then drains, which is
 *     the difference between "you are at 40%" and "you just lost a third".
 *   - Under its low threshold the glyph takes the danger tone and, if asked,
 *     beats like a pulse.
 *
 * Motion is a render transform, never a resize: Slate's vector cache keys a
 * rasterised glyph by its pixel size, so a meter that changed size every frame
 * would rasterise a new atlas entry every frame.
 *
 * A leaf. It never takes focus or input.
 */
class UMGDESIGNSYSTEM_API SDsIconMeter : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDsIconMeter)
		: _Percent(1.0f)
		, _Direction(EDsFillDirection::BottomToTop)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
		SLATE_ARGUMENT(float, Percent)
		SLATE_ARGUMENT(EDsFillDirection, Direction)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetStyleParams(const FDsIconMeterStyleParams& InParams);

	/** Moves the level. Animated unless told otherwise, or unless motion is reduced. */
	void SetPercent(float InPercent, bool bAnimate = true);

	void SetDirection(EDsFillDirection InDirection);

	/** Where the artwork starts and ends along the fill axis, as fractions of the glyph's box. */
	void SetGlyphExtent(float InStart, float InEnd);

	/** At or under this level the fill takes the low tone. Zero for never. */
	void SetLowThreshold(float InThreshold);

	/** Whether the glyph beats while it is low. */
	void SetPulseWhenLow(bool bInPulse);

	/** A motion the glyph carries all the time. */
	void SetMotion(EDsIconMotion InMotion);

	/** One swell, now: the meter has something to say. */
	void PlayPop();

	/** The level as drawn this frame, which lags the target while it eases. */
	float GetShownPercent() const { return Shown; }

	float GetTargetPercent() const { return Target; }

	/** Whether anything is still moving. */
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
	bool IsLow() const;
	EDsIconMotion GetEffectiveMotion() const;
	void EnsureTimer();
	EActiveTimerReturnType TickAnim(double InCurrentTime, float InDeltaTime);

	FDsIconMeterStyleParams Style;
	EDsFillDirection Direction = EDsFillDirection::BottomToTop;
	EDsIconMotion Motion = EDsIconMotion::None;

	float GlyphStart = 0.08f;
	float GlyphEnd = 0.92f;
	float LowThreshold = 0.0f;
	bool bPulseWhenLow = false;

	float Target = 1.0f;
	float Shown = 1.0f;
	float ShownVelocity = 0.0f;

	/** The paler level behind a loss, and how long it still holds before it drains. */
	float Trail = 1.0f;
	float TrailHold = 0.0f;

	/** One to nought: the fill lifted toward the flash tone after a gain. */
	float Gain = 0.0f;

	/** One to nought: the swell of a pop. */
	float Pop = 0.0f;

	/** Seconds the loop has run. */
	float Clock = 0.0f;

	TSharedPtr<FActiveTimerHandle> AnimTimer;
};
