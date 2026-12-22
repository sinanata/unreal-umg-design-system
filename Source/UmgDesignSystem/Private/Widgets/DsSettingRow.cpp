// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSettingRow.h"

#include "Components/PanelSlot.h"
#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsSettingRow::RebuildWidget()
{
	MyLabel = SNew(STextBlock);
	MyDescription = SNew(STextBlock).AutoWrapText(true);
	MyControlBox = SNew(SBox).VAlign(VAlign_Center).HAlign(HAlign_Right);

	if (UPanelSlot* ContentSlot = GetContentSlot())
	{
		if (ContentSlot->Content)
		{
			MyControlBox->SetContent(ContentSlot->Content->TakeWidget());
		}
	}

	SAssignNew(MyRow, SBorder)
		.BorderImage(&RowBrush)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					MyLabel.ToSharedRef()
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MyDescription.ToSharedRef()
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				MyControlBox.ToSharedRef()
			]
		];

	ThemeBinding.Bind(this, &UDsSettingRow::HandleThemeChanged);

	ApplyDsStyle();
	return MyRow.ToSharedRef();
}

void UDsSettingRow::ApplyDsStyle()
{
	if (!MyRow.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	// The separator is drawn as the row's own bottom border rather than a
	// sibling divider, so a list of rows needs no interleaving and the last
	// row's line can be turned off with one property.
	RowBrush = FDsStyles::MakeRoundedBrush(FLinearColor::Transparent, 0.0f,
		bSeparator ? Theme.BorderColor : FLinearColor::Transparent,
		bSeparator ? Theme.BorderThin : 0.0f);
	MyRow->SetBorderImage(&RowBrush);
	MyRow->SetPadding(FMargin(0.0f, Theme.GetSpace(EDsSpace::S3)));

	MyLabel->SetText(Label);
	FDsStyles::SetTextRole(*MyLabel, Theme, EDsTextRole::Body1);
	MyLabel->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));

	MyDescription->SetText(Description);
	FDsStyles::SetTextRole(*MyDescription, Theme, EDsTextRole::Body2);
	MyDescription->SetColorAndOpacity(FSlateColor(Theme.TextSecondary));
	MyDescription->SetMargin(FMargin(0.0f, Theme.GetSpace(EDsSpace::S1), 0.0f, 0.0f));
	MyDescription->SetVisibility(Description.IsEmpty()
		? EVisibility::Collapsed : EVisibility::Visible);

	MyControlBox->SetWidthOverride(ControlWidth > 0.0f
		? FOptionalSize(Theme.ScaleMetric(ControlWidth))
		: FOptionalSize());
	MyControlBox->SetPadding(FMargin(Theme.GetSpace(EDsSpace::S4), 0.0f, 0.0f, 0.0f));

	// The row announces the label and its explanation; the control inside keeps
	// its own announcement, which is what a screen reader needs to hear next.
	DsAccessibility::SetLabel(MyRow, Description.IsEmpty()
		? Label
		: FText::Format(LOCTEXT("SettingRowA11y", "{0}. {1}"), Label, Description));
	DsAccessibility::SetChildrenAccessible(MyRow, true);
}

void UDsSettingRow::HandleThemeChanged()
{
	if (MyRow.IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsSettingRow::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyControlBox.IsValid() && InSlot->Content)
	{
		MyControlBox->SetContent(InSlot->Content->TakeWidget());
	}
}

void UDsSettingRow::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyControlBox.IsValid())
	{
		MyControlBox->SetContent(SNullWidget::NullWidget);
	}
}

void UDsSettingRow::SetLabel(FText InLabel)
{
	Label = InLabel;
	ApplyDsStyle();
}

void UDsSettingRow::SetDescription(FText InDescription)
{
	Description = InDescription;
	ApplyDsStyle();
}

void UDsSettingRow::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsSettingRow::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyRow.Reset();
	MyLabel.Reset();
	MyDescription.Reset();
	MyControlBox.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsSettingRow::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
