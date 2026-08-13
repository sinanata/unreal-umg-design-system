// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsBadge.h"

#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

namespace
{
	constexpr float BadgeHeight = 22.0f;
}

TSharedRef<SWidget> UDsBadge::RebuildWidget()
{
	MyText = SNew(STextBlock);

	MyBorder = SNew(SBorder)
		.BorderImage(&BadgeBrush)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			MyText.ToSharedRef()
		];

	MyBox = SNew(SBox)
		.HeightOverride(BadgeHeight)
		[
			MyBorder.ToSharedRef()
		];

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsBadge::HandleThemeChanged);
	}

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsBadge::ApplyDsStyle()
{
	if (!MyBorder.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = *UDsTheme::Resolve(this);

	FLinearColor Fill, TextColor, Outline;
	FDsStyles::GetBadgeColors(Theme, Variant, bSolid, Fill, TextColor, Outline);

	// ds-badge: radius-sm corners; ds-tag: a true pill (height / 2).
	const float Radius = bPill ? BadgeHeight * 0.5f : Theme.RadiusSM;
	BadgeBrush = FDsStyles::MakeRoundedBrush(Fill, Radius);
	MyBorder->SetBorderImage(&BadgeBrush);
	MyBorder->SetPadding(FMargin(bPill ? Theme.Space3 : Theme.Space2, 0.0f));

	// Caption-size bold with 1px-equivalent tracking.
	MyText->SetText(Text);
	MyText->SetFont(Theme.MakeFontInfo(Theme.Caption.Size, EDsFontWeight::Bold, 90));
	MyText->SetColorAndOpacity(FSlateColor(TextColor));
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
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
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
