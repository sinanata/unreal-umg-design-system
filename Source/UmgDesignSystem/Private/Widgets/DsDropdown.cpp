// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsDropdown.h"

#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsFocusRing.h"
#include "Styling/StyleDefaults.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsDropdown::UDsDropdown()
{
	// Font and foreground are construction-only on ComboBoxString. The type
	// ramp does not change between palettes, so the CDO theme's body-1 is
	// authoritative; the foreground defers to the field's per-state style so
	// ink stays theme-reactive.
	InitFont(GetDefault<UDsTheme>()->MakeFontInfo(EDsTextRole::Body1));
	// UseForeground() defers the value to an ancestor, which is what lets the
	// selected-item text follow the theme: ForegroundColor is construction-only
	// (UComboBoxString.h notes it "is not modifiable at runtime"), so a runtime
	// palette swap could never reach it directly. The wrapper below supplies it.
	InitForegroundColor(FSlateColor::UseForeground());
	// The inherited ContentPadding property overrides the style's; align the
	// value text with the other input wells (space-3 inset).
	SetContentPadding(FMargin(GetDefault<UDsTheme>()->Space3, 0.0f));
}

TSharedRef<SWidget> UDsDropdown::RebuildWidget()
{
	ApplyDsStyle();
	TSharedRef<SWidget> ComboBox = Super::RebuildWidget();

	ThemeBinding.Bind(this, &UDsDropdown::HandleThemeChanged);

	// A foreground-propagating wrapper. Without it the combo's text inherits
	// the viewport's default ink - a mid grey that happens to read on the dark
	// palette and fails WCAG badly on the light one.
	MyHeightBox = SNew(SBox)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(MyFocusRing, SDsFocusRing)
			[
				SAssignNew(MyForegroundHost, SBorder)
				.BorderImage(FStyleDefaults::GetNoBrush())
				.Padding(0.0f)
				.VAlign(VAlign_Fill)
				[
					ComboBox
				]
			]
		];

	ApplyDsStyle();
	return MyHeightBox.ToSharedRef();
}

void UDsDropdown::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	SetWidgetStyle(FDsStyles::MakeComboBoxStyle(Theme));
	SetItemStyle(FDsStyles::MakeComboItemStyle(Theme));

	if (MyForegroundHost.IsValid())
	{
		MyForegroundHost->SetForegroundColor(Theme.TextPrimary);
	}
	if (MyFocusRing.IsValid())
	{
		const FDsFocusRingParams Focus = FDsStyles::MakeFocusRingParams(Theme);
		MyFocusRing->SetRingStyle(Focus.Color, Focus.Width, Focus.Offset, Theme.RadiusMD);
	}
	if (MyHeightBox.IsValid())
	{
		MyHeightBox->SetHeightOverride(FDsStyles::GetTextBoxHeight(Theme));
	}

	DsAccessibility::SetAuto(GetCachedWidget());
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
	MyHeightBox.Reset();
	MyForegroundHost.Reset();
	MyFocusRing.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsDropdown::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
