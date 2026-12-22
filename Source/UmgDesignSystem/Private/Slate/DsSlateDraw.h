// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/SlateBrush.h"
#include "Styling/WidgetStyle.h"

/**
 * Shared raw-paint helpers for the Ds Slate widgets. A named namespace (not
 * an anonymous one) because unity builds merge these widgets' .cpp files
 * into one translation unit.
 */
namespace DsSlateDraw
{
	/**
	 * FSlateDrawElement::MakeBox does NOT apply the brush's own TintColor -
	 * engine widgets (SImage, SBorder) multiply it into the element tint
	 * explicitly, and so must we. Skipping this renders every fill white
	 * while outlines (a separate shader input) keep their colors.
	 */
	inline FLinearColor BrushTint(const FSlateBrush& Brush, const FWidgetStyle& InWidgetStyle, float ExtraAlpha = 1.0f)
	{
		FLinearColor Tint = Brush.GetTint(InWidgetStyle) * InWidgetStyle.GetColorAndOpacityTint();
		Tint.A *= ExtraAlpha;
		return Tint;
	}

	/**
	 * The same box leaning forward about its own middle, the way an italic does:
	 * the top goes right by as much as the foot goes left. Layout is untouched,
	 * so a plate overhangs its own box by half its height times the angle's
	 * tangent on each side - what a control's padding is there to take.
	 */
	inline FGeometry Slant(const FGeometry& Geo, float Degrees)
	{
		if (FMath::IsNearlyZero(Degrees))
		{
			return Geo;
		}
		return Geo.MakeChild(FSlateRenderTransform(
			FShear2D(FVector2f(-FMath::Tan(FMath::DegreesToRadians(Degrees)), 0.0f))));
	}

	inline void DrawBrush(FSlateWindowElementList& OutDrawElements, int32 Layer, const FGeometry& Geo,
		const FSlateBrush& Brush, const FWidgetStyle& InWidgetStyle, ESlateDrawEffect Effects,
		float ExtraAlpha = 1.0f)
	{
		const FLinearColor Tint = BrushTint(Brush, InWidgetStyle, ExtraAlpha);

		// A rounded box's outline is a separate shader input that the element tint
		// never reaches, so a cross-fade would pop the outline in at full strength
		// on the first frame while the fill was still transparent - and a widget
		// faded out by its parent's render opacity would keep its border, whole,
		// round nothing. Fade it by hand on a local copy, by the cross-fade and by
		// the widget's own inherited opacity - draw elements read what they need
		// out of the brush, so a stack copy is enough. (A brush that already takes
		// its outline's alpha from its fill - FDsStyles::OutlineFadesWithWidget -
		// is left to the engine: the tint above is that alpha.)
		const float OutlineFade = ExtraAlpha * InWidgetStyle.GetColorAndOpacityTint().A;

		if (OutlineFade < 1.0f && !Brush.OutlineSettings.bUseBrushTransparency &&
			Brush.OutlineSettings.Color.GetSpecifiedColor().A > 0.0f)
		{
			FSlateBrush Faded = Brush;
			FLinearColor Outline = Faded.OutlineSettings.Color.GetSpecifiedColor();
			Outline.A *= OutlineFade;
			Faded.OutlineSettings.Color = FSlateColor(Outline);
			FSlateDrawElement::MakeBox(OutDrawElements, Layer, Geo.ToPaintGeometry(),
				&Faded, Effects, Tint);
			return;
		}

		FSlateDrawElement::MakeBox(OutDrawElements, Layer, Geo.ToPaintGeometry(),
			&Brush, Effects, Tint);
	}
}
