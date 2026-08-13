// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSpinner.h"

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
	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsSpinner::HandleThemeChanged);
	}
	return Widget;
}

void UDsSpinner::ApplyDsStyle()
{
	const UDsTheme& Theme = *UDsTheme::Resolve(this);

	float OrbitRadius = 12.0f;
	float PieceSize = 6.0f;
	switch (Size)
	{
	case EDsControlSize::Small: OrbitRadius = 7.0f; PieceSize = 4.0f; break;
	case EDsControlSize::Large: OrbitRadius = 18.0f; PieceSize = 8.0f; break;
	default: break;
	}

	SetRadius(OrbitRadius);
	SetImage(FDsStyles::MakeCircleBrush(Theme.GetAccent(Accent).Base, PieceSize));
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
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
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
