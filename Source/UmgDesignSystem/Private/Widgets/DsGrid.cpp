// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsGrid.h"

#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsGrid::UDsGrid()
{
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
}

TSharedRef<SWidget> UDsGrid::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsGrid::HandleThemeChanged);
	ApplyDsStyle();
	return Widget;
}

void UDsGrid::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	// InnerSlotPadding is the gap *between* cells, applied once - so the token
	// lands as the literal spacing a designer measures between two cards.
	const float Size = Theme.GetSpace(Gutter);
	SetInnerSlotPadding(FVector2D(Size, Size));
}

void UDsGrid::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsGrid::SetGutter(EDsSpace InGutter)
{
	Gutter = InGutter;
	ApplyDsStyle();
}

void UDsGrid::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsGrid::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsGrid::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
