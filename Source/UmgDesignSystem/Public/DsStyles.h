// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "DsTypes.h"

class UDsTheme;

/** Everything SDsToggle needs to paint a switch or a checkbox from the theme. */
struct UMGDESIGNSYSTEM_API FDsToggleStyleParams
{
	// Switch mode
	FSlateBrush TrackOff;
	FSlateBrush TrackOffHover;
	FSlateBrush TrackOn;
	FSlateBrush TrackDisabled;
	FSlateBrush Knob;
	FSlateBrush KnobDisabled;

	// Checkbox mode
	FSlateBrush BoxOff;
	FSlateBrush BoxOffHover;
	FSlateBrush BoxOn;
	FSlateBrush BoxDisabled;
	FSlateBrush Tick;
	FSlateBrush TickDisabled;

	// Radio mode
	FSlateBrush RingOff;
	FSlateBrush RingOffHover;
	FSlateBrush RingOn;
	FSlateBrush RingDisabled;
	FSlateBrush RadioDot;
	FSlateBrush RadioDotDisabled;

	FVector2f SwitchSize = FVector2f(44.0f, 24.0f);
	float KnobSize = 18.0f;
	FVector2f CheckBoxSize = FVector2f(20.0f, 20.0f);
	float TickSize = 12.0f;
	FVector2f RadioSize = FVector2f(20.0f, 20.0f);
	float RadioDotSize = 8.0f;
	float MotionFast = 0.12f;
};

/** Everything SDsRangeSlider needs to paint a dual-thumb slider. */
struct UMGDESIGNSYSTEM_API FDsRangeSliderStyleParams
{
	FSlateBrush Track;
	FSlateBrush TrackDisabled;
	FSlateBrush Fill;
	FSlateBrush FillDisabled;
	FSlateBrush Thumb;
	FSlateBrush ThumbDisabled;

	float TrackThickness = 6.0f;
	float ThumbSize = 18.0f;
};

/** Everything UDsTabs needs to dress a segmented tab strip or a side nav. */
struct UMGDESIGNSYSTEM_API FDsTabsStyleParams
{
	// Horizontal strip.

	/** The strip: elevated surface, hairline border, radius-md, 4px padding. */
	FSlateBrush ContainerBrush;
	/** Active tab: accent fill, on-accent ink. */
	FButtonStyle ActiveTab;
	/** Inactive tab: transparent, secondary ink that lifts on hover. */
	FButtonStyle InactiveTab;
	/** Tab label: 12px bold. */
	FSlateFontInfo Font;

	float TabHeight = 32.0f;
	FMargin ContainerPadding = FMargin(4.0f);
	FMargin TabPadding = FMargin(12.0f, 0.0f);

	// Vertical strip (side nav).

	/** The nav panel: surface fill, hairline border, radius-lg, 8px padding. */
	FSlateBrush NavContainerBrush;
	/** Active item: soft accent wash, accent ink. */
	FButtonStyle ActiveNavItem;
	/** Inactive item: transparent, secondary ink, elevated wash on hover. */
	FButtonStyle InactiveNavItem;
	/** Item label: body-1; the active item's label goes bold. */
	FSlateFontInfo NavFont;
	FSlateFontInfo NavFontActive;

	float NavItemHeight = 40.0f;
	FMargin NavContainerPadding = FMargin(8.0f);
	FMargin NavItemPadding = FMargin(12.0f, 0.0f);
	float NavIconSize = 18.0f;
	float NavIconGap = 12.0f;
	float NavItemGap = 4.0f;
};

/**
 * Translates theme tokens into concrete Slate styles - the design system's
 * stylesheet layer, expressed as C++ builders. Ds widgets consume these;
 * they are public so custom widgets (or restyled stock widgets) can share the
 * exact same look.
 */
struct UMGDESIGNSYSTEM_API FDsStyles
{
	/** Rounded-rectangle brush: the workhorse behind every Ds surface. */
	static FSlateBrush MakeRoundedBrush(const FLinearColor& Fill, float Radius,
		const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.0f,
		const FVector2f& ImageSize = FVector2f::ZeroVector);

	/** Circle brush (radius = half of Size). */
	static FSlateBrush MakeCircleBrush(const FLinearColor& Fill, float Size);

	// ---------- Buttons ----------

	static FButtonStyle MakeButtonStyle(const UDsTheme& Theme, EDsButtonVariant Variant,
		bool bIconOnly = false);
	static float GetButtonHeight(EDsControlSize Size);           // 28 / 36 / 44
	static FMargin GetButtonContentPadding(const UDsTheme& Theme, EDsControlSize Size, bool bIconOnly);
	static FSlateFontInfo GetButtonFont(const UDsTheme& Theme, EDsControlSize Size);

	// ---------- Text ----------

	static FTextBlockStyle MakeTextStyle(const UDsTheme& Theme, EDsTextRole Role, EDsTextTone Tone);
	static FLinearColor GetTextToneColor(const UDsTheme& Theme, EDsTextRole Role, EDsTextTone Tone);

	// ---------- Icons ----------

	static FLinearColor GetIconToneColor(const UDsTheme& Theme, EDsIconTone Tone);
	static float GetIconSize(EDsIconSize Size);                  // 12/16/20/24/32/48

	// ---------- Inputs ----------

	static FEditableTextBoxStyle MakeTextBoxStyle(const UDsTheme& Theme);
	static float GetTextBoxHeight() { return 40.0f; }

	/** Multiline well: the text-box look with uniform padding and a taller floor. */
	static FEditableTextBoxStyle MakeTextAreaStyle(const UDsTheme& Theme);
	static float GetTextAreaMinHeight() { return 96.0f; }

	/** Closed state wears the input well; the open menu is an elevated card. */
	static FComboBoxStyle MakeComboBoxStyle(const UDsTheme& Theme);
	/** Menu rows: transparent, surface-hover on hover, soft accent wash when selected. */
	static FTableRowStyle MakeComboItemStyle(const UDsTheme& Theme);

	// ---------- Controls ----------

	static FDsToggleStyleParams MakeToggleParams(const UDsTheme& Theme);
	static FSliderStyle MakeSliderStyle(const UDsTheme& Theme);
	static FDsRangeSliderStyleParams MakeRangeSliderParams(const UDsTheme& Theme);
	static FDsTabsStyleParams MakeTabsParams(const UDsTheme& Theme);

	/** 8px pill thumb in border-strong, no track, no buttons. */
	static FScrollBarStyle MakeScrollBarStyle(const UDsTheme& Theme);
	static FProgressBarStyle MakeProgressBarStyle(const UDsTheme& Theme, EDsAccent Accent,
		float BarHeight = 8.0f, bool bVertical = false);

	// ---------- Surfaces ----------

	static FSlateBrush MakeCardBrush(const UDsTheme& Theme, bool bElevated);
	static void GetBadgeColors(const UDsTheme& Theme, EDsBadgeVariant Variant, bool bSolid,
		FLinearColor& OutFill, FLinearColor& OutText, FLinearColor& OutOutline);
};
