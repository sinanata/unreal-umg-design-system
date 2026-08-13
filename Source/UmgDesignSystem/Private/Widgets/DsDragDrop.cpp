// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsDragDrop.h"

#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

// ---------------------------------------------------------------------------
// Slate: the chip surface that recognizes the drag gesture
// ---------------------------------------------------------------------------

class SDsDragChipSlate : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDsDragChipSlate) {}
		SLATE_ARGUMENT(const FSlateBrush*, ChipBrush)
		SLATE_ARGUMENT(const FSlateBrush*, IconBrush)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UDsDragChip* InOwner)
	{
		Owner = InOwner;
		SetCursor(EMouseCursor::Hand);

		ChildSlot
		[
			SNew(SBox)
			.HeightOverride(24.0f)
			[
				SNew(SBorder)
				.BorderImage(InArgs._ChipBrush)
				.Padding(FMargin(8.0f, 0.0f, 12.0f, 0.0f))
				.VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0.0f, 0.0f, 8.0f, 0.0f)
					[
						SAssignNew(IconImage, SImage)
						.Image(InArgs._IconBrush)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SAssignNew(LabelText, STextBlock)
					]
				]
			]
		];
	}

	void SetLabel(const FText& InLabel)
	{
		if (LabelText.IsValid())
		{
			LabelText->SetText(InLabel);
		}
	}

	void SetLabelStyle(const FSlateFontInfo& InFont, const FLinearColor& InInk)
	{
		if (LabelText.IsValid())
		{
			LabelText->SetFont(InFont);
			LabelText->SetColorAndOpacity(FSlateColor(InInk));
		}
	}

	void SetIconVisible(bool bVisible)
	{
		if (IconImage.IsValid())
		{
			IconImage->SetVisibility(bVisible ? EVisibility::Visible : EVisibility::Collapsed);
		}
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (IsEnabled() && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
		}
		return FReply::Unhandled();
	}

	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (UDsDragChip* OwnerChip = Owner.Get())
		{
			return OwnerChip->HandleDragDetected();
		}
		return FReply::Unhandled();
	}

private:
	TWeakObjectPtr<UDsDragChip> Owner;
	TSharedPtr<SImage> IconImage;
	TSharedPtr<STextBlock> LabelText;
};

// ---------------------------------------------------------------------------
// Slate: the drop surface
// ---------------------------------------------------------------------------

class SDsDropZoneSlate : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDsDropZoneSlate) {}
		SLATE_ARGUMENT(const FSlateBrush*, ZoneBrush)
		SLATE_ARGUMENT(const FSlateBrush*, DragOverBrush)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UDsDropZone* InOwner)
	{
		Owner = InOwner;
		ZoneBrush = InArgs._ZoneBrush;
		DragOverBrush = InArgs._DragOverBrush;

		ChildSlot
		[
			SAssignNew(Border, SBorder)
			.BorderImage(ZoneBrush)
			.Padding(FMargin(12.0f))
		];
	}

	void SetContent(const TSharedRef<SWidget>& InContent)
	{
		if (Border.IsValid())
		{
			Border->SetContent(InContent);
		}
	}

	virtual void OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		if (Border.IsValid() && DragDropEvent.GetOperationAs<FDsDragDropOp>().IsValid())
		{
			Border->SetBorderImage(DragOverBrush);
		}
	}

	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override
	{
		if (Border.IsValid())
		{
			Border->SetBorderImage(ZoneBrush);
		}
	}

	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		if (Border.IsValid())
		{
			Border->SetBorderImage(ZoneBrush);
		}
		if (const TSharedPtr<FDsDragDropOp> Operation = DragDropEvent.GetOperationAs<FDsDragDropOp>())
		{
			if (UDsDropZone* OwnerZone = Owner.Get())
			{
				OwnerZone->HandleDropped(*Operation);
			}
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

private:
	TWeakObjectPtr<UDsDropZone> Owner;
	TSharedPtr<SBorder> Border;
	const FSlateBrush* ZoneBrush = nullptr;
	const FSlateBrush* DragOverBrush = nullptr;
};

// ---------------------------------------------------------------------------
// FDsDragDropOp
// ---------------------------------------------------------------------------

TSharedRef<FDsDragDropOp> FDsDragDropOp::New(UDsDragChip* InSourceChip)
{
	TSharedRef<FDsDragDropOp> Operation = MakeShareable(new FDsDragDropOp());
	Operation->ItemId = InSourceChip->ItemId;
	Operation->SourceChip = InSourceChip;
	Operation->GhostLabel = InSourceChip->Label;
	Operation->bGhostHasIcon = !InSourceChip->Icon.IsNone();

	// The ghost is the chip lifted onto the elevated surface with an accent
	// border - resolved now so the decorator never touches the theme again.
	const UDsTheme& Theme = *UDsTheme::Resolve(InSourceChip);
	Operation->GhostInk = InSourceChip->bAccented ? Theme.Primary.Base : Theme.TextSecondary;
	Operation->GhostBrush = FDsStyles::MakeRoundedBrush(
		Theme.SurfaceElevated, 12.0f, Theme.Primary.Base, Theme.BorderRegular);
	Operation->GhostFont = Theme.MakeFontInfo(Theme.Caption.Size, EDsFontWeight::Bold, 90);
	if (Operation->bGhostHasIcon)
	{
		Operation->GhostIconBrush = UDsIconLibrary::MakeIconBrush(
			InSourceChip->Icon, 14.0f, Operation->GhostInk);
	}

	TSharedRef<SHorizontalBox> Content = SNew(SHorizontalBox);
	if (Operation->bGhostHasIcon)
	{
		Content->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, 8.0f, 0.0f)
			[
				SNew(SImage).Image(&Operation->GhostIconBrush)
			];
	}
	Content->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Operation->GhostLabel)
			.Font(Operation->GhostFont)
			.ColorAndOpacity(FSlateColor(Operation->GhostInk))
		];

	Operation->Decorator = SNew(SBox)
		.HeightOverride(24.0f)
		.RenderOpacity(0.92f)
		[
			SNew(SBorder)
			.BorderImage(&Operation->GhostBrush)
			.Padding(FMargin(8.0f, 0.0f, 12.0f, 0.0f))
			.VAlign(VAlign_Center)
			[
				Content
			]
		];
	// Measured now so the first OnDragged can center on the pointer.
	Operation->Decorator->SlatePrepass();

	Operation->Construct();
	return Operation;
}

TSharedPtr<SWidget> FDsDragDropOp::GetDefaultDecorator() const
{
	return Decorator;
}

void FDsDragDropOp::OnDragged(const FDragDropEvent& DragDropEvent)
{
	// The in-viewport painter reads DecoratorPosition; ride the pointer,
	// centered like the source chip under the finger.
	const FVector2D GhostSize = Decorator.IsValid()
		? FVector2D(Decorator->GetDesiredSize())
		: FVector2D::ZeroVector;
	DecoratorPosition = FVector2D(DragDropEvent.GetScreenSpacePosition()) - GhostSize * 0.5;
}

void FDsDragDropOp::OnDrop(bool bDropWasHandled, const FPointerEvent& MouseEvent)
{
	// Fires however the drag ends; the source chip un-dims here.
	if (UDsDragChip* Chip = SourceChip.Get())
	{
		Chip->HandleDragEnded();
	}
	FGameDragDropOperation::OnDrop(bDropWasHandled, MouseEvent);
}

// ---------------------------------------------------------------------------
// UDsDragChip
// ---------------------------------------------------------------------------

TSharedRef<SWidget> UDsDragChip::RebuildWidget()
{
	ApplyDsStyle();

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsDragChip::HandleThemeChanged);
	}

	MyChip = SNew(SDsDragChipSlate, this)
		.ChipBrush(&ChipBrush)
		.IconBrush(&IconBrush);

	SynchronizeProperties();
	return MyChip.ToSharedRef();
}

void UDsDragChip::ApplyDsStyle()
{
	const UDsTheme& Theme = *UDsTheme::Resolve(this);

	// Owned chip: quiet outline. Accented chip: soft accent fill + accent ink.
	const FLinearColor Ink = bAccented ? Theme.Primary.Base : Theme.TextSecondary;
	ChipBrush = bAccented
		? FDsStyles::MakeRoundedBrush(Theme.Primary.Soft, 12.0f, Theme.Primary.Base, Theme.BorderThin)
		: FDsStyles::MakeRoundedBrush(FLinearColor::Transparent, 12.0f, Theme.BorderStrong, Theme.BorderThin);
	IconBrush = Icon.IsNone()
		? FSlateBrush()
		: UDsIconLibrary::MakeIconBrush(Icon, 14.0f, Ink);

	if (MyChip.IsValid())
	{
		MyChip->SetLabelStyle(Theme.MakeFontInfo(Theme.Caption.Size, EDsFontWeight::Bold, 90), Ink);
	}
}

void UDsDragChip::HandleThemeChanged()
{
	if (MyChip.IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsDragChip::HandleDragDetected()
{
	OnDragStarted.Broadcast(this);
	if (MyChip.IsValid())
	{
		// is-dragging: the source dims while its ghost is out.
		MyChip->SetRenderOpacity(0.35f);
	}
	return FReply::Handled().BeginDragDrop(FDsDragDropOp::New(this));
}

void UDsDragChip::HandleDragEnded()
{
	if (MyChip.IsValid())
	{
		MyChip->SetRenderOpacity(1.0f);
	}
}

void UDsDragChip::SetAccented(bool bInAccented)
{
	bAccented = bInAccented;
	ApplyDsStyle();
}

void UDsDragChip::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
	if (MyChip.IsValid())
	{
		MyChip->SetLabel(Label);
		MyChip->SetIconVisible(!Icon.IsNone());
	}
}

void UDsDragChip::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyChip.Reset();
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsDragChip::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

// ---------------------------------------------------------------------------
// UDsDropZone
// ---------------------------------------------------------------------------

TSharedRef<SWidget> UDsDropZone::RebuildWidget()
{
	ApplyDsStyle();

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsDropZone::HandleThemeChanged);
	}

	MyZone = SNew(SDsDropZoneSlate, this)
		.ZoneBrush(&ZoneBrush)
		.DragOverBrush(&ZoneDragOverBrush);

	if (GetChildrenCount() > 0)
	{
		if (UWidget* Content = GetContentSlot() ? GetContentSlot()->Content : nullptr)
		{
			MyZone->SetContent(Content->TakeWidget());
		}
	}
	return MyZone.ToSharedRef();
}

void UDsDropZone::ApplyDsStyle()
{
	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	ZoneBrush = FDsStyles::MakeRoundedBrush(
		Theme.Surface, Theme.RadiusMD, Theme.BorderColor, Theme.BorderThin);
	// is-drag-over: soft accent wash behind an accent hairline.
	ZoneDragOverBrush = FDsStyles::MakeRoundedBrush(
		Theme.Primary.Soft, Theme.RadiusMD, Theme.Primary.Base, Theme.BorderThin);
}

void UDsDropZone::HandleThemeChanged()
{
	if (MyZone.IsValid())
	{
		// Both brushes are re-filled in place; Slate keeps the same pointers.
		ApplyDsStyle();
	}
}

void UDsDropZone::HandleDropped(const FDsDragDropOp& Operation)
{
	UDsDragChip* Chip = Operation.SourceChip.Get();
	OnItemDropped.Broadcast(this, Operation.ItemId, Chip);
	OnItemDroppedNative.Broadcast(this, Operation.ItemId, Chip);
}

void UDsDropZone::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyZone.IsValid() && InSlot->Content)
	{
		MyZone->SetContent(InSlot->Content->TakeWidget());
	}
}

void UDsDropZone::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyZone.IsValid())
	{
		MyZone->SetContent(SNullWidget::NullWidget);
	}
}

void UDsDropZone::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsDropZone::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyZone.Reset();
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsDropZone::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
