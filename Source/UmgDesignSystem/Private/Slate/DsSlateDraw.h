// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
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

	inline void DrawBrush(FSlateWindowElementList& OutDrawElements, int32 Layer, const FGeometry& Geo,
		const FSlateBrush& Brush, const FWidgetStyle& InWidgetStyle, ESlateDrawEffect Effects,
		float ExtraAlpha = 1.0f)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, Layer, Geo.ToPaintGeometry(),
			&Brush, Effects, BrushTint(Brush, InWidgetStyle, ExtraAlpha));
	}
}
