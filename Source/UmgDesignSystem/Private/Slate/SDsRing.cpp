// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsRing.h"

#include "DsMotion.h"
#include "Rendering/DrawElements.h"

namespace DsRing
{
	/** Degrees a segment of the polyline covers: fine enough that a ring forty units across is round. */
	constexpr float DegreesPerSegment = 4.0f;

	/** The spinner: how much of the ring it is, and how fast it goes round, degrees a second. */
	constexpr float SpinnerSweep = 96.0f;
	constexpr float SpinnerSpeed = 300.0f;

	constexpr float PopSwell = 0.14f;
	constexpr float Settled = 0.0015f;

	/** A polyline along the ring between two clock angles, in the ring's own space. */
	static void MakeArc(TArray<FVector2f>& OutPoints, const FVector2f& Centre, float Radius, float FromDegrees,
		float ToDegrees)
	{
		const float Sweep = ToDegrees - FromDegrees;
		const int32 Segments = FMath::Max(2, FMath::CeilToInt32(FMath::Abs(Sweep) / DegreesPerSegment));

		OutPoints.Reset(Segments + 1);
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float Degrees = FromDegrees + Sweep * static_cast<float>(Index) / static_cast<float>(Segments);
			OutPoints.Add(DsMotion::OnCircle(Centre, Radius, Degrees));
		}
	}
}

void SDsRing::Construct(const FArguments& InArgs)
{
	Target = Shown = FMath::Clamp(InArgs._Percent, 0.0f, 1.0f);
	SetCanTick(false);
}

void SDsRing::SetStyleParams(const FDsRingStyleParams& InParams)
{
	const bool bResized = !FMath::IsNearlyEqual(Style.Size, InParams.Size);
	Style = InParams;
	Invalidate(bResized ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);

	if (Style.MotionMedium <= 0.0f)
	{
		Shown = Target;
		ShownVelocity = 0.0f;
		Pop = 0.0f;
	}
	else
	{
		EnsureTimer();
	}
}

void SDsRing::SetPercent(float InPercent, bool bAnimate)
{
	const float Clamped = FMath::Clamp(InPercent, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(Clamped, Target, KINDA_SMALL_NUMBER) && bAnimate)
	{
		return;
	}

	Target = Clamped;

	if (!bAnimate || Style.MotionMedium <= 0.0f)
	{
		Shown = Target;
		ShownVelocity = 0.0f;
		Invalidate(EInvalidateWidgetReason::Paint);
		return;
	}

	EnsureTimer();
}

void SDsRing::SetIndeterminate(bool bInIndeterminate)
{
	if (bIndeterminate != bInIndeterminate)
	{
		bIndeterminate = bInIndeterminate;
		Invalidate(EInvalidateWidgetReason::Paint);
		EnsureTimer();
	}
}

void SDsRing::SetLowThreshold(float InThreshold)
{
	LowThreshold = FMath::Clamp(InThreshold, 0.0f, 1.0f);
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SDsRing::SetCounterClockwise(bool bInCounterClockwise)
{
	if (bCounterClockwise != bInCounterClockwise)
	{
		bCounterClockwise = bInCounterClockwise;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SDsRing::SetGlyphMotion(EDsIconMotion InMotion)
{
	if (GlyphMotion != InMotion)
	{
		GlyphMotion = InMotion;
		Invalidate(EInvalidateWidgetReason::Paint);
		EnsureTimer();
	}
}

void SDsRing::PlayPop()
{
	if (Style.MotionFast <= 0.0f)
	{
		return;
	}
	Pop = 1.0f;
	EnsureTimer();
}

bool SDsRing::IsAnimating() const
{
	if (Style.MotionMedium <= 0.0f)
	{
		return false;
	}
	return !FMath::IsNearlyEqual(Shown, Target, DsRing::Settled)
		|| Pop > 0.0f
		|| bIndeterminate
		|| GlyphMotion != EDsIconMotion::None;
}

void SDsRing::EnsureTimer()
{
	if (!AnimTimer.IsValid() && IsAnimating())
	{
		AnimTimer = RegisterActiveTimer(0.0f,
			FWidgetActiveTimerDelegate::CreateSP(this, &SDsRing::TickAnim));
	}
}

void SDsRing::Advance(float DeltaTime)
{
	const float Dt = FMath::Clamp(DeltaTime, 0.0f, 0.1f);

	if (Style.MotionMedium <= 0.0f)
	{
		Shown = Target;
		ShownVelocity = 0.0f;
		Pop = 0.0f;
		return;
	}

	DsMotion::SmoothDamp(Shown, ShownVelocity, Target, Style.MotionMedium, Dt);
	if (FMath::IsNearlyEqual(Shown, Target, DsRing::Settled))
	{
		Shown = Target;
		ShownVelocity = 0.0f;
	}

	Pop = FMath::Max(0.0f, Pop - Dt / FMath::Max(Style.MotionFast * 3.0f, KINDA_SMALL_NUMBER));
	Clock += Dt;
}

EActiveTimerReturnType SDsRing::TickAnim(double, float InDeltaTime)
{
	Advance(InDeltaTime);
	Invalidate(EInvalidateWidgetReason::Paint);

	if (!IsAnimating())
	{
		AnimTimer.Reset();
		return EActiveTimerReturnType::Stop;
	}
	return EActiveTimerReturnType::Continue;
}

FVector2D SDsRing::ComputeDesiredSize(float) const
{
	return FVector2D(Style.Size, Style.Size);
}

int32 SDsRing::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (Style.Size <= 0.0f || Style.Thickness <= 0.0f)
	{
		return LayerId;
	}

	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect Effects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Inherited = InWidgetStyle.GetColorAndOpacityTint();

	const FVector2f Local = AllottedGeometry.GetLocalSize();
	const FVector2f Origin((Local.X - Style.Size) * 0.5f, (Local.Y - Style.Size) * 0.5f);

	// The whole ring swells about its middle on a pop; nothing is resized.
	const float Swell = 1.0f + DsRing::PopSwell * FMath::Sin(Pop * UE_PI);
	const FGeometry Ring = AllottedGeometry.MakeChild(FVector2f(Style.Size, Style.Size),
		FSlateLayoutTransform(Origin), FSlateRenderTransform(Swell), FVector2f(0.5f, 0.5f));

	const FVector2f Centre(Style.Size * 0.5f, Style.Size * 0.5f);
	const float Radius = (Style.Size - Style.Thickness) * 0.5f;

	// A line's thickness is given in screen pixels, not in Slate units: without
	// the geometry's own scale a ring would thin out as the interface grew.
	const float Stroke = Style.Thickness * Ring.Scale;

	TArray<FVector2f> Points;

	// The track: all the way round, and a little over so the seam is covered.
	DsRing::MakeArc(Points, Centre, Radius, 0.0f, 360.0f + DsRing::DegreesPerSegment);
	FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Ring.ToPaintGeometry(), Points, Effects,
		Style.Track * Inherited, /*bAntialias*/ true, Stroke);

	float From = 0.0f;
	float To = 0.0f;
	if (bIndeterminate)
	{
		From = FMath::Fmod(Clock * DsRing::SpinnerSpeed, 360.0f);
		To = From + DsRing::SpinnerSweep;
	}
	else
	{
		To = (bCounterClockwise ? -360.0f : 360.0f) * Shown;
	}

	const bool bLow = !bIndeterminate && LowThreshold > 0.0f && Target <= LowThreshold;
	const FLinearColor Ink = (bLow ? Style.Low : Style.Fill) * Inherited;

	if (!FMath::IsNearlyEqual(From, To, 0.5f))
	{
		DsRing::MakeArc(Points, Centre, Radius, From, To);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, Ring.ToPaintGeometry(), Points, Effects,
			Ink, /*bAntialias*/ true, Stroke);

		// Round caps: a dot at each end, unless the arc has closed on itself.
		if (FMath::Abs(To - From) < 359.0f && Style.Cap.DrawAs != ESlateBrushDrawType::NoDrawType)
		{
			const FVector2f Dot(Style.Thickness, Style.Thickness);
			for (const float Degrees : {From, To})
			{
				const FVector2f At = DsMotion::OnCircle(Centre, Radius, Degrees) - Dot * 0.5f;
				FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
					Ring.ToPaintGeometry(Dot, FSlateLayoutTransform(At)), &Style.Cap, Effects, Ink);
			}
		}
	}

	// The glyph in the middle.
	if (Style.Glyph.DrawAs != ESlateBrushDrawType::NoDrawType && Style.GlyphSize > 0.0f)
	{
		const DsMotion::FPose Pose = Style.MotionMedium > 0.0f
			? DsMotion::Evaluate(GlyphMotion, Clock)
			: DsMotion::FPose();

		const FVector2f GlyphOrigin = Centre - FVector2f(Style.GlyphSize, Style.GlyphSize) * 0.5f;
		const FSlateRenderTransform Transform(
			::Concatenate(FScale2f(Pose.Scale), FQuat2f(Pose.Angle)), Pose.Offset * Style.GlyphSize);
		const FGeometry Glyph = Ring.MakeChild(FVector2f(Style.GlyphSize, Style.GlyphSize),
			FSlateLayoutTransform(GlyphOrigin), Transform, Pose.Pivot);

		FLinearColor Tint = (bLow ? Style.Low : Style.GlyphTint) * Inherited;
		Tint.A *= Pose.Alpha;
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, Glyph.ToPaintGeometry(), &Style.Glyph,
			Effects, Tint);
	}

	return LayerId + 2;
}
