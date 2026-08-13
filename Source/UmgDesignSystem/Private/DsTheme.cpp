// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsTheme.h"

#include "DsSettings.h"
#include "DsThemeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"

FSimpleMulticastDelegate FDsThemeEvents::OnThemeChanged;

namespace
{
	FDsAccentRamp Ramp(uint32 Base, uint32 Hover, uint32 Press)
	{
		FDsAccentRamp R;
		R.Base = UDsTheme::Hex(Base);
		R.Hover = UDsTheme::Hex(Hover);
		R.Press = UDsTheme::Hex(Press);
		R.Soft = UDsTheme::Hex(Base, 0.16f);
		return R;
	}
}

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
	// Both palettes draw from Tailwind-derived color ramps; the warning
	// hover/press values extend the same amber ramp as the base.
	if (Preset == EDsThemePreset::Dark)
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

	MotionFast = 0.12f;
	MotionMedium = 0.2f;
}

void UDsTheme::ApplyDarkPreset()
{
	ApplyPreset(EDsThemePreset::Dark);
#if WITH_EDITOR
	Modify();
	FDsThemeEvents::OnThemeChanged.Broadcast();
#endif
}

void UDsTheme::ApplyLightPreset()
{
	ApplyPreset(EDsThemePreset::Light);
#if WITH_EDITOR
	Modify();
	FDsThemeEvents::OnThemeChanged.Broadcast();
#endif
}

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

float UDsTheme::GetRadius(EDsRadius Radius) const
{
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

float UDsTheme::GetSpace(EDsSpace Space) const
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

FSlateFontInfo UDsTheme::MakeFontInfo(EDsTextRole Role) const
{
	const FDsTypeRole& R = GetTypeRole(Role);
	return MakeFontInfo(R.Size, R.Weight, R.LetterSpacing);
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

	FSlateFontInfo Info;
	if (const UFont* Font = FontFamily.IsNull() ? nullptr : FontFamily.LoadSynchronous())
	{
		Info = FSlateFontInfo(Font, Size, FName(WeightName));
	}
	else
	{
		// The engine's built-in Roboto composite has no "SemiBold" face; Bold is
		// the closest honest weight until a real font family is assigned.
		if (Weight == EDsFontWeight::SemiBold)
		{
			WeightName = TEXT("Bold");
		}
		Info = FCoreStyle::GetDefaultFontStyle(FName(WeightName), Size);
	}

	Info.LetterSpacing = LetterSpacing;
	return Info;
}

const UDsTheme* UDsTheme::Resolve(const UObject* WorldContext)
{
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

#if WITH_EDITOR
void UDsTheme::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Live retheme: every Ds widget currently on screen (designer included)
	// re-resolves its style when any token changes.
	FDsThemeEvents::OnThemeChanged.Broadcast();
}
#endif
