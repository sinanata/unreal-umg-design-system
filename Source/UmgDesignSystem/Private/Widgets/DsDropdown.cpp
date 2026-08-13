// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsDropdown.h"

#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsDropdown::UDsDropdown()
{
	// Font and foreground are construction-only on ComboBoxString. The type
	// ramp does not change between palettes, so the CDO theme's body-1 is
	// authoritative; the foreground defers to the field's per-state style so
	// ink stays theme-reactive.
	InitFont(GetDefault<UDsTheme>()->MakeFontInfo(EDsTextRole::Body1));
	InitForegroundColor(FSlateColor::UseForeground());
	// The inherited ContentPadding property overrides the style's; align the
	// value text with the other input wells (space-3 inset).
	SetContentPadding(FMargin(12.0f, 0.0f));
}

TSharedRef<SWidget> UDsDropdown::RebuildWidget()
{
	ApplyDsStyle();
	TSharedRef<SWidget> ComboBox = Super::RebuildWidget();

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsDropdown::HandleThemeChanged);
	}

	return SNew(SBox)
		.HeightOverride(FDsStyles::GetTextBoxHeight())
		.VAlign(VAlign_Fill)
		[
			ComboBox
		];
}

void UDsDropdown::ApplyDsStyle()
{
	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	SetWidgetStyle(FDsStyles::MakeComboBoxStyle(Theme));
	SetItemStyle(FDsStyles::MakeComboItemStyle(Theme));
}

void UDsDropdown::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsDropdown::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsDropdown::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsDropdown::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
