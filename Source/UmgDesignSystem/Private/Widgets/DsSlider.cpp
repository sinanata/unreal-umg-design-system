// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSlider.h"

#include "DsAccessibility.h"
#include "DsStyles.h"
#include "Slate/SDsFocusRing.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsSlider::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsSlider::HandleThemeChanged);

	MyFocusRing = SNew(SDsFocusRing)
		[
			Widget
		];

	ApplyDsStyle();
	return MyFocusRing.ToSharedRef();
}

void UDsSlider::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	SetWidgetStyle(*FDsStyleCache::GetSliderStyle(Theme));

	if (MyFocusRing.IsValid())
	{
		const FDsFocusRingParams Focus = FDsStyles::MakeFocusRingParams(Theme);
		MyFocusRing->SetRingStyle(Focus.Color, Focus.Width, Focus.Offset, Theme.RadiusSM);
	}

	DsAccessibility::SetAuto(GetCachedWidget());
}

void UDsSlider::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsSlider::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsSlider::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyFocusRing.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsSlider::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
