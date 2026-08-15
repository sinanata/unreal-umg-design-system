// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Rendering/DrawElements.h"
#include "Styling/WidgetStyle.h"
#include "Widgets/SCompoundWidget.h"

/**
 * The visible "you are here" for keyboard and gamepad users.
 *
 * Hover is not focus. A mouse user's hover state and a controller user's focus
 * state must look different, or navigating a screen with a stick becomes
 * guesswork - which is why the ring is its own token (UDsTheme::FocusRing)
 * rather than a reuse of an accent, and why it draws on top of accent-filled
 * controls without disappearing into them.
 */
namespace DsFocusRing
{
	/**
	 * Slate draws a focus rectangle of its own, from SWidget::Paint, on every
	 * focusable widget on every platform where PLATFORM_UI_NEEDS_FOCUS_OUTLINES
	 * is set - which is everything but Android and iOS. It is FAppStyle's
	 * "FocusRectangle": the editor's blue, at the editor's corner radius,
	 * hard-coded and unaware of any theme.
	 *
	 * Left alone it lands *inside* the Ds ring on a different curve, which is
	 * the stepped, notched corners a focused button used to show. Every Ds
	 * control that owns a focus visual therefore answers OnQueryShowFocus with
	 * false, which is the engine's own opt-out: Slate walks the focus path from
	 * the focused widget outward and takes the first answer it gets, so a
	 * control can speak for itself and a scope can speak for its subtree.
	 *
	 * Ds widgets that draw their own ring (SDsButton, SDsToggle,
	 * SDsRangeSlider) answer it directly; anything built out of stock Slate
	 * sits inside an SDsFocusRing, which answers for it.
	 */
	inline TOptional<bool> SuppressEngineFocusRectangle()
	{
		return TOptional<bool>(false);
	}

	/**
	 * Paints a rounded outline just outside the widget's bounds and returns the
	 * layer it drew on.
	 *
	 * Offset is the *gap* between the control and the ring, the way CSS
	 * outline-offset reads it; the stroke sits outside that gap, so the ring
	 * reaches Offset + Width past the control's edge and stays concentric with
	 * its corners.
	 *
	 * Deliberately reserves no layout space: reserving it would change every
	 * control's footprint the moment focus support was added, and Slate is
	 * happy to draw a couple of pixels into the gutter. Keep Offset + Width
	 * within the spacing scale and neighbours never collide.
	 *
	 * The brush is built locally on purpose - draw elements copy what they need
	 * out of a brush (unlike widget setters such as SImage::SetImage, which
	 * retain the pointer and require stable member storage).
	 */
	UMGDESIGNSYSTEM_API int32 Paint(FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FGeometry& AllottedGeometry, const FWidgetStyle& InWidgetStyle,
		ESlateDrawEffect DrawEffects, FLinearColor RingColor, float RingWidth, float RingOffset,
		float CornerRadius);
}

/**
 * The focus scope for a control built out of stock Slate: it draws the ring
 * when that control - or anything inside it - holds user focus, and it hides
 * Slate's built-in focus rectangle for the whole subtree.
 *
 * Ds widgets that own their paint (SDsButton, SDsToggle, SDsRangeSlider) do
 * both of those themselves and need no wrapper.
 *
 * A control with a focus affordance of its own - a text input lifts its well
 * and rings it from the style - takes this with RingWidth 0: no second ring,
 * and the engine's rectangle still goes away.
 */
class UMGDESIGNSYSTEM_API SDsFocusRing : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDsFocusRing)
		: _RingColor(FLinearColor::White)
		, _RingWidth(2.0f)
		, _RingOffset(2.0f)
		, _CornerRadius(8.0f)
		, _FocusFollowsDescendants(true)
	{}
		SLATE_ATTRIBUTE(FLinearColor, RingColor)
		SLATE_ATTRIBUTE(float, RingWidth)
		SLATE_ATTRIBUTE(float, RingOffset)
		SLATE_ATTRIBUTE(float, CornerRadius)
		/** Also ring when a child has focus - what you want around a text input. */
		SLATE_ARGUMENT(bool, FocusFollowsDescendants)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Push new ring tokens after a theme change. */
	void SetRingStyle(FLinearColor InColor, float InWidth, float InOffset, float InCornerRadius);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual TOptional<bool> OnQueryShowFocus(const EFocusCause InFocusCause) const override
	{
		return DsFocusRing::SuppressEngineFocusRectangle();
	}

private:
	TAttribute<FLinearColor> RingColor;
	TAttribute<float> RingWidth;
	TAttribute<float> RingOffset;
	TAttribute<float> CornerRadius;
	bool bFocusFollowsDescendants = true;
};
