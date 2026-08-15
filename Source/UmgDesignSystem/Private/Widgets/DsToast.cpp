// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsToast.h"

#include "DsAccessibility.h"
#include "DsWidgetHelpers.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

struct FDsToastButtons
{
	DsWidgetHelpers::FIconButton Dismiss;
};

FName UDsToast::SeverityIcon(EDsSeverity Severity)
{
	switch (Severity)
	{
	case EDsSeverity::Success: return TEXT("check");
	case EDsSeverity::Warning: return TEXT("warning");
	case EDsSeverity::Danger: return TEXT("error");
	case EDsSeverity::Info:
	default: return TEXT("info");
	}
}

TSharedRef<SWidget> UDsToast::RebuildWidget()
{
	Buttons = MakePimpl<FDsToastButtons>();
	Buttons->Dismiss.Build(FOnClicked::CreateUObject(this, &UDsToast::HandleDismissClicked));

	MyStripe = SNew(SImage).Image(&StripeBrush);
	MyIcon = SNew(SImage).Image(&IconBrush);
	MyTitle = SNew(STextBlock);
	MyMessage = SNew(STextBlock).AutoWrapText(true);

	SAssignNew(MyCard, SBorder)
		.BorderImage(&CardBrush)
		.Padding(0.0f)
		[
			SNew(SHorizontalBox)
			// The severity stripe runs the full height of the card.
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SAssignNew(MyStripeBox, SBox)
				[
					MyStripe.ToSharedRef()
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				SAssignNew(MyIconBox, SBox)
				[
					MyIcon.ToSharedRef()
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					MyTitle.ToSharedRef()
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MyMessage.ToSharedRef()
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				Buttons->Dismiss.Box.ToSharedRef()
			]
		];

	MyBox = SNew(SBox)[MyCard.ToSharedRef()];

	ThemeBinding.Bind(this, &UDsToast::HandleThemeChanged);

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsToast::ApplyDsStyle()
{
	if (!MyCard.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const FLinearColor Accent = Theme.GetSeverityColor(Severity);
	const float Inset = Theme.GetSpace(EDsSpace::S3);

	MyBox->SetWidthOverride(Theme.ScaleMetric(Theme.Metrics.ToastWidth));

	CardBrush = FDsStyles::MakeOverlaySurfaceBrush(Theme, Theme.RadiusMD);
	MyCard->SetBorderImage(&CardBrush);

	StripeBrush = FDsStyles::MakeRoundedBrush(Accent, 0.0f);
	MyStripe->SetImage(&StripeBrush);
	MyStripeBox->SetWidthOverride(Theme.ScaleMetric(Theme.Metrics.ToastStripeWidth));

	IconBrush = UDsIconLibrary::MakeIconBrush(SeverityIcon(Severity),
		Theme.GetIconSize(EDsIconSize::MD), Accent);
	MyIcon->SetImage(&IconBrush);
	MyIconBox->SetWidthOverride(Theme.GetIconSize(EDsIconSize::MD));
	MyIconBox->SetHeightOverride(Theme.GetIconSize(EDsIconSize::MD));
	MyIconBox->SetPadding(FMargin(Inset, Inset, 0.0f, Inset));

	MyTitle->SetText(Title);
	MyTitle->SetFont(Theme.MakeFontInfo(Theme.Body1.Size, EDsFontWeight::Bold));
	MyTitle->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));
	MyTitle->SetMargin(FMargin(Inset, Inset, Inset, 0.0f));
	MyTitle->SetVisibility(Title.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);

	MyMessage->SetText(Message);
	MyMessage->SetFont(Theme.MakeFontInfo(EDsTextRole::Body2));
	MyMessage->SetColorAndOpacity(FSlateColor(Theme.TextSecondary));
	MyMessage->SetMargin(FMargin(Inset, Theme.GetSpace(EDsSpace::S1), Inset, Inset));
	MyMessage->SetVisibility(Message.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);
	// The title carries the bottom inset when there is no detail line.
	if (Message.IsEmpty())
	{
		MyTitle->SetMargin(FMargin(Inset));
	}

	Buttons->Dismiss.Restyle(Theme, TEXT("close"), EDsControlSize::Small, TEXT("ghost"));
	Buttons->Dismiss.Box->SetPadding(FMargin(0.0f, Theme.GetSpace(EDsSpace::S1),
		Theme.GetSpace(EDsSpace::S1), 0.0f));
	Buttons->Dismiss.Box->SetVisibility(bDismissible ? EVisibility::Visible : EVisibility::Collapsed);
	DsAccessibility::SetLabel(Buttons->Dismiss.Button, LOCTEXT("DismissToast", "Dismiss"));

	// One announcement for the whole toast, severity first: a screen-reader
	// user needs to know it is an error before they hear the detail.
	const FText SeverityWord = FText::FromString(StaticEnum<EDsSeverity>()
		->GetDisplayNameTextByValue(static_cast<int64>(Severity)).ToString());
	DsAccessibility::SetLabel(MyCard, FText::Format(LOCTEXT("ToastA11y", "{0}. {1}. {2}"),
		SeverityWord, Title, Message));
	DsAccessibility::SetChildrenAccessible(MyCard, false);
}

void UDsToast::HandleThemeChanged()
{
	if (MyCard.IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsToast::HandleDismissClicked()
{
	Dismiss();
	return FReply::Handled();
}

void UDsToast::Dismiss()
{
	OnDismissed.Broadcast();
	OnDismissedNative.Broadcast();
}

void UDsToast::SetToast(EDsSeverity InSeverity, FText InTitle, FText InMessage)
{
	Severity = InSeverity;
	Title = InTitle;
	Message = InMessage;
	ApplyDsStyle();
}

void UDsToast::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsToast::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBox.Reset();
	MyCard.Reset();
	MyStripe.Reset();
	MyStripeBox.Reset();
	MyIcon.Reset();
	MyIconBox.Reset();
	MyTitle.Reset();
	MyMessage.Reset();
	if (Buttons)
	{
		Buttons->Dismiss.Reset();
	}
	Buttons.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsToast::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
