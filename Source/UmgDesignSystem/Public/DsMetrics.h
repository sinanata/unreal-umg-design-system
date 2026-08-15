// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsMetrics.generated.h"

/**
 * Component metrics - the third tier of the token system.
 *
 * Colors and spacing are the design language; these are the numbers that make
 * a control a control. They live in the theme (not in FDsStyles) so a project
 * can build a compact desktop tool, a 10-foot console menu, and a touch build
 * from one system without forking the plugin.
 *
 * Every value is in unscaled Slate units. Read them through the theme's
 * accessors (UDsTheme::GetControlHeight, GetIconSize, ...) rather than
 * directly, so density and UI scale apply.
 */
USTRUCT(BlueprintType)
struct UMGDESIGNSYSTEM_API FDsMetrics
{
	GENERATED_BODY()

	// ---------- Controls ----------

	/** Button and control heights per size preset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "1"))
	float ControlHeightSmall = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "1"))
	float ControlHeightMedium = 36.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "1"))
	float ControlHeightLarge = 44.0f;

	/** Glyph size inside a labelled button, and inside a square icon-only button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "1"))
	float ButtonIconSize = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "1"))
	float ButtonIconOnlySize = 20.0f;

	/** Gap between a button's leading icon and its label. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "0"))
	float ButtonIconGap = 6.0f;

	// ---------- Icons ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons", meta = (ClampMin = "1"))
	float IconXS = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons", meta = (ClampMin = "1"))
	float IconSM = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons", meta = (ClampMin = "1"))
	float IconMD = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons", meta = (ClampMin = "1"))
	float IconLG = 24.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons", meta = (ClampMin = "1"))
	float IconXL = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons", meta = (ClampMin = "1"))
	float IconXXL = 48.0f;

	// ---------- Text inputs ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inputs", meta = (ClampMin = "1"))
	float TextBoxHeight = 40.0f;

	/** Floor for the multiline well; it grows from here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inputs", meta = (ClampMin = "1"))
	float TextAreaMinHeight = 96.0f;

	/** Vertical padding that centers body-1 text inside TextBoxHeight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inputs", meta = (ClampMin = "0"))
	float TextBoxVerticalPadding = 11.0f;

	// ---------- Booleans ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Booleans")
	FVector2f SwitchSize = FVector2f(44.0f, 24.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Booleans", meta = (ClampMin = "1"))
	float SwitchKnobSize = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Booleans")
	FVector2f CheckBoxSize = FVector2f(20.0f, 20.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Booleans", meta = (ClampMin = "1"))
	float CheckTickSize = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Booleans")
	FVector2f RadioSize = FVector2f(20.0f, 20.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Booleans", meta = (ClampMin = "1"))
	float RadioDotSize = 8.0f;

	// ---------- Sliders and bars ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sliders", meta = (ClampMin = "1"))
	float SliderTrackThickness = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sliders", meta = (ClampMin = "1"))
	float SliderThumbSize = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sliders", meta = (ClampMin = "1"))
	float ProgressBarHeight = 8.0f;

	/** Width a slider asks for before layout stretches it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sliders", meta = (ClampMin = "1"))
	float SliderMinWidth = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sliders", meta = (ClampMin = "1"))
	float ScrollBarThickness = 8.0f;

	// ---------- Navigation ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation", meta = (ClampMin = "1"))
	float TabHeight = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation", meta = (ClampMin = "1"))
	float NavItemHeight = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation", meta = (ClampMin = "1"))
	float NavIconSize = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation", meta = (ClampMin = "0"))
	float NavIconGap = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation", meta = (ClampMin = "0"))
	float NavItemGap = 4.0f;

	/** Tab-strip label size; deliberately independent of the body ramp. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation", meta = (ClampMin = "1"))
	float TabLabelSize = 12.0f;

	// ---------- Badges and chips ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Badges", meta = (ClampMin = "1"))
	float BadgeHeight = 22.0f;

	/** Draggable chip height. Slightly taller than a badge - it is a hit target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Badges", meta = (ClampMin = "1"))
	float ChipHeight = 24.0f;

	/** Opacity of the ghost that follows the cursor during a drag. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Badges",
		meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float DragGhostOpacity = 0.92f;

	// ---------- Focus ----------

	/**
	 * The focus ring drawn around the keyboard- or gamepad-focused control.
	 * Width 0 disables the ring entirely (not recommended: without it a gamepad
	 * user cannot see where they are).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Focus", meta = (ClampMin = "0"))
	float FocusRingWidth = 2.0f;

	/** Gap between the control's edge and the ring. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Focus", meta = (ClampMin = "0"))
	float FocusRingOffset = 2.0f;

	// ---------- Accessibility ----------

	/**
	 * Minimum hit-target edge for pointer and touch input. When
	 * UDsTheme::bEnforceMinTouchTarget is on, control heights are clamped up to
	 * this value - the cheapest way to make a desktop layout usable on a phone.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility", meta = (ClampMin = "0"))
	float MinTouchTarget = 44.0f;

	// ---------- Overlays ----------

	/** Toast width, and the maximum width a modal grows to. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlays", meta = (ClampMin = "1"))
	float ToastWidth = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlays", meta = (ClampMin = "1"))
	float ModalMaxWidth = 480.0f;

	/** Colored severity stripe down the leading edge of a toast. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlays", meta = (ClampMin = "0"))
	float ToastStripeWidth = 3.0f;
};
