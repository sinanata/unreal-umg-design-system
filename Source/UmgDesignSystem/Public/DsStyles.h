// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "DsTypes.h"

class STextBlock;
class UDsTheme;
struct FDsTypeRole;

/** The focus ring's tokens, carried into raw-paint widgets. */
struct UMGDESIGNSYSTEM_API FDsFocusRingParams
{
	FLinearColor Color = FLinearColor::White;
	float Width = 2.0f;
	float Offset = 2.0f;
};

/** Everything SDsToggle needs to paint a switch, a checkbox, or a radio. */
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

	// Geometry, resolved from the theme's metrics and density.
	FVector2f SwitchSize = FVector2f(44.0f, 24.0f);
	float KnobSize = 18.0f;
	FVector2f CheckBoxSize = FVector2f(20.0f, 20.0f);
	float TickSize = 12.0f;
	FVector2f RadioSize = FVector2f(20.0f, 20.0f);
	float RadioDotSize = 8.0f;
	float MotionFast = 0.12f;

	FDsFocusRingParams Focus;
	/** Corner radius the focus ring follows; the track's for switches, radius-xs for boxes. */
	float SwitchRadius = 12.0f;
	float CheckBoxRadius = 4.0f;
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
	/** The corner the focus ring follows round a thumb. */
	float ThumbRadius = 9.0f;
	float MinWidth = 160.0f;

	FDsFocusRingParams Focus;
};

/** Everything SDsIconMeter needs to paint: the glyph, its colours, its pace. */
struct UMGDESIGNSYSTEM_API FDsIconMeterStyleParams
{
	/** The glyph, as a vector brush already sized to Size. */
	FSlateBrush Glyph;

	/** The glyph's edge, in Slate units. */
	float Size = 24.0f;

	/** The empty glyph, drawn whole under the fill. */
	FLinearColor Track = FLinearColor::White;

	/** The filled part. */
	FLinearColor Fill = FLinearColor::White;

	/** The filled part while the meter is at or under its low threshold. */
	FLinearColor Low = FLinearColor::White;

	/** What was lost a moment ago, between the old level and the new, before it drains. */
	FLinearColor Trail = FLinearColor::White;

	/** What the fill is lifted toward for an instant when it rises. */
	FLinearColor Flash = FLinearColor::White;

	/** A copy of the glyph set just under it, so it reads over a bright picture. Transparent for none. */
	FLinearColor Shadow = FLinearColor::Transparent;

	float ShadowOffset = 0.0f;

	/** Seconds. Zero collapses every animation to a state change (reduced motion). */
	float MotionFast = 0.0f;
	float MotionMedium = 0.0f;
};

/** Everything SDsRing needs to paint a radial progress. */
struct UMGDESIGNSYSTEM_API FDsRingStyleParams
{
	FLinearColor Track = FLinearColor::White;
	FLinearColor Fill = FLinearColor::White;
	FLinearColor Low = FLinearColor::White;

	/** A round dot, drawn at each end of the arc so the stroke has round caps. */
	FSlateBrush Cap;

	/** Outer diameter and stroke width, in Slate units. */
	float Size = 40.0f;
	float Thickness = 4.0f;

	/** The glyph in the ring's middle, already sized to GlyphSize. NoDrawType for a bare ring. */
	FSlateBrush Glyph;
	float GlyphSize = 0.0f;
	FLinearColor GlyphTint = FLinearColor::White;

	float MotionFast = 0.0f;
	float MotionMedium = 0.0f;
};

/** Everything SDsPips needs to paint a row of glyphs that light one by one. */
struct UMGDESIGNSYSTEM_API FDsPipsStyleParams
{
	FSlateBrush Glyph;

	float Size = 20.0f;
	float Gap = 3.0f;

	/** A pip that is not lit, and one that is. */
	FLinearColor Off = FLinearColor::White;
	FLinearColor On = FLinearColor::White;

	/** What a pip flashes toward as it lights. */
	FLinearColor Flash = FLinearColor::White;

	FLinearColor Shadow = FLinearColor::Transparent;
	float ShadowOffset = 0.0f;

	float MotionFast = 0.0f;
	float MotionMedium = 0.0f;
};

/** Everything UDsTabs needs to dress a segmented tab strip or a side nav. */
struct UMGDESIGNSYSTEM_API FDsTabsStyleParams
{
	// Horizontal strip.

	/** The strip: elevated surface, hairline border, radius-md, space-1 padding. */
	FSlateBrush ContainerBrush;
	/** Active tab: accent fill, on-accent ink. */
	FButtonStyle ActiveTab;
	/** Inactive tab: transparent, secondary ink that lifts on hover. */
	FButtonStyle InactiveTab;
	/** Tab label. */
	FSlateFontInfo Font;

	float TabHeight = 32.0f;
	FMargin ContainerPadding = FMargin(4.0f);
	FMargin TabPadding = FMargin(12.0f, 0.0f);

	// Vertical strip (side nav).

	/** The nav panel: surface fill, hairline border, radius-lg, space-2 padding. */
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

	FDsFocusRingParams Focus;
	float TabRadius = 6.0f;

	/** The case a tab's and a nav item's label are set in, and the lean of the plate behind the active one. */
	ETextTransformPolicy LabelCase = ETextTransformPolicy::None;
	ETextTransformPolicy NavCase = ETextTransformPolicy::None;
	float PlateSlant = 0.0f;
};

/**
 * Translates theme tokens into concrete Slate styles - the design system's
 * stylesheet layer, expressed as C++ builders. Ds widgets consume these;
 * they are public so custom widgets (or restyled stock widgets) can share the
 * exact same look.
 *
 * Every geometry query takes the theme, because sizes are tokens too: control
 * heights, icon sizes, and toggle geometry live in UDsTheme::Metrics and are
 * scaled by density. There are no numeric literals in this layer, by rule and
 * by lint (Tools/lint_ds.py).
 *
 * These builders allocate. For anything that restyles per widget, go through
 * FDsStyleCache instead - it hands out shared, revision-keyed styles.
 */
struct UMGDESIGNSYSTEM_API FDsStyles
{
	/**
	 * Rounded-rectangle brush: the workhorse behind every Ds surface.
	 *
	 * Its outline fades with the widget that draws it wherever Slate can be
	 * made to do that (see OutlineFadesWithWidget).
	 */
	static FSlateBrush MakeRoundedBrush(const FLinearColor& Fill, float Radius,
		const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.0f,
		const FVector2f& ImageSize = FVector2f::ZeroVector);

	/**
	 * Whether a box of these colours has its outline follow its widget's
	 * opacity.
	 *
	 * Slate draws a rounded box's outline at the outline colour's own alpha,
	 * whatever the widget's render opacity or tint is: a chip faded out with
	 * its panel keeps a full-strength border round nothing. The one switch the
	 * engine has (FSlateBrushOutlineSettings::bUseBrushTransparency) replaces
	 * the outline's alpha with the fill's final alpha - which is the widget's
	 * opacity exactly when the fill and the outline are both opaque. So that is
	 * when it is used. A hairline over a clear or tinted fill, and a tinted
	 * hairline, keep the engine's behaviour: with the switch the first would
	 * vanish and the second would be drawn solid. Fade those by collapsing
	 * them, or draw the frame yourself (SDsGlassPane does).
	 */
	static bool OutlineFadesWithWidget(const FLinearColor& Fill, const FLinearColor& Outline, float OutlineWidth);

	/** Circle brush (radius = half of Size). */
	static FSlateBrush MakeCircleBrush(const FLinearColor& Fill, float Size);

	/** The corner radius of a pill of this height: half of it, by the theme's PillRoundness. */
	static float GetPillRadius(const UDsTheme& Theme, float Height);

	// ---------- Buttons ----------

	/** By registry name - the extensible path. Unknown names fall back to "primary". */
	static FButtonStyle MakeButtonStyle(const UDsTheme& Theme, FName VariantName);

	/** By built-in enum. bIconOnly routes to the "icon" / "icon.danger" variants. */
	static FButtonStyle MakeButtonStyle(const UDsTheme& Theme, EDsButtonVariant Variant,
		bool bIconOnly = false);

	/** The registry name a button resolves to, accounting for the icon-only forms. */
	static FName ResolveButtonVariantName(EDsButtonVariant Variant, bool bIconOnly,
		FName CustomVariant = NAME_None);

	static float GetButtonHeight(const UDsTheme& Theme, EDsControlSize Size);
	static FMargin GetButtonContentPadding(const UDsTheme& Theme, EDsControlSize Size, bool bIconOnly);
	static FSlateFontInfo GetButtonFont(const UDsTheme& Theme, EDsControlSize Size);

	// ---------- Text ----------

	static FTextBlockStyle MakeTextStyle(const UDsTheme& Theme, EDsTextRole Role, EDsTextTone Tone);

	/** Capitals or as written: what a type role asks of its text. */
	static ETextTransformPolicy GetTextCase(const FDsTypeRole& Type);

	/** The hard block behind a role's letters, in Slate units. Zero for a role without one. */
	static FVector2f GetTextShadowOffset(const UDsTheme& Theme, const FDsTypeRole& Type);

	/** Sets a raw text block as a role: font, capitals and the block behind its letters. Its colour is the caller's. */
	static void SetTextRole(STextBlock& Block, const UDsTheme& Theme, EDsTextRole Role);

	/** Sets a raw text block as a control's label (UDsTheme::Label), at the size the control asks for. */
	static void SetLabelStyle(STextBlock& Block, const UDsTheme& Theme, float ControlSize, int32 LetterSpacing = 0);
	static FLinearColor GetTextToneColor(const UDsTheme& Theme, EDsTextRole Role, EDsTextTone Tone);

	// ---------- Icons ----------

	static FLinearColor GetIconToneColor(const UDsTheme& Theme, EDsIconTone Tone);
	static float GetIconSize(const UDsTheme& Theme, EDsIconSize Size);

	// ---------- Inputs ----------

	static FEditableTextBoxStyle MakeTextBoxStyle(const UDsTheme& Theme);
	static float GetTextBoxHeight(const UDsTheme& Theme);

	/** Multiline well: the text-box look with uniform padding and a taller floor. */
	static FEditableTextBoxStyle MakeTextAreaStyle(const UDsTheme& Theme);
	static float GetTextAreaMinHeight(const UDsTheme& Theme);

	/** Closed state wears the input well; the open menu is an elevated card. */
	static FComboBoxStyle MakeComboBoxStyle(const UDsTheme& Theme);
	/** Menu rows: transparent, surface-hover on hover, soft accent wash when selected. */
	static FTableRowStyle MakeComboItemStyle(const UDsTheme& Theme);

	/** List and tile rows: the combo-row look with the list's own radius. */
	static FTableRowStyle MakeListRowStyle(const UDsTheme& Theme);

	// ---------- Controls ----------

	static FDsToggleStyleParams MakeToggleParams(const UDsTheme& Theme);
	static FSliderStyle MakeSliderStyle(const UDsTheme& Theme);
	static FDsRangeSliderStyleParams MakeRangeSliderParams(const UDsTheme& Theme);
	static FDsTabsStyleParams MakeTabsParams(const UDsTheme& Theme);

	/** A pill thumb in border-strong, no track, no buttons. */
	static FScrollBarStyle MakeScrollBarStyle(const UDsTheme& Theme);

	/** BarHeight <= 0 takes the metric. */
	static FProgressBarStyle MakeProgressBarStyle(const UDsTheme& Theme, EDsAccent Accent,
		float BarHeight = -1.0f, bool bVertical = false);

	/** The focus ring's tokens, ready for raw paint code. */
	static FDsFocusRingParams MakeFocusRingParams(const UDsTheme& Theme);

	// ---------- Meters ----------

	/** Colours and pace for an icon meter. The caller supplies the glyph and its size. */
	static FDsIconMeterStyleParams MakeIconMeterParams(const UDsTheme& Theme, EDsAccent Accent,
		bool bShadow = false);

	/** Size and Thickness <= 0 take the metrics. */
	static FDsRingStyleParams MakeRingParams(const UDsTheme& Theme, EDsAccent Accent,
		float Size = -1.0f, float Thickness = -1.0f);

	/** Colours, gap and pace for a row of pips. The caller supplies the glyph and its size. */
	static FDsPipsStyleParams MakePipsParams(const UDsTheme& Theme, EDsAccent Accent,
		bool bShadow = false);

	// ---------- Glass ----------

	/**
	 * A glass pane's own brush: its tier's colour let through at the glass
	 * opacity, a strong hairline for the edge. Opacity <= 0 takes the metric.
	 */
	static FSlateBrush MakeGlassBrush(const UDsTheme& Theme, EDsSurfaceTier Tier, float Radius,
		bool bBorder, float Opacity = -1.0f);

	/**
	 * What goes under a glass pane where the background cannot be blurred: more
	 * of its tier's colour, at the theme's fallback opacity - never opaque.
	 */
	static FSlateBrush MakeGlassFallbackBrush(const UDsTheme& Theme, EDsSurfaceTier Tier, float Radius);

	/** A glass pane's wash: its tier's colour at the glass opacity. Opacity <= 0 takes the metric. */
	static FLinearColor GetGlassWash(const UDsTheme& Theme, EDsSurfaceTier Tier, float Opacity = -1.0f);

	// ---------- Surfaces ----------

	static FSlateBrush MakeCardBrush(const UDsTheme& Theme, bool bElevated);

	/** Fill for a surface tier, for panels and screens. */
	static FLinearColor GetSurfaceColor(const UDsTheme& Theme, EDsSurfaceTier Tier);

	/** The elevated card an overlay floats on: menus, tooltips, modals, toasts. */
	static FSlateBrush MakeOverlaySurfaceBrush(const UDsTheme& Theme, float Radius);

	/** The scrim painted behind a modal. */
	static FSlateBrush MakeScrimBrush(const UDsTheme& Theme);

	static void GetBadgeColors(const UDsTheme& Theme, EDsBadgeVariant Variant, bool bSolid,
		FLinearColor& OutFill, FLinearColor& OutText, FLinearColor& OutOutline);

	/** By registry name - the extensible path. */
	static void GetBadgeColors(const UDsTheme& Theme, FName VariantName, bool bSolid,
		FLinearColor& OutFill, FLinearColor& OutText, FLinearColor& OutOutline);
};

/**
 * Shared, revision-keyed styles.
 *
 * Building an FButtonStyle means building eight brushes; doing that per widget
 * per SynchronizeProperties, and then storing a private copy on every one of
 * them, is how a HUD with four hundred widgets gets expensive in both time and
 * memory. The cache hands every widget with the same (theme, variant, size)
 * the same shared style instead.
 *
 * The shared reference doubles as the stable storage Slate requires: setters
 * like SButton::SetButtonStyle retain the pointer, and a TSharedRef held by
 * both the cache and the widget outlives any frame.
 *
 * Entries are dropped when FDsThemeEvents' revision moves, and validated
 * against a weak pointer to the theme so a garbage-collected-and-reallocated
 * theme can never be mistaken for a cache hit. Game thread only.
 */
class UMGDESIGNSYSTEM_API FDsStyleCache
{
public:
	static TSharedRef<const FButtonStyle> GetButtonStyle(const UDsTheme& Theme, FName VariantName);
	static TSharedRef<const FTextBlockStyle> GetTextStyle(const UDsTheme& Theme, EDsTextRole Role,
		EDsTextTone Tone);
	static TSharedRef<const FEditableTextBoxStyle> GetTextBoxStyle(const UDsTheme& Theme,
		bool bMultiline);
	static TSharedRef<const FSlateBrush> GetCardBrush(const UDsTheme& Theme, bool bElevated);
	static TSharedRef<const FScrollBarStyle> GetScrollBarStyle(const UDsTheme& Theme);
	static TSharedRef<const FSliderStyle> GetSliderStyle(const UDsTheme& Theme);

	/** Drop everything. Called automatically when the theme revision moves. */
	static void Flush();

	/** Live entry count, for Ds.Bench and the tests. */
	static int32 Num();

	/** Hits and misses since the last ResetStats, for Ds.Bench. */
	static void GetStats(int32& OutHits, int32& OutMisses);
	static void ResetStats();
};
