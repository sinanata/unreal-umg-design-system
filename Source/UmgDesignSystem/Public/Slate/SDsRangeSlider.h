// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsStyles.h"
#include "Slate/SDsFocusRing.h"
#include "Widgets/SLeafWidget.h"

DECLARE_DELEGATE_TwoParams(FDsOnRangeChanged, float /*Lower*/, float /*Upper*/);

/**
 * A dual-thumb slider (ds-range): a 6px pill track with an accent fill
 * spanning the two 18px circular thumbs. Values are normalized [0..1] and
 * the lower thumb can never pass the upper one.
 *
 * Input: dragging grabs the nearest thumb. Focused, it behaves as the two
 * sliders it really is - focus arrives on the lower thumb, and left/right nudge
 * whichever thumb is active.
 *
 * Two ways to reach the other thumb, because the two input devices have
 * different vocabularies. Tab moves lower -> upper -> out, which is what a
 * keyboard user expects of two adjacent controls. **Accept** (A, Enter, Space)
 * swaps the active thumb where it stands, which is the only one a gamepad can
 * offer: a controller has no Tab, and up/down have to keep meaning "leave this
 * row" or the slider becomes a place navigation goes to die.
 *
 * The nudge is served from OnNavigation rather than OnKeyDown, which is what
 * makes a gamepad's d-pad and stick work as well as the arrow keys - both
 * arrive as EUINavigation, and only the arrow keys arrive as key events. The
 * navigation is consumed only when the value actually moves, so a thumb parked
 * at the end of its range lets the user navigate out instead of trapping them.
 */
class UMGDESIGNSYSTEM_API SDsRangeSlider : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDsRangeSlider)
		: _LowerValue(0.25f)
		, _UpperValue(0.75f)
		{}
		SLATE_ARGUMENT(float, LowerValue)
		SLATE_ARGUMENT(float, UpperValue)
		SLATE_EVENT(FDsOnRangeChanged, OnValuesChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetStyleParams(const FDsRangeSliderStyleParams& InParams);
	void SetValues(float InLower, float InUpper);
	float GetLowerValue() const { return LowerValue; }
	float GetUpperValue() const { return UpperValue; }

	// SWidget interface
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry,
		const FNavigationEvent& InNavigationEvent) override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** This control owns its focus visual - see DsFocusRing::SuppressEngineFocusRectangle. */
	virtual TOptional<bool> OnQueryShowFocus(const EFocusCause InFocusCause) const override
	{
		return DsFocusRing::SuppressEngineFocusRectangle();
	}
	// End SWidget interface

private:
	/** Steps the active thumb. Returns false when it was already at its limit. */
	bool StepActiveThumb(float Delta);

	/** Thumb-center x for a normalized value inside the current geometry. */
	float ValueToX(const FGeometry& Geometry, float Value) const;
	/** Normalized value for a local x, clamped to [0..1]. */
	float XToValue(const FGeometry& Geometry, float X) const;
	void DragThumbTo(const FGeometry& Geometry, float LocalX);
	void NotifyChanged();

	FDsRangeSliderStyleParams Params;
	FDsOnRangeChanged OnValuesChanged;

	float LowerValue = 0.25f;
	float UpperValue = 0.75f;

	/**
	 * True while a drag owns the lower thumb; also the arrow-key target and the
	 * thumb the focus ring marks. Starts on the lower thumb because that is the
	 * one a reader meets first.
	 */
	bool bActiveThumbIsLower = true;
};
