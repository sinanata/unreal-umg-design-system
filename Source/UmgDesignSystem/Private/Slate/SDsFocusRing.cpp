// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsFocusRing.h"

#include "Brushes/SlateRoundedBoxBrush.h"

int32 DsFocusRing::Paint(FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FGeometry& AllottedGeometry, const FWidgetStyle& InWidgetStyle,
	ESlateDrawEffect DrawEffects, FLinearColor RingColor, float RingWidth, float RingOffset,
	float CornerRadius)
{
	// The outline is a separate shader input that MakeBox never tints, so the
	// widget style's opacity has to be folded in here or a fading control keeps
	// a solid ring.
	const FLinearColor Ring = RingColor * InWidgetStyle.GetColorAndOpacityTint();
	if (RingWidth <= 0.0f || Ring.A <= 0.0f)
	{
		return LayerId;
	}

	// Offset is the gap between the control and the ring, and the stroke sits
	// outside that gap - the same reading as CSS outline-offset, and what
	// SDsRangeSlider::ComputeDesiredSize already reserves room for. The rounded
	// box draws its outline *inward* from its own edge, so the box has to grow
	// by gap + stroke and its radius by the same amount to stay concentric with
	// the control's corners. Growing by the offset alone put the stroke flush
	// against the control and left the corner arcs fighting each other.
	const float Extent = RingOffset + RingWidth;
	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const FVector2f RingSize(LocalSize.X + Extent * 2.0f, LocalSize.Y + Extent * 2.0f);

	// Transparent fill, outline only: the ring must never obscure the control
	// it is marking, including a filled primary button.
	const FSlateRoundedBoxBrush Brush(FLinearColor::Transparent, CornerRadius + Extent,
		Ring, RingWidth, RingSize);

	// The tint argument IS a rounded box's fill - MakeBox ignores the brush's own
	// TintColor (see DsSlateDraw::BrushTint). Passing the ring color here painted
	// a solid block of it over the control instead of a ring around it; the
	// outline keeps its color from the brush, so the fill stays transparent.
	// Slate only culls a fully transparent tint when the outline is transparent
	// too, so the ring still draws.
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(RingSize, FSlateLayoutTransform(FVector2f(-Extent, -Extent))),
		&Brush,
		DrawEffects,
		FLinearColor::Transparent);

	return LayerId;
}

void SDsFocusRing::Construct(const FArguments& InArgs)
{
	RingColor = InArgs._RingColor;
	RingWidth = InArgs._RingWidth;
	RingOffset = InArgs._RingOffset;
	CornerRadius = InArgs._CornerRadius;
	bFocusFollowsDescendants = InArgs._FocusFollowsDescendants;

	ChildSlot
	[
		InArgs._Content.Widget
	];
}

void SDsFocusRing::SetRingStyle(FLinearColor InColor, float InWidth, float InOffset,
	float InCornerRadius)
{
	RingColor = InColor;
	RingWidth = InWidth;
	RingOffset = InOffset;
	CornerRadius = InCornerRadius;
	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 SDsFocusRing::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 ContentLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect,
		OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const bool bFocused = HasAnyUserFocus().IsSet()
		|| (bFocusFollowsDescendants && HasFocusedDescendants());
	if (!bFocused || !ShouldBeEnabled(bParentEnabled))
	{
		return ContentLayer;
	}

	return DsFocusRing::Paint(OutDrawElements, ContentLayer + 1, AllottedGeometry, InWidgetStyle,
		ESlateDrawEffect::None, RingColor.Get(), RingWidth.Get(), RingOffset.Get(),
		CornerRadius.Get());
}
