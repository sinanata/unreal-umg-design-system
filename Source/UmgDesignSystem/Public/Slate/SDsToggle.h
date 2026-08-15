// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsStyles.h"
#include "Slate/SDsFocusRing.h"
#include "Widgets/SLeafWidget.h"

DECLARE_DELEGATE_OneParam(FOnDsToggleChanged, bool /*bIsChecked*/);

enum class EDsToggleMode : uint8
{
	Switch,
	CheckBox,
	Radio
};

/**
 * The design system's boolean control, painted directly from theme tokens.
 *
 * Switch mode: a 44x24 pill track with an 18px knob that slides over
 * MotionFast seconds while the track cross-fades to the accent color - the
 * familiar iOS-style toggle.
 *
 * CheckBox mode: a 20x20 rounded box that fills with the accent color and
 * fades in a 12px vector tick (the icon set's check.svg).
 *
 * Radio mode: a 20px ring whose border adopts the accent and whose 8px dot
 * scales in. Radios only switch ON from input; the owning group unchecks
 * the rest through their widgets.
 *
 * One custom widget exists for all three because Slate's SCheckBox cannot
 * vary its background by check-state, and a brush can't compose "accent
 * box + tick glyph" in a single layer.
 */
class UMGDESIGNSYSTEM_API SDsToggle : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDsToggle)
		: _Mode(EDsToggleMode::Switch)
		, _IsChecked(false)
	{}
		SLATE_ARGUMENT(EDsToggleMode, Mode)
		SLATE_ARGUMENT(bool, IsChecked)
		SLATE_EVENT(FOnDsToggleChanged, OnToggled)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetStyleParams(const FDsToggleStyleParams& InParams);
	void SetIsChecked(bool bInIsChecked, bool bAnimate);
	bool IsChecked() const { return bIsChecked; }

	// SWidget interface
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** This control owns its focus visual - see DsFocusRing::SuppressEngineFocusRectangle. */
	virtual TOptional<bool> OnQueryShowFocus(const EFocusCause InFocusCause) const override
	{
		return DsFocusRing::SuppressEngineFocusRectangle();
	}
	// End SWidget interface

private:
	void Toggle();
	void AnimateTo(float InTarget);
	EActiveTimerReturnType TickAnim(double InCurrentTime, float InDeltaTime);

	EDsToggleMode Mode = EDsToggleMode::Switch;
	FDsToggleStyleParams Params;
	FOnDsToggleChanged OnToggled;

	bool bIsChecked = false;
	/** 0 = fully unchecked visuals, 1 = fully checked. */
	float CurrentT = 0.0f;
	float TargetT = 0.0f;
	TSharedPtr<FActiveTimerHandle> AnimTimer;
};
