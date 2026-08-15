// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSpacer.h"

#include "DsAccessibility.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsSpacer::UDsSpacer()
{
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
}

TSharedRef<SWidget> UDsSpacer::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsSpacer::HandleThemeChanged);
	ApplyDsStyle();
	return Widget;
}

void UDsSpacer::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Amount = Theme.GetSpace(Space);
	SetSize(Orientation == EDsOrientation::Vertical
		? FVector2D(0.0f, Amount)
		: FVector2D(Amount, 0.0f));

	DsAccessibility::SetDecorative(GetCachedWidget());
}

void UDsSpacer::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsSpacer::SetSpace(EDsSpace InSpace)
{
	Space = InSpace;
	ApplyDsStyle();
}

void UDsSpacer::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsSpacer::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsSpacer::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
