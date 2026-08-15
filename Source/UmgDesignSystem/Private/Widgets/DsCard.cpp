// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsCard.h"

#include "DsStyles.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsCard::UDsCard()
{
	// Comfortable default padding (space-4). A class default, so designers can
	// still edit Padding per instance without the theme stomping it. The CDO
	// supplies the value because a constructor has no world to resolve a theme
	// through - and spacing is identical across the built-in palettes anyway.
	SetPadding(FMargin(GetDefault<UDsTheme>()->Space4));
}

TSharedRef<SWidget> UDsCard::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsCard::HandleThemeChanged);
	return Widget;
}

void UDsCard::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	// UBorder copies the brush into its own member, so reading the shared one
	// from the cache costs nothing and couples no lifetimes.
	SetBrush(*FDsStyleCache::GetCardBrush(Theme, bElevated));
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
	ThemeBinding.Unbind();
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
