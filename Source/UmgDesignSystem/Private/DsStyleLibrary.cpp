// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsStyleLibrary.h"

#include "DsStyles.h"
#include "DsTheme.h"

namespace
{
	const UDsTheme& ThemeOrDefault(const UDsTheme* Theme)
	{
		return Theme ? *Theme : *GetDefault<UDsTheme>();
	}
}

const UDsTheme* UDsStyleLibrary::GetResolvedTheme(const UObject* WorldContextObject)
{
	return UDsTheme::Resolve(WorldContextObject);
}

FButtonStyle UDsStyleLibrary::MakeButtonStyle(const UDsTheme* Theme, EDsButtonVariant Variant, bool bIconOnly)
{
	return FDsStyles::MakeButtonStyle(ThemeOrDefault(Theme), Variant, bIconOnly);
}

FTextBlockStyle UDsStyleLibrary::MakeTextStyle(const UDsTheme* Theme, EDsTextRole Role, EDsTextTone Tone)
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

FProgressBarStyle UDsStyleLibrary::MakeProgressBarStyle(const UDsTheme* Theme, EDsAccent Accent)
{
	return FDsStyles::MakeProgressBarStyle(ThemeOrDefault(Theme), Accent);
}

FSlateBrush UDsStyleLibrary::MakeCardBrush(const UDsTheme* Theme, bool bElevated)
{
	return FDsStyles::MakeCardBrush(ThemeOrDefault(Theme), bElevated);
}
