// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

/**
 * The shimmering placeholder shown while content loads.
 *
 * A leaf widget rather than an animated UMG image because the pulse must cost
 * nothing when it is not running: the active timer registers on construction
 * and stops itself the moment the theme says motion is off, and a skeleton is
 * by definition on screen in numbers.
 */
class UMGDESIGNSYSTEM_API SDsSkeleton : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDsSkeleton) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/**
	 * @param InBase       fill at the trough of the pulse
	 * @param InHighlight  fill at the crest
	 * @param InRadius     corner radius; half the height gives a pill or circle
	 * @param InSize       desired size
	 * @param InPeriod     seconds for a full pulse; zero holds it static
	 */
	void SetSkeletonStyle(const FLinearColor& InBase, const FLinearColor& InHighlight,
		float InRadius, const FVector2f& InSize, float InPeriod);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	EActiveTimerReturnType TickPulse(double InCurrentTime, float InDeltaTime);

	FLinearColor BaseColor = FLinearColor::Gray;
	FLinearColor HighlightColor = FLinearColor::White;
	float Radius = 4.0f;
	FVector2f DesiredSize = FVector2f(120.0f, 12.0f);
	float Period = 1.2f;

	/** 0..1 around the pulse. */
	float Phase = 0.0f;
	TSharedPtr<FActiveTimerHandle> PulseTimer;
};
