// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsGlassPane.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "DsSlateDraw.h"

void SDsGlassPane::Construct(const FArguments& InArgs)
{
	SetCanTick(false);

	// It is what is behind the content, never what is clicked.
	SetVisibility(EVisibility::HitTestInvisible);
}

void SDsGlassPane::SetGlassStyle(const FLinearColor& InWash, const FLinearColor& InEdge, float InEdgeWidth,
	float InRadius, float InGloss)
{
	Wash = InWash;
	Edge = InEdge;
	EdgeWidth = FMath::Max(0.0f, InEdgeWidth);
	Radius = FMath::Max(0.0f, InRadius);
	Gloss = FMath::Clamp(InGloss, 0.0f, 1.0f);

	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SDsGlassPane::ComputeDesiredSize(float) const
{
	// It fills what it is given: the content beside it in the stack is what has a size.
	return FVector2D::ZeroVector;
}

int32 SDsGlassPane::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Size = AllottedGeometry.GetLocalSize();

	if (Size.X < 1.0f || Size.Y < 1.0f)
	{
		return LayerId;
	}

	const float Corner = FMath::Min(Radius, 0.5f * FMath::Min(Size.X, Size.Y));
	const FVector4f Corners(Corner, Corner, Corner, Corner);

	// ---- The wash: the pane's own colour, let through ----
	const bool bEdge = EdgeWidth > 0.0f && Edge.A > 0.0f;

	const FSlateRoundedBoxBrush Body(Wash, Corner, bEdge ? Edge : FLinearColor::Transparent,
		bEdge ? EdgeWidth : 0.0f, Size);

	DsSlateDraw::DrawBrush(OutDrawElements, LayerId, AllottedGeometry, Body, InWidgetStyle,
		ESlateDrawEffect::None);

	if (Gloss <= 0.0f)
	{
		return LayerId;
	}

	const float Fade = InWidgetStyle.GetColorAndOpacityTint().A * Gloss;

	const auto Light = [Fade](float Alpha) { return FLinearColor(1.0f, 1.0f, 1.0f, Alpha * Fade); };
	const auto Dark = [Fade](float Alpha) { return FLinearColor(0.0f, 0.0f, 0.0f, Alpha * Fade); };

	// ---- The light on it: the sky on its upper part, the shade at its foot ----
	//
	// One gradient down the pane, with the pane's own corners. The sky's part
	// ends on a line - that edge is what reads as gloss, a wash that only fades
	// reads as fog - and it reaches a fixed distance at most, so a tall panel is
	// lit along its top rather than cut across its middle.
	{
		const float Sky = FMath::Min(0.5f * Size.Y, GlossReach);
		const float Foot = Size.Y - FMath::Min(0.4f * Size.Y, ShadeReach);

		TArray<FSlateGradientStop> Stops;
		Stops.Reserve(5);
		Stops.Emplace(FVector2f(0.0f, 0.0f), Light(0.20f));
		Stops.Emplace(FVector2f(0.0f, Sky), Light(0.055f));

		if (Foot > Sky + 2.0f)
		{
			Stops.Emplace(FVector2f(0.0f, Sky + 1.0f), Light(0.0f));
			Stops.Emplace(FVector2f(0.0f, Foot), Dark(0.0f));
			Stops.Emplace(FVector2f(0.0f, Size.Y), Dark(0.20f));
		}
		else
		{
			Stops.Emplace(FVector2f(0.0f, Size.Y), Light(0.0f));
		}

		FSlateDrawElement::MakeGradient(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(),
			MoveTemp(Stops), Orient_Horizontal, ESlateDrawEffect::None, Corners);
	}

	// ---- The lit edge: a line of light along the top, where a border would be ----
	//
	// Inside the corners, and fading to nothing at both its ends: a pane has no
	// outline, and the eye finds its top by this.
	{
		const float Inset = Corner * 0.6f + 1.0f;
		const float Width = Size.X - 2.0f * Inset;

		if (Width > 6.0f)
		{
			TArray<FSlateGradientStop> Stops;
			Stops.Reserve(4);
			Stops.Emplace(FVector2f(0.0f, 0.0f), Light(0.0f));
			Stops.Emplace(FVector2f(Width * 0.2f, 0.0f), Light(0.5f));
			Stops.Emplace(FVector2f(Width * 0.8f, 0.0f), Light(0.5f));
			Stops.Emplace(FVector2f(Width, 0.0f), Light(0.0f));

			FSlateDrawElement::MakeGradient(OutDrawElements, LayerId + 2,
				AllottedGeometry.ToPaintGeometry(FVector2f(Width, 1.0f), FSlateLayoutTransform(FVector2f(Inset, 0.5f))),
				MoveTemp(Stops), Orient_Vertical, ESlateDrawEffect::None);
		}
	}

	return LayerId + 2;
}
