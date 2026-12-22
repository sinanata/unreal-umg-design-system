// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsTypes.generated.h"

/**
 * Shared enums for the UMG Design System - the vocabulary every Ds widget
 * and style builder speaks.
 */

/** Button color variant. */
UENUM(BlueprintType)
enum class EDsButtonVariant : uint8
{
	Primary,
	Secondary,
	Tertiary,
	Ghost,
	Danger
};

/**
 * Control size. Buttons: 28 / 36 / 44 px tall (ds-btn--sm / base / ds-btn--lg),
 * and XLarge, 64 px with an H1 label: the few buttons of a title screen.
 */
UENUM(BlueprintType)
enum class EDsControlSize : uint8
{
	Small,
	Medium,
	Large,
	XLarge
};

/** Text role - the type ramp. Sizes 26/20/16/13/11/11, weights per role. */
UENUM(BlueprintType)
enum class EDsTextRole : uint8
{
	H1,
	H2,
	H3,
	Body1,
	Body2,
	Caption
};

/**
 * Text tone. Default resolves to the role's natural color
 * (H1-H3 + Body1 -> text-primary, Body2 + Caption -> text-secondary).
 */
UENUM(BlueprintType)
enum class EDsTextTone : uint8
{
	Default,
	Primary		UMETA(ToolTip = "text-primary"),
	Secondary	UMETA(ToolTip = "text-secondary"),
	Disabled,
	OnAccent	UMETA(ToolTip = "Dark ink for use on accent-filled surfaces"),
	Success		UMETA(ToolTip = "Accent green"),
	Warning,
	Danger,
	Info		UMETA(ToolTip = "Accent blue")
};

/** One of the five accent color ramps. */
UENUM(BlueprintType)
enum class EDsAccent : uint8
{
	Primary,
	Secondary,
	Tertiary,
	Warning,
	Danger
};

/** Icon size presets: 12/16/20/24/32/48 px (ds-icon--xs .. --xxl). */
UENUM(BlueprintType)
enum class EDsIconSize : uint8
{
	XS,
	SM,
	MD,
	LG,
	XL,
	XXL
};

/** Icon tint. Default = text-secondary (the passive state), like .ds-icon. */
UENUM(BlueprintType)
enum class EDsIconTone : uint8
{
	Default		UMETA(ToolTip = "text-secondary"),
	Primary		UMETA(ToolTip = "text-primary"),
	Disabled,
	Accent		UMETA(ToolTip = "Accent green"),
	Warning,
	Danger,
	Info		UMETA(ToolTip = "Accent blue"),
	OnAccent,
	RarityCommon,
	RarityRare,
	RarityEpic,
	RarityLegendary
};

/** Badge color variant. Soft rarity badges mirror ds-badge--common/rare/epic/legendary. */
UENUM(BlueprintType)
enum class EDsBadgeVariant : uint8
{
	Neutral,
	Success,
	Info,
	Special		UMETA(ToolTip = "Tertiary purple"),
	Warning,
	Danger
};

/** Item rarity, a first-class token set in game UIs. Identical in dark and light themes. */
UENUM(BlueprintType)
enum class EDsRarity : uint8
{
	Common,
	Rare,
	Epic,
	Legendary
};

/** Spacing scale: 4/8/12/16/20/24/32 px. */
UENUM(BlueprintType)
enum class EDsSpace : uint8
{
	S1	UMETA(DisplayName = "4"),
	S2	UMETA(DisplayName = "8"),
	S3	UMETA(DisplayName = "12"),
	S4	UMETA(DisplayName = "16"),
	S5	UMETA(DisplayName = "20"),
	S6	UMETA(DisplayName = "24"),
	S8	UMETA(DisplayName = "32")
};

/** Corner radius scale: 4/6/8/12/16 px. Pills are computed as height/2 at draw time. */
UENUM(BlueprintType)
enum class EDsRadius : uint8
{
	XS,
	SM,
	MD,
	LG,
	XL
};

/** Font weight. Resolved against the theme font's typeface entry names. */
UENUM(BlueprintType)
enum class EDsFontWeight : uint8
{
	Light,
	Regular,
	Medium,
	SemiBold,
	Bold,
	Black
};

/**
 * The built-in palettes. Dark is the canonical one - it doubles as the
 * UDsTheme class defaults, which is what makes the plugin work with no assets.
 *
 * New entries are appended, never inserted: the value is serialized in
 * project settings and save games.
 */
UENUM(BlueprintType)
enum class EDsThemePreset : uint8
{
	Dark,
	Light,
	/** Dark, pushed to WCAG AAA text contrast with stronger borders. */
	DarkHighContrast	UMETA(DisplayName = "Dark (high contrast)"),
	/** Light, pushed to WCAG AAA text contrast with stronger borders. */
	LightHighContrast	UMETA(DisplayName = "Light (high contrast)")
};

/** Divider / separator orientation. */
UENUM(BlueprintType)
enum class EDsOrientation : uint8
{
	Horizontal,
	Vertical
};

/**
 * Global size posture. Scales control heights, spacing, and icon sizes
 * together, so one theme serves a dense desktop tool, a comfortable default,
 * and a 10-foot console menu.
 */
UENUM(BlueprintType)
enum class EDsDensity : uint8
{
	Compact			UMETA(ToolTip = "0.875x - dense desktop tools, editor panels"),
	Comfortable		UMETA(ToolTip = "1.0x - the authored values"),
	Spacious		UMETA(ToolTip = "1.125x - controllers, touch, 10-foot UI")
};

/**
 * Color-vision adaptation. Applied on top of the palette: accents are
 * re-mapped to hues that stay distinguishable, and semantic meaning is
 * preserved (danger stays the "stop" color even when it is no longer red).
 */
UENUM(BlueprintType)
enum class EDsColorVision : uint8
{
	Normal,
	/** Red-green, green-weak. The most common form. */
	Deuteranopia,
	/** Red-green, red-weak. */
	Protanopia,
	/** Blue-yellow. */
	Tritanopia
};

/** Severity of a toast, banner, or inline message. */
UENUM(BlueprintType)
enum class EDsSeverity : uint8
{
	Info,
	Success,
	Warning,
	Danger
};

/** Presence dot on an avatar. */
UENUM(BlueprintType)
enum class EDsPresence : uint8
{
	None,
	Online,
	Away,
	Busy,
	Offline
};

/** Which surface tier a panel paints itself with. */
UENUM(BlueprintType)
enum class EDsSurfaceTier : uint8
{
	Background	UMETA(ToolTip = "The deepest layer - screen background"),
	Surface,
	Elevated,
	Transparent
};

/** When a scroll region takes focus itself, so a controller can scroll it. */
UENUM(BlueprintType)
enum class EDsScrollFocus : uint8
{
	Auto		UMETA(ToolTip = "Focusable only when nothing inside it can take focus - a wall of text needs the stop, a page of controls does not"),
	Always,
	Never
};

/** Shape of a loading placeholder. */
UENUM(BlueprintType)
enum class EDsSkeletonShape : uint8
{
	Line,
	Block,
	Circle
};

/** Which way an icon meter or a pip fills. */
UENUM(BlueprintType)
enum class EDsFillDirection : uint8
{
	BottomToTop,
	TopToBottom,
	LeftToRight,
	RightToLeft
};

/**
 * A looping motion an icon can carry, so a state reads without a word beside
 * it. Every one of them stops under reduced motion.
 */
UENUM(BlueprintType)
enum class EDsIconMotion : uint8
{
	None,
	Pulse	UMETA(ToolTip = "Swells and settles - a heartbeat, a warning"),
	Blink	UMETA(ToolTip = "Fades out and back - searching, waiting"),
	Spin	UMETA(ToolTip = "Turns steadily - working"),
	Swing	UMETA(ToolTip = "Rocks about its top - a bell, an alarm"),
	Bob		UMETA(ToolTip = "Rises and falls - take this"),
	Shake	UMETA(ToolTip = "Jitters sideways - refused, hurt")
};

/** What a world marker does when its target leaves the screen. */
UENUM(BlueprintType)
enum class EDsMarkerEdge : uint8
{
	Hide	UMETA(ToolTip = "Gone while its target is off screen or behind the camera"),
	Clamp	UMETA(ToolTip = "Held at the screen's edge, on the side its target is")
};

/** The input device currently driving the UI, for prompt glyphs. */
UENUM(BlueprintType)
enum class EDsInputDevice : uint8
{
	KeyboardMouse,
	Gamepad,
	Touch
};
