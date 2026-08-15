// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSurface.h"

#include "DsStyles.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsSurface::UDsSurface()
{
	SetPadding(FMargin(GetDefault<UDsTheme>()->Space4));
}

TSharedRef<SWidget> UDsSurface::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsSurface::HandleThemeChanged);
	return Widget;
}

void UDsSurface::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	SetBrush(FDsStyles::MakeRoundedBrush(
		FDsStyles::GetSurfaceColor(Theme, Tier),
		Theme.GetRadius(Radius),
		bBorder ? Theme.BorderColor : FLinearColor::Transparent,
		bBorder ? Theme.BorderThin : 0.0f));

	SetPadding(FMargin(Theme.GetSpace(Inset)));
}

void UDsSurface::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsSurface::SetTier(EDsSurfaceTier InTier)
{
	Tier = InTier;
	ApplyDsStyle();
}

void UDsSurface::SetInset(EDsSpace InInset)
{
	Inset = InInset;
	ApplyDsStyle();
}

void UDsSurface::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsSurface::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsSurface::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

// ---------------------------------------------------------------------------

UDsScreen::UDsScreen()
{
	Tier = EDsSurfaceTier::Background;
	bBorder = false;
	// A screen root sets its own generous inset; nested content uses stacks.
	Inset = EDsSpace::S6;
}

void UDsScreen::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	SetBrush(FDsStyles::MakeRoundedBrush(FDsStyles::GetSurfaceColor(Theme, Tier), 0.0f));
	SetPadding(FMargin(Theme.GetSpace(Inset)));
}

#undef LOCTEXT_NAMESPACE
