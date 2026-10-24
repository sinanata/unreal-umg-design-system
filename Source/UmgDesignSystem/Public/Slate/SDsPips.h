// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsStyles.h"
#include "DsTypes.h"
#include "Widgets/SLeafWidget.h"

/**
 * A row of the same glyph, lit one by one: stars, lives, charges, rounds.
 *
 * The count is the message, which is why this is not a number: "three of
 * five" is read at a glance as a shape - three lit, two not - where "3/5" has
 * to be read as text. The value may be fractional, and the pip it lands in is
 * part filled, so a row can also be a timer: a star that is draining says "one
 * of these is about to go" without a second widget.
 *
 * A pip swells as it lights. The lit pips can carry a motion - blinking while
 * something is unresolved - and the unlit ones never move.
 *
 * A leaf. It never takes focus or input.
 */
class UMGDESIGNSYSTEM_API SDsPips : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDsPips)
		: _Count(5)
		, _Value(0.0f)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
		SLATE_ARGUMENT(int32, Count)
		SLATE_ARGUMENT(float, Value)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetStyleParams(const FDsPipsStyleParams& InParams);

	void SetCount(int32 InCount);

	/** How many are lit, 0 to Count. A fraction part fills the pip it lands in. */
	void SetValue(float InValue, bool bAnimate = true);

	/** Which way a part-lit pip fills. */
	void SetDirection(EDsFillDirection InDirection);

	/** Where the artwork starts and ends along the fill axis, as fractions of the glyph's box. */
	void SetGlyphExtent(float InStart, float InEnd);

	/** A motion the lit pips carry. */
	void SetMotion(EDsIconMotion InMotion);

	float GetShownValue() const { return Shown; }
	int32 GetCount() const { return Count; }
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

	FDsPipsStyleParams Style;
	EDsFillDirection Direction = EDsFillDirection::LeftToRight;
	EDsIconMotion Motion = EDsIconMotion::None;

	int32 Count = 5;
	float Target = 0.0f;
	float Shown = 0.0f;
	float ShownVelocity = 0.0f;

	float GlyphStart = 0.08f;
	float GlyphEnd = 0.92f;

	/** One to nought a pip: the swell of the one that has just lit. */
	TArray<float> Pops;

	float Clock = 0.0f;

	TSharedPtr<FActiveTimerHandle> AnimTimer;
};
