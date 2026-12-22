// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsStyles.h"
#include "Slate/SDsFocusRing.h"
#include "Widgets/Input/SButton.h"

/**
 * SButton plus the design system's two additions: a press-scale
 * micro-interaction and a visible focus ring.
 *
 * Press()/Release() are the single funnel every input path goes through -
 * mouse, touch, keyboard, and gamepad - so overriding them gives all four the
 * same feedback. The animation registers an active timer only while it is
 * running: no Tick, no volatile widget, nothing at rest.
 *
 * The ring is drawn here rather than by wrapping the button in SDsFocusRing so
 * that adding focus support did not change any button's layout footprint.
 */
class UMGDESIGNSYSTEM_API SDsButton : public SButton
{
public:
	void Construct(const FArguments& InArgs);

	/** Scale at full press. 1.0 disables the effect. */
	void SetPressScale(float InScale) { PressScale = InScale; }

	/** Seconds for a full press or release travel. Zero snaps (reduced motion). */
	void SetPressAnimDuration(float InSeconds) { PressAnimDuration = InSeconds; }

	/**
	 * Degrees the button's plate leans forward, its focus ring with it. The
	 * label and the glyph stay as they were set. Zero is an upright box.
	 */
	void SetPlateSlant(float InDegrees);

	/** SButton keeps its style to itself, and a leaning plate is painted here: this remembers it on the way through. */
	void SetButtonStyle(const FButtonStyle* InStyle)
	{
		PlateStyle = InStyle;
		SButton::SetButtonStyle(InStyle);
	}

	/** Focus ring tokens, plus the corner radius the ring should follow. */
	void SetFocusRingParams(const FDsFocusRingParams& InParams, float InCornerRadius);

	/** This button owns its focus visual - see DsFocusRing::SuppressEngineFocusRectangle. */
	virtual TOptional<bool> OnQueryShowFocus(const EFocusCause InFocusCause) const override
	{
		return DsFocusRing::SuppressEngineFocusRectangle();
	}

	virtual void Press() override;
	virtual void Release() override;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void AnimateScaleTo(float InTarget);
	EActiveTimerReturnType TickPressAnim(double InCurrentTime, float InDeltaTime);

	float PressScale = 0.97f;
	float PressAnimDuration = 0.12f;
	float CurrentScale = 1.0f;
	float TargetScale = 1.0f;
	TSharedPtr<FActiveTimerHandle> PressAnimTimer;

	FDsFocusRingParams FocusParams;
	float FocusCornerRadius = 8.0f;

	/** Owned by whoever set it, exactly as SButton's own pointer is. */
	const FButtonStyle* PlateStyle = nullptr;
	float PlateSlant = 0.0f;
};
