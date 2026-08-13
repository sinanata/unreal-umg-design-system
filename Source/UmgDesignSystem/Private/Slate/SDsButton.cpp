// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsButton.h"

void SDsButton::Construct(const FArguments& InArgs)
{
	SButton::Construct(InArgs);
	SetRenderTransformPivot(FVector2D(0.5, 0.5));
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
