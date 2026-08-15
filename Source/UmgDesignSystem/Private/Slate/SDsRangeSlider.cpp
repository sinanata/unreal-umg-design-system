// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsRangeSlider.h"

#include "DsSlateDraw.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SDsFocusRing.h"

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
	// Width stretches with the layout; the height leaves the thumb room for
	// its focus ring so the ring never clips into a neighbouring row.
	const float Height = Params.ThumbSize + (Params.Focus.Offset + Params.Focus.Width) * 2.0f;
	return FVector2D(Params.MinWidth, Height);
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

	// The ring marks the thumb the arrow keys will move, not the whole track -
	// otherwise a focused range slider gives no clue which end has the keys.
	if (bEnabled && HasAnyUserFocus().IsSet())
	{
		const float ActiveX = bActiveThumbIsLower ? LowerX : UpperX;
		const FGeometry ActiveThumbGeo = AllottedGeometry.MakeChild(
			FVector2f(Params.ThumbSize, Params.ThumbSize),
			FSlateLayoutTransform(FVector2f(ActiveX - Params.ThumbSize * 0.5f, ThumbY)));
		DsFocusRing::Paint(OutDrawElements, LayerId + 3, ActiveThumbGeo, InWidgetStyle, DrawEffects,
			Params.Focus.Color, Params.Focus.Width, Params.Focus.Offset, Params.ThumbSize * 0.5f);
		return LayerId + 3;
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

FReply SDsRangeSlider::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	// Arriving by tab or stick starts on the lower thumb, every time. A mouse
	// press picks its own thumb before it moves focus here, so leave that alone.
	if (InFocusEvent.GetCause() == EFocusCause::Navigation)
	{
		bActiveThumbIsLower = true;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	return SLeafWidget::OnFocusReceived(MyGeometry, InFocusEvent);
}

FReply SDsRangeSlider::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// Accept swaps thumbs. A gamepad has no Tab, and giving up/down to the
	// slider would cost the user the only way out of the row - so the swap goes
	// on the one button every controller, keyboard, and remote agrees on.
	const bool bAccept = FSlateApplication::IsInitialized()
		&& FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept;

	if (bAccept && IsEnabled())
	{
		bActiveThumbIsLower = !bActiveThumbIsLower;
		Invalidate(EInvalidateWidgetReason::Paint);
		return FReply::Handled();
	}
	return SLeafWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

bool SDsRangeSlider::StepActiveThumb(float Delta)
{
	const float Before = bActiveThumbIsLower ? LowerValue : UpperValue;
	if (bActiveThumbIsLower)
	{
		LowerValue = FMath::Clamp(LowerValue + Delta, 0.0f, UpperValue);
	}
	else
	{
		UpperValue = FMath::Clamp(UpperValue + Delta, LowerValue, 1.0f);
	}

	const float After = bActiveThumbIsLower ? LowerValue : UpperValue;
	if (FMath::IsNearlyEqual(Before, After))
	{
		return false;
	}

	Invalidate(EInvalidateWidgetReason::Paint);
	NotifyChanged();
	return true;
}

FNavigationReply SDsRangeSlider::OnNavigation(const FGeometry& MyGeometry,
	const FNavigationEvent& InNavigationEvent)
{
	// Value changes live here rather than in OnKeyDown, the way SSlider does it:
	// the arrow keys and a gamepad's d-pad and stick all arrive as EUINavigation,
	// and only the arrow keys ever arrive as a key event.
	const float Step = 0.05f;
	const EUINavigation Direction = InNavigationEvent.GetNavigationType();

	if (IsEnabled())
	{
		if (Direction == EUINavigation::Left || Direction == EUINavigation::Right)
		{
			// Consumed only when the thumb actually moved: a thumb parked at the
			// end of its range hands the navigation back rather than trapping the
			// user inside the control.
			if (StepActiveThumb(Direction == EUINavigation::Left ? -Step : Step))
			{
				return FNavigationReply::Stop();
			}
		}
		// A range is two sliders wearing one track, so it takes two tab stops:
		// forward moves lower -> upper -> out, backward retraces it. Stop() keeps
		// the focus where it is - re-focusing this widget explicitly would run
		// OnFocusReceived again and reset the thumb we just moved to.
		else if (Direction == EUINavigation::Next && bActiveThumbIsLower)
		{
			bActiveThumbIsLower = false;
			Invalidate(EInvalidateWidgetReason::Paint);
			return FNavigationReply::Stop();
		}
		else if (Direction == EUINavigation::Previous && !bActiveThumbIsLower)
		{
			bActiveThumbIsLower = true;
			Invalidate(EInvalidateWidgetReason::Paint);
			return FNavigationReply::Stop();
		}
	}

	return SLeafWidget::OnNavigation(MyGeometry, InNavigationEvent);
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
