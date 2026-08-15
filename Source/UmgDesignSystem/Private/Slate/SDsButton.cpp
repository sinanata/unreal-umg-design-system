// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsButton.h"

#include "Slate/SDsFocusRing.h"

void SDsButton::Construct(const FArguments& InArgs)
{
	SButton::Construct(InArgs);
	SetRenderTransformPivot(FVector2D(0.5, 0.5));
}

void SDsButton::SetFocusRingParams(const FDsFocusRingParams& InParams, float InCornerRadius)
{
	FocusParams = InParams;
	FocusCornerRadius = InCornerRadius;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SDsButton::Press()
{
	SButton::Press();
	AnimateScaleTo(PressScale);
}

void SDsButton::Release()
{
	SButton::Release();
	AnimateScaleTo(1.0f);
}

void SDsButton::AnimateScaleTo(float InTarget)
{
	TargetScale = InTarget;

	// Reduced motion (or a disabled press effect) skips the timer entirely
	// rather than running a zero-length animation.
	if (PressAnimDuration <= 0.0f || FMath::IsNearlyEqual(PressScale, 1.0f))
	{
		CurrentScale = TargetScale;
		SetRenderTransform(FMath::IsNearlyEqual(TargetScale, 1.0f)
			? TOptional<FSlateRenderTransform>()
			: TOptional<FSlateRenderTransform>(FSlateRenderTransform(FScale2D(TargetScale))));
		Invalidate(EInvalidateWidgetReason::Paint);
		return;
	}

	// Label and icon snap to whole pixels independently, so a fractional
	// scale makes the letters shuffle frame to frame; snapping goes off
	// while any transform is live and back on at rest.
	SetPixelSnapping(EWidgetPixelSnapping::Disabled);
	if (!PressAnimTimer.IsValid())
	{
		PressAnimTimer = RegisterActiveTimer(0.0f,
			FWidgetActiveTimerDelegate::CreateSP(this, &SDsButton::TickPressAnim));
	}
}

EActiveTimerReturnType SDsButton::TickPressAnim(double /*InCurrentTime*/, float InDeltaTime)
{
	const float Range = FMath::Max(1.0f - PressScale, KINDA_SMALL_NUMBER);
	const float Step = InDeltaTime * (Range / PressAnimDuration);
	CurrentScale = FMath::FInterpConstantTo(CurrentScale, TargetScale, 1.0f, Step);
	SetRenderTransform(FSlateRenderTransform(FScale2D(CurrentScale)));

	if (FMath::IsNearlyEqual(CurrentScale, TargetScale, 0.0005f))
	{
		CurrentScale = TargetScale;
		const bool bAtRest = FMath::IsNearlyEqual(TargetScale, 1.0f);
		SetRenderTransform(bAtRest
			? TOptional<FSlateRenderTransform>()
			: TOptional<FSlateRenderTransform>(FSlateRenderTransform(FScale2D(TargetScale))));
		if (bAtRest)
		{
			SetPixelSnapping(EWidgetPixelSnapping::Inherit);
		}
		PressAnimTimer.Reset();
		return EActiveTimerReturnType::Stop;
	}
	return EActiveTimerReturnType::Continue;
}

int32 SDsButton::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 ContentLayer = SButton::OnPaint(Args, AllottedGeometry, MyCullingRect,
		OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	// Focus, not hover: a controller user needs a marker a mouse user never
	// sees, and the button's own hover brush already covers the mouse case.
	if (!HasAnyUserFocus().IsSet() || !ShouldBeEnabled(bParentEnabled))
	{
		return ContentLayer;
	}

	return DsFocusRing::Paint(OutDrawElements, ContentLayer + 1, AllottedGeometry, InWidgetStyle,
		ESlateDrawEffect::None, FocusParams.Color, FocusParams.Width, FocusParams.Offset,
		FocusCornerRadius);
}
