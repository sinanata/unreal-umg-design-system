// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsStyles.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "DsIconLibrary.h"
#include "DsTheme.h"
#include "Widgets/Text/STextBlock.h"

FSlateBrush FDsStyles::MakeRoundedBrush(const FLinearColor& Fill, float Radius,
	const FLinearColor& Outline, float OutlineWidth, const FVector2f& ImageSize)
{
	FSlateRoundedBoxBrush Brush(Fill, Radius, Outline, OutlineWidth, ImageSize);

	// Without this a box that fades out with its panel leaves its border behind,
	// at full strength, until the panel is collapsed.
	Brush.OutlineSettings.bUseBrushTransparency = OutlineFadesWithWidget(Fill, Outline, OutlineWidth);

	return Brush;
}

bool FDsStyles::OutlineFadesWithWidget(const FLinearColor& Fill, const FLinearColor& Outline, float OutlineWidth)
{
	// Both opaque: the fill's final alpha is the widget's opacity and nothing
	// else, and an outline given it is the outline, faded.
	const float Opaque = 1.0f - UE_KINDA_SMALL_NUMBER;

	return OutlineWidth > 0.0f && Outline.A >= Opaque && Fill.A >= Opaque;
}

FSlateBrush FDsStyles::MakeCircleBrush(const FLinearColor& Fill, float Size)
{
	return FSlateRoundedBoxBrush(Fill, Size * 0.5f, FVector2f(Size, Size));
}

float FDsStyles::GetPillRadius(const UDsTheme& T, float Height)
{
	return Height * 0.5f * T.Metrics.PillRoundness;
}

// ---------------------------------------------------------------------------
// Buttons - every variant is a registry entry, so a project can add a sixth
// without editing the enum. A 1px border on every variant keeps widths
// identical whether or not the variant draws one.
// ---------------------------------------------------------------------------

FName FDsStyles::ResolveButtonVariantName(EDsButtonVariant Variant, bool bIconOnly,
	FName CustomVariant)
{
	if (!CustomVariant.IsNone())
	{
		return CustomVariant;
	}
	if (bIconOnly)
	{
		return Variant == EDsButtonVariant::Danger ? FName(TEXT("icon.danger")) : FName(TEXT("icon"));
	}
	return UDsTheme::VariantName(Variant);
}

FButtonStyle FDsStyles::MakeButtonStyle(const UDsTheme& T, FName VariantName)
{
	const FDsButtonVariantTokens& V = T.GetButtonVariant(VariantName);
	const float R = T.RadiusMD;
	const float BW = T.BorderThin;

	FButtonStyle Style;
	Style.SetNormalPadding(FMargin(0.0f));
	Style.SetPressedPadding(FMargin(0.0f));

	Style.SetNormal(MakeRoundedBrush(V.Fill, R, V.Outline, BW));
	Style.SetHovered(MakeRoundedBrush(V.FillHover, R, V.OutlineHover, BW));
	Style.SetPressed(MakeRoundedBrush(V.FillPress, R, V.OutlinePress, BW));
	Style.SetDisabled(MakeRoundedBrush(V.FillDisabled, R, V.Outline, BW));

	// Per-state ink rides the style: FSlateColor::UseForeground() on the label
	// and the glyph means text and icon track press / hover / disabled with no
	// bound attributes and no per-frame work.
	Style.SetNormalForeground(V.Ink);
	Style.SetHoveredForeground(V.InkHover);
	Style.SetPressedForeground(V.InkPress);
	Style.SetDisabledForeground(V.InkDisabled);

	return Style;
}

FButtonStyle FDsStyles::MakeButtonStyle(const UDsTheme& T, EDsButtonVariant Variant, bool bIconOnly)
{
	return MakeButtonStyle(T, ResolveButtonVariantName(Variant, bIconOnly));
}

float FDsStyles::GetButtonHeight(const UDsTheme& T, EDsControlSize Size)
{
	return T.GetControlHeight(Size);
}

FMargin FDsStyles::GetButtonContentPadding(const UDsTheme& T, EDsControlSize Size, bool bIconOnly)
{
	if (bIconOnly)
	{
		return FMargin(0.0f);
	}
	switch (Size)
	{
	case EDsControlSize::Small: return FMargin(T.GetSpace(EDsSpace::S3), 0.0f);
	case EDsControlSize::Large: return FMargin(T.GetSpace(EDsSpace::S5), 0.0f);
	case EDsControlSize::XLarge: return FMargin(T.GetSpace(EDsSpace::S8), 0.0f);
	case EDsControlSize::Medium:
	default: return FMargin(T.GetSpace(EDsSpace::S4), 0.0f);
	}
}

FSlateFontInfo FDsStyles::GetButtonFont(const UDsTheme& T, EDsControlSize Size)
{
	// ds-btn: body-1 size; --sm: body-2; --lg: h3; --xl: h1. How it is set is the theme's Label.
	const float FontSize =
		Size == EDsControlSize::Small ? T.Body2.Size :
		Size == EDsControlSize::Large ? T.H3.Size :
		Size == EDsControlSize::XLarge ? T.H1.Size : T.Body1.Size;
	return T.MakeLabelFont(FontSize);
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
	const FDsTypeRole& Type = T.GetTypeRole(Role);

	FTextBlockStyle Style = FTextBlockStyle::GetDefault();
	Style.SetFont(T.MakeFontInfo(Role));
	Style.SetColorAndOpacity(GetTextToneColor(T, Role, Tone));
	Style.SetTransformPolicy(GetTextCase(Type));
	if (Type.ShadowOffset > 0.0f)
	{
		Style.SetShadowOffset(FVector2D(GetTextShadowOffset(T, Type)));
		Style.SetShadowColorAndOpacity(T.TextShadow);
	}
	return Style;
}

ETextTransformPolicy FDsStyles::GetTextCase(const FDsTypeRole& Type)
{
	return Type.bAllCaps ? ETextTransformPolicy::ToUpper : ETextTransformPolicy::None;
}

FVector2f FDsStyles::GetTextShadowOffset(const UDsTheme& T, const FDsTypeRole& Type)
{
	// A share of the size, so a title and a caption carry the same weight, and
	// a whole number, so the block's edge is as sharp as the letters'.
	return Type.ShadowOffset > 0.0f
		? FVector2f(FMath::Max(FMath::RoundToFloat(Type.Size * T.TextScale * Type.ShadowOffset), T.BorderThin))
		: FVector2f::ZeroVector;
}

void FDsStyles::SetTextRole(STextBlock& Block, const UDsTheme& T, EDsTextRole Role)
{
	const FDsTypeRole& Type = T.GetTypeRole(Role);
	Block.SetFont(T.MakeFontInfo(Role));
	Block.SetTransformPolicy(GetTextCase(Type));
	Block.SetShadowOffset(FVector2D(GetTextShadowOffset(T, Type)));
	Block.SetShadowColorAndOpacity(Type.ShadowOffset > 0.0f ? T.TextShadow : FLinearColor::Transparent);
}

void FDsStyles::SetLabelStyle(STextBlock& Block, const UDsTheme& T, float ControlSize, int32 LetterSpacing)
{
	Block.SetFont(T.MakeLabelFont(ControlSize, LetterSpacing));
	Block.SetTransformPolicy(GetTextCase(T.Label));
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

float FDsStyles::GetIconSize(const UDsTheme& T, EDsIconSize Size)
{
	return T.GetIconSize(Size);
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
	// Focus lifts the well to surface and rings it - the input's own focus
	// affordance, which is why text fields do not need SDsFocusRing.
	Style.SetBackgroundImageFocused(MakeRoundedBrush(T.Surface, R, T.FocusRing,
		FMath::Max(T.Metrics.FocusRingWidth, BW)));
	Style.SetBackgroundImageReadOnly(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderColor, BW));

	FTextBlockStyle TextStyle = FTextBlockStyle::GetDefault();
	TextStyle.SetFont(T.MakeFontInfo(EDsTextRole::Body1));
	TextStyle.SetColorAndOpacity(FSlateColor::UseForeground());
	Style.SetTextStyle(TextStyle);

	Style.SetForegroundColor(T.TextPrimary);
	Style.SetFocusedForegroundColor(T.TextPrimary);
	Style.SetReadOnlyForegroundColor(T.TextDisabled);
	Style.SetBackgroundColor(FLinearColor::White);

	// Vertical padding centers body-1 text inside the input well.
	Style.SetPadding(FMargin(T.GetSpace(EDsSpace::S3), T.ScaleMetric(T.Metrics.TextBoxVerticalPadding)));

	return Style;
}

float FDsStyles::GetTextBoxHeight(const UDsTheme& T)
{
	return T.ScaleMetric(T.Metrics.TextBoxHeight);
}

FEditableTextBoxStyle FDsStyles::MakeTextAreaStyle(const UDsTheme& T)
{
	// The input well with uniform space-3 padding; text flows from the top.
	FEditableTextBoxStyle Style = MakeTextBoxStyle(T);
	Style.SetPadding(FMargin(T.GetSpace(EDsSpace::S3)));
	return Style;
}

float FDsStyles::GetTextAreaMinHeight(const UDsTheme& T)
{
	return T.ScaleMetric(T.Metrics.TextAreaMinHeight);
}

FComboBoxStyle FDsStyles::MakeComboBoxStyle(const UDsTheme& T)
{
	const float R = T.RadiusMD;
	const float BW = T.BorderThin;

	// The closed field is the input well; pressing lifts it like input focus.
	FButtonStyle Field;
	Field.SetNormal(MakeRoundedBrush(T.Background, R, T.BorderColor, BW));
	Field.SetHovered(MakeRoundedBrush(T.Background, R, T.BorderStrong, BW));
	Field.SetPressed(MakeRoundedBrush(T.Surface, R, T.FocusRing, BW));
	Field.SetDisabled(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderColor, BW));
	Field.SetNormalForeground(T.TextPrimary);
	Field.SetHoveredForeground(T.TextPrimary);
	Field.SetPressedForeground(T.TextPrimary);
	Field.SetDisabledForeground(T.TextDisabled);
	Field.SetNormalPadding(FMargin(0.0f));
	Field.SetPressedPadding(FMargin(0.0f));

	FComboButtonStyle ComboButton;
	ComboButton.SetButtonStyle(Field);
	// A small chevron in text-secondary, tucked toward the right corner.
	ComboButton.SetDownArrowImage(UDsIconLibrary::MakeIconBrush(TEXT("chevron_down"),
		T.GetIconSize(EDsIconSize::SM), T.TextSecondary));
	ComboButton.SetDownArrowPadding(FMargin(T.GetSpace(EDsSpace::S2), 0.0f,
		T.GetSpace(EDsSpace::S3) - T.BorderRegular, 0.0f));
	ComboButton.SetDownArrowAlignment(VAlign_Center);
	ComboButton.SetShadowOffset(FVector2f::ZeroVector);
	// The open menu is an elevated card: surface-elev, hairline, radius-md.
	ComboButton.SetMenuBorderBrush(MakeRoundedBrush(T.SurfaceElevated, R, T.BorderColor, BW));
	ComboButton.SetMenuBorderPadding(FMargin(T.GetSpace(EDsSpace::S1)));

	FComboBoxStyle Style;
	Style.SetComboButtonStyle(ComboButton);
	Style.SetContentPadding(FMargin(T.GetSpace(EDsSpace::S3), 0.0f, 0.0f, 0.0f));
	Style.SetMenuRowPadding(FMargin(T.GetSpace(EDsSpace::S3), T.GetSpace(EDsSpace::S1) + T.BorderRegular));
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
	Row.SetSelectorFocusedBrush(MakeRoundedBrush(FLinearColor::Transparent, T.RadiusSM,
		T.FocusRing, T.Metrics.FocusRingWidth));
	Row.SetTextColor(T.TextPrimary);
	Row.SetSelectedTextColor(T.TextPrimary);
	return Row;
}

FTableRowStyle FDsStyles::MakeListRowStyle(const UDsTheme& T)
{
	// List rows are taller and sit inside cards, so they take the card radius
	// and a slightly stronger selected wash than a dropdown row.
	const FSlateBrush None = MakeRoundedBrush(FLinearColor::Transparent, T.RadiusMD);
	const FSlateBrush Hover = MakeRoundedBrush(T.SurfaceHover, T.RadiusMD);
	const FSlateBrush Selected = MakeRoundedBrush(T.Primary.Soft, T.RadiusMD,
		T.Primary.Base, T.BorderThin);

	FTableRowStyle Row;
	Row.SetEvenRowBackgroundBrush(None);
	Row.SetOddRowBackgroundBrush(None);
	Row.SetEvenRowBackgroundHoveredBrush(Hover);
	Row.SetOddRowBackgroundHoveredBrush(Hover);
	Row.SetActiveBrush(Selected);
	Row.SetActiveHoveredBrush(Selected);
	Row.SetInactiveBrush(Selected);
	Row.SetInactiveHoveredBrush(Selected);
	Row.SetSelectorFocusedBrush(MakeRoundedBrush(FLinearColor::Transparent, T.RadiusMD,
		T.FocusRing, T.Metrics.FocusRingWidth));
	Row.SetTextColor(T.TextPrimary);
	Row.SetSelectedTextColor(T.TextPrimary);
	return Row;
}

// ---------------------------------------------------------------------------
// Controls
// ---------------------------------------------------------------------------

FDsFocusRingParams FDsStyles::MakeFocusRingParams(const UDsTheme& T)
{
	FDsFocusRingParams P;
	P.Color = T.FocusRing;
	P.Width = T.Metrics.FocusRingWidth;
	P.Offset = T.ScaleMetric(T.Metrics.FocusRingOffset);
	return P;
}

FDsToggleStyleParams FDsStyles::MakeToggleParams(const UDsTheme& T)
{
	FDsToggleStyleParams P;
	P.MotionFast = T.GetMotionFast();
	P.Focus = MakeFocusRingParams(T);

	const float Scale = T.GetDensityScale();
	P.SwitchSize = T.Metrics.SwitchSize * Scale;
	P.KnobSize = T.ScaleMetric(T.Metrics.SwitchKnobSize);
	P.CheckBoxSize = T.Metrics.CheckBoxSize * Scale;
	P.TickSize = T.ScaleMetric(T.Metrics.CheckTickSize);
	P.RadioSize = T.Metrics.RadioSize * Scale;
	P.RadioDotSize = T.ScaleMetric(T.Metrics.RadioDotSize);
	P.CheckBoxRadius = T.RadiusXS;

	// Switch: a pill track with a circular knob.
	const float TrackR = GetPillRadius(T, P.SwitchSize.Y);
	const float KnobR = GetPillRadius(T, P.KnobSize);
	P.SwitchRadius = TrackR;
	P.TrackOff = MakeRoundedBrush(T.SurfaceElevated, TrackR, T.BorderColor, T.BorderThin);
	P.TrackOffHover = MakeRoundedBrush(T.SurfaceElevated, TrackR, T.BorderStrong, T.BorderThin);
	P.TrackOn = MakeRoundedBrush(T.Primary.Base, TrackR, T.Primary.Base, T.BorderThin);
	P.TrackDisabled = MakeRoundedBrush(T.SurfaceElevated, TrackR, T.BorderColor, T.BorderThin);
	// The knob keeps its own colour in both moods, plus a faint ring - without
	// it the knob vanishes on the light theme's near-white off-track. Both are
	// tokens so a third-party palette can move them.
	P.Knob = MakeRoundedBrush(T.KnobFill, KnobR, T.KnobRing, T.BorderThin);
	P.KnobDisabled = MakeRoundedBrush(T.TextDisabled, KnobR, T.KnobRing, T.BorderThin);

	// Checkbox: radius-xs box with a regular-weight border.
	P.BoxOff = MakeRoundedBrush(T.SurfaceElevated, T.RadiusXS, T.BorderColor, T.BorderRegular);
	P.BoxOffHover = MakeRoundedBrush(T.SurfaceElevated, T.RadiusXS, T.BorderStrong, T.BorderRegular);
	P.BoxOn = MakeRoundedBrush(T.Primary.Base, T.RadiusXS, T.Primary.Base, T.BorderRegular);
	P.BoxDisabled = MakeRoundedBrush(T.SurfaceElevated, T.RadiusXS, T.BorderColor, T.BorderRegular);
	P.Tick = UDsIconLibrary::MakeIconBrush(TEXT("check"), P.TickSize, T.TextOnAccent);
	P.TickDisabled = UDsIconLibrary::MakeIconBrush(TEXT("check"), P.TickSize, T.TextDisabled);

	// Radio: a ring with a scaling dot.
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
	// Pill track, circular thumb in text-primary so it inverts cleanly
	// between themes.
	const float Thickness = T.ScaleMetric(T.Metrics.SliderTrackThickness);
	const float ThumbSize = T.ScaleMetric(T.Metrics.SliderThumbSize);

	const float BarR = GetPillRadius(T, Thickness);
	const float ThumbR = GetPillRadius(T, ThumbSize);
	const FVector2f ThumbBox(ThumbSize, ThumbSize);

	FSlateBrush Bar = MakeRoundedBrush(T.SurfaceElevated, BarR);
	FSlateBrush BarDisabled = MakeRoundedBrush(T.SurfaceElevated.CopyWithNewOpacity(0.5f), BarR);
	FSlateBrush Thumb = MakeRoundedBrush(T.TextPrimary, ThumbR, FLinearColor::Transparent, 0.0f, ThumbBox);
	FSlateBrush ThumbDisabled = MakeRoundedBrush(T.TextDisabled, ThumbR, FLinearColor::Transparent, 0.0f, ThumbBox);

	FSliderStyle Style;
	Style.SetNormalBarImage(Bar);
	Style.SetHoveredBarImage(Bar);
	Style.SetDisabledBarImage(BarDisabled);
	Style.SetNormalThumbImage(Thumb);
	Style.SetHoveredThumbImage(Thumb);
	Style.SetDisabledThumbImage(ThumbDisabled);
	Style.SetBarThickness(Thickness);
	return Style;
}

FDsRangeSliderStyleParams FDsStyles::MakeRangeSliderParams(const UDsTheme& T)
{
	// The single slider's geometry with two thumbs and an accent span between.
	FDsRangeSliderStyleParams P;
	P.TrackThickness = T.ScaleMetric(T.Metrics.SliderTrackThickness);
	P.ThumbSize = T.ScaleMetric(T.Metrics.SliderThumbSize);
	P.MinWidth = T.ScaleMetric(T.Metrics.SliderMinWidth);
	P.Focus = MakeFocusRingParams(T);

	const float TrackR = GetPillRadius(T, P.TrackThickness);
	const float ThumbR = GetPillRadius(T, P.ThumbSize);
	const FVector2f ThumbBox(P.ThumbSize, P.ThumbSize);

	P.Track = MakeRoundedBrush(T.SurfaceElevated, TrackR);
	P.TrackDisabled = MakeRoundedBrush(T.SurfaceElevated.CopyWithNewOpacity(0.5f), TrackR);
	P.Fill = MakeRoundedBrush(T.Primary.Base, TrackR);
	P.FillDisabled = MakeRoundedBrush(T.TextDisabled, TrackR);
	P.Thumb = MakeRoundedBrush(T.TextPrimary, ThumbR, FLinearColor::Transparent, 0.0f, ThumbBox);
	P.ThumbDisabled = MakeRoundedBrush(T.TextDisabled, ThumbR, FLinearColor::Transparent, 0.0f, ThumbBox);
	P.ThumbRadius = ThumbR;
	return P;
}

FDsTabsStyleParams FDsStyles::MakeTabsParams(const UDsTheme& T)
{
	FDsTabsStyleParams P;
	P.ContainerBrush = MakeRoundedBrush(T.SurfaceElevated, T.RadiusMD, T.BorderColor, T.BorderThin);
	// Tab labels hold at their own metric regardless of the body ramp.
	P.Font = T.MakeLabelFont(T.Metrics.TabLabelSize);
	P.LabelCase = GetTextCase(T.Label);
	P.PlateSlant = T.Metrics.PlateSlant;
	P.TabHeight = T.ScaleMetric(T.Metrics.TabHeight);
	P.ContainerPadding = FMargin(T.GetSpace(EDsSpace::S1));
	P.TabPadding = FMargin(T.GetSpace(EDsSpace::S3), 0.0f);
	P.Focus = MakeFocusRingParams(T);
	P.TabRadius = T.RadiusSM;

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
	P.NavFontActive = T.MakeFontInfo(T.Body1.Size, EDsFontWeight::Bold, T.Body1.LetterSpacing);
	P.NavCase = GetTextCase(T.Body1);
	P.NavItemHeight = T.ScaleMetric(T.Metrics.NavItemHeight);
	P.NavContainerPadding = FMargin(T.GetSpace(EDsSpace::S2));
	P.NavItemPadding = FMargin(T.GetSpace(EDsSpace::S3), 0.0f);
	P.NavIconSize = T.ScaleMetric(T.Metrics.NavIconSize);
	P.NavIconGap = T.ScaleMetric(T.Metrics.NavIconGap);
	P.NavItemGap = T.ScaleMetric(T.Metrics.NavItemGap);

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
	// A quiet pill thumb that brightens under the cursor; the track and the
	// arrow-button slots stay invisible.
	const float Thickness = T.ScaleMetric(T.Metrics.ScrollBarThickness);
	const FSlateBrush NoBrush = MakeRoundedBrush(FLinearColor::Transparent, 0.0f);

	FScrollBarStyle Style;
	Style.SetHorizontalBackgroundImage(NoBrush);
	Style.SetVerticalBackgroundImage(NoBrush);
	Style.SetVerticalTopSlotImage(NoBrush);
	Style.SetVerticalBottomSlotImage(NoBrush);
	Style.SetHorizontalTopSlotImage(NoBrush);
	Style.SetHorizontalBottomSlotImage(NoBrush);
	const float ThumbR = GetPillRadius(T, Thickness);
	Style.SetNormalThumbImage(MakeRoundedBrush(T.BorderStrong, ThumbR));
	Style.SetHoveredThumbImage(MakeRoundedBrush(T.TextSecondary, ThumbR));
	Style.SetDraggedThumbImage(MakeRoundedBrush(T.TextSecondary, ThumbR));
	Style.SetThickness(Thickness);
	return Style;
}

FProgressBarStyle FDsStyles::MakeProgressBarStyle(const UDsTheme& T, EDsAccent Accent,
	float BarHeight, bool bVertical)
{
	// Pill track and fill; the metric is ds-progress, taller bars are ds-meter.
	// BarHeight is the bar's thickness; vertical bars swap the axes.
	const float Height = BarHeight > 0.0f ? BarHeight : T.ScaleMetric(T.Metrics.ProgressBarHeight);
	const float R = GetPillRadius(T, Height);
	const float Length = T.GetSpace(EDsSpace::S8);
	const FVector2f Size = bVertical ? FVector2f(Height, Length) : FVector2f(Length, Height);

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
// Meters - glyphs that fill, rings, pips. Every tone is a token: the empty part
// is the secondary ink let down, the lost part the primary ink, low is danger.
// ---------------------------------------------------------------------------

FDsIconMeterStyleParams FDsStyles::MakeIconMeterParams(const UDsTheme& T, EDsAccent Accent, bool bShadow)
{
	FDsIconMeterStyleParams Params;
	Params.Track = T.TextSecondary.CopyWithNewOpacity(T.TextSecondary.A * T.Metrics.MeterTrackOpacity);
	Params.Fill = T.GetAccent(Accent).Base;
	Params.Low = T.Danger.Base;
	Params.Trail = T.TextPrimary.CopyWithNewOpacity(T.TextPrimary.A * T.Metrics.MeterTrailOpacity);
	Params.Flash = T.TextPrimary;
	Params.Shadow = bShadow ? T.Overlay : FLinearColor::Transparent;
	Params.ShadowOffset = T.ScaleMetric(T.Metrics.MeterShadowOffset);
	Params.MotionFast = T.GetMotionFast();
	Params.MotionMedium = T.GetMotionMedium();
	return Params;
}

FDsRingStyleParams FDsStyles::MakeRingParams(const UDsTheme& T, EDsAccent Accent, float Size, float Thickness)
{
	FDsRingStyleParams Params;
	Params.Size = Size > 0.0f ? Size : T.ScaleMetric(T.Metrics.RingSize);
	Params.Thickness = Thickness > 0.0f ? Thickness : T.ScaleMetric(T.Metrics.RingThickness);
	Params.Track = T.TextSecondary.CopyWithNewOpacity(T.TextSecondary.A * T.Metrics.MeterTrackOpacity);
	Params.Fill = T.GetAccent(Accent).Base;
	Params.Low = T.Danger.Base;
	Params.Cap = MakeCircleBrush(FLinearColor::White, Params.Thickness);
	Params.Glyph.DrawAs = ESlateBrushDrawType::NoDrawType;
	Params.GlyphTint = T.TextPrimary;
	Params.MotionFast = T.GetMotionFast();
	Params.MotionMedium = T.GetMotionMedium();
	return Params;
}

FDsPipsStyleParams FDsStyles::MakePipsParams(const UDsTheme& T, EDsAccent Accent, bool bShadow)
{
	FDsPipsStyleParams Params;
	Params.Gap = T.ScaleMetric(T.Metrics.PipGap);
	Params.Off = T.TextSecondary.CopyWithNewOpacity(T.TextSecondary.A * T.Metrics.MeterTrackOpacity);
	Params.On = T.GetAccent(Accent).Base;
	Params.Flash = T.TextPrimary;
	Params.Shadow = bShadow ? T.Overlay : FLinearColor::Transparent;
	Params.ShadowOffset = T.ScaleMetric(T.Metrics.MeterShadowOffset);
	Params.MotionFast = T.GetMotionFast();
	Params.MotionMedium = T.GetMotionMedium();
	return Params;
}

// ---------------------------------------------------------------------------
// Glass - a tier's colour let through over a blur of what is behind it.
// ---------------------------------------------------------------------------

FSlateBrush FDsStyles::MakeGlassBrush(const UDsTheme& T, EDsSurfaceTier Tier, float Radius, bool bBorder,
	float Opacity)
{
	const FLinearColor Colour = GetSurfaceColor(T, Tier);
	const float Share = Opacity > 0.0f ? Opacity : T.Metrics.GlassOpacity;
	return MakeRoundedBrush(Colour.CopyWithNewOpacity(Colour.A * Share), Radius,
		bBorder ? T.BorderStrong : FLinearColor::Transparent,
		bBorder ? T.BorderThin : 0.0f);
}

FSlateBrush FDsStyles::MakeGlassFallbackBrush(const UDsTheme& T, EDsSurfaceTier Tier, float Radius)
{
	const FLinearColor Colour = GetSurfaceColor(T, Tier);
	return MakeRoundedBrush(Colour.CopyWithNewOpacity(Colour.A * T.Metrics.GlassFallbackOpacity), Radius);
}

FLinearColor FDsStyles::GetGlassWash(const UDsTheme& T, EDsSurfaceTier Tier, float Opacity)
{
	const FLinearColor Colour = GetSurfaceColor(T, Tier);
	const float Share = Opacity > 0.0f ? Opacity : T.Metrics.GlassOpacity;
	return Colour.CopyWithNewOpacity(Colour.A * Share);
}

// ---------------------------------------------------------------------------
// Surfaces
// ---------------------------------------------------------------------------

FSlateBrush FDsStyles::MakeCardBrush(const UDsTheme& T, bool bElevated)
{
	return MakeRoundedBrush(bElevated ? T.SurfaceElevated : T.Surface,
		T.RadiusLG, T.BorderColor, T.BorderThin);
}

FLinearColor FDsStyles::GetSurfaceColor(const UDsTheme& T, EDsSurfaceTier Tier)
{
	switch (Tier)
	{
	case EDsSurfaceTier::Background: return T.Background;
	case EDsSurfaceTier::Elevated: return T.SurfaceElevated;
	case EDsSurfaceTier::Transparent: return FLinearColor::Transparent;
	case EDsSurfaceTier::Surface:
	default: return T.Surface;
	}
}

FSlateBrush FDsStyles::MakeOverlaySurfaceBrush(const UDsTheme& T, float Radius)
{
	// Anything floating above the page sits on the elevated tier with a
	// stronger hairline, so it reads as detached rather than inset.
	return MakeRoundedBrush(T.SurfaceElevated, Radius, T.BorderStrong, T.BorderThin);
}

FSlateBrush FDsStyles::MakeScrimBrush(const UDsTheme& T)
{
	return MakeRoundedBrush(T.Overlay, 0.0f);
}

void FDsStyles::GetBadgeColors(const UDsTheme& T, FName VariantName, bool bSolid,
	FLinearColor& OutFill, FLinearColor& OutText, FLinearColor& OutOutline)
{
	const FDsBadgeVariantTokens& V = T.GetBadgeVariant(VariantName);
	OutFill = bSolid ? V.SolidFill : V.SoftFill;
	OutText = bSolid ? V.SolidInk : V.SoftInk;
	OutOutline = V.Outline;
}

void FDsStyles::GetBadgeColors(const UDsTheme& T, EDsBadgeVariant Variant, bool bSolid,
	FLinearColor& OutFill, FLinearColor& OutText, FLinearColor& OutOutline)
{
	GetBadgeColors(T, UDsTheme::VariantName(Variant), bSolid, OutFill, OutText, OutOutline);
}

// ---------------------------------------------------------------------------
// FDsStyleCache
// ---------------------------------------------------------------------------

namespace
{
	/**
	 * One cache bucket per style type. Entries hold a weak pointer to the theme
	 * they were built from, so a garbage-collected theme whose address gets
	 * reused can never be mistaken for a hit.
	 */
	template <typename StyleType>
	struct TDsStyleBucket
	{
		struct FEntry
		{
			TWeakObjectPtr<const UDsTheme> Theme;
			uint32 A = 0;
			uint32 B = 0;
			TSharedPtr<const StyleType> Style;
		};

		TMap<uint32, FEntry> Entries;

		TSharedRef<const StyleType> Get(const UDsTheme& Theme, uint32 A, uint32 B,
			TFunctionRef<StyleType()> Build, int32& Hits, int32& Misses)
		{
			const uint32 Key = HashCombine(HashCombine(PointerHash(&Theme), A), B);

			// The full key is re-checked rather than trusted: a hash collision
			// would otherwise hand back a style built for a different variant,
			// and the weak pointer catches a theme that was collected and had
			// its address reused.
			if (const FEntry* Found = Entries.Find(Key))
			{
				if (Found->Style.IsValid() && Found->A == A && Found->B == B
					&& Found->Theme.Get() == &Theme)
				{
					++Hits;
					return Found->Style.ToSharedRef();
				}
			}

			++Misses;
			TSharedRef<const StyleType> Built = MakeShared<StyleType>(Build());
			Entries.Add(Key, FEntry{ &Theme, A, B, Built });
			return Built;
		}

		void Reset() { Entries.Reset(); }
		int32 Num() const { return Entries.Num(); }
	};

	struct FDsStyleCacheState
	{
		TDsStyleBucket<FButtonStyle> Buttons;
		TDsStyleBucket<FTextBlockStyle> Texts;
		TDsStyleBucket<FEditableTextBoxStyle> TextBoxes;
		TDsStyleBucket<FSlateBrush> CardBrushes;
		TDsStyleBucket<FScrollBarStyle> ScrollBars;
		TDsStyleBucket<FSliderStyle> Sliders;

		uint32 Revision = 0;
		int32 Hits = 0;
		int32 Misses = 0;

		void ResetAll()
		{
			Buttons.Reset();
			Texts.Reset();
			TextBoxes.Reset();
			CardBrushes.Reset();
			ScrollBars.Reset();
			Sliders.Reset();
		}

		/** Drops everything when the theme revision has moved on. */
		void SyncRevision()
		{
			const uint32 Current = FDsThemeEvents::GetRevision();
			if (Current != Revision)
			{
				Revision = Current;
				ResetAll();
			}
		}
	};

	FDsStyleCacheState& CacheState()
	{
		// Function-local static: the cache must outlive module teardown order
		// questions and cost nothing until the first widget asks for a style.
		static FDsStyleCacheState State;
		return State;
	}
}

TSharedRef<const FButtonStyle> FDsStyleCache::GetButtonStyle(const UDsTheme& Theme, FName VariantName)
{
	check(IsInGameThread());
	FDsStyleCacheState& State = CacheState();
	State.SyncRevision();
	return State.Buttons.Get(Theme, GetTypeHash(VariantName), 0u,
		[&Theme, VariantName]() { return FDsStyles::MakeButtonStyle(Theme, VariantName); },
		State.Hits, State.Misses);
}

TSharedRef<const FTextBlockStyle> FDsStyleCache::GetTextStyle(const UDsTheme& Theme,
	EDsTextRole Role, EDsTextTone Tone)
{
	check(IsInGameThread());
	FDsStyleCacheState& State = CacheState();
	State.SyncRevision();
	return State.Texts.Get(Theme, static_cast<uint32>(Role), static_cast<uint32>(Tone),
		[&Theme, Role, Tone]() { return FDsStyles::MakeTextStyle(Theme, Role, Tone); },
		State.Hits, State.Misses);
}

TSharedRef<const FEditableTextBoxStyle> FDsStyleCache::GetTextBoxStyle(const UDsTheme& Theme,
	bool bMultiline)
{
	check(IsInGameThread());
	FDsStyleCacheState& State = CacheState();
	State.SyncRevision();
	return State.TextBoxes.Get(Theme, bMultiline ? 1u : 0u, 0u,
		[&Theme, bMultiline]()
		{
			return bMultiline ? FDsStyles::MakeTextAreaStyle(Theme) : FDsStyles::MakeTextBoxStyle(Theme);
		},
		State.Hits, State.Misses);
}

TSharedRef<const FSlateBrush> FDsStyleCache::GetCardBrush(const UDsTheme& Theme, bool bElevated)
{
	check(IsInGameThread());
	FDsStyleCacheState& State = CacheState();
	State.SyncRevision();
	return State.CardBrushes.Get(Theme, bElevated ? 1u : 0u, 0u,
		[&Theme, bElevated]() { return FDsStyles::MakeCardBrush(Theme, bElevated); },
		State.Hits, State.Misses);
}

TSharedRef<const FScrollBarStyle> FDsStyleCache::GetScrollBarStyle(const UDsTheme& Theme)
{
	check(IsInGameThread());
	FDsStyleCacheState& State = CacheState();
	State.SyncRevision();
	return State.ScrollBars.Get(Theme, 0u, 0u,
		[&Theme]() { return FDsStyles::MakeScrollBarStyle(Theme); },
		State.Hits, State.Misses);
}

TSharedRef<const FSliderStyle> FDsStyleCache::GetSliderStyle(const UDsTheme& Theme)
{
	check(IsInGameThread());
	FDsStyleCacheState& State = CacheState();
	State.SyncRevision();
	return State.Sliders.Get(Theme, 0u, 0u,
		[&Theme]() { return FDsStyles::MakeSliderStyle(Theme); },
		State.Hits, State.Misses);
}

void FDsStyleCache::Flush()
{
	CacheState().ResetAll();
}

int32 FDsStyleCache::Num()
{
	const FDsStyleCacheState& State = CacheState();
	return State.Buttons.Num() + State.Texts.Num() + State.TextBoxes.Num()
		+ State.CardBrushes.Num() + State.ScrollBars.Num() + State.Sliders.Num();
}

void FDsStyleCache::GetStats(int32& OutHits, int32& OutMisses)
{
	const FDsStyleCacheState& State = CacheState();
	OutHits = State.Hits;
	OutMisses = State.Misses;
}

void FDsStyleCache::ResetStats()
{
	FDsStyleCacheState& State = CacheState();
	State.Hits = 0;
	State.Misses = 0;
}
