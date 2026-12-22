// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsModal.h"

#include "DsAccessibility.h"
#include "DsWidgetHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

struct FDsModalButtons
{
	DsWidgetHelpers::FTextButton Confirm;
	DsWidgetHelpers::FTextButton Cancel;
};

namespace
{
	/**
	 * The scrim. Swallows every pointer event so the screen behind a modal
	 * really is unreachable, and answers Escape and Enter so the dialog can be
	 * resolved without a mouse.
	 */
	class SDsModalScrim : public SBorder
	{
	public:
		SLATE_BEGIN_ARGS(SDsModalScrim) {}
			SLATE_ARGUMENT(const FSlateBrush*, BrushPtr)
			SLATE_EVENT(FSimpleDelegate, OnCancel)
			SLATE_EVENT(FSimpleDelegate, OnConfirm)
			SLATE_ARGUMENT(bool, DismissOnClick)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnCancel = InArgs._OnCancel;
			OnConfirm = InArgs._OnConfirm;
			bDismissOnClick = InArgs._DismissOnClick;

			SBorder::Construct(SBorder::FArguments()
				.BorderImage(InArgs._BrushPtr)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.Padding(0.0f)
				[
					InArgs._Content.Widget
				]);
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }

		virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			// Handled unconditionally: even when the scrim does not dismiss, the
			// click must not fall through to the game underneath.
			if (bDismissOnClick)
			{
				OnCancel.ExecuteIfBound();
			}
			return FReply::Handled();
		}

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			if (Event.GetKey() == EKeys::Escape)
			{
				OnCancel.ExecuteIfBound();
				return FReply::Handled();
			}
			if (Event.GetKey() == EKeys::Enter)
			{
				OnConfirm.ExecuteIfBound();
				return FReply::Handled();
			}
			return SBorder::OnKeyDown(Geometry, Event);
		}

	private:
		FSimpleDelegate OnCancel;
		FSimpleDelegate OnConfirm;
		bool bDismissOnClick = true;
	};
}

TSharedRef<SWidget> UDsModal::RebuildWidget()
{
	Buttons = MakePimpl<FDsModalButtons>();
	Buttons->Confirm.Build(FOnClicked::CreateUObject(this, &UDsModal::HandleConfirm));
	Buttons->Cancel.Build(FOnClicked::CreateUObject(this, &UDsModal::HandleCancel));

	MyTitle = SNew(STextBlock);
	MyMessage = SNew(STextBlock).AutoWrapText(true);

	SAssignNew(MyCard, SBorder)
		.BorderImage(&CardBrush)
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
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					Buttons->Cancel.Box.ToSharedRef()
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					Buttons->Confirm.Box.ToSharedRef()
				]
			]
		];

	MyCardBox = SNew(SBox)[MyCard.ToSharedRef()];

	SAssignNew(MyScrim, SDsModalScrim)
		.BrushPtr(&ScrimBrush)
		.DismissOnClick(bDismissOnScrimClick)
		.OnCancel(FSimpleDelegate::CreateWeakLambda(this, [this]() { HandleCancel(); }))
		.OnConfirm(FSimpleDelegate::CreateWeakLambda(this, [this]() { HandleConfirm(); }))
		[
			MyCardBox.ToSharedRef()
		];

	ThemeBinding.Bind(this, &UDsModal::HandleThemeChanged);

	ApplyDsStyle();
	return MyScrim.ToSharedRef();
}

void UDsModal::ApplyDsStyle()
{
	if (!MyCard.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Inset = Theme.GetSpace(EDsSpace::S5);

	ScrimBrush = FDsStyles::MakeScrimBrush(Theme);
	MyScrim->SetBorderImage(&ScrimBrush);

	CardBrush = FDsStyles::MakeOverlaySurfaceBrush(Theme, Theme.RadiusLG);
	MyCard->SetBorderImage(&CardBrush);
	MyCard->SetPadding(FMargin(Inset));
	MyCardBox->SetMaxDesiredWidth(Theme.ScaleMetric(Theme.Metrics.ModalMaxWidth));

	MyTitle->SetText(Title);
	FDsStyles::SetTextRole(*MyTitle, Theme, EDsTextRole::H3);
	MyTitle->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));
	MyTitle->SetVisibility(Title.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);

	MyMessage->SetText(Message);
	FDsStyles::SetTextRole(*MyMessage, Theme, EDsTextRole::Body1);
	MyMessage->SetColorAndOpacity(FSlateColor(Theme.TextSecondary));
	MyMessage->SetMargin(FMargin(0.0f, Theme.GetSpace(EDsSpace::S2), 0.0f,
		Theme.GetSpace(EDsSpace::S5)));
	MyMessage->SetVisibility(Message.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);

	// The affirmative action sits on the right, nearest the thumb on a pad and
	// last in reading order - the position players already expect.
	Buttons->Confirm.Restyle(Theme, ConfirmText, EDsControlSize::Medium,
		UDsTheme::VariantName(ConfirmVariant));
	Buttons->Cancel.Restyle(Theme, CancelText, EDsControlSize::Medium, TEXT("ghost"));
	Buttons->Cancel.Box->SetPadding(FMargin(0.0f, 0.0f, Theme.GetSpace(EDsSpace::S2), 0.0f));
	Buttons->Cancel.Box->SetVisibility(CancelText.IsEmpty()
		? EVisibility::Collapsed : EVisibility::Visible);
	Buttons->Confirm.Box->SetVisibility(ConfirmText.IsEmpty()
		? EVisibility::Collapsed : EVisibility::Visible);

	DsAccessibility::SetLabel(MyCard, FText::Format(LOCTEXT("ModalA11y", "{0}. {1}"), Title, Message));
	DsAccessibility::SetLabel(Buttons->Confirm.Button, ConfirmText);
	DsAccessibility::SetLabel(Buttons->Cancel.Button, CancelText);
}

void UDsModal::HandleThemeChanged()
{
	if (MyCard.IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsModal::HandleConfirm()
{
	OnConfirmed.Broadcast();
	OnConfirmedNative.Broadcast();
	return FReply::Handled();
}

FReply UDsModal::HandleCancel()
{
	OnCancelled.Broadcast();
	OnCancelledNative.Broadcast();
	return FReply::Handled();
}

void UDsModal::SetModal(FText InTitle, FText InMessage, FText InConfirmText, FText InCancelText)
{
	Title = InTitle;
	Message = InMessage;
	ConfirmText = InConfirmText;
	CancelText = InCancelText;
	ApplyDsStyle();
}

void UDsModal::FocusConfirm()
{
	if (Buttons && Buttons->Confirm.Button.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetKeyboardFocus(Buttons->Confirm.Button,
			EFocusCause::SetDirectly);
	}
}

void UDsModal::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsModal::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyScrim.Reset();
	MyCard.Reset();
	MyCardBox.Reset();
	MyTitle.Reset();
	MyMessage.Reset();
	if (Buttons)
	{
		Buttons->Confirm.Reset();
		Buttons->Cancel.Reset();
	}
	Buttons.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsModal::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
