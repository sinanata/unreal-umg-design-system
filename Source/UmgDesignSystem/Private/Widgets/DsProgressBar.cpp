// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsProgressBar.h"

#include "DsStyles.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsProgressBar::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsProgressBar::HandleThemeChanged);
	}
	return Widget;
}

void UDsProgressBar::ApplyDsStyle()
{
	// Vertical bars are requested through the stock BarFillType property.
	const EProgressBarFillType::Type FillType = GetBarFillType();
	const bool bVertical =
		FillType == EProgressBarFillType::BottomToTop ||
		FillType == EProgressBarFillType::TopToBottom;
	SetWidgetStyle(FDsStyles::MakeProgressBarStyle(*UDsTheme::Resolve(this), Accent, BarHeight, bVertical));
}

void UDsProgressBar::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsProgressBar::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsProgressBar::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

void UDsProgressBar::SetAccent(EDsAccent InAccent)
{
	Accent = InAccent;
	ApplyDsStyle();
}

void UDsProgressBar::SetBarHeight(float InBarHeight)
{
	BarHeight = InBarHeight;
	ApplyDsStyle();
}

#if WITH_EDITOR
const FText UDsProgressBar::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
