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

/** Control size. Buttons: 28 / 36 / 44 px tall (ds-btn--sm / base / ds-btn--lg). */
UENUM(BlueprintType)
enum class EDsControlSize : uint8
{
	Small,
	Medium,
	Large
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

/** The two built-in palettes. */
UENUM(BlueprintType)
enum class EDsThemePreset : uint8
{
	Dark,
	Light
};

/** Divider / separator orientation. */
UENUM(BlueprintType)
enum class EDsOrientation : uint8
{
	Horizontal,
	Vertical
};
