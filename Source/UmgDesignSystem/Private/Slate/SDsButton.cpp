// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsButton.h"

#include "DsSlateDraw.h"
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

void SDsButton::SetPlateSlant(float InDegrees)
{
	if (PlateSlant != InDegrees)
	{
		PlateSlant = InDegrees;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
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
	const FGeometry Plate = DsSlateDraw::Slant(AllottedGeometry, PlateSlant);
	int32 ContentLayer = LayerId;

	if (FMath::IsNearlyZero(PlateSlant))
	{
		ContentLayer = SButton::OnPaint(Args, AllottedGeometry, MyCullingRect,
			OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	}
	else
	{
		// SButton paints its box and its content in one geometry, and only the box
		// leans: the box is painted here, by SButton's own rules, and the content
		// by the compound widget under it.
		const bool bEnabled = ShouldBeEnabled(bParentEnabled);
		const bool bDisabledEffect = !bEnabled && GetShowDisabledEffect();
		const FSlateBrush* Brush = !bEnabled && !bDisabledEffect && PlateStyle
			? &PlateStyle->Disabled : GetBorderImage();

		if (Brush && Brush->DrawAs != ESlateBrushDrawType::NoDrawType)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Plate.ToPaintGeometry(), Brush,
				bDisabledEffect ? ESlateDrawEffect::DisabledEffect : ESlateDrawEffect::None,
				DsSlateDraw::BrushTint(*Brush, InWidgetStyle)
					* GetBorderBackgroundColor().GetColor(InWidgetStyle));
		}

		ContentLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect,
			OutDrawElements, LayerId, InWidgetStyle, bEnabled);
	}

	// Focus, not hover: a controller user needs a marker a mouse user never
	// sees, and the button's own hover brush already covers the mouse case.
	if (!HasAnyUserFocus().IsSet() || !ShouldBeEnabled(bParentEnabled))
	{
		return ContentLayer;
	}

	return DsFocusRing::Paint(OutDrawElements, ContentLayer + 1, Plate, InWidgetStyle,
		ESlateDrawEffect::None, FocusParams.Color, FocusParams.Width, FocusParams.Offset,
		FocusCornerRadius);
}
