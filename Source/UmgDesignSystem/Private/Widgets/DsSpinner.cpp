// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSpinner.h"

#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsSpinner::UDsSpinner()
{
	SetNumberOfPieces(8);
	SetPeriod(0.75f);
}

TSharedRef<SWidget> UDsSpinner::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsSpinner::HandleThemeChanged);
	return Widget;
}

void UDsSpinner::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	// The spinner rides the icon scale: its diameter matches the icon size it
	// would sit beside in a caption, a body row, or a heading.
	const EDsIconSize IconScale =
		Size == EDsControlSize::Small ? EDsIconSize::SM :
		Size == EDsControlSize::Large ? EDsIconSize::XL : EDsIconSize::LG;
	const float Diameter = Theme.GetIconSize(IconScale);

	SetRadius(Diameter * 0.75f);
	SetImage(FDsStyles::MakeCircleBrush(Theme.GetAccent(Accent).Base, Diameter * 0.25f));

	// A spinner says "wait", which a screen reader gets from the surrounding
	// copy; announcing eight orbiting dots individually is pure noise.
	DsAccessibility::SetDecorative(GetCachedWidget());
}

void UDsSpinner::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsSpinner::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsSpinner::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

void UDsSpinner::SetAccent(EDsAccent InAccent)
{
	Accent = InAccent;
	ApplyDsStyle();
}

#if WITH_EDITOR
const FText UDsSpinner::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
