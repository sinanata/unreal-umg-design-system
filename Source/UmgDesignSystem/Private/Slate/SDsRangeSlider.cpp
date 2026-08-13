// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsRangeSlider.h"

#include "DsSlateDraw.h"

using DsSlateDraw::DrawBrush;

void SDsRangeSlider::Construct(const FArguments& InArgs)
{
	LowerValue = FMath::Clamp(InArgs._LowerValue, 0.0f, 1.0f);
	UpperValue = FMath::Clamp(InArgs._UpperValue, LowerValue, 1.0f);
	OnValuesChanged = InArgs._OnValuesChanged;
	SetCursor(EMouseCursor::Hand);
}

void SDsRangeSlider::SetStyleParams(const FDsRangeSliderStyleParams& InParams)
{
	Params = InParams;
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SDsRangeSlider::SetValues(float InLower, float InUpper)
{
	LowerValue = FMath::Clamp(InLower, 0.0f, 1.0f);
	UpperValue = FMath::Clamp(InUpper, LowerValue, 1.0f);
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SDsRangeSlider::ComputeDesiredSize(float) const
{
	// Width stretches with the layout; 24px of height centers the thumbs.
	return FVector2D(160.0f, 24.0f);
}

float SDsRangeSlider::ValueToX(const FGeometry& Geometry, float Value) const
{
	const float HalfThumb = Params.ThumbSize * 0.5f;
	const float Span = FMath::Max(Geometry.GetLocalSize().X - Params.ThumbSize, 1.0f);
	return HalfThumb + Value * Span;
}

float SDsRangeSlider::XToValue(const FGeometry& Geometry, float X) const
{
	const float HalfThumb = Params.ThumbSize * 0.5f;
	const float Span = FMath::Max(Geometry.GetLocalSize().X - Params.ThumbSize, 1.0f);
	return FMath::Clamp((X - HalfThumb) / Span, 0.0f, 1.0f);
}

int32 SDsRangeSlider::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect DrawEffects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const float TrackY = (LocalSize.Y - Params.TrackThickness) * 0.5f;

	// Track: full width, centered on the row.
	const FGeometry TrackGeo = AllottedGeometry.MakeChild(
		FVector2f(LocalSize.X, Params.TrackThickness),
		FSlateLayoutTransform(FVector2f(0.0f, TrackY)));
	DrawBrush(OutDrawElements, LayerId, TrackGeo,
		bEnabled ? Params.Track : Params.TrackDisabled, InWidgetStyle, DrawEffects);

	// Accent span between the thumb centers.
	const float LowerX = ValueToX(AllottedGeometry, LowerValue);
	const float UpperX = ValueToX(AllottedGeometry, UpperValue);
	if (UpperX - LowerX > KINDA_SMALL_NUMBER)
	{
		const FGeometry FillGeo = AllottedGeometry.MakeChild(
			FVector2f(UpperX - LowerX, Params.TrackThickness),
			FSlateLayoutTransform(FVector2f(LowerX, TrackY)));
		DrawBrush(OutDrawElements, LayerId + 1, FillGeo,
			bEnabled ? Params.Fill : Params.FillDisabled, InWidgetStyle, DrawEffects);
	}

	// Thumbs.
	const float ThumbY = (LocalSize.Y - Params.ThumbSize) * 0.5f;
	const FSlateBrush& ThumbBrush = bEnabled ? Params.Thumb : Params.ThumbDisabled;
	for (const float ThumbX : { LowerX, UpperX })
	{
		const FGeometry ThumbGeo = AllottedGeometry.MakeChild(
			FVector2f(Params.ThumbSize, Params.ThumbSize),
			FSlateLayoutTransform(FVector2f(ThumbX - Params.ThumbSize * 0.5f, ThumbY)));
		DrawBrush(OutDrawElements, LayerId + 2, ThumbGeo, ThumbBrush, InWidgetStyle, DrawEffects);
	}

	return LayerId + 2;
}

FReply SDsRangeSlider::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!IsEnabled() || MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}

	const float LocalX = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()).X;
	const float LowerX = ValueToX(MyGeometry, LowerValue);
	const float UpperX = ValueToX(MyGeometry, UpperValue);

	// Grab the nearest thumb; when they overlap, the press side decides.
	const float DistLower = FMath::Abs(LocalX - LowerX);
	const float DistUpper = FMath::Abs(LocalX - UpperX);
	bActiveThumbIsLower = FMath::IsNearlyEqual(DistLower, DistUpper)
		? LocalX < LowerX
		: DistLower < DistUpper;

	DragThumbTo(MyGeometry, LocalX);
	return FReply::Handled().CaptureMouse(SharedThis(this)).SetUserFocus(SharedThis(this), EFocusCause::Mouse);
}

FReply SDsRangeSlider::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (HasMouseCapture())
	{
		DragThumbTo(MyGeometry, MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()).X);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SDsRangeSlider::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && HasMouseCapture())
	{
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply SDsRangeSlider::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const float Step = 0.05f;
	float Delta = 0.0f;
	if (InKeyEvent.GetKey() == EKeys::Left) { Delta = -Step; }
	else if (InKeyEvent.GetKey() == EKeys::Right) { Delta = Step; }
	else
	{
		return SLeafWidget::OnKeyDown(MyGeometry, InKeyEvent);
	}

	if (IsEnabled())
	{
		if (bActiveThumbIsLower)
		{
			LowerValue = FMath::Clamp(LowerValue + Delta, 0.0f, UpperValue);
		}
		else
		{
			UpperValue = FMath::Clamp(UpperValue + Delta, LowerValue, 1.0f);
		}
		Invalidate(EInvalidateWidgetReason::Paint);
		NotifyChanged();
	}
	return FReply::Handled();
}

void SDsRangeSlider::DragThumbTo(const FGeometry& Geometry, float LocalX)
{
	const float Value = XToValue(Geometry, LocalX);
	if (bActiveThumbIsLower)
	{
		LowerValue = FMath::Min(Value, UpperValue);
	}
	else
	{
		UpperValue = FMath::Max(Value, LowerValue);
	}
	Invalidate(EInvalidateWidgetReason::Paint);
	NotifyChanged();
}

void SDsRangeSlider::NotifyChanged()
{
	OnValuesChanged.ExecuteIfBound(LowerValue, UpperValue);
}
