// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsIconMeter.h"

#include "DsMotion.h"
#include "Rendering/DrawElements.h"

namespace DsIconMeter
{
	/** How long what was lost stays whole before it starts to drain, in units of MotionMedium. */
	constexpr float TrailHoldFactor = 1.6f;

	/** How long the drain takes from full to nothing, in units of MotionMedium. */
	constexpr float TrailDrainFactor = 2.4f;

	/** A pop's swell at its height, as a share of the glyph. */
	constexpr float PopSwell = 0.26f;

	/** Below this a level has arrived. */
	constexpr float Settled = 0.0015f;

	/** The transform a pose asks for, about the pose's own pivot. */
	static FGeometry MakePosed(const FGeometry& Parent, const FVector2f& Origin, float Size,
		const DsMotion::FPose& Pose, const FVector2f& Nudge = FVector2f::ZeroVector)
	{
		const FSlateRenderTransform Transform(
			::Concatenate(FScale2f(Pose.Scale), FQuat2f(Pose.Angle)),
			Pose.Offset * Size + Nudge);

		return Parent.MakeChild(FVector2f(Size, Size), FSlateLayoutTransform(Origin), Transform, Pose.Pivot);
	}
}

void SDsIconMeter::Construct(const FArguments& InArgs)
{
	Direction = InArgs._Direction;
	Target = Shown = Trail = FMath::Clamp(InArgs._Percent, 0.0f, 1.0f);
	SetCanTick(false);
}

void SDsIconMeter::SetStyleParams(const FDsIconMeterStyleParams& InParams)
{
	const bool bResized = !FMath::IsNearlyEqual(Style.Size, InParams.Size);
	Style = InParams;
	Invalidate(bResized ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);

	// A theme that has just turned motion off must not leave a loop running.
	if (Style.MotionMedium <= 0.0f)
	{
		Shown = Trail = Target;
		ShownVelocity = 0.0f;
		TrailHold = Gain = Pop = 0.0f;
	}
	else
	{
		EnsureTimer();
	}
}

void SDsIconMeter::SetPercent(float InPercent, bool bAnimate)
{
	const float Clamped = FMath::Clamp(InPercent, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(Clamped, Target, KINDA_SMALL_NUMBER) && bAnimate)
	{
		return;
	}

	const float Before = Target;
	Target = Clamped;

	if (!bAnimate || Style.MotionMedium <= 0.0f)
	{
		Shown = Trail = Target;
		ShownVelocity = 0.0f;
		TrailHold = Gain = 0.0f;
		Invalidate(EInvalidateWidgetReason::Paint);
		return;
	}

	if (Target < Before)
	{
		// A loss: the old level stays behind, pale, for a beat. A second loss
		// before the first has drained keeps the higher of the two, so three
		// quick hits read as one large one rather than as three small ones.
		Trail = FMath::Max(Trail, Shown);
		TrailHold = Style.MotionMedium * DsIconMeter::TrailHoldFactor;
	}
	else
	{
		Gain = 1.0f;
	}

	EnsureTimer();
}

void SDsIconMeter::SetDirection(EDsFillDirection InDirection)
{
	if (Direction != InDirection)
	{
		Direction = InDirection;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SDsIconMeter::SetGlyphExtent(float InStart, float InEnd)
{
	GlyphStart = FMath::Clamp(InStart, 0.0f, 1.0f);
	GlyphEnd = FMath::Clamp(FMath::Max(InEnd, GlyphStart), 0.0f, 1.0f);
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SDsIconMeter::SetLowThreshold(float InThreshold)
{
	LowThreshold = FMath::Clamp(InThreshold, 0.0f, 1.0f);
	Invalidate(EInvalidateWidgetReason::Paint);
	EnsureTimer();
}

void SDsIconMeter::SetPulseWhenLow(bool bInPulse)
{
	bPulseWhenLow = bInPulse;
	Invalidate(EInvalidateWidgetReason::Paint);
	EnsureTimer();
}

void SDsIconMeter::SetMotion(EDsIconMotion InMotion)
{
	if (Motion != InMotion)
	{
		Motion = InMotion;
		Invalidate(EInvalidateWidgetReason::Paint);
		EnsureTimer();
	}
}

void SDsIconMeter::PlayPop()
{
	if (Style.MotionFast <= 0.0f)
	{
		return;
	}
	Pop = 1.0f;
	EnsureTimer();
}

bool SDsIconMeter::IsLow() const
{
	return LowThreshold > 0.0f && Target <= LowThreshold;
}

EDsIconMotion SDsIconMeter::GetEffectiveMotion() const
{
	if (Style.MotionMedium <= 0.0f)
	{
		return EDsIconMotion::None;
	}
	if (bPulseWhenLow && IsLow())
	{
		return EDsIconMotion::Pulse;
	}
	return Motion;
}

bool SDsIconMeter::IsAnimating() const
{
	return !FMath::IsNearlyEqual(Shown, Target, DsIconMeter::Settled)
		|| Trail > Shown + DsIconMeter::Settled
		|| Gain > 0.0f
		|| Pop > 0.0f
		|| GetEffectiveMotion() != EDsIconMotion::None;
}

void SDsIconMeter::EnsureTimer()
{
	if (!AnimTimer.IsValid() && IsAnimating())
	{
		AnimTimer = RegisterActiveTimer(0.0f,
			FWidgetActiveTimerDelegate::CreateSP(this, &SDsIconMeter::TickAnim));
	}
}

void SDsIconMeter::Advance(float DeltaTime)
{
	// A hitch must not turn into a jump: a long frame is taken as a short one.
	const float Dt = FMath::Clamp(DeltaTime, 0.0f, 0.1f);

	if (Style.MotionMedium <= 0.0f)
	{
		Shown = Trail = Target;
		ShownVelocity = 0.0f;
		TrailHold = Gain = Pop = 0.0f;
		return;
	}

	DsMotion::SmoothDamp(Shown, ShownVelocity, Target, Style.MotionMedium, Dt);
	if (FMath::IsNearlyEqual(Shown, Target, DsIconMeter::Settled))
	{
		Shown = Target;
		ShownVelocity = 0.0f;
	}

	// The trail: whole while it holds, then down to the level at a fixed pace.
	if (TrailHold > 0.0f)
	{
		TrailHold = FMath::Max(0.0f, TrailHold - Dt);
	}
	else if (Trail > Shown)
	{
		Trail = FMath::Max(Shown, Trail - Dt / (Style.MotionMedium * DsIconMeter::TrailDrainFactor));
	}
	Trail = FMath::Max(Trail, Shown);

	Gain = FMath::Max(0.0f, Gain - Dt / FMath::Max(Style.MotionMedium * 2.0f, KINDA_SMALL_NUMBER));
	Pop = FMath::Max(0.0f, Pop - Dt / FMath::Max(Style.MotionFast * 3.0f, KINDA_SMALL_NUMBER));

	Clock += Dt;
}

EActiveTimerReturnType SDsIconMeter::TickAnim(double, float InDeltaTime)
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

FVector2D SDsIconMeter::ComputeDesiredSize(float) const
{
	return FVector2D(Style.Size, Style.Size);
}

int32 SDsIconMeter::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (Style.Glyph.DrawAs == ESlateBrushDrawType::NoDrawType || Style.Size <= 0.0f)
	{
		return LayerId;
	}

	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect Effects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor Inherited = InWidgetStyle.GetColorAndOpacityTint();

	const float Size = Style.Size;
	const FVector2f Local = AllottedGeometry.GetLocalSize();
	const FVector2f Origin((Local.X - Size) * 0.5f, (Local.Y - Size) * 0.5f);

	DsMotion::FPose Pose = DsMotion::Evaluate(GetEffectiveMotion(), Clock);
	if (Pop > 0.0f)
	{
		Pose.Scale *= 1.0f + DsIconMeter::PopSwell * FMath::Sin(Pop * UE_PI);
	}

	const auto Tinted = [&Inherited, &Pose](const FLinearColor& Colour)
	{
		FLinearColor Out = Colour * Inherited;
		Out.A *= Pose.Alpha;
		return Out;
	};

	const FGeometry Glyph = DsIconMeter::MakePosed(AllottedGeometry, Origin, Size, Pose);

	// The shadow: the same glyph, a little lower, under everything.
	if (Style.Shadow.A > 0.0f)
	{
		const FGeometry Under = DsIconMeter::MakePosed(AllottedGeometry, Origin, Size, Pose,
			FVector2f(0.0f, Style.ShadowOffset));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Under.ToPaintGeometry(), &Style.Glyph,
			Effects, Tinted(Style.Shadow));
	}

	// The track: the whole glyph, empty.
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1, Glyph.ToPaintGeometry(), &Style.Glyph,
		Effects, Tinted(Style.Track));

	const auto DrawBetween = [&](float From, float To, const FLinearColor& Colour, int32 Layer)
	{
		FVector2f ClipOffset;
		FVector2f ClipSize;
		DsMotion::FillRect(Direction, Size, From, To, GlyphStart, GlyphEnd, ClipOffset, ClipSize);
		if (ClipSize.X <= 0.0f || ClipSize.Y <= 0.0f || Colour.A <= 0.0f)
		{
			return;
		}

		// The clip rides the glyph's own transform, so a beating heart keeps
		// its level where the heart is rather than where it was at rest.
		const FGeometry Clip = Glyph.MakeChild(ClipSize, FSlateLayoutTransform(ClipOffset));
		OutDrawElements.PushClip(FSlateClippingZone(Clip));
		FSlateDrawElement::MakeBox(OutDrawElements, Layer, Glyph.ToPaintGeometry(), &Style.Glyph,
			Effects, Tinted(Colour));
		OutDrawElements.PopClip();
	};

	// What was just lost, between the level and where it was.
	if (Trail > Shown + DsIconMeter::Settled)
	{
		DrawBetween(Shown, Trail, Style.Trail, LayerId + 2);
	}

	// The level itself.
	if (Shown > 0.0f)
	{
		const FLinearColor Base = IsLow() ? Style.Low : Style.Fill;
		const FLinearColor Lit = FMath::Lerp(Base, Style.Flash, 0.6f * Gain * Gain);
		DrawBetween(0.0f, Shown, Lit, LayerId + 3);
	}

	return LayerId + 3;
}
