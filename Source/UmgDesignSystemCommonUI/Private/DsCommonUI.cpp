// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsCommonUI.h"

#include "DsStyles.h"
#include "DsTheme.h"
#include "DsTypes.h"

#if WITH_DS_COMMONUI
#include "CommonButtonBase.h"
#include "CommonTextBlock.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogDsCommonUI, Log, All);

namespace DsCommonUI
{
	bool IsAvailable()
	{
#if WITH_DS_COMMONUI
		return true;
#else
		return false;
#endif
	}

#if WITH_DS_COMMONUI
	namespace
	{
		/**
		 * CommonUI's button style carries a brush and a colour per state, the
		 * same four states FButtonStyle uses. Rather than invent a second
		 * mapping, this reads the style the design system already built for
		 * that variant and copies it across - so the two paths cannot drift.
		 */
		void CopyFromButtonStyle(UCommonButtonStyle& Target, const FButtonStyle& Source)
		{
			Target.NormalBase = Source.Normal;
			Target.NormalHovered = Source.Hovered;
			Target.NormalPressed = Source.Pressed;
			Target.Disabled = Source.Disabled;

			// Selected states reuse the pressed look: a selected CommonUI button
			// is the same visual weight as a held one, and inventing a fifth
			// fill here would be a colour the design system never authored.
			Target.SelectedBase = Source.Pressed;
			Target.SelectedHovered = Source.Pressed;
			Target.SelectedPressed = Source.Pressed;

			Target.NormalTextColor = Source.NormalForeground.GetSpecifiedColor();
			Target.NormalHoveredTextColor = Source.HoveredForeground.GetSpecifiedColor();
			Target.NormalPressedTextColor = Source.PressedForeground.GetSpecifiedColor();
			Target.DisabledTextColor = Source.DisabledForeground.GetSpecifiedColor();
			Target.SelectedTextColor = Source.PressedForeground.GetSpecifiedColor();
			Target.SelectedHoveredTextColor = Source.PressedForeground.GetSpecifiedColor();
			Target.SelectedPressedTextColor = Source.PressedForeground.GetSpecifiedColor();
		}
	}
#endif

	bool ApplyButtonStyle(UObject* CommonButtonStyle, const UDsTheme& Theme, FName VariantName)
	{
#if WITH_DS_COMMONUI
		UCommonButtonStyle* Style = Cast<UCommonButtonStyle>(CommonButtonStyle);
		if (!Style)
		{
			UE_LOG(LogDsCommonUI, Warning,
				TEXT("ApplyButtonStyle: '%s' is not a UCommonButtonStyle."),
				*GetNameSafe(CommonButtonStyle));
			return false;
		}

		CopyFromButtonStyle(*Style, FDsStyles::MakeButtonStyle(Theme, VariantName));
		return true;
#else
		return false;
#endif
	}

	bool ApplyTextStyle(UObject* CommonTextStyle, const UDsTheme& Theme, uint8 TextRole,
		uint8 TextTone)
	{
#if WITH_DS_COMMONUI
		UCommonTextStyle* Style = Cast<UCommonTextStyle>(CommonTextStyle);
		if (!Style)
		{
			UE_LOG(LogDsCommonUI, Warning,
				TEXT("ApplyTextStyle: '%s' is not a UCommonTextStyle."),
				*GetNameSafe(CommonTextStyle));
			return false;
		}

		const EDsTextRole Role = static_cast<EDsTextRole>(
			FMath::Clamp<uint8>(TextRole, 0, static_cast<uint8>(EDsTextRole::Caption)));
		const EDsTextTone Tone = static_cast<EDsTextTone>(
			FMath::Clamp<uint8>(TextTone, 0, static_cast<uint8>(EDsTextTone::Info)));

		Style->Font = Theme.MakeFontInfo(Role);
		Style->Color = FDsStyles::GetTextToneColor(Theme, Role, Tone);
		return true;
#else
		return false;
#endif
	}

	UObject* CreateButtonStyle(UObject* Outer, const UDsTheme& Theme, FName VariantName)
	{
#if WITH_DS_COMMONUI
		if (!Outer)
		{
			return nullptr;
		}

		UCommonButtonStyle* Style = NewObject<UCommonButtonStyle>(Outer, NAME_None, RF_Transient);
		CopyFromButtonStyle(*Style, FDsStyles::MakeButtonStyle(Theme, VariantName));
		return Style;
#else
		return nullptr;
#endif
	}
}
