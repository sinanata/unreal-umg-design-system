// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsCard.h"

#include "DsStyles.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsCard::UDsCard()
{
	// Comfortable default padding (space-4). A class default, so designers can
	// still edit Padding per instance without the theme stomping it.
	SetPadding(FMargin(16.0f));
}

TSharedRef<SWidget> UDsCard::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsCard::HandleThemeChanged);
	}
	return Widget;
}

void UDsCard::ApplyDsStyle()
{
	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	SetBrush(FDsStyles::MakeCardBrush(Theme, bElevated));
}

void UDsCard::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsCard::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsCard::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

void UDsCard::SetElevated(bool bInElevated)
{
	bElevated = bInElevated;
	ApplyDsStyle();
}

#if WITH_EDITOR
const FText UDsCard::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
