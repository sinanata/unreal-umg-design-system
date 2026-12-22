// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsBadge.h"

#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsPlate.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsBadge::RebuildWidget()
{
	MyText = SNew(STextBlock);

	MyBorder = SNew(SDsPlate)
		.BorderImage(&BadgeBrush)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			MyText.ToSharedRef()
		];

	MyBox = SNew(SBox)
		[
			MyBorder.ToSharedRef()
		];

	ThemeBinding.Bind(this, &UDsBadge::HandleThemeChanged);

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsBadge::ApplyDsStyle()
{
	if (!MyBorder.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	FLinearColor Fill, TextColor, Outline;
	const FName ResolvedVariant = CustomVariant.IsNone()
		? UDsTheme::VariantName(Variant)
		: CustomVariant;
	FDsStyles::GetBadgeColors(Theme, ResolvedVariant, bSolid, Fill, TextColor, Outline);

	const float Height = Theme.ScaleMetric(Theme.Metrics.BadgeHeight);
	MyBox->SetHeightOverride(Height);

	// ds-badge: radius-sm corners; ds-tag: a true pill (height / 2), computed
	// at draw time rather than carried as a pill-radius token.
	const float Radius = bPill ? FDsStyles::GetPillRadius(Theme, Height) : Theme.RadiusSM;
	BadgeBrush = FDsStyles::MakeRoundedBrush(Fill, Radius);
	MyBorder->SetBorderImage(&BadgeBrush);
	MyBorder->SetSlant(Theme.Metrics.PlateSlant);
	MyBorder->SetPadding(FMargin(
		bPill ? Theme.GetSpace(EDsSpace::S3) : Theme.GetSpace(EDsSpace::S2), 0.0f));

	// Caption size with 1px-equivalent tracking.
	MyText->SetText(Text);
	FDsStyles::SetLabelStyle(*MyText, Theme, Theme.Caption.Size, 90);
	MyText->SetColorAndOpacity(FSlateColor(TextColor));

	DsAccessibility::SetLabel(MyBox, Text);
	DsAccessibility::SetChildrenAccessible(MyBox, false);
}

void UDsBadge::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsBadge::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsBadge::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBox.Reset();
	MyBorder.Reset();
	MyText.Reset();
	ThemeBinding.Unbind();
}

void UDsBadge::SetText(FText InText)
{
	Text = InText;
	ApplyDsStyle();
}

void UDsBadge::SetVariant(EDsBadgeVariant InVariant)
{
	Variant = InVariant;
	ApplyDsStyle();
}

#if WITH_EDITOR
const FText UDsBadge::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
