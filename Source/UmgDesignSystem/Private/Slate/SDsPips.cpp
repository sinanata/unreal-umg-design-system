// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsPips.h"

#include "DsMotion.h"
#include "Rendering/DrawElements.h"

namespace DsPips
{
	constexpr float PopSwell = 0.42f;
	constexpr float Settled = 0.002f;

	/** More than this is a row nobody counts; it is also what keeps a typo from allocating a million floats. */
	constexpr int32 MaxCount = 32;
}

void SDsPips::Construct(const FArguments& InArgs)
{
	Count = FMath::Clamp(InArgs._Count, 1, DsPips::MaxCount);
	Target = Shown = FMath::Clamp(InArgs._Value, 0.0f, static_cast<float>(Count));
	Pops.Init(0.0f, Count);
	SetCanTick(false);
}

void SDsPips::SetStyleParams(const FDsPipsStyleParams& InParams)
{
	const bool bResized = !FMath::IsNearlyEqual(Style.Size, InParams.Size)
		|| !FMath::IsNearlyEqual(Style.Gap, InParams.Gap);
	Style = InParams;
	Invalidate(bResized ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);

	if (Style.MotionMedium <= 0.0f)
	{
		Shown = Target;
		ShownVelocity = 0.0f;
		for (float& Pop : Pops)
		{
			Pop = 0.0f;
		}
	}
	else
	{
		EnsureTimer();
	}
}

void SDsPips::SetCount(int32 InCount)
{
	const int32 Clamped = FMath::Clamp(InCount, 1, DsPips::MaxCount);
	if (Clamped == Count)
	{
		return;
	}

	Count = Clamped;
	Pops.Init(0.0f, Count);
	Target = FMath::Min(Target, static_cast<float>(Count));
	Shown = FMath::Min(Shown, static_cast<float>(Count));
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SDsPips::SetValue(float InValue, bool bAnimate)
{
	const float Clamped = FMath::Clamp(InValue, 0.0f, static_cast<float>(Count));
	if (FMath::IsNearlyEqual(Clamped, Target, KINDA_SMALL_NUMBER) && bAnimate)
	{
		return;
	}

	// Which pips this lights, by whole numbers: 2.6 to 3.1 lights the third.
	const int32 LitBefore = FMath::CeilToInt32(Target - KINDA_SMALL_NUMBER);
	const int32 LitAfter = FMath::CeilToInt32(Clamped - KINDA_SMALL_NUMBER);

	Target = Clamped;

	if (!bAnimate || Style.MotionMedium <= 0.0f)
	{
		Shown = Target;
		ShownVelocity = 0.0f;
		Invalidate(EInvalidateWidgetReason::Paint);
		return;
	}

	for (int32 Index = FMath::Max(0, LitBefore); Index < LitAfter && Index < Pops.Num(); ++Index)
	{
		Pops[Index] = 1.0f;
	}

	EnsureTimer();
}

void SDsPips::SetDirection(EDsFillDirection InDirection)
{
	if (Direction != InDirection)
	{
		Direction = InDirection;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SDsPips::SetGlyphExtent(float InStart, float InEnd)
{
	GlyphStart = FMath::Clamp(InStart, 0.0f, 1.0f);
	GlyphEnd = FMath::Clamp(FMath::Max(InEnd, GlyphStart), 0.0f, 1.0f);
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SDsPips::SetMotion(EDsIconMotion InMotion)
{
	if (Motion != InMotion)
	{
		Motion = InMotion;
		Invalidate(EInvalidateWidgetReason::Paint);
		EnsureTimer();
	}
}

bool SDsPips::IsAnimating() const
{
	if (Style.MotionMedium <= 0.0f)
	{
		return false;
	}
	if (!FMath::IsNearlyEqual(Shown, Target, DsPips::Settled) || Motion != EDsIconMotion::None)
	{
		return true;
	}
	for (const float Pop : Pops)
	{
		if (Pop > 0.0f)
		{
			return true;
		}
	}
	return false;
}

void SDsPips::EnsureTimer()
{
	if (!AnimTimer.IsValid() && IsAnimating())
	{
		AnimTimer = RegisterActiveTimer(0.0f,
			FWidgetActiveTimerDelegate::CreateSP(this, &SDsPips::TickAnim));
	}
}

void SDsPips::Advance(float DeltaTime)
{
	const float Dt = FMath::Clamp(DeltaTime, 0.0f, 0.1f);

	if (Style.MotionMedium <= 0.0f)
	{
		Shown = Target;
		ShownVelocity = 0.0f;
		for (float& Pop : Pops)
		{
			Pop = 0.0f;
		}
		return;
	}

	DsMotion::SmoothDamp(Shown, ShownVelocity, Target, Style.MotionMedium, Dt);
	if (FMath::IsNearlyEqual(Shown, Target, DsPips::Settled))
	{
		Shown = Target;
		ShownVelocity = 0.0f;
	}

	const float PopRate = Dt / FMath::Max(Style.MotionFast * 3.5f, KINDA_SMALL_NUMBER);
	for (float& Pop : Pops)
	{
		Pop = FMath::Max(0.0f, Pop - PopRate);
	}

	Clock += Dt;
}

EActiveTimerReturnType SDsPips::TickAnim(double, float InDeltaTime)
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

FVector2D SDsPips::ComputeDesiredSize(float) const
{
	return FVector2D(Count * Style.Size + FMath::Max(0, Count - 1) * Style.Gap, Style.Size);
}

int32 SDsPips::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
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
	const FVector2f Desired(Count * Size + FMath::Max(0, Count - 1) * Style.Gap, Size);
	const FVector2f Origin((Local.X - Desired.X) * 0.5f, (Local.Y - Desired.Y) * 0.5f);

	const DsMotion::FPose Loop = Style.MotionMedium > 0.0f ? DsMotion::Evaluate(Motion, Clock) : DsMotion::FPose();

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Lit = FMath::Clamp(Shown - static_cast<float>(Index), 0.0f, 1.0f);
		const float Pop = Pops.IsValidIndex(Index) ? Pops[Index] : 0.0f;

		// Only what is lit moves: a dim star that blinked would read as a lit one.
		DsMotion::FPose Pose = Lit > 0.0f ? Loop : DsMotion::FPose();
		Pose.Scale *= 1.0f + DsPips::PopSwell * FMath::Sin(Pop * UE_PI);

		const FVector2f At = Origin + FVector2f(Index * (Size + Style.Gap), 0.0f);
		const FSlateRenderTransform Transform(
			::Concatenate(FScale2f(Pose.Scale), FQuat2f(Pose.Angle)), Pose.Offset * Size);
		const FGeometry Glyph = AllottedGeometry.MakeChild(FVector2f(Size, Size), FSlateLayoutTransform(At),
			Transform, Pose.Pivot);

		if (Style.Shadow.A > 0.0f)
		{
			const FGeometry Under = AllottedGeometry.MakeChild(FVector2f(Size, Size),
				FSlateLayoutTransform(At + FVector2f(0.0f, Style.ShadowOffset)), Transform, Pose.Pivot);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Under.ToPaintGeometry(), &Style.Glyph,
				Effects, Style.Shadow * Inherited);
		}

		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1, Glyph.ToPaintGeometry(), &Style.Glyph,
			Effects, Style.Off * Inherited);

		if (Lit <= 0.0f)
		{
			continue;
		}

		FLinearColor Ink = FMath::Lerp(Style.On, Style.Flash, 0.7f * Pop) * Inherited;
		Ink.A *= Pose.Alpha;

		if (Lit >= 1.0f)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, Glyph.ToPaintGeometry(), &Style.Glyph,
				Effects, Ink);
			continue;
		}

		FVector2f ClipOffset;
		FVector2f ClipSize;
		DsMotion::FillRect(Direction, Size, 0.0f, Lit, GlyphStart, GlyphEnd, ClipOffset, ClipSize);
		if (ClipSize.X > 0.0f && ClipSize.Y > 0.0f)
		{
			const FGeometry Clip = Glyph.MakeChild(ClipSize, FSlateLayoutTransform(ClipOffset));
			OutDrawElements.PushClip(FSlateClippingZone(Clip));
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, Glyph.ToPaintGeometry(), &Style.Glyph,
				Effects, Ink);
			OutDrawElements.PopClip();
		}
	}

	return LayerId + 2;
}
