// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Layout/SBorder.h"

/**
 * A border whose box leans forward while what is written on it stays as it was
 * set: the shape behind a badge or a chip in a theme with a PlateSlant. At zero
 * it is an SBorder to the pixel.
 */
class UMGDESIGNSYSTEM_API SDsPlate : public SBorder
{
public:
	/** Degrees the box leans. Zero is upright. */
	void SetSlant(float InDegrees);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	float Slant = 0.0f;
};
