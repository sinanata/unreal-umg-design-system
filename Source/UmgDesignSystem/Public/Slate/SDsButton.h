// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Input/SButton.h"

/**
 * SButton with the design system's press micro-interaction: the whole button
 * scales to 97% while pressed and springs back on release, over MotionFast
 * seconds.
 *
 * Press()/Release() are the single funnel for every input path - mouse,
 * touch, keyboard, and gamepad accept all animate identically.
 */
class UMGDESIGNSYSTEM_API SDsButton : public SButton
{
public:
	void Construct(const FArguments& InArgs);

	/** Scale while pressed (1.0 disables the effect). */
	void SetPressScale(float InPressScale) { PressScale = InPressScale; }

	/** Seconds to reach the target scale. */
	void SetPressAnimDuration(float InSeconds) { PressAnimDuration = FMath::Max(InSeconds, KINDA_SMALL_NUMBER); }

protected:
	virtual void Press() override;
	virtual void Release() override;

private:
	void AnimateScaleTo(float InTarget);
	EActiveTimerReturnType TickPressAnim(double InCurrentTime, float InDeltaTime);

	float PressScale = 0.97f;
	float PressAnimDuration = 0.12f;
	float CurrentScale = 1.0f;
	float TargetScale = 1.0f;
	TSharedPtr<FActiveTimerHandle> PressAnimTimer;
};
