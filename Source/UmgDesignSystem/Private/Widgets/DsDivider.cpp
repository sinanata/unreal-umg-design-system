// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsDivider.h"

#include "Brushes/SlateColorBrush.h"
#include "DsTheme.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsDivider::RebuildWidget()
{
	LineBrush = FSlateColorBrush(FLinearColor::White);

	MyImage = SNew(SImage)
		.Image(&LineBrush);

	MyBox = SNew(SBox)
		[
			MyImage.ToSharedRef()
		];

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsDivider::HandleThemeChanged);
	}

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsDivider::ApplyDsStyle()
{
	if (!MyBox.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	MyImage->SetColorAndOpacity(Theme.BorderColor);

	if (Orientation == EDsOrientation::Horizontal)
	{
		MyBox->SetHeightOverride(Thickness);
		MyBox->SetWidthOverride(FOptionalSize());
	}
	else
	{
		MyBox->SetWidthOverride(Thickness);
		MyBox->SetHeightOverride(FOptionalSize());
	}
}

void UDsDivider::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsDivider::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsDivider::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBox.Reset();
	MyImage.Reset();
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsDivider::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
