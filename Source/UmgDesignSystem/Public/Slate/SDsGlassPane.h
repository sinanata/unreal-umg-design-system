// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * The body of a pane of glass: its wash, and the light on it.
 *
 * Glass is not a flat colour with a line round it. What makes a pane read as
 * glass is the light: the sky on its upper part, the shade at its foot, and a
 * line of light along its top edge where a border would have been. Those are
 * three gradients over the wash, drawn here in one leaf so a pane costs four
 * quads whatever is inside it - and so the same pane is glass where the
 * background can be blurred and where it cannot.
 *
 * No edge by default: the lit top is the edge. A hairline can still be asked
 * for (a pane on a background of its own colour needs one).
 */
class UMGDESIGNSYSTEM_API SDsGlassPane : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDsGlassPane) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/**
	 * @param InWash       the pane's own colour, at the opacity it is let through at
	 * @param InEdge       a hairline round it; transparent, or a width of zero, for none
	 * @param InEdgeWidth  the hairline's width
	 * @param InRadius     corner radius
	 * @param InGloss      how strong the light on it is, 0 (a plain wash) to 1
	 */
	void SetGlassStyle(const FLinearColor& InWash, const FLinearColor& InEdge, float InEdgeWidth,
		float InRadius, float InGloss);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	/** How far down a pane the sky's light reaches, at most: a tall panel is lit along its top, not across its middle. */
	static constexpr float GlossReach = 72.0f;

	/** How far up from its foot a pane is shaded, at most. */
	static constexpr float ShadeReach = 48.0f;

private:
	FLinearColor Wash = FLinearColor::Transparent;
	FLinearColor Edge = FLinearColor::Transparent;
	float EdgeWidth = 0.0f;
	float Radius = 8.0f;
	float Gloss = 1.0f;
};
