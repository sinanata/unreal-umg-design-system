// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsTheme.h"

#include "DsLog.h"
#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "Containers/Ticker.h"
#include "DsPlayerThemeSubsystem.h"
#include "DsSettings.h"
#include "DsThemeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectThreadContext.h"
#include "UObject/UnrealType.h"

// ---------------------------------------------------------------------------
// FDsThemeEvents - the one signal, its revision counter, and frame coalescing.
// ---------------------------------------------------------------------------

FSimpleMulticastDelegate FDsThemeEvents::OnThemeChanged;

namespace
{
	uint32 GDsThemeRevision = 1;
	bool GDsBroadcastPending = false;
}

void FDsThemeEvents::Broadcast()
{
	++GDsThemeRevision;
	OnThemeChanged.Broadcast();
}

void FDsThemeEvents::RequestBroadcast()
{
	if (GDsBroadcastPending)
	{
		return;
	}
	GDsBroadcastPending = true;

	// One restyle per frame no matter how many tokens moved: dragging a color
	// picker writes a property per tick, and every Ds widget on screen would
	// otherwise rebuild its styles at that rate.
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
		{
			GDsBroadcastPending = false;
			FDsThemeEvents::Broadcast();
			return false; // one-shot
		}));
}

uint32 FDsThemeEvents::GetRevision()
{
	return GDsThemeRevision;
}

// ---------------------------------------------------------------------------
// Palette authoring helpers
// ---------------------------------------------------------------------------

namespace
{
	/**
	 * Linear multipliers that approximate a Tailwind 500 -> 600 -> 700 step.
	 * Derived from the authored dark palette: #22C55E -> #16A34A -> #15803D.
	 */
	constexpr float DsHoverFactor = 0.62f;
	constexpr float DsPressFactor = 0.39f;

	FLinearColor Scaled(const FLinearColor& C, float Factor)
	{
		return FLinearColor(C.R * Factor, C.G * Factor, C.B * Factor, C.A);
	}

	FDsAccentRamp Ramp(uint32 Base, uint32 Hover, uint32 Press)
	{
		FDsAccentRamp R;
		R.Base = UDsTheme::Hex(Base);
		R.Hover = UDsTheme::Hex(Hover);
		R.Press = UDsTheme::Hex(Press);
		R.Soft = UDsTheme::Hex(Base, 0.16f);
		return R;
	}

	/** Derives hover / press / soft from a base color, for generated ramps. */
	FDsAccentRamp RampFromBase(const FLinearColor& Base)
	{
		FDsAccentRamp R;
		R.Base = Base;
		R.Hover = Scaled(Base, DsHoverFactor);
		R.Press = Scaled(Base, DsPressFactor);
		R.Soft = Base.CopyWithNewOpacity(0.16f);
		return R;
	}

	/** WCAG 2.1's floor for UI text and edges. Body text wants 4.5, AAA 7.0. */
	constexpr float DsMinUiContrast = 3.0f;

	/**
	 * The ink for an accent-filled control.
	 *
	 * Which of the two ink tokens reads on a saturated fill is a property of the
	 * palette, not of the design system: the built-ins pair dark ink with the
	 * light green primary and text-primary with the saturated blue/purple/red,
	 * and every one of those pairings clears 3:1. A palette that arrives from a
	 * design tool - or from the gallery's showcase shelf - has made no such
	 * promise, so fall back to the other ink when the preferred one fails the
	 * floor and the alternative does better.
	 *
	 * Judged on the rest fill alone. Hover and press are transient and the label
	 * must not change color underneath the cursor.
	 */
	FLinearColor ReadableInk(const FLinearColor& Fill, const FLinearColor& Preferred,
		const FLinearColor& Alternative)
	{
		const float PreferredRatio = UDsTheme::ContrastRatio(Preferred, Fill);
		if (PreferredRatio >= DsMinUiContrast)
		{
			return Preferred;
		}
		return UDsTheme::ContrastRatio(Alternative, Fill) > PreferredRatio ? Alternative : Preferred;
	}

	/**
	 * Walks a theme's parent chain, materializing each level before the one
	 * below it. Depth-capped and cycle-guarded so a mis-authored asset degrades
	 * to "ignores its parent" instead of hanging the editor.
	 */
	void MaterializeChain(UDsTheme* Theme, int32 Depth)
	{
		if (!Theme || !Theme->Parent || Theme->Parent == Theme)
		{
			return;
		}
		if (Depth >= 8)
		{
			UE_LOG(LogDsTheme, Warning,
				TEXT("Theme '%s' has a parent chain deeper than 8 (or a cycle); ")
				TEXT("inheritance stops here."), *GetNameSafe(Theme));
			return;
		}

		MaterializeChain(Theme->Parent, Depth + 1);

		const UClass* TokenClass = UDsTheme::StaticClass();
		static const FName ParentName = GET_MEMBER_NAME_CHECKED(UDsTheme, Parent);
		static const FName OverridesName = GET_MEMBER_NAME_CHECKED(UDsTheme, OverriddenTokens);

		for (TFieldIterator<FProperty> It(TokenClass); It; ++It)
		{
			FProperty* Property = *It;
			if (Property->GetOwnerClass() != TokenClass)
			{
				continue;
			}
			if (Property->HasAnyPropertyFlags(CPF_Transient))
			{
				continue;
			}

			const FName PropertyName = Property->GetFName();
			if (PropertyName == ParentName || PropertyName == OverridesName)
			{
				continue;
			}
			if (Theme->OverriddenTokens.Contains(PropertyName))
			{
				continue;
			}

			Property->CopyCompleteValue_InContainer(Theme, Theme->Parent);
		}
	}
}

// ---------------------------------------------------------------------------
// Construction and presets
// ---------------------------------------------------------------------------

UDsTheme::UDsTheme()
{
	// The class defaults ARE the dark theme; the CDO doubles as the ultimate
	// fallback theme, which is what makes the plugin work with zero assets.
	ApplyPreset(EDsThemePreset::Dark);
}

FLinearColor UDsTheme::Hex(uint32 RGB, float Alpha)
{
	FLinearColor C = FLinearColor::FromSRGBColor(FColor(
		static_cast<uint8>((RGB >> 16) & 0xFF),
		static_cast<uint8>((RGB >> 8) & 0xFF),
		static_cast<uint8>(RGB & 0xFF)));
	C.A = Alpha;
	return C;
}

void UDsTheme::ApplyPreset(EDsThemePreset Preset)
{
	const bool bDark = (Preset == EDsThemePreset::Dark || Preset == EDsThemePreset::DarkHighContrast);
	const bool bHighContrast =
		(Preset == EDsThemePreset::DarkHighContrast || Preset == EDsThemePreset::LightHighContrast);

	// Both palettes draw from Tailwind-derived color ramps; the warning
	// hover/press values extend the same amber ramp as the base.
	if (bDark)
	{
		Primary   = Ramp(0x22C55E, 0x16A34A, 0x15803D);
		Secondary = Ramp(0x3B82F6, 0x2563EB, 0x1D4ED8);
		Tertiary  = Ramp(0xA855F7, 0x9333EA, 0x7E22CE);
		Warning   = Ramp(0xF59E0B, 0xD97706, 0xB45309);
		Danger    = Ramp(0xEF4444, 0xDC2626, 0xB91C1C);

		TextPrimary   = Hex(0xF2F4F7);
		TextSecondary = Hex(0xA1A7B3);
		TextDisabled  = Hex(0x677085);
		TextOnAccent  = Hex(0x0B0F17);

		Background      = Hex(0x0B0F17);
		Surface         = Hex(0x131A24);
		SurfaceElevated = Hex(0x1A2330);
		SurfaceHover    = Hex(0x1F2937);
		BorderColor     = Hex(0x263041);
		BorderStrong    = Hex(0x364152);
		Overlay         = FLinearColor(0.0f, 0.0f, 0.0f, 0.6f);
	}
	else
	{
		Primary   = Ramp(0x16A34A, 0x15803D, 0x14532D);
		Secondary = Ramp(0x2563EB, 0x1D4ED8, 0x1E40AF);
		Tertiary  = Ramp(0x9333EA, 0x7E22CE, 0x6B21A8);
		Warning   = Ramp(0xD97706, 0xB45309, 0x92400E);
		Danger    = Ramp(0xDC2626, 0xB91C1C, 0x991B1B);

		TextPrimary   = Hex(0x0F172A);
		TextSecondary = Hex(0x475569);
		TextDisabled  = Hex(0x94A3B8);
		TextOnAccent  = Hex(0xFFFFFF);

		Background      = Hex(0xF8FAFC);
		Surface         = Hex(0xFFFFFF);
		SurfaceElevated = Hex(0xF1F5F9);
		SurfaceHover    = Hex(0xE2E8F0);
		BorderColor     = Hex(0xE2E8F0);
		BorderStrong    = Hex(0xCBD5E1);
		Overlay         = FLinearColor(0.0f, 0.0f, 0.0f, 0.5f);
	}

	if (bHighContrast)
	{
		// AAA text contrast and borders you can actually see. Surfaces keep
		// their tiers so depth still reads; only the separations get louder.
		if (bDark)
		{
			TextPrimary   = Hex(0xFFFFFF);
			TextSecondary = Hex(0xD4DAE3);
			TextDisabled  = Hex(0x8B93A3);
			BorderColor   = Hex(0x4A5568);
			BorderStrong  = Hex(0x7A8699);
			Background    = Hex(0x05070C);
		}
		else
		{
			TextPrimary   = Hex(0x000000);
			TextSecondary = Hex(0x2B3543);
			TextDisabled  = Hex(0x62708A);
			BorderColor   = Hex(0x94A3B8);
			BorderStrong  = Hex(0x4B5A70);
			Background    = Hex(0xFFFFFF);
			Surface       = Hex(0xFFFFFF);
		}
	}

	// Focus must stay visible on every surface AND on every accent-filled
	// control, so it is its own token rather than an alias of Primary.
	FocusRing = bDark ? Hex(0x8AB4FF) : Hex(0x1D4ED8);

	KnobFill = FLinearColor::White;
	KnobRing = FLinearColor(0.0f, 0.0f, 0.0f, 0.15f);

	// Rarity reads the same in both moods.
	RarityCommon    = Hex(0x22C55E);
	RarityRare      = Hex(0x3B82F6);
	RarityEpic      = Hex(0xA855F7);
	RarityLegendary = Hex(0xF59E0B);

	// Geometry and motion are identical in both moods: turning the lights on
	// does not make a button a different size.
	H1      = FDsTypeRole(26.0f, EDsFontWeight::Bold);
	H2      = FDsTypeRole(20.0f, EDsFontWeight::Bold);
	H3      = FDsTypeRole(16.0f, EDsFontWeight::SemiBold);
	Body1   = FDsTypeRole(13.0f, EDsFontWeight::Regular);
	Body2   = FDsTypeRole(11.0f, EDsFontWeight::Regular);
	Caption = FDsTypeRole(11.0f, EDsFontWeight::Medium, 45); // ~0.5px tracking at 11px
	Label   = FDsTypeRole(100.0f, EDsFontWeight::Bold); // a percentage: controls size their own labels
	TextScale = 1.0f;

	TextShadow = FLinearColor(0.0f, 0.0f, 0.0f, 0.6f);

	RadiusXS = 4.0f;
	RadiusSM = 6.0f;
	RadiusMD = 8.0f;
	RadiusLG = 12.0f;
	RadiusXL = 16.0f;

	Space1 = 4.0f;
	Space2 = 8.0f;
	Space3 = 12.0f;
	Space4 = 16.0f;
	Space5 = 20.0f;
	Space6 = 24.0f;
	Space8 = 32.0f;

	BorderThin = 1.0f;
	BorderRegular = 2.0f;

	Metrics = FDsMetrics();
	if (bHighContrast)
	{
		Metrics.FocusRingWidth = 3.0f;
	}

	Density = EDsDensity::Comfortable;
	ScaleMultiplier = 1.0f;
	bEnforceMinTouchTarget = false;

	MotionFast = 0.12f;
	MotionMedium = 0.2f;
	bReducedMotion = false;

	SeedVariantRegistries();
	RefreshDerived();
}

void UDsTheme::ApplyColorVision(EDsColorVision Vision)
{
	if (Vision == EDsColorVision::Normal)
	{
		return;
	}

	// Okabe-Ito, the palette designed to stay separable under the common
	// dichromacies. This is a sound starting point, not a substitute for
	// testing with your own content - and color is never the only signal a
	// design system should carry, which is why badges have icons and text.
	uint32 Success = 0x009E73; // bluish green
	uint32 Info    = 0x0072B2; // blue
	uint32 Special = 0xCC79A7; // reddish purple
	uint32 Caution = 0xE69F00; // orange
	uint32 Stop    = 0xD55E00; // vermillion

	if (Vision == EDsColorVision::Tritanopia)
	{
		// Blue-yellow confusion: move the informational hue off blue and pull
		// the two alert hues apart along the red axis instead.
		Success = 0x009E73;
		Info    = 0xCC79A7;
		Special = 0x7B3294;
		Caution = 0xE69F00;
		Stop    = 0xB2182B;
	}

	Primary   = RampFromBase(Hex(Success));
	Secondary = RampFromBase(Hex(Info));
	Tertiary  = RampFromBase(Hex(Special));
	Warning   = RampFromBase(Hex(Caution));
	Danger    = RampFromBase(Hex(Stop));

	// Rarity is meaning carried purely by color, so it needs the same treatment.
	RarityCommon    = Hex(Success);
	RarityRare      = Hex(Info);
	RarityEpic      = Hex(Special);
	RarityLegendary = Hex(Caution);

	SeedVariantRegistries();
}

void UDsTheme::GenerateRampsFromBaseColors()
{
	Primary   = RampFromBase(Primary.Base);
	Secondary = RampFromBase(Secondary.Base);
	Tertiary  = RampFromBase(Tertiary.Base);
	Warning   = RampFromBase(Warning.Base);
	Danger    = RampFromBase(Danger.Base);

	SeedVariantRegistries();

#if WITH_EDITOR
	Modify();
	MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Primary));
	MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Secondary));
	MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Tertiary));
	MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Warning));
	MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Danger));
#endif
	FDsThemeEvents::RequestBroadcast();
}

void UDsTheme::SeedVariantRegistries()
{
	SeedButtonVariants();
	SeedBadgeVariants();
}

void UDsTheme::SeedButtonVariants()
{
	// Add() overwrites the built-in keys and leaves anything a project registered
	// under its own name in place: re-deriving from the accents must never delete
	// authored data.
	auto Filled = [this](const FDsAccentRamp& R, const FLinearColor& Ink)
	{
		FDsButtonVariantTokens V;
		V.Fill = R.Base;
		V.FillHover = R.Hover;
		V.FillPress = R.Press;
		V.FillDisabled = SurfaceElevated;
		V.Ink = V.InkHover = V.InkPress = ReadableInk(R.Base, Ink,
			Ink.Equals(TextOnAccent) ? TextPrimary : TextOnAccent);
		V.InkDisabled = TextDisabled;
		V.Outline = V.OutlineHover = V.OutlinePress = FLinearColor::Transparent;
		return V;
	};

	// Primary green is light enough to carry dark ink; the saturated
	// blue/purple/red fills keep text-primary. Both built-in palettes clear the
	// 3:1 floor on every one of these, so ReadableInk changes nothing here - it
	// is there for the palettes that did not come from this file.
	ButtonVariants.Add(TEXT("primary"), Filled(Primary, TextOnAccent));
	ButtonVariants.Add(TEXT("secondary"), Filled(Secondary, TextPrimary));
	ButtonVariants.Add(TEXT("tertiary"), Filled(Tertiary, TextPrimary));
	ButtonVariants.Add(TEXT("danger"), Filled(Danger, TextPrimary));

	{
		FDsButtonVariantTokens Ghost;
		Ghost.Fill = FLinearColor::Transparent;
		Ghost.FillHover = SurfaceElevated;
		Ghost.FillPress = Surface;
		Ghost.FillDisabled = FLinearColor::Transparent;
		Ghost.Ink = Ghost.InkHover = Ghost.InkPress = TextPrimary;
		Ghost.InkDisabled = TextDisabled;
		Ghost.Outline = BorderColor;
		Ghost.OutlineHover = BorderStrong;
		Ghost.OutlinePress = BorderStrong;
		ButtonVariants.Add(TEXT("ghost"), Ghost);
	}

	{
		// ds-btn--icon: neutral square chrome regardless of the color variant.
		FDsButtonVariantTokens Icon;
		Icon.Fill = SurfaceElevated;
		Icon.FillHover = SurfaceHover;
		Icon.FillPress = SurfaceHover;
		Icon.FillDisabled = SurfaceElevated;
		Icon.Ink = Icon.InkHover = Icon.InkPress = TextPrimary;
		Icon.InkDisabled = TextDisabled;
		Icon.Outline = BorderColor;
		Icon.OutlineHover = BorderStrong;
		Icon.OutlinePress = BorderStrong;
		ButtonVariants.Add(TEXT("icon"), Icon);
	}

	{
		// ds-btn--icon-danger: soft red fill, red border, red glyph.
		FDsButtonVariantTokens IconDanger;
		IconDanger.Fill = IconDanger.FillHover = IconDanger.FillPress = Danger.Soft;
		IconDanger.FillDisabled = SurfaceElevated;
		IconDanger.Ink = Danger.Base;
		IconDanger.InkHover = Danger.Hover;
		IconDanger.InkPress = Danger.Press;
		IconDanger.InkDisabled = TextDisabled;
		IconDanger.Outline = Danger.Base;
		IconDanger.OutlineHover = Danger.Hover;
		IconDanger.OutlinePress = Danger.Press;
		ButtonVariants.Add(TEXT("icon.danger"), IconDanger);
	}
}

void UDsTheme::SeedBadgeVariants()
{
	auto Badge = [this](const FDsAccentRamp& R, const FLinearColor& SolidInk)
	{
		FDsBadgeVariantTokens B;
		B.SoftFill = R.Soft;
		B.SoftInk = R.Base;
		B.SolidFill = R.Base;
		B.SolidInk = ReadableInk(R.Base, SolidInk,
			SolidInk.Equals(TextOnAccent) ? TextPrimary : TextOnAccent);
		B.Outline = R.Base;
		return B;
	};

	{
		FDsBadgeVariantTokens Neutral;
		Neutral.SoftFill = SurfaceElevated;
		Neutral.SoftInk = TextSecondary;
		Neutral.SolidFill = SurfaceHover;
		Neutral.SolidInk = TextPrimary;
		Neutral.Outline = BorderColor;
		BadgeVariants.Add(TEXT("neutral"), Neutral);
	}
	BadgeVariants.Add(TEXT("success"), Badge(Primary, TextOnAccent));
	BadgeVariants.Add(TEXT("info"), Badge(Secondary, TextPrimary));
	BadgeVariants.Add(TEXT("special"), Badge(Tertiary, TextPrimary));
	BadgeVariants.Add(TEXT("warning"), Badge(Warning, TextPrimary));
	BadgeVariants.Add(TEXT("danger"), Badge(Danger, TextPrimary));
}

void UDsTheme::ApplyDarkPreset()
{
	ApplyPreset(EDsThemePreset::Dark);
#if WITH_EDITOR
	Modify();
#endif
	FDsThemeEvents::RequestBroadcast();
}

void UDsTheme::ApplyLightPreset()
{
	ApplyPreset(EDsThemePreset::Light);
#if WITH_EDITOR
	Modify();
#endif
	FDsThemeEvents::RequestBroadcast();
}

void UDsTheme::ApplyDarkHighContrastPreset()
{
	ApplyPreset(EDsThemePreset::DarkHighContrast);
#if WITH_EDITOR
	Modify();
#endif
	FDsThemeEvents::RequestBroadcast();
}

void UDsTheme::ApplyLightHighContrastPreset()
{
	ApplyPreset(EDsThemePreset::LightHighContrast);
#if WITH_EDITOR
	Modify();
#endif
	FDsThemeEvents::RequestBroadcast();
}

void UDsTheme::ClearOverrides()
{
	OverriddenTokens.Reset();
#if WITH_EDITOR
	Modify();
#endif
	MaterializeFromParent();
	FDsThemeEvents::RequestBroadcast();
}

void UDsTheme::MarkTokenOverridden(FName PropertyName)
{
	OverriddenTokens.Add(PropertyName);
}

bool UDsTheme::IsTokenAuthoredInChain(FName PropertyName) const
{
	// Same depth cap and cycle guard as MaterializeChain: a mis-authored asset
	// degrades to "ignores its parent" rather than hanging the editor.
	const UDsTheme* Theme = this;
	for (int32 Depth = 0; Theme && Depth < 8; ++Depth)
	{
		if (Theme->OverriddenTokens.Contains(PropertyName))
		{
			return true;
		}
		if (Theme->Parent == Theme)
		{
			break;
		}
		Theme = Theme->Parent;
	}
	return false;
}

void UDsTheme::MaterializeFromParent()
{
	MaterializeChain(this, 0);
	RefreshDerived();
}

void UDsTheme::RefreshDerived()
{
	ResolvedFont = nullptr;
	if (!FontFamily.IsNull())
	{
		// Prefer an already-loaded font; only pay for a synchronous load when
		// we are not inside the loader ourselves (PostLoad can run there). That
		// is not the question IsAsyncLoading() answers: it is true while anything
		// at all is being streamed, so a theme set at start-up kept the engine's
		// font for every widget built until the queue ran dry.
		const bool bInsideLoader = IsInAsyncLoadingThread() || FUObjectThreadContext::Get().IsRoutingPostLoad;
		ResolvedFont = FontFamily.Get();
		if (!ResolvedFont && !bInsideLoader)
		{
			ResolvedFont = FontFamily.LoadSynchronous();
		}
	}

	// The variant registries are tier-3 tokens *derived* from tier-2 ones, so any
	// write to an accent, a surface, or a text color leaves them stale - which is
	// how a re-themed palette used to reach every card and label on screen while
	// every button kept the colors of the preset it started from. Re-derive here,
	// which puts it on the tail of ApplyPreset, MaterializeFromParent, a details
	// panel edit, and a token import alike.
	//
	// A registry the theme (or an ancestor) authors is left alone: editing one
	// entry in the details panel marks the whole map overridden, and from then on
	// it is authored data that materialization must not overwrite.
	static const FName ButtonVariantsName = GET_MEMBER_NAME_CHECKED(UDsTheme, ButtonVariants);
	static const FName BadgeVariantsName = GET_MEMBER_NAME_CHECKED(UDsTheme, BadgeVariants);

	if (ButtonVariants.IsEmpty() || !IsTokenAuthoredInChain(ButtonVariantsName))
	{
		SeedButtonVariants();
	}
	if (BadgeVariants.IsEmpty() || !IsTokenAuthoredInChain(BadgeVariantsName))
	{
		SeedBadgeVariants();
	}
}

// ---------------------------------------------------------------------------
// Accessors
// ---------------------------------------------------------------------------

const FDsAccentRamp& UDsTheme::GetAccent(EDsAccent Accent) const
{
	switch (Accent)
	{
	case EDsAccent::Secondary: return Secondary;
	case EDsAccent::Tertiary: return Tertiary;
	case EDsAccent::Warning: return Warning;
	case EDsAccent::Danger: return Danger;
	case EDsAccent::Primary:
	default: return Primary;
	}
}

const FDsTypeRole& UDsTheme::GetTypeRole(EDsTextRole Role) const
{
	switch (Role)
	{
	case EDsTextRole::H1: return H1;
	case EDsTextRole::H2: return H2;
	case EDsTextRole::H3: return H3;
	case EDsTextRole::Body2: return Body2;
	case EDsTextRole::Caption: return Caption;
	case EDsTextRole::Body1:
	default: return Body1;
	}
}

FLinearColor UDsTheme::GetRarityColor(EDsRarity Rarity) const
{
	switch (Rarity)
	{
	case EDsRarity::Rare: return RarityRare;
	case EDsRarity::Epic: return RarityEpic;
	case EDsRarity::Legendary: return RarityLegendary;
	case EDsRarity::Common:
	default: return RarityCommon;
	}
}

FLinearColor UDsTheme::GetSeverityColor(EDsSeverity Severity) const
{
	switch (Severity)
	{
	case EDsSeverity::Success: return Primary.Base;
	case EDsSeverity::Warning: return Warning.Base;
	case EDsSeverity::Danger: return Danger.Base;
	case EDsSeverity::Info:
	default: return Secondary.Base;
	}
}

float UDsTheme::GetRadius(EDsRadius Radius) const
{
	// Radii deliberately do not scale with density: a compact button should be
	// shorter, not squarer. Scale them in the theme if you want that.
	switch (Radius)
	{
	case EDsRadius::XS: return RadiusXS;
	case EDsRadius::SM: return RadiusSM;
	case EDsRadius::LG: return RadiusLG;
	case EDsRadius::XL: return RadiusXL;
	case EDsRadius::MD:
	default: return RadiusMD;
	}
}

float UDsTheme::GetRawSpace(EDsSpace Space) const
{
	switch (Space)
	{
	case EDsSpace::S1: return Space1;
	case EDsSpace::S2: return Space2;
	case EDsSpace::S3: return Space3;
	case EDsSpace::S5: return Space5;
	case EDsSpace::S6: return Space6;
	case EDsSpace::S8: return Space8;
	case EDsSpace::S4:
	default: return Space4;
	}
}

float UDsTheme::GetSpace(EDsSpace Space) const
{
	return GetRawSpace(Space) * GetDensityScale();
}

float UDsTheme::GetDensityScale() const
{
	float DensityFactor = 1.0f;
	switch (Density)
	{
	case EDsDensity::Compact: DensityFactor = 0.875f; break;
	case EDsDensity::Spacious: DensityFactor = 1.125f; break;
	case EDsDensity::Comfortable:
	default: break;
	}
	return DensityFactor * FMath::Max(ScaleMultiplier, 0.01f);
}

float UDsTheme::ScaleMetric(float RawValue) const
{
	return RawValue * GetDensityScale();
}

float UDsTheme::GetControlHeight(EDsControlSize Size) const
{
	float Raw = Metrics.ControlHeightMedium;
	switch (Size)
	{
	case EDsControlSize::Small: Raw = Metrics.ControlHeightSmall; break;
	case EDsControlSize::Large: Raw = Metrics.ControlHeightLarge; break;
	case EDsControlSize::XLarge: Raw = Metrics.ControlHeightXLarge; break;
	case EDsControlSize::Medium:
	default: break;
	}

	const float Scaled = Raw * GetDensityScale();
	return bEnforceMinTouchTarget ? FMath::Max(Scaled, Metrics.MinTouchTarget) : Scaled;
}

float UDsTheme::GetIconSize(EDsIconSize Size) const
{
	float Raw = Metrics.IconMD;
	switch (Size)
	{
	case EDsIconSize::XS: Raw = Metrics.IconXS; break;
	case EDsIconSize::SM: Raw = Metrics.IconSM; break;
	case EDsIconSize::LG: Raw = Metrics.IconLG; break;
	case EDsIconSize::XL: Raw = Metrics.IconXL; break;
	case EDsIconSize::XXL: Raw = Metrics.IconXXL; break;
	case EDsIconSize::MD:
	default: break;
	}
	return Raw * GetDensityScale();
}

float UDsTheme::GetMotionFast() const
{
	return bReducedMotion ? 0.0f : MotionFast;
}

float UDsTheme::GetMotionMedium() const
{
	return bReducedMotion ? 0.0f : MotionMedium;
}

FLinearColor UDsTheme::GetColorToken(FName TokenName, FLinearColor Fallback) const
{
	if (const FLinearColor* Found = ExtraColors.Find(TokenName))
	{
		return *Found;
	}
	if (const FLinearColor* Found = Primitives.Find(TokenName))
	{
		return *Found;
	}
	return Fallback;
}

float UDsTheme::GetMetricToken(FName TokenName, float Fallback) const
{
	if (const float* Found = ExtraMetrics.Find(TokenName))
	{
		return *Found * GetDensityScale();
	}
	return Fallback;
}

FLinearColor UDsTheme::GetPrimitive(FName TokenName, FLinearColor Fallback) const
{
	if (const FLinearColor* Found = Primitives.Find(TokenName))
	{
		return *Found;
	}
	return Fallback;
}

const FDsButtonVariantTokens& UDsTheme::GetButtonVariant(FName VariantName) const
{
	if (const FDsButtonVariantTokens* Found = ButtonVariants.Find(VariantName))
	{
		return *Found;
	}
	if (const FDsButtonVariantTokens* Fallback = ButtonVariants.Find(TEXT("primary")))
	{
		return *Fallback;
	}
	static const FDsButtonVariantTokens Empty;
	return Empty;
}

const FDsBadgeVariantTokens& UDsTheme::GetBadgeVariant(FName VariantName) const
{
	if (const FDsBadgeVariantTokens* Found = BadgeVariants.Find(VariantName))
	{
		return *Found;
	}
	if (const FDsBadgeVariantTokens* Fallback = BadgeVariants.Find(TEXT("neutral")))
	{
		return *Fallback;
	}
	static const FDsBadgeVariantTokens Empty;
	return Empty;
}

FName UDsTheme::VariantName(EDsButtonVariant Variant)
{
	switch (Variant)
	{
	case EDsButtonVariant::Secondary: return TEXT("secondary");
	case EDsButtonVariant::Tertiary: return TEXT("tertiary");
	case EDsButtonVariant::Ghost: return TEXT("ghost");
	case EDsButtonVariant::Danger: return TEXT("danger");
	case EDsButtonVariant::Primary:
	default: return TEXT("primary");
	}
}

FName UDsTheme::VariantName(EDsBadgeVariant Variant)
{
	switch (Variant)
	{
	case EDsBadgeVariant::Success: return TEXT("success");
	case EDsBadgeVariant::Info: return TEXT("info");
	case EDsBadgeVariant::Special: return TEXT("special");
	case EDsBadgeVariant::Warning: return TEXT("warning");
	case EDsBadgeVariant::Danger: return TEXT("danger");
	case EDsBadgeVariant::Neutral:
	default: return TEXT("neutral");
	}
}

namespace
{
	/** FreeType shears by a ratio, not an angle: how far a point moves for each unit it stands above the baseline. */
	float SkewOf(const FDsTypeRole& Type)
	{
		return FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Type.Slant, -30.0f, 30.0f)));
	}
}

FSlateFontInfo UDsTheme::MakeFontInfo(EDsTextRole Role) const
{
	const FDsTypeRole& R = GetTypeRole(Role);
	FSlateFontInfo Info = MakeFontInfo(R.Size, R.Weight, R.LetterSpacing);
	Info.SkewAmount = SkewOf(R);
	return Info;
}

FSlateFontInfo UDsTheme::MakeLabelFont(float ControlSize, int32 LetterSpacing) const
{
	FSlateFontInfo Info = MakeFontInfo(ControlSize * Label.Size / 100.0f, Label.Weight,
		Label.LetterSpacing + LetterSpacing);
	Info.SkewAmount = SkewOf(Label);
	return Info;
}

FSlateFontInfo UDsTheme::MakeFontInfo(float Size, EDsFontWeight Weight, int32 LetterSpacing) const
{
	static const TCHAR* WeightNames[] =
	{
		TEXT("Light"), TEXT("Regular"), TEXT("Medium"),
		TEXT("SemiBold"), TEXT("Bold"), TEXT("Black")
	};
	const TCHAR* WeightName = WeightNames[FMath::Clamp(
		static_cast<int32>(Weight), 0, static_cast<int32>(UE_ARRAY_COUNT(WeightNames)) - 1)];

	const float ScaledSize = FMath::Max(Size * FMath::Max(TextScale, 0.1f), 1.0f);

	const UFont* Font = ResolvedFont;
	if (!Font && !FontFamily.IsNull())
	{
		// Safety net for themes mutated from code without a RefreshDerived call.
		// Costs one synchronous load, once, ever.
		const_cast<UDsTheme*>(this)->RefreshDerived();
		Font = ResolvedFont;
	}

	FSlateFontInfo Info;
	if (Font)
	{
		Info = FSlateFontInfo(Font, ScaledSize, FName(WeightName));
	}
	else
	{
		// The engine's built-in Roboto composite has no "SemiBold" face; Bold is
		// the closest honest weight until a real font family is assigned.
		if (Weight == EDsFontWeight::SemiBold)
		{
			WeightName = TEXT("Bold");
		}
		Info = FCoreStyle::GetDefaultFontStyle(FName(WeightName), ScaledSize);
	}

	Info.LetterSpacing = LetterSpacing;
	return Info;
}

// ---------------------------------------------------------------------------
// Resolution
// ---------------------------------------------------------------------------

const UDsTheme* UDsTheme::ResolveForPlayer(const ULocalPlayer* LocalPlayer)
{
	if (LocalPlayer)
	{
		if (const UDsPlayerThemeSubsystem* PlayerThemes =
			LocalPlayer->GetSubsystem<UDsPlayerThemeSubsystem>())
		{
			if (const UDsTheme* Theme = PlayerThemes->GetPlayerTheme())
			{
				return Theme;
			}
		}
	}
	return nullptr;
}

const UDsTheme* UDsTheme::Resolve(const UObject* WorldContext)
{
	// 0) A per-local-player override, so split-screen players can run
	//    different palettes (one colorblind, one not).
	if (const UUserWidget* AsWidget = Cast<UUserWidget>(WorldContext))
	{
		if (const UDsTheme* Theme = ResolveForPlayer(AsWidget->GetOwningLocalPlayer()))
		{
			return Theme;
		}
	}
	else if (const UWidget* AsChild = Cast<UWidget>(WorldContext))
	{
		if (const UUserWidget* Owner = AsChild->GetTypedOuter<UUserWidget>())
		{
			if (const UDsTheme* Theme = ResolveForPlayer(Owner->GetOwningLocalPlayer()))
			{
				return Theme;
			}
		}
	}

	// 1) The running game instance's active theme.
	if (WorldContext && GEngine)
	{
		if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull))
		{
			if (const UGameInstance* GameInstance = World->GetGameInstance())
			{
				if (const UDsThemeSubsystem* Subsystem = GameInstance->GetSubsystem<UDsThemeSubsystem>())
				{
					if (const UDsTheme* Theme = Subsystem->GetActiveTheme())
					{
						return Theme;
					}
				}
			}
		}
	}

	// 2) The project default from settings (also the editor / UMG-designer path).
	if (const UDsSettings* Settings = GetDefault<UDsSettings>())
	{
		if (!Settings->DefaultTheme.IsNull())
		{
			if (const UDsTheme* Theme = Settings->DefaultTheme.LoadSynchronous())
			{
				return Theme;
			}
		}
	}

	// 3) The class defaults - the built-in dark palette. Never null.
	return GetDefault<UDsTheme>();
}

UDsTheme* UDsTheme::MakeAccessibilityLayer(UObject* Outer, const UDsTheme* Source,
	bool bInReducedMotion, float InTextScale, EDsDensity InDensity, EDsColorVision ColorVision)
{
	const bool bIsDefault =
		!bInReducedMotion &&
		FMath::IsNearlyEqual(InTextScale, 1.0f) &&
		InDensity == EDsDensity::Comfortable &&
		ColorVision == EDsColorVision::Normal;
	if (bIsDefault || !Outer)
	{
		return nullptr;
	}

	UDsTheme* Layer = NewObject<UDsTheme>(Outer, NAME_None, RF_Transient);
	Layer->Parent = const_cast<UDsTheme*>(Source);

	Layer->bReducedMotion = bInReducedMotion;
	Layer->TextScale = FMath::Clamp(InTextScale, 0.5f, 2.0f);
	Layer->Density = InDensity;

	Layer->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, bReducedMotion));
	Layer->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, TextScale));
	Layer->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Density));

	Layer->MaterializeFromParent();

	if (ColorVision != EDsColorVision::Normal)
	{
		// Re-mapping accents has to happen after materialization, and the
		// results must then be pinned or the next materialize would undo them.
		Layer->ApplyColorVision(ColorVision);
		static const FName Pinned[] =
		{
			GET_MEMBER_NAME_CHECKED(UDsTheme, Primary),
			GET_MEMBER_NAME_CHECKED(UDsTheme, Secondary),
			GET_MEMBER_NAME_CHECKED(UDsTheme, Tertiary),
			GET_MEMBER_NAME_CHECKED(UDsTheme, Warning),
			GET_MEMBER_NAME_CHECKED(UDsTheme, Danger),
			GET_MEMBER_NAME_CHECKED(UDsTheme, RarityCommon),
			GET_MEMBER_NAME_CHECKED(UDsTheme, RarityRare),
			GET_MEMBER_NAME_CHECKED(UDsTheme, RarityEpic),
			GET_MEMBER_NAME_CHECKED(UDsTheme, RarityLegendary),
			GET_MEMBER_NAME_CHECKED(UDsTheme, ButtonVariants),
			GET_MEMBER_NAME_CHECKED(UDsTheme, BadgeVariants),
		};
		for (const FName& Name : Pinned)
		{
			Layer->MarkTokenOverridden(Name);
		}
	}

	return Layer;
}

float UDsTheme::ContrastRatio(FLinearColor A, FLinearColor B)
{
	// WCAG 2.1 relative luminance. FLinearColor is already linearized, which is
	// exactly the space the formula wants - no sRGB decode needed here.
	auto Luminance = [](const FLinearColor& C)
	{
		return 0.2126f * FMath::Max(C.R, 0.0f)
			+ 0.7152f * FMath::Max(C.G, 0.0f)
			+ 0.0722f * FMath::Max(C.B, 0.0f);
	};

	const float L1 = Luminance(A);
	const float L2 = Luminance(B);
	const float Lighter = FMath::Max(L1, L2);
	const float Darker = FMath::Min(L1, L2);
	return (Lighter + 0.05f) / (Darker + 0.05f);
}

// ---------------------------------------------------------------------------
// UObject
// ---------------------------------------------------------------------------

void UDsTheme::PostLoad()
{
	Super::PostLoad();
	MaterializeFromParent();
}

#if WITH_EDITOR
void UDsTheme::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	static const FName ParentName = GET_MEMBER_NAME_CHECKED(UDsTheme, Parent);
	static const FName OverridesName = GET_MEMBER_NAME_CHECKED(UDsTheme, OverriddenTokens);

	// The outermost property is the token; MemberProperty is what the details
	// panel calls the struct a nested edit lives in (Primary.Hover -> Primary).
	const FProperty* Member = PropertyChangedEvent.MemberProperty;
	const FName MemberName = Member ? Member->GetFName() : PropertyChangedEvent.GetPropertyName();

	if (MemberName != NAME_None && MemberName != ParentName && MemberName != OverridesName)
	{
		// Editing a token in the details panel is what marks it authored here
		// rather than inherited - no per-property override checkbox needed.
		MarkTokenOverridden(MemberName);
	}

	MaterializeFromParent();

	// Live retheme: every Ds widget currently on screen (designer included)
	// re-resolves its style. Coalesced, so a color-picker drag is one restyle.
	FDsThemeEvents::RequestBroadcast();
}
#endif
