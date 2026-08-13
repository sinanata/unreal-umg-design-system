// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsStyles.h"
#include "Widgets/SLeafWidget.h"

DECLARE_DELEGATE_TwoParams(FDsOnRangeChanged, float /*Lower*/, float /*Upper*/);

/**
 * A dual-thumb slider (ds-range): a 6px pill track with an accent fill
 * spanning the two 18px circular thumbs. Values are normalized [0..1] and
 * the lower thumb can never pass the upper one.
 *
 * Input: dragging grabs the nearest thumb; with keyboard focus the arrow
 * keys nudge the thumb that was moved last.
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
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	// End SWidget interface

private:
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

	/** True while a drag owns the lower thumb; also the arrow-key target. */
	bool bActiveThumbIsLower = false;
};
