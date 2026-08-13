// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsText.h"

#include "DsStyles.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsText::UDsText()
{
	SetAutoWrapText(true);
}

TSharedRef<SWidget> UDsText::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsText::HandleThemeChanged);
	}
	return Widget;
}

void UDsText::ApplyDsStyle()
{
	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	SetFont(Theme.MakeFontInfo(Role));
	SetColorAndOpacity(FSlateColor(FDsStyles::GetTextToneColor(Theme, Role, Tone)));
}

void UDsText::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsText::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsText::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

void UDsText::SetRole(EDsTextRole InRole)
{
	Role = InRole;
	ApplyDsStyle();
}

void UDsText::SetTone(EDsTextTone InTone)
{
	Tone = InTone;
	ApplyDsStyle();
}

#if WITH_EDITOR
const FText UDsText::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
