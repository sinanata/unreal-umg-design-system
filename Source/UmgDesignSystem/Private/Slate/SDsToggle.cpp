// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsToggle.h"

#include "DsSlateDraw.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SDsFocusRing.h"

using DsSlateDraw::DrawBrush;

void SDsToggle::Construct(const FArguments& InArgs)
{
	Mode = InArgs._Mode;
	bIsChecked = InArgs._IsChecked;
	OnToggled = InArgs._OnToggled;
	CurrentT = TargetT = bIsChecked ? 1.0f : 0.0f;
	SetCursor(EMouseCursor::Hand);
}

void SDsToggle::SetStyleParams(const FDsToggleStyleParams& InParams)
{
	Params = InParams;
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SDsToggle::SetIsChecked(bool bInIsChecked, bool bAnimate)
{
	if (bIsChecked != bInIsChecked)
	{
		bIsChecked = bInIsChecked;
		if (bAnimate)
		{
			AnimateTo(bIsChecked ? 1.0f : 0.0f);
		}
		else
		{
			CurrentT = TargetT = bIsChecked ? 1.0f : 0.0f;
			Invalidate(EInvalidateWidgetReason::Paint);
		}
	}
}

FVector2D SDsToggle::ComputeDesiredSize(float) const
{
	switch (Mode)
	{
	case EDsToggleMode::Switch: return FVector2D(Params.SwitchSize);
	case EDsToggleMode::Radio: return FVector2D(Params.RadioSize);
	default: return FVector2D(Params.CheckBoxSize);
	}
}

int32 SDsToggle::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect DrawEffects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	// Hover and focus are different states with different audiences: hover
	// brightens the border for a pointer, focus draws a ring for a controller.
	const bool bHighlightBorder = bEnabled && IsHovered();
	const bool bFocused = bEnabled && HasAnyUserFocus().IsSet();
	const float T = CurrentT;

	if (Mode == EDsToggleMode::Switch)
	{
		const FVector2f TrackSize = Params.SwitchSize;
		const FGeometry TrackGeo = AllottedGeometry.MakeChild(
			FVector2f(TrackSize), FSlateLayoutTransform(FVector2f(
				(AllottedGeometry.GetLocalSize().X - TrackSize.X) * 0.5f,
				(AllottedGeometry.GetLocalSize().Y - TrackSize.Y) * 0.5f)));

		// Off-state track (or its hover/disabled variant) is always the base layer...
		const FSlateBrush& OffBrush = !bEnabled ? Params.TrackDisabled
			: bHighlightBorder ? Params.TrackOffHover : Params.TrackOff;
		DrawBrush(OutDrawElements, LayerId, TrackGeo, OffBrush, InWidgetStyle, DrawEffects);

		// ...and the on-state track cross-fades in over it as the knob travels.
		if (bEnabled && T > KINDA_SMALL_NUMBER)
		{
			DrawBrush(OutDrawElements, LayerId + 1, TrackGeo, Params.TrackOn, InWidgetStyle, DrawEffects, T);
		}

		// Knob: 3px inset both ends, 20px travel.
		const float Inset = (TrackSize.Y - Params.KnobSize) * 0.5f;
		const float KnobX = FMath::Lerp(Inset, TrackSize.X - Params.KnobSize - Inset, T);
		const FGeometry KnobGeo = TrackGeo.MakeChild(
			FVector2f(Params.KnobSize, Params.KnobSize),
			FSlateLayoutTransform(FVector2f(KnobX, Inset)));
		DrawBrush(OutDrawElements, LayerId + 2, KnobGeo,
			bEnabled ? Params.Knob : Params.KnobDisabled, InWidgetStyle, DrawEffects);

		if (bFocused)
		{
			DsFocusRing::Paint(OutDrawElements, LayerId + 3, TrackGeo, InWidgetStyle, DrawEffects,
				Params.Focus.Color, Params.Focus.Width, Params.Focus.Offset, Params.SwitchRadius);
			return LayerId + 3;
		}
		return LayerId + 2;
	}

	if (Mode == EDsToggleMode::Radio)
	{
		const FVector2f RingSize = Params.RadioSize;
		const FGeometry RingGeo = AllottedGeometry.MakeChild(
			FVector2f(RingSize), FSlateLayoutTransform(FVector2f(
				(AllottedGeometry.GetLocalSize().X - RingSize.X) * 0.5f,
				(AllottedGeometry.GetLocalSize().Y - RingSize.Y) * 0.5f)));

		const FSlateBrush& RingBrush = !bEnabled ? Params.RingDisabled
			: T > 0.5f ? Params.RingOn
			: bHighlightBorder ? Params.RingOffHover : Params.RingOff;
		DrawBrush(OutDrawElements, LayerId, RingGeo, RingBrush, InWidgetStyle, DrawEffects);

		if (T > KINDA_SMALL_NUMBER)
		{
			// 8px dot centered in the 20px ring, scaling in with the animation.
			const float DotSize = Params.RadioDotSize * T;
			const float DotInset = (RingSize.X - DotSize) * 0.5f;
			const FGeometry DotGeo = RingGeo.MakeChild(
				FVector2f(DotSize, DotSize),
				FSlateLayoutTransform(FVector2f(DotInset, DotInset)));
			DrawBrush(OutDrawElements, LayerId + 1, DotGeo,
				bEnabled ? Params.RadioDot : Params.RadioDotDisabled, InWidgetStyle, DrawEffects, T);
		}

		if (bFocused)
		{
			DsFocusRing::Paint(OutDrawElements, LayerId + 2, RingGeo, InWidgetStyle, DrawEffects,
				Params.Focus.Color, Params.Focus.Width, Params.Focus.Offset, RingSize.Y * 0.5f);
			return LayerId + 2;
		}
		return LayerId + 1;
	}

	// CheckBox
	const FVector2f BoxSize = Params.CheckBoxSize;
	const FGeometry BoxGeo = AllottedGeometry.MakeChild(
		FVector2f(BoxSize), FSlateLayoutTransform(FVector2f(
			(AllottedGeometry.GetLocalSize().X - BoxSize.X) * 0.5f,
			(AllottedGeometry.GetLocalSize().Y - BoxSize.Y) * 0.5f)));

	const FSlateBrush& OffBrush = !bEnabled ? Params.BoxDisabled
		: bHighlightBorder ? Params.BoxOffHover : Params.BoxOff;
	DrawBrush(OutDrawElements, LayerId, BoxGeo, OffBrush, InWidgetStyle, DrawEffects);

	if (bEnabled && T > KINDA_SMALL_NUMBER)
	{
		DrawBrush(OutDrawElements, LayerId + 1, BoxGeo, Params.BoxOn, InWidgetStyle, DrawEffects, T);
	}

	if (T > KINDA_SMALL_NUMBER)
	{
		const float TickInset = (BoxSize.X - Params.TickSize) * 0.5f;
		const FGeometry TickGeo = BoxGeo.MakeChild(
			FVector2f(Params.TickSize, Params.TickSize),
			FSlateLayoutTransform(FVector2f(TickInset, TickInset)));
		DrawBrush(OutDrawElements, LayerId + 2, TickGeo,
			bEnabled ? Params.Tick : Params.TickDisabled, InWidgetStyle, DrawEffects, T);
	}

	if (bFocused)
	{
		DsFocusRing::Paint(OutDrawElements, LayerId + 3, BoxGeo, InWidgetStyle, DrawEffects,
			Params.Focus.Color, Params.Focus.Width, Params.Focus.Offset, Params.CheckBoxRadius);
		return LayerId + 3;
	}
	return LayerId + 2;
}

FReply SDsToggle::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (IsEnabled() && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	return FReply::Unhandled();
}

FReply SDsToggle::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && HasMouseCapture())
	{
		if (IsEnabled() && MyGeometry.IsUnderLocation(MouseEvent.GetScreenSpacePosition()))
		{
			Toggle();
		}
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply SDsToggle::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const bool bAccept =
		InKeyEvent.GetKey() == EKeys::SpaceBar ||
		InKeyEvent.GetKey() == EKeys::Enter ||
		(FSlateApplication::IsInitialized() &&
			FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept);

	if (IsEnabled() && bAccept)
	{
		Toggle();
		return FReply::Handled();
	}
	return SLeafWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

void SDsToggle::Toggle()
{
	// Radios only switch on; a group turns the others off through their widgets.
	if (Mode == EDsToggleMode::Radio && bIsChecked)
	{
		return;
	}
	bIsChecked = !bIsChecked;
	AnimateTo(bIsChecked ? 1.0f : 0.0f);
	OnToggled.ExecuteIfBound(bIsChecked);
}

void SDsToggle::AnimateTo(float InTarget)
{
	TargetT = InTarget;
	if (!AnimTimer.IsValid())
	{
		AnimTimer = RegisterActiveTimer(0.0f,
			FWidgetActiveTimerDelegate::CreateSP(this, &SDsToggle::TickAnim));
	}
}

EActiveTimerReturnType SDsToggle::TickAnim(double, float InDeltaTime)
{
	// Reduced motion sets MotionFast to zero; snap rather than run a
	// zero-length interpolation forever.
	if (Params.MotionFast <= 0.0f)
	{
		CurrentT = TargetT;
		Invalidate(EInvalidateWidgetReason::Paint);
		AnimTimer.Reset();
		return EActiveTimerReturnType::Stop;
	}

	const float Duration = FMath::Max(Params.MotionFast, KINDA_SMALL_NUMBER);
	CurrentT = FMath::FInterpConstantTo(CurrentT, TargetT, InDeltaTime, 1.0f / Duration);
	Invalidate(EInvalidateWidgetReason::Paint);

	if (FMath::IsNearlyEqual(CurrentT, TargetT, 0.001f))
	{
		CurrentT = TargetT;
		AnimTimer.Reset();
		return EActiveTimerReturnType::Stop;
	}
	return EActiveTimerReturnType::Continue;
}
