// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsStyles.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "DsIconLibrary.h"
#include "DsTheme.h"

FSlateBrush FDsStyles::MakeRoundedBrush(const FLinearColor& Fill, float Radius,
	const FLinearColor& Outline, float OutlineWidth, const FVector2f& ImageSize)
{
	return FSlateRoundedBoxBrush(Fill, Radius, Outline, OutlineWidth, ImageSize);
}

FSlateBrush FDsStyles::MakeCircleBrush(const FLinearColor& Fill, float Size)
{
	return FSlateRoundedBoxBrush(Fill, Size * 0.5f, FVector2f(Size, Size));
}

// ---------------------------------------------------------------------------
// Buttons - 5 variants, 1px border on every variant so widths stay
// identical, radius-md corners, per-state fills.
// ---------------------------------------------------------------------------

FButtonStyle FDsStyles::MakeButtonStyle(const UDsTheme& T, EDsButtonVariant Variant, bool bIconOnly)
{
	const float R = T.RadiusMD;
	const float BW = T.BorderThin;
	const FLinearColor NoColor = FLinearColor::Transparent;

	FButtonStyle Style;
	Style.SetNormalPadding(FMargin(0.0f));
	Style.SetPressedPadding(FMargin(0.0f));

	// Disabled reads the same for every filled variant: surface-elev + gray text.
	Style.SetDisabled(MakeRoundedBrush(T.SurfaceElevated, R, NoColor, BW));
	Style.SetDisabledForeground(T.TextDisabled);

	if (bIconOnly && Variant == EDsButtonVariant::Danger)
	{
		// ds-btn--icon-danger: soft red fill, red border, red glyph.
		Style.SetNormal(MakeRoundedBrush(T.Danger.Soft, R, T.Danger.Base, BW));
		Style.SetHovered(MakeRoundedBrush(T.Danger.Soft, R, T.Danger.Hover, BW));
		Style.SetPressed(MakeRoundedBrush(T.Danger.Soft, R, T.Danger.Press, BW));
		Style.SetNormalForeground(T.Danger.Base);
		Style.SetHoveredForeground(T.Danger.Hover);
		Style.SetPressedForeground(T.Danger.Press);
		return Style;
	}

	if (bIconOnly)
	{
		// ds-btn--icon: neutral square chrome regardless of variant.
		Style.SetNormal(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderColor, BW));
		Style.SetHovered(MakeRoundedBrush(T.SurfaceHover, R, T.BorderStrong, BW));
		Style.SetPressed(MakeRoundedBrush(T.SurfaceHover, R, T.BorderStrong, BW));
		Style.SetNormalForeground(T.TextPrimary);
		Style.SetHoveredForeground(T.TextPrimary);
		Style.SetPressedForeground(T.TextPrimary);
		return Style;
	}

	switch (Variant)
	{
	case EDsButtonVariant::Ghost:
		Style.SetNormal(MakeRoundedBrush(NoColor, R, T.BorderColor, BW));
		Style.SetHovered(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderStrong, BW));
		Style.SetPressed(MakeRoundedBrush(T.Surface, R, T.BorderStrong, BW));
		Style.SetDisabled(MakeRoundedBrush(NoColor, R, T.BorderColor, BW));
		Style.SetNormalForeground(T.TextPrimary);
		Style.SetHoveredForeground(T.TextPrimary);
		Style.SetPressedForeground(T.TextPrimary);
		break;

	case EDsButtonVariant::Primary:
	case EDsButtonVariant::Secondary:
	case EDsButtonVariant::Tertiary:
	case EDsButtonVariant::Danger:
	default:
	{
		const FDsAccentRamp& Ramp =
			Variant == EDsButtonVariant::Primary ? T.Primary :
			Variant == EDsButtonVariant::Secondary ? T.Secondary :
			Variant == EDsButtonVariant::Tertiary ? T.Tertiary : T.Danger;

		// Primary green is light enough to carry dark ink; the saturated
		// blue/purple/red fills keep text-primary.
		const FLinearColor Ink =
			Variant == EDsButtonVariant::Primary ? T.TextOnAccent : T.TextPrimary;

		Style.SetNormal(MakeRoundedBrush(Ramp.Base, R, NoColor, BW));
		Style.SetHovered(MakeRoundedBrush(Ramp.Hover, R, NoColor, BW));
		Style.SetPressed(MakeRoundedBrush(Ramp.Press, R, NoColor, BW));
		Style.SetNormalForeground(Ink);
		Style.SetHoveredForeground(Ink);
		Style.SetPressedForeground(Ink);
		break;
	}
	}

	return Style;
}

float FDsStyles::GetButtonHeight(EDsControlSize Size)
{
	switch (Size)
	{
	case EDsControlSize::Small: return 28.0f;
	case EDsControlSize::Large: return 44.0f;
	case EDsControlSize::Medium:
	default: return 36.0f;
	}
}

FMargin FDsStyles::GetButtonContentPadding(const UDsTheme& T, EDsControlSize Size, bool bIconOnly)
{
	if (bIconOnly)
	{
		return FMargin(0.0f);
	}
	switch (Size)
	{
	case EDsControlSize::Small: return FMargin(T.Space3, 0.0f);
	case EDsControlSize::Large: return FMargin(T.Space5, 0.0f);
	case EDsControlSize::Medium:
	default: return FMargin(T.Space4, 0.0f);
	}
}

FSlateFontInfo FDsStyles::GetButtonFont(const UDsTheme& T, EDsControlSize Size)
{
	// ds-btn: body-1 bold; --sm: body-2; --lg: h3 size.
	const float FontSize =
		Size == EDsControlSize::Small ? T.Body2.Size :
		Size == EDsControlSize::Large ? T.H3.Size : T.Body1.Size;
	return T.MakeFontInfo(FontSize, EDsFontWeight::Bold);
}

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------

FLinearColor FDsStyles::GetTextToneColor(const UDsTheme& T, EDsTextRole Role, EDsTextTone Tone)
{
	switch (Tone)
	{
	case EDsTextTone::Primary: return T.TextPrimary;
	case EDsTextTone::Secondary: return T.TextSecondary;
	case EDsTextTone::Disabled: return T.TextDisabled;
	case EDsTextTone::OnAccent: return T.TextOnAccent;
	case EDsTextTone::Success: return T.Primary.Base;
	case EDsTextTone::Warning: return T.Warning.Base;
	case EDsTextTone::Danger: return T.Danger.Base;
	case EDsTextTone::Info: return T.Secondary.Base;
	case EDsTextTone::Default:
	default:
		// The role's natural color: supporting text is secondary, the rest primary.
		return (Role == EDsTextRole::Body2 || Role == EDsTextRole::Caption)
			? T.TextSecondary : T.TextPrimary;
	}
}

FTextBlockStyle FDsStyles::MakeTextStyle(const UDsTheme& T, EDsTextRole Role, EDsTextTone Tone)
{
	FTextBlockStyle Style = FTextBlockStyle::GetDefault();
	Style.SetFont(T.MakeFontInfo(Role));
	Style.SetColorAndOpacity(GetTextToneColor(T, Role, Tone));
	return Style;
}

// ---------------------------------------------------------------------------
// Icons
// ---------------------------------------------------------------------------

FLinearColor FDsStyles::GetIconToneColor(const UDsTheme& T, EDsIconTone Tone)
{
	switch (Tone)
	{
	case EDsIconTone::Primary: return T.TextPrimary;
	case EDsIconTone::Disabled: return T.TextDisabled;
	case EDsIconTone::Accent: return T.Primary.Base;
	case EDsIconTone::Warning: return T.Warning.Base;
	case EDsIconTone::Danger: return T.Danger.Base;
	case EDsIconTone::Info: return T.Secondary.Base;
	case EDsIconTone::OnAccent: return T.TextOnAccent;
	case EDsIconTone::RarityCommon: return T.RarityCommon;
	case EDsIconTone::RarityRare: return T.RarityRare;
	case EDsIconTone::RarityEpic: return T.RarityEpic;
	case EDsIconTone::RarityLegendary: return T.RarityLegendary;
	case EDsIconTone::Default:
	default: return T.TextSecondary; // .ds-icon's passive tint
	}
}

float FDsStyles::GetIconSize(EDsIconSize Size)
{
	switch (Size)
	{
	case EDsIconSize::XS: return 12.0f;
	case EDsIconSize::SM: return 16.0f;
	case EDsIconSize::LG: return 24.0f;
	case EDsIconSize::XL: return 32.0f;
	case EDsIconSize::XXL: return 48.0f;
	case EDsIconSize::MD:
	default: return 20.0f;
	}
}

// ---------------------------------------------------------------------------
// Inputs - recessed wells (deepest background tier) that lift back up to
// surface on focus.
// ---------------------------------------------------------------------------

FEditableTextBoxStyle FDsStyles::MakeTextBoxStyle(const UDsTheme& T)
{
	const float R = T.RadiusMD;
	const float BW = T.BorderThin;

	FEditableTextBoxStyle Style = FEditableTextBoxStyle::GetDefault();
	Style.SetBackgroundImageNormal(MakeRoundedBrush(T.Background, R, T.BorderColor, BW));
	Style.SetBackgroundImageHovered(MakeRoundedBrush(T.Background, R, T.BorderStrong, BW));
	Style.SetBackgroundImageFocused(MakeRoundedBrush(T.Surface, R, T.Primary.Base, BW));
	Style.SetBackgroundImageReadOnly(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderColor, BW));

	FTextBlockStyle TextStyle = FTextBlockStyle::GetDefault();
	TextStyle.SetFont(T.MakeFontInfo(EDsTextRole::Body1));
	TextStyle.SetColorAndOpacity(FSlateColor::UseForeground());
	Style.SetTextStyle(TextStyle);

	Style.SetForegroundColor(T.TextPrimary);
	Style.SetFocusedForegroundColor(T.TextPrimary);
	Style.SetReadOnlyForegroundColor(T.TextDisabled);
	Style.SetBackgroundColor(FLinearColor::White);

	// Vertical padding centers body-1 text inside the 40px input well.
	Style.SetPadding(FMargin(T.Space3, 11.0f));

	return Style;
}

FEditableTextBoxStyle FDsStyles::MakeTextAreaStyle(const UDsTheme& T)
{
	// The input well with uniform space-3 padding; text flows from the top.
	FEditableTextBoxStyle Style = MakeTextBoxStyle(T);
	Style.SetPadding(FMargin(T.Space3));
	return Style;
}

FComboBoxStyle FDsStyles::MakeComboBoxStyle(const UDsTheme& T)
{
	const float R = T.RadiusMD;
	const float BW = T.BorderThin;

	// The closed field is the input well; pressing lifts it like input focus.
	FButtonStyle Field;
	Field.SetNormal(MakeRoundedBrush(T.Background, R, T.BorderColor, BW));
	Field.SetHovered(MakeRoundedBrush(T.Background, R, T.BorderStrong, BW));
	Field.SetPressed(MakeRoundedBrush(T.Surface, R, T.Primary.Base, BW));
	Field.SetDisabled(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderColor, BW));
	Field.SetNormalForeground(T.TextPrimary);
	Field.SetHoveredForeground(T.TextPrimary);
	Field.SetPressedForeground(T.TextPrimary);
	Field.SetDisabledForeground(T.TextDisabled);
	Field.SetNormalPadding(FMargin(0.0f));
	Field.SetPressedPadding(FMargin(0.0f));

	FComboButtonStyle ComboButton;
	ComboButton.SetButtonStyle(Field);
	// 16px chevron in text-secondary, tucked toward the right corner.
	ComboButton.SetDownArrowImage(UDsIconLibrary::MakeIconBrush(TEXT("chevron_down"), 16.0f, T.TextSecondary));
	ComboButton.SetDownArrowPadding(FMargin(T.Space2, 0.0f, 10.0f, 0.0f));
	ComboButton.SetDownArrowAlignment(VAlign_Center);
	ComboButton.SetShadowOffset(FVector2f::ZeroVector);
	// The open menu is an elevated card: surface-elev, hairline, radius-md.
	ComboButton.SetMenuBorderBrush(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderColor, BW));
	ComboButton.SetMenuBorderPadding(FMargin(T.Space1));

	FComboBoxStyle Style;
	Style.SetComboButtonStyle(ComboButton);
	Style.SetContentPadding(FMargin(T.Space3, 0.0f, 0.0f, 0.0f));
	Style.SetMenuRowPadding(FMargin(T.Space3, 6.0f));
	return Style;
}

FTableRowStyle FDsStyles::MakeComboItemStyle(const UDsTheme& T)
{
	const FSlateBrush None = MakeRoundedBrush(FLinearColor::Transparent, T.RadiusSM);
	const FSlateBrush Hover = MakeRoundedBrush(T.SurfaceHover, T.RadiusSM);
	const FSlateBrush Selected = MakeRoundedBrush(T.Primary.Soft, T.RadiusSM);

	FTableRowStyle Row;
	Row.SetEvenRowBackgroundBrush(None);
	Row.SetOddRowBackgroundBrush(None);
	Row.SetEvenRowBackgroundHoveredBrush(Hover);
	Row.SetOddRowBackgroundHoveredBrush(Hover);
	Row.SetActiveBrush(Selected);
	Row.SetActiveHoveredBrush(Selected);
	Row.SetInactiveBrush(Selected);
	Row.SetInactiveHoveredBrush(Selected);
	Row.SetSelectorFocusedBrush(Hover);
	Row.SetTextColor(T.TextPrimary);
	Row.SetSelectedTextColor(T.TextPrimary);
	return Row;
}

// ---------------------------------------------------------------------------
// Controls
// ---------------------------------------------------------------------------

FDsToggleStyleParams FDsStyles::MakeToggleParams(const UDsTheme& T)
{
	FDsToggleStyleParams P;
	P.MotionFast = T.MotionFast;

	// Switch: 44x24 pill track, 18px knob.
	const float TrackR = P.SwitchSize.Y * 0.5f;
	P.TrackOff = MakeRoundedBrush(T.SurfaceElevated, TrackR, T.BorderColor, T.BorderThin);
	P.TrackOffHover = MakeRoundedBrush(T.SurfaceElevated, TrackR, T.BorderStrong, T.BorderThin);
	P.TrackOn = MakeRoundedBrush(T.Primary.Base, TrackR, T.Primary.Base, T.BorderThin);
	P.TrackDisabled = MakeRoundedBrush(T.SurfaceElevated, TrackR, T.BorderColor, T.BorderThin);
	// Knob: literal white in both themes, plus a faint dark ring - without
	// it the knob vanishes on the light theme's near-white off-track.
	const FLinearColor KnobRing(0.0f, 0.0f, 0.0f, 0.15f);
	P.Knob = MakeRoundedBrush(FLinearColor::White, P.KnobSize * 0.5f, KnobRing, 1.0f);
	P.KnobDisabled = MakeRoundedBrush(T.TextDisabled, P.KnobSize * 0.5f, KnobRing, 1.0f);

	// Checkbox: 20x20, radius-xs, 2px border.
	P.BoxOff = MakeRoundedBrush(T.SurfaceElevated, T.RadiusXS, T.BorderColor, T.BorderRegular);
	P.BoxOffHover = MakeRoundedBrush(T.SurfaceElevated, T.RadiusXS, T.BorderStrong, T.BorderRegular);
	P.BoxOn = MakeRoundedBrush(T.Primary.Base, T.RadiusXS, T.Primary.Base, T.BorderRegular);
	P.BoxDisabled = MakeRoundedBrush(T.SurfaceElevated, T.RadiusXS, T.BorderColor, T.BorderRegular);
	P.Tick = UDsIconLibrary::MakeIconBrush(TEXT("check"), P.TickSize, T.TextOnAccent);
	P.TickDisabled = UDsIconLibrary::MakeIconBrush(TEXT("check"), P.TickSize, T.TextDisabled);

	// Radio: 20px ring, 2px border, 8px dot.
	const float RingR = P.RadioSize.Y * 0.5f;
	P.RingOff = MakeRoundedBrush(T.SurfaceElevated, RingR, T.BorderColor, T.BorderRegular);
	P.RingOffHover = MakeRoundedBrush(T.SurfaceElevated, RingR, T.BorderStrong, T.BorderRegular);
	P.RingOn = MakeRoundedBrush(T.SurfaceElevated, RingR, T.Primary.Base, T.BorderRegular);
	P.RingDisabled = MakeRoundedBrush(T.SurfaceElevated, RingR, T.BorderColor, T.BorderRegular);
	P.RadioDot = MakeCircleBrush(T.Primary.Base, P.RadioDotSize);
	P.RadioDotDisabled = MakeCircleBrush(T.TextDisabled, P.RadioDotSize);

	return P;
}

FSliderStyle FDsStyles::MakeSliderStyle(const UDsTheme& T)
{
	// Track 6px pill, 18px circular thumb in text-primary so it inverts
	// cleanly between themes.
	FSlateBrush Bar = MakeRoundedBrush(T.SurfaceElevated, 3.0f);
	FSlateBrush BarDisabled = MakeRoundedBrush(T.SurfaceElevated.CopyWithNewOpacity(0.5f), 3.0f);
	FSlateBrush Thumb = MakeCircleBrush(T.TextPrimary, 18.0f);
	FSlateBrush ThumbDisabled = MakeCircleBrush(T.TextDisabled, 18.0f);

	FSliderStyle Style;
	Style.SetNormalBarImage(Bar);
	Style.SetHoveredBarImage(Bar);
	Style.SetDisabledBarImage(BarDisabled);
	Style.SetNormalThumbImage(Thumb);
	Style.SetHoveredThumbImage(Thumb);
	Style.SetDisabledThumbImage(ThumbDisabled);
	Style.SetBarThickness(6.0f);
	return Style;
}

FDsRangeSliderStyleParams FDsStyles::MakeRangeSliderParams(const UDsTheme& T)
{
	// The single slider's geometry with two thumbs and an accent span between.
	FDsRangeSliderStyleParams P;
	P.Track = MakeRoundedBrush(T.SurfaceElevated, P.TrackThickness * 0.5f);
	P.TrackDisabled = MakeRoundedBrush(T.SurfaceElevated.CopyWithNewOpacity(0.5f), P.TrackThickness * 0.5f);
	P.Fill = MakeRoundedBrush(T.Primary.Base, P.TrackThickness * 0.5f);
	P.FillDisabled = MakeRoundedBrush(T.TextDisabled, P.TrackThickness * 0.5f);
	P.Thumb = MakeCircleBrush(T.TextPrimary, P.ThumbSize);
	P.ThumbDisabled = MakeCircleBrush(T.TextDisabled, P.ThumbSize);
	return P;
}

FDsTabsStyleParams FDsStyles::MakeTabsParams(const UDsTheme& T)
{
	FDsTabsStyleParams P;
	P.ContainerBrush = MakeRoundedBrush(T.SurfaceElevated, T.RadiusMD, T.BorderColor, T.BorderThin);
	// Tab labels hold at 12px regardless of the body ramp.
	P.Font = T.MakeFontInfo(12.0f, EDsFontWeight::Bold);

	const FSlateBrush NoBrush = MakeRoundedBrush(FLinearColor::Transparent, T.RadiusSM);

	// Active: accent fill, on-accent ink.
	P.ActiveTab.SetNormal(MakeRoundedBrush(T.Primary.Base, T.RadiusSM));
	P.ActiveTab.SetHovered(MakeRoundedBrush(T.Primary.Hover, T.RadiusSM));
	P.ActiveTab.SetPressed(MakeRoundedBrush(T.Primary.Press, T.RadiusSM));
	P.ActiveTab.SetDisabled(MakeRoundedBrush(T.SurfaceHover, T.RadiusSM));
	P.ActiveTab.SetNormalForeground(T.TextOnAccent);
	P.ActiveTab.SetHoveredForeground(T.TextOnAccent);
	P.ActiveTab.SetPressedForeground(T.TextOnAccent);
	P.ActiveTab.SetDisabledForeground(T.TextDisabled);
	P.ActiveTab.SetNormalPadding(FMargin(0.0f));
	P.ActiveTab.SetPressedPadding(FMargin(0.0f));

	// Inactive: transparent; hover lifts only the ink, press adds a wash.
	P.InactiveTab.SetNormal(NoBrush);
	P.InactiveTab.SetHovered(NoBrush);
	P.InactiveTab.SetPressed(MakeRoundedBrush(T.SurfaceHover, T.RadiusSM));
	P.InactiveTab.SetDisabled(NoBrush);
	P.InactiveTab.SetNormalForeground(T.TextSecondary);
	P.InactiveTab.SetHoveredForeground(T.TextPrimary);
	P.InactiveTab.SetPressedForeground(T.TextPrimary);
	P.InactiveTab.SetDisabledForeground(T.TextDisabled);
	P.InactiveTab.SetNormalPadding(FMargin(0.0f));
	P.InactiveTab.SetPressedPadding(FMargin(0.0f));

	// Side nav: a quieter statement of the same idea - the active item is a
	// soft accent wash with accent ink instead of a solid accent fill.
	P.NavContainerBrush = MakeRoundedBrush(T.Surface, T.RadiusLG, T.BorderColor, T.BorderThin);
	P.NavFont = T.MakeFontInfo(EDsTextRole::Body1);
	P.NavFontActive = T.MakeFontInfo(T.Body1.Size, EDsFontWeight::Bold);

	const FSlateBrush NavNone = MakeRoundedBrush(FLinearColor::Transparent, T.RadiusMD);
	const FSlateBrush NavSoft = MakeRoundedBrush(T.Primary.Soft, T.RadiusMD);

	P.ActiveNavItem.SetNormal(NavSoft);
	P.ActiveNavItem.SetHovered(NavSoft);
	P.ActiveNavItem.SetPressed(NavSoft);
	P.ActiveNavItem.SetDisabled(NavNone);
	P.ActiveNavItem.SetNormalForeground(T.Primary.Base);
	P.ActiveNavItem.SetHoveredForeground(T.Primary.Base);
	P.ActiveNavItem.SetPressedForeground(T.Primary.Base);
	P.ActiveNavItem.SetDisabledForeground(T.TextDisabled);
	P.ActiveNavItem.SetNormalPadding(FMargin(0.0f));
	P.ActiveNavItem.SetPressedPadding(FMargin(0.0f));

	P.InactiveNavItem.SetNormal(NavNone);
	P.InactiveNavItem.SetHovered(MakeRoundedBrush(T.SurfaceElevated, T.RadiusMD));
	P.InactiveNavItem.SetPressed(MakeRoundedBrush(T.SurfaceHover, T.RadiusMD));
	P.InactiveNavItem.SetDisabled(NavNone);
	P.InactiveNavItem.SetNormalForeground(T.TextSecondary);
	P.InactiveNavItem.SetHoveredForeground(T.TextPrimary);
	P.InactiveNavItem.SetPressedForeground(T.TextPrimary);
	P.InactiveNavItem.SetDisabledForeground(T.TextDisabled);
	P.InactiveNavItem.SetNormalPadding(FMargin(0.0f));
	P.InactiveNavItem.SetPressedPadding(FMargin(0.0f));

	return P;
}

FScrollBarStyle FDsStyles::MakeScrollBarStyle(const UDsTheme& T)
{
	// A quiet 8px pill thumb that brightens under the cursor; the track and
	// the arrow-button slots stay invisible.
	const FSlateBrush NoBrush = MakeRoundedBrush(FLinearColor::Transparent, 0.0f);
	FScrollBarStyle Style;
	Style.SetHorizontalBackgroundImage(NoBrush);
	Style.SetVerticalBackgroundImage(NoBrush);
	Style.SetVerticalTopSlotImage(NoBrush);
	Style.SetVerticalBottomSlotImage(NoBrush);
	Style.SetHorizontalTopSlotImage(NoBrush);
	Style.SetHorizontalBottomSlotImage(NoBrush);
	Style.SetNormalThumbImage(MakeRoundedBrush(T.BorderStrong, 4.0f));
	Style.SetHoveredThumbImage(MakeRoundedBrush(T.TextSecondary, 4.0f));
	Style.SetDraggedThumbImage(MakeRoundedBrush(T.TextSecondary, 4.0f));
	Style.SetThickness(8.0f);
	return Style;
}

FProgressBarStyle FDsStyles::MakeProgressBarStyle(const UDsTheme& T, EDsAccent Accent, float BarHeight,
	bool bVertical)
{
	// Pill track and fill; 8px is ds-progress, taller bars are ds-meter.
	// BarHeight is the bar's thickness; vertical bars swap the axes.
	const float R = BarHeight * 0.5f;
	const FVector2f Size = bVertical ? FVector2f(BarHeight, 32.0f) : FVector2f(32.0f, BarHeight);
	FProgressBarStyle Style;
	Style.SetBackgroundImage(MakeRoundedBrush(T.SurfaceElevated, R,
		T.BorderColor, T.BorderThin, Size));
	Style.SetFillImage(MakeRoundedBrush(T.GetAccent(Accent).Base, R,
		FLinearColor::Transparent, 0.0f, Size));
	Style.SetMarqueeImage(Style.FillImage);
	Style.SetEnableFillAnimation(false);
	return Style;
}

// ---------------------------------------------------------------------------
// Surfaces
// ---------------------------------------------------------------------------

FSlateBrush FDsStyles::MakeCardBrush(const UDsTheme& T, bool bElevated)
{
	return MakeRoundedBrush(bElevated ? T.SurfaceElevated : T.Surface,
		T.RadiusLG, T.BorderColor, T.BorderThin);
}

void FDsStyles::GetBadgeColors(const UDsTheme& T, EDsBadgeVariant Variant, bool bSolid,
	FLinearColor& OutFill, FLinearColor& OutText, FLinearColor& OutOutline)
{
	const FDsAccentRamp* Ramp = nullptr;
	switch (Variant)
	{
	case EDsBadgeVariant::Success: Ramp = &T.Primary; break;
	case EDsBadgeVariant::Info: Ramp = &T.Secondary; break;
	case EDsBadgeVariant::Special: Ramp = &T.Tertiary; break;
	case EDsBadgeVariant::Warning: Ramp = &T.Warning; break;
	case EDsBadgeVariant::Danger: Ramp = &T.Danger; break;
	default: break;
	}

	if (!Ramp) // Neutral
	{
		OutFill = bSolid ? T.SurfaceHover : T.SurfaceElevated;
		OutText = bSolid ? T.TextPrimary : T.TextSecondary;
		OutOutline = T.BorderColor;
		return;
	}

	if (bSolid)
	{
		// Solid accent chip: accent fill, on-accent ink (ds-tag--amphibious).
		OutFill = Ramp->Base;
		OutText = (Variant == EDsBadgeVariant::Success) ? T.TextOnAccent : T.TextPrimary;
		OutOutline = Ramp->Base;
	}
	else
	{
		// Soft badge: 16% accent fill, accent ink (ds-badge--common etc).
		OutFill = Ramp->Soft;
		OutText = Ramp->Base;
		OutOutline = Ramp->Base;
	}
}
