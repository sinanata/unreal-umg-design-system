// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsEmptyState.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsEmptyState::RebuildWidget()
{
	MyIcon = SNew(SImage).Image(&IconBrush);
	MyTitle = SNew(STextBlock).Justification(ETextJustify::Center);
	MyMessage = SNew(STextBlock).Justification(ETextJustify::Center).AutoWrapText(true);
	MyActionLabel = SNew(STextBlock).ColorAndOpacity(FSlateColor::UseForeground());

	MyAction = SNew(SDsButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, HandleActionClicked))
		[
			MyActionLabel.ToSharedRef()
		];

	TSharedRef<SVerticalBox> Column =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SAssignNew(MyIconBox, SBox)
			[
				MyIcon.ToSharedRef()
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MyTitle.ToSharedRef()
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MyMessage.ToSharedRef()
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SAssignNew(MyActionBox, SBox)
			[
				MyAction.ToSharedRef()
			]
		];

	ThemeBinding.Bind(this, &UDsEmptyState::HandleThemeChanged);

	ApplyDsStyle();
	return Column;
}

void UDsEmptyState::ApplyDsStyle()
{
	if (!MyTitle.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	const float IconSize = Theme.GetIconSize(EDsIconSize::XXL);
	IconBrush = UDsIconLibrary::MakeIconBrush(Icon, IconSize, Theme.TextDisabled);
	MyIcon->SetImage(&IconBrush);
	MyIconBox->SetWidthOverride(IconSize);
	MyIconBox->SetHeightOverride(IconSize);
	MyIconBox->SetPadding(FMargin(0.0f, 0.0f, 0.0f, Theme.GetSpace(EDsSpace::S4)));
	MyIconBox->SetVisibility(Icon.IsNone() ? EVisibility::Collapsed : EVisibility::Visible);

	MyTitle->SetText(Title);
	FDsStyles::SetTextRole(*MyTitle, Theme, EDsTextRole::H3);
	MyTitle->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));
	MyTitle->SetVisibility(Title.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);

	MyMessage->SetText(Message);
	FDsStyles::SetTextRole(*MyMessage, Theme, EDsTextRole::Body1);
	MyMessage->SetColorAndOpacity(FSlateColor(Theme.TextSecondary));
	MyMessage->SetMargin(FMargin(0.0f, Theme.GetSpace(EDsSpace::S2), 0.0f, 0.0f));
	MyMessage->SetVisibility(Message.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);
	// Wrapping width keeps the copy near a readable measure instead of running
	// the full width of whatever card it lands in.
	MyMessage->SetWrapTextAt(Theme.GetSpace(EDsSpace::S8) * 10.0f);

	const bool bHasAction = !ActionText.IsEmpty();
	ActionStyle = FDsStyleCache::GetButtonStyle(Theme, UDsTheme::VariantName(ActionVariant));
	MyAction->SetButtonStyle(ActionStyle.Get());
	MyAction->SetContentPadding(FDsStyles::GetButtonContentPadding(Theme, EDsControlSize::Medium, false));
	MyAction->SetPressAnimDuration(Theme.GetMotionFast());
	MyAction->SetFocusRingParams(FDsStyles::MakeFocusRingParams(Theme), Theme.RadiusMD);
	MyActionLabel->SetText(ActionText);
	MyActionLabel->SetFont(FDsStyles::GetButtonFont(Theme, EDsControlSize::Medium));
	MyActionLabel->SetTransformPolicy(FDsStyles::GetTextCase(Theme.Label));
	MyActionBox->SetHeightOverride(Theme.GetControlHeight(EDsControlSize::Medium));
	MyActionBox->SetPadding(FMargin(0.0f, Theme.GetSpace(EDsSpace::S5), 0.0f, 0.0f));
	MyActionBox->SetVisibility(bHasAction ? EVisibility::Visible : EVisibility::Collapsed);

	DsAccessibility::SetLabel(MyAction, ActionText);
	DsAccessibility::SetChildrenAccessible(MyAction, false);
	DsAccessibility::SetDecorative(MyIcon);
}

void UDsEmptyState::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsEmptyState::HandleActionClicked()
{
	OnActionClicked.Broadcast();
	OnActionClickedNative.Broadcast();
	return FReply::Handled();
}

void UDsEmptyState::SetTitle(FText InTitle)
{
	Title = InTitle;
	ApplyDsStyle();
}

void UDsEmptyState::SetMessage(FText InMessage)
{
	Message = InMessage;
	ApplyDsStyle();
}

void UDsEmptyState::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsEmptyState::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyIcon.Reset();
	MyIconBox.Reset();
	MyTitle.Reset();
	MyMessage.Reset();
	MyAction.Reset();
	MyActionLabel.Reset();
	MyActionBox.Reset();
	ActionStyle.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsEmptyState::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
