// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsPlate.h"

#include "DsSlateDraw.h"

void SDsPlate::SetSlant(float InDegrees)
{
	if (Slant != InDegrees)
	{
		Slant = InDegrees;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

int32 SDsPlate::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (FMath::IsNearlyZero(Slant))
	{
		return SBorder::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId,
			InWidgetStyle, bParentEnabled);
	}

	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const FSlateBrush* Brush = GetBorderImage();

	if (Brush && Brush->DrawAs != ESlateBrushDrawType::NoDrawType)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			DsSlateDraw::Slant(AllottedGeometry, Slant).ToPaintGeometry(), Brush,
			bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect,
			DsSlateDraw::BrushTint(*Brush, InWidgetStyle) * GetBorderBackgroundColor().GetColor(InWidgetStyle));
	}

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId,
		InWidgetStyle, bEnabled);
}
