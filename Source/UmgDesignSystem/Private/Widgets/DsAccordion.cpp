// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsAccordion.h"

#include "DsAccessibility.h"
#include "DsWidgetHelpers.h"
#include "Components/PanelSlot.h"
#include "Slate/SDsButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

struct FDsAccordionHeader
{
	TSharedPtr<SDsButton> Button;
	TSharedPtr<const FButtonStyle> Style;
};

TSharedRef<SWidget> UDsAccordion::RebuildWidget()
{
	Header = MakePimpl<FDsAccordionHeader>();

	MyTitle = SNew(STextBlock).ColorAndOpacity(FSlateColor::UseForeground());
	MyLeadIcon = SNew(SImage).ColorAndOpacity(FSlateColor::UseForeground());
	MyChevron = SNew(SImage).ColorAndOpacity(FSlateColor::UseForeground());

	Header->Button = SNew(SDsButton)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Center)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, HandleHeaderClicked))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SAssignNew(MyLeadIconBox, SBox)
				[
					MyLeadIcon.ToSharedRef()
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				MyTitle.ToSharedRef()
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SAssignNew(MyChevronBox, SBox)
				[
					MyChevron.ToSharedRef()
				]
			]
		];

	MyContentBox = SNew(SBox);
	if (UPanelSlot* ContentSlot = GetContentSlot())
	{
		if (ContentSlot->Content)
		{
			MyContentBox->SetContent(ContentSlot->Content->TakeWidget());
		}
	}

	SAssignNew(MyPanel, SBorder)
		.BorderImage(&PanelBrush)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				Header->Button.ToSharedRef()
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				MyContentBox.ToSharedRef()
			]
		];

	ThemeBinding.Bind(this, &UDsAccordion::HandleThemeChanged);

	ApplyDsStyle();
	return MyPanel.ToSharedRef();
}

void UDsAccordion::ApplyDsStyle()
{
	if (!MyPanel.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Inset = Theme.GetSpace(EDsSpace::S3);

	PanelBrush = FDsStyles::MakeRoundedBrush(Theme.Surface, Theme.RadiusMD,
		Theme.BorderColor, Theme.BorderThin);
	MyPanel->SetBorderImage(&PanelBrush);
	MyPanel->SetPadding(FMargin(Theme.BorderThin));

	Header->Style = FDsStyleCache::GetButtonStyle(Theme, TEXT("ghost"));
	Header->Button->SetButtonStyle(Header->Style.Get());
	Header->Button->SetContentPadding(FMargin(Inset));
	// The header is a full-width row, not a chip: a press-scale bounce on
	// something this wide reads as the panel wobbling.
	Header->Button->SetPressScale(1.0f);
	Header->Button->SetFocusRingParams(FDsStyles::MakeFocusRingParams(Theme), Theme.RadiusMD);

	MyTitle->SetText(Title);
	MyTitle->SetFont(Theme.MakeFontInfo(Theme.Body1.Size, EDsFontWeight::SemiBold, Theme.Body1.LetterSpacing));
	MyTitle->SetTransformPolicy(FDsStyles::GetTextCase(Theme.Body1));

	const float IconSize = Theme.GetIconSize(EDsIconSize::SM);
	const bool bHasIcon = !Icon.IsNone();
	LeadIconBrush = UDsIconLibrary::MakeIconBrush(Icon, IconSize, FLinearColor::White);
	MyLeadIcon->SetImage(&LeadIconBrush);
	MyLeadIconBox->SetWidthOverride(IconSize);
	MyLeadIconBox->SetHeightOverride(IconSize);
	MyLeadIconBox->SetPadding(FMargin(0.0f, 0.0f, Theme.GetSpace(EDsSpace::S2), 0.0f));
	MyLeadIconBox->SetVisibility(bHasIcon ? EVisibility::Visible : EVisibility::Collapsed);

	// Two glyphs rather than a rotation: the icon set already carries both, and
	// swapping them costs nothing while a render transform would need a timer.
	ChevronBrush = UDsIconLibrary::MakeIconBrush(
		bExpanded ? TEXT("chevron_up") : TEXT("chevron_down"), IconSize, FLinearColor::White);
	MyChevron->SetImage(&ChevronBrush);
	MyChevronBox->SetWidthOverride(IconSize);
	MyChevronBox->SetHeightOverride(IconSize);

	// Collapsed, not Hidden: Slate skips layout entirely for a collapsed child,
	// which is the whole point on a page of twenty sections.
	MyContentBox->SetVisibility(bExpanded ? EVisibility::Visible : EVisibility::Collapsed);
	MyContentBox->SetPadding(FMargin(Inset, 0.0f, Inset, Inset));

	DsAccessibility::SetLabel(Header->Button, Title);
	DsAccessibility::SetChildrenAccessible(Header->Button, false);
}

void UDsAccordion::HandleThemeChanged()
{
	if (MyPanel.IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsAccordion::HandleHeaderClicked()
{
	ToggleExpanded();
	return FReply::Handled();
}

void UDsAccordion::ToggleExpanded()
{
	SetExpanded(!bExpanded);
}

void UDsAccordion::SetExpanded(bool bInExpanded)
{
	if (bExpanded != bInExpanded)
	{
		bExpanded = bInExpanded;
		ApplyDsStyle();
		OnExpansionChanged.Broadcast(bExpanded);
		OnExpansionChangedNative.Broadcast(bExpanded);
	}
}

void UDsAccordion::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyContentBox.IsValid() && InSlot->Content)
	{
		MyContentBox->SetContent(InSlot->Content->TakeWidget());
	}
}

void UDsAccordion::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyContentBox.IsValid())
	{
		MyContentBox->SetContent(SNullWidget::NullWidget);
	}
}

void UDsAccordion::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsAccordion::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyPanel.Reset();
	MyTitle.Reset();
	MyLeadIcon.Reset();
	MyLeadIconBox.Reset();
	MyChevron.Reset();
	MyChevronBox.Reset();
	MyContentBox.Reset();
	if (Header)
	{
		Header->Button.Reset();
		Header->Style.Reset();
	}
	Header.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsAccordion::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
