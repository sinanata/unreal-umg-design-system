// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsSkeleton.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "DsSlateDraw.h"

void SDsSkeleton::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
}

void SDsSkeleton::SetSkeletonStyle(const FLinearColor& InBase, const FLinearColor& InHighlight,
	float InRadius, const FVector2f& InSize, float InPeriod)
{
	BaseColor = InBase;
	HighlightColor = InHighlight;
	Radius = InRadius;
	DesiredSize = InSize;
	Period = InPeriod;

	if (Period > 0.0f)
	{
		if (!PulseTimer.IsValid())
		{
			PulseTimer = RegisterActiveTimer(0.0f,
				FWidgetActiveTimerDelegate::CreateSP(this, &SDsSkeleton::TickPulse));
		}
	}
	else if (PulseTimer.IsValid())
	{
		// Reduced motion: stop the timer and hold the trough colour, rather
		// than leaving a timer running that computes a constant.
		UnRegisterActiveTimer(PulseTimer.ToSharedRef());
		PulseTimer.Reset();
		Phase = 0.0f;
	}

	Invalidate(EInvalidateWidgetReason::Layout);
}

EActiveTimerReturnType SDsSkeleton::TickPulse(double, float InDeltaTime)
{
	if (Period <= 0.0f)
	{
		PulseTimer.Reset();
		return EActiveTimerReturnType::Stop;
	}

	Phase = FMath::Fmod(Phase + InDeltaTime / Period, 1.0f);
	Invalidate(EInvalidateWidgetReason::Paint);
	return EActiveTimerReturnType::Continue;
}

FVector2D SDsSkeleton::ComputeDesiredSize(float) const
{
	return FVector2D(DesiredSize);
}

int32 SDsSkeleton::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// A sine rather than a saw: the turn at each end is what reads as breathing
	// instead of a strobe.
	const float Wave = 0.5f - 0.5f * FMath::Cos(Phase * 2.0f * PI);
	const FLinearColor Fill = FMath::Lerp(BaseColor, HighlightColor, Wave);

	const FSlateRoundedBoxBrush Brush(Fill, Radius, AllottedGeometry.GetLocalSize());
	DsSlateDraw::DrawBrush(OutDrawElements, LayerId, AllottedGeometry, Brush, InWidgetStyle,
		ESlateDrawEffect::None);

	return LayerId;
}
