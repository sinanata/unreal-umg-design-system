// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsStyleLibrary.h"

#include "DsStyles.h"
#include "DsTheme.h"

namespace
{
	/** Blueprint can hand us a null theme; the CDO is the honest fallback. */
	const UDsTheme& ThemeOrDefault(const UDsTheme* Theme)
	{
		return Theme ? *Theme : *GetDefault<UDsTheme>();
	}

	TArray<FString> NamesToOptions(const TArray<FName>& Names)
	{
		TArray<FString> Options;
		Options.Reserve(Names.Num() + 1);
		Options.Add(TEXT("None"));
		for (const FName& Name : Names)
		{
			Options.Add(Name.ToString());
		}
		return Options;
	}
}

const UDsTheme* UDsStyleLibrary::GetResolvedTheme(const UObject* WorldContextObject)
{
	return UDsTheme::Resolve(WorldContextObject);
}

// ---------------------------------------------------------------------------
// Tokens
// ---------------------------------------------------------------------------

FLinearColor UDsStyleLibrary::GetAccentColor(const UDsTheme* Theme, EDsAccent Accent)
{
	return ThemeOrDefault(Theme).GetAccent(Accent).Base;
}

FLinearColor UDsStyleLibrary::GetTextColor(const UDsTheme* Theme, EDsTextRole Role, EDsTextTone Tone)
{
	return FDsStyles::GetTextToneColor(ThemeOrDefault(Theme), Role, Tone);
}

FLinearColor UDsStyleLibrary::GetSurfaceColor(const UDsTheme* Theme, EDsSurfaceTier Tier)
{
	return FDsStyles::GetSurfaceColor(ThemeOrDefault(Theme), Tier);
}

FLinearColor UDsStyleLibrary::GetRarityColor(const UDsTheme* Theme, EDsRarity Rarity)
{
	return ThemeOrDefault(Theme).GetRarityColor(Rarity);
}

FLinearColor UDsStyleLibrary::GetSeverityColor(const UDsTheme* Theme, EDsSeverity Severity)
{
	return ThemeOrDefault(Theme).GetSeverityColor(Severity);
}

float UDsStyleLibrary::GetSpace(const UDsTheme* Theme, EDsSpace Space)
{
	return ThemeOrDefault(Theme).GetSpace(Space);
}

float UDsStyleLibrary::GetRadius(const UDsTheme* Theme, EDsRadius Radius)
{
	return ThemeOrDefault(Theme).GetRadius(Radius);
}

float UDsStyleLibrary::GetControlHeight(const UDsTheme* Theme, EDsControlSize Size)
{
	return ThemeOrDefault(Theme).GetControlHeight(Size);
}

float UDsStyleLibrary::GetIconSize(const UDsTheme* Theme, EDsIconSize Size)
{
	return ThemeOrDefault(Theme).GetIconSize(Size);
}

FSlateFontInfo UDsStyleLibrary::GetFont(const UDsTheme* Theme, EDsTextRole Role)
{
	return ThemeOrDefault(Theme).MakeFontInfo(Role);
}

// ---------------------------------------------------------------------------
// Styles
// ---------------------------------------------------------------------------

FButtonStyle UDsStyleLibrary::MakeButtonStyle(const UDsTheme* Theme, EDsButtonVariant Variant,
	bool bIconOnly)
{
	return FDsStyles::MakeButtonStyle(ThemeOrDefault(Theme), Variant, bIconOnly);
}

FButtonStyle UDsStyleLibrary::MakeButtonStyleByName(const UDsTheme* Theme, FName VariantName)
{
	return FDsStyles::MakeButtonStyle(ThemeOrDefault(Theme), VariantName);
}

FTextBlockStyle UDsStyleLibrary::MakeTextStyle(const UDsTheme* Theme, EDsTextRole Role,
	EDsTextTone Tone)
{
	return FDsStyles::MakeTextStyle(ThemeOrDefault(Theme), Role, Tone);
}

FEditableTextBoxStyle UDsStyleLibrary::MakeTextBoxStyle(const UDsTheme* Theme)
{
	return FDsStyles::MakeTextBoxStyle(ThemeOrDefault(Theme));
}

FSliderStyle UDsStyleLibrary::MakeSliderStyle(const UDsTheme* Theme)
{
	return FDsStyles::MakeSliderStyle(ThemeOrDefault(Theme));
}

FProgressBarStyle UDsStyleLibrary::MakeProgressBarStyle(const UDsTheme* Theme, EDsAccent Accent,
	float BarHeight)
{
	return FDsStyles::MakeProgressBarStyle(ThemeOrDefault(Theme), Accent,
		BarHeight > 0.0f ? BarHeight : -1.0f);
}

FScrollBarStyle UDsStyleLibrary::MakeScrollBarStyle(const UDsTheme* Theme)
{
	return FDsStyles::MakeScrollBarStyle(ThemeOrDefault(Theme));
}

FComboBoxStyle UDsStyleLibrary::MakeComboBoxStyle(const UDsTheme* Theme)
{
	return FDsStyles::MakeComboBoxStyle(ThemeOrDefault(Theme));
}

FSlateBrush UDsStyleLibrary::MakeCardBrush(const UDsTheme* Theme, bool bElevated)
{
	return FDsStyles::MakeCardBrush(ThemeOrDefault(Theme), bElevated);
}

FSlateBrush UDsStyleLibrary::MakeRoundedBrush(FLinearColor Fill, float Radius,
	FLinearColor Outline, float OutlineWidth)
{
	return FDsStyles::MakeRoundedBrush(Fill, Radius, Outline, OutlineWidth);
}

// ---------------------------------------------------------------------------
// Variant registries
// ---------------------------------------------------------------------------

TArray<FString> UDsStyleLibrary::GetButtonVariantOptions()
{
	// The dropdown lists whatever the *project default* theme registers, which
	// is the theme the designer is looking at while editing.
	TArray<FName> Names;
	UDsTheme::Resolve(nullptr)->ButtonVariants.GenerateKeyArray(Names);
	Names.Sort(FNameLexicalLess());
	return NamesToOptions(Names);
}

TArray<FString> UDsStyleLibrary::GetBadgeVariantOptions()
{
	TArray<FName> Names;
	UDsTheme::Resolve(nullptr)->BadgeVariants.GenerateKeyArray(Names);
	Names.Sort(FNameLexicalLess());
	return NamesToOptions(Names);
}

void UDsStyleLibrary::RegisterButtonVariant(UDsTheme* Theme, FName VariantName,
	FDsButtonVariantTokens Tokens)
{
	if (Theme && !VariantName.IsNone())
	{
		Theme->ButtonVariants.Add(VariantName, Tokens);
		// The variant map is now authored rather than inherited, or the next
		// materialize from a parent theme would drop the registration.
		Theme->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, ButtonVariants));
		FDsThemeEvents::RequestBroadcast();
	}
}

void UDsStyleLibrary::RegisterBadgeVariant(UDsTheme* Theme, FName VariantName,
	FDsBadgeVariantTokens Tokens)
{
	if (Theme && !VariantName.IsNone())
	{
		Theme->BadgeVariants.Add(VariantName, Tokens);
		Theme->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, BadgeVariants));
		FDsThemeEvents::RequestBroadcast();
	}
}

// ---------------------------------------------------------------------------
// Contrast
// ---------------------------------------------------------------------------

float UDsStyleLibrary::GetContrastRatio(FLinearColor Foreground, FLinearColor Background)
{
	return UDsTheme::ContrastRatio(Foreground, Background);
}

bool UDsStyleLibrary::PassesContrastAA(FLinearColor Foreground, FLinearColor Background,
	bool bLargeText)
{
	const float Ratio = UDsTheme::ContrastRatio(Foreground, Background);
	return Ratio >= (bLargeText ? 3.0f : 4.5f);
}
