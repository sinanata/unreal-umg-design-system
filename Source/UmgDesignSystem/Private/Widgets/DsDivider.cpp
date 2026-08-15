// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsDivider.h"

#include "Brushes/SlateColorBrush.h"
#include "DsAccessibility.h"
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

	ThemeBinding.Bind(this, &UDsDivider::HandleThemeChanged);

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsDivider::ApplyDsStyle()
{
	if (!MyBox.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	MyImage->SetColorAndOpacity(Theme.BorderColor);

	// Zero means "the theme's hairline", which is what a divider almost always
	// wants; an explicit value is for the rare heavier rule.
	const float Line = Thickness > 0.0f ? Thickness : Theme.BorderThin;

	if (Orientation == EDsOrientation::Horizontal)
	{
		MyBox->SetHeightOverride(Line);
		MyBox->SetWidthOverride(FOptionalSize());
	}
	else
	{
		MyBox->SetWidthOverride(Line);
		MyBox->SetHeightOverride(FOptionalSize());
	}

	DsAccessibility::SetDecorative(MyBox);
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
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsDivider::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
