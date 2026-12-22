// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsDragDrop.h"

#include "DsIconLibrary.h"
#include "DsAccessibility.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SDsFocusRing.h"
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

		// Geometry arrives later, from the theme, through SetMetrics: a Slate
		// widget built here has no world to resolve a theme through.
		ChildSlot
		[
			SAssignNew(HeightBox, SBox)
			[
				SAssignNew(ChipBorder, SBorder)
				.BorderImage(InArgs._ChipBrush)
				.VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.Expose(IconSlot)
					.AutoWidth()
					.VAlign(VAlign_Center)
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

	/** Pushes the theme's chip geometry in. Called on every restyle. */
	void SetMetrics(float InHeight, const FMargin& InPadding, float InIconGap)
	{
		if (HeightBox.IsValid())
		{
			HeightBox->SetHeightOverride(InHeight);
		}
		if (ChipBorder.IsValid())
		{
			ChipBorder->SetPadding(InPadding);
		}
		if (IconSlot)
		{
			IconSlot->SetPadding(FMargin(0.0f, 0.0f, InIconGap, 0.0f));
		}
	}

	void SetLabel(const FText& InLabel)
	{
		if (LabelText.IsValid())
		{
			LabelText->SetText(InLabel);
		}
	}

	void SetLabelStyle(const UDsTheme& Theme, const FLinearColor& InInk)
	{
		if (LabelText.IsValid())
		{
			FDsStyles::SetLabelStyle(*LabelText, Theme, Theme.Caption.Size, 90);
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

	/** Ring tokens, pushed in with the rest of the chip's geometry. */
	void SetFocusRing(const FDsFocusRingParams& InFocus, float InRadius)
	{
		Focus = InFocus;
		FocusRadius = InRadius;
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (IsEnabled() && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
		}
		return FReply::Unhandled();
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	/** The chip owns its focus visual - see DsFocusRing::SuppressEngineFocusRectangle. */
	virtual TOptional<bool> OnQueryShowFocus(const EFocusCause InFocusCause) const override
	{
		return DsFocusRing::SuppressEngineFocusRectangle();
	}

	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
	{
		if (IsEnabled() && FSlateApplication::IsInitialized())
		{
			const EUINavigationAction Action =
				FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent);

			// Accept picks up, and picks back down: pressing it twice on the
			// same chip is the way out for a user who did not mean to lift it.
			if (Action == EUINavigationAction::Accept)
			{
				if (FDsDragCarry::Get() == Owner.Get())
				{
					FDsDragCarry::Cancel();
				}
				else
				{
					FDsDragCarry::Begin(Owner.Get());
				}
				return FReply::Handled();
			}
			if (Action == EUINavigationAction::Back && FDsDragCarry::IsCarrying())
			{
				FDsDragCarry::Cancel();
				return FReply::Handled();
			}
		}
		return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const int32 ContentLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect,
			OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
		if (!HasAnyUserFocus().IsSet() || !ShouldBeEnabled(bParentEnabled))
		{
			return ContentLayer;
		}
		return DsFocusRing::Paint(OutDrawElements, ContentLayer + 1, AllottedGeometry, InWidgetStyle,
			ESlateDrawEffect::None, Focus.Color, Focus.Width, Focus.Offset, FocusRadius);
	}

	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (UDsDragChip* OwnerChip = Owner.Get())
		{
			return OwnerChip->HandleDragDetected();
		}
		return FReply::Unhandled();
	}

	/**
	 * While something is in hand, navigation belongs to the carry: every
	 * direction moves between drop zones, and nothing wanders off the page
	 * still holding an item.
	 */
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry,
		const FNavigationEvent& InNavigationEvent) override
	{
		if (FDsDragCarry::IsCarrying())
		{
			if (const TSharedPtr<SWidget> Zone = FDsDragCarry::NextZoneWidget(
				this, InNavigationEvent.GetNavigationType()))
			{
				return FNavigationReply::Explicit(Zone);
			}
		}
		return SCompoundWidget::OnNavigation(MyGeometry, InNavigationEvent);
	}

private:
	TWeakObjectPtr<UDsDragChip> Owner;
	FDsFocusRingParams Focus;
	float FocusRadius = 0.0f;
	TSharedPtr<SImage> IconImage;
	TSharedPtr<STextBlock> LabelText;
	TSharedPtr<SBox> HeightBox;
	TSharedPtr<SBorder> ChipBorder;
	/** Owned by ChipBorder's box; dies with this widget, so no manual clear. */
	SHorizontalBox::FSlot* IconSlot = nullptr;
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
			// A carried chip washes the zone the moment it is the focused
			// destination, which is the same signal the pointer gets from
			// hovering - one look for both devices.
			.BorderImage_Lambda([this]() -> const FSlateBrush*
				{
					const bool bCarryTarget = FDsDragCarry::IsCarrying() && HasAnyUserFocus().IsSet();
					return (bPointerOver || bCarryTarget) ? DragOverBrush : ZoneBrush;
				})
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

	/** Ring tokens, pushed in with the zone's style. */
	void SetFocusRing(const FDsFocusRingParams& InFocus, float InRadius)
	{
		Focus = InFocus;
		FocusRadius = InRadius;
	}

	/**
	 * A zone is a destination only while something is in hand. Joining the
	 * navigation chain exactly then is what makes the route from a lifted chip
	 * to a zone the shortest one on screen, and keeps zones out of the way the
	 * rest of the time.
	 */
	virtual bool SupportsKeyboardFocus() const override { return FDsDragCarry::IsCarrying(); }

	/** The zone owns its focus visual - see DsFocusRing::SuppressEngineFocusRectangle. */
	virtual TOptional<bool> OnQueryShowFocus(const EFocusCause InFocusCause) const override
	{
		return DsFocusRing::SuppressEngineFocusRectangle();
	}

	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
	{
		if (FDsDragCarry::IsCarrying() && FSlateApplication::IsInitialized())
		{
			const EUINavigationAction Action =
				FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent);
			if (Action == EUINavigationAction::Accept)
			{
				FDsDragCarry::DropOn(Owner.Get());
				return FReply::Handled();
			}
			if (Action == EUINavigationAction::Back)
			{
				FDsDragCarry::Cancel();
				return FReply::Handled();
			}
		}
		return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const int32 ContentLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect,
			OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
		if (!HasAnyUserFocus().IsSet() || !ShouldBeEnabled(bParentEnabled))
		{
			return ContentLayer;
		}
		return DsFocusRing::Paint(OutDrawElements, ContentLayer + 1, AllottedGeometry, InWidgetStyle,
			ESlateDrawEffect::None, Focus.Color, Focus.Width, Focus.Offset, FocusRadius);
	}


	/**
	 * While something is in hand, navigation belongs to the carry: every
	 * direction moves between drop zones, and nothing wanders off the page
	 * still holding an item.
	 */
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry,
		const FNavigationEvent& InNavigationEvent) override
	{
		if (FDsDragCarry::IsCarrying())
		{
			if (const TSharedPtr<SWidget> Zone = FDsDragCarry::NextZoneWidget(
				this, InNavigationEvent.GetNavigationType()))
			{
				return FNavigationReply::Explicit(Zone);
			}
		}
		return SCompoundWidget::OnNavigation(MyGeometry, InNavigationEvent);
	}

	virtual void OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		bPointerOver = DragDropEvent.GetOperationAs<FDsDragDropOp>().IsValid();
	}

	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override
	{
		bPointerOver = false;
	}

	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		bPointerOver = false;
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
	FDsFocusRingParams Focus;
	float FocusRadius = 0.0f;
	bool bPointerOver = false;
};

// ---------------------------------------------------------------------------
// FDsDragCarry - the controller's answer to a drag
// ---------------------------------------------------------------------------

namespace
{
	TWeakObjectPtr<UDsDragChip> GCarriedChip;
	TArray<TWeakObjectPtr<UDsDropZone>> GDropZones;
}

FSimpleMulticastDelegate FDsDragCarry::OnChanged;

UDsDragChip* FDsDragCarry::Get()
{
	return GCarriedChip.Get();
}

void FDsDragCarry::Begin(UDsDragChip* Chip)
{
	if (!Chip || GCarriedChip.Get() == Chip)
	{
		return;
	}

	Cancel();
	GCarriedChip = Chip;
	Chip->SetLiftedVisual(true);
	// The same event a pointer drag broadcasts: a project listening for a lift
	// should not have to care which device did the lifting.
	Chip->OnDragStarted.Broadcast(Chip);
	Chip->OnDragStartedNative.Broadcast(Chip);
	OnChanged.Broadcast();
}

void FDsDragCarry::DropOn(UDsDropZone* Zone)
{
	UDsDragChip* Chip = GCarriedChip.Get();
	if (!Chip || !Zone)
	{
		Cancel();
		return;
	}

	GCarriedChip.Reset();
	Chip->SetLiftedVisual(false);
	Zone->HandleDropped(Chip->ItemId, Chip);
	OnChanged.Broadcast();

	// Leave the user holding what they just moved. The drop usually reparents
	// the chip, and focus would otherwise land wherever the old widget was.
	Chip->FocusChip();
}

void FDsDragCarry::RegisterZone(UDsDropZone* Zone)
{
	GDropZones.RemoveAll([](const TWeakObjectPtr<UDsDropZone>& Existing) { return !Existing.IsValid(); });
	GDropZones.AddUnique(Zone);
}

void FDsDragCarry::UnregisterZone(UDsDropZone* Zone)
{
	GDropZones.RemoveAll([Zone](const TWeakObjectPtr<UDsDropZone>& Existing)
		{ return !Existing.IsValid() || Existing.Get() == Zone; });
}

TSharedPtr<SWidget> FDsDragCarry::NextZoneWidget(const SWidget* From, EUINavigation Direction)
{
	TArray<TSharedPtr<SWidget>> Widgets;
	for (const TWeakObjectPtr<UDsDropZone>& Zone : GDropZones)
	{
		if (UDsDropZone* Live = Zone.Get())
		{
			if (TSharedPtr<SWidget> Widget = Live->GetCachedWidget())
			{
				if (Widget->GetVisibility().IsVisible())
				{
					Widgets.Add(Widget);
				}
			}
		}
	}
	if (Widgets.Num() == 0)
	{
		return nullptr;
	}

	// Reading order, so "next" means the same thing every time.
	Widgets.Sort([](const TSharedPtr<SWidget>& A, const TSharedPtr<SWidget>& B)
		{
			const FVector2f PosA = A->GetTickSpaceGeometry().GetAbsolutePosition();
			const FVector2f PosB = B->GetTickSpaceGeometry().GetAbsolutePosition();
			return FMath::IsNearlyEqual(PosA.Y, PosB.Y) ? PosA.X < PosB.X : PosA.Y < PosB.Y;
		});

	const int32 CurrentIndex = Widgets.IndexOfByPredicate(
		[From](const TSharedPtr<SWidget>& W) { return W.Get() == From; });
	const bool bForward = Direction == EUINavigation::Down || Direction == EUINavigation::Right
		|| Direction == EUINavigation::Next;

	if (CurrentIndex == INDEX_NONE)
	{
		// Coming from the lifted chip: start at the end the direction implies.
		return bForward ? Widgets[0] : Widgets.Last();
	}
	const int32 NextIndex = (CurrentIndex + (bForward ? 1 : Widgets.Num() - 1)) % Widgets.Num();
	return Widgets[NextIndex];
}

void FDsDragCarry::Cancel()
{
	if (UDsDragChip* Chip = GCarriedChip.Get())
	{
		GCarriedChip.Reset();
		Chip->SetLiftedVisual(false);
		OnChanged.Broadcast();
	}
	else
	{
		GCarriedChip.Reset();
	}
}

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
		Theme.SurfaceElevated, Theme.RadiusLG, Theme.Primary.Base, Theme.BorderRegular);
	Operation->GhostFont = Theme.MakeLabelFont(Theme.Caption.Size, 90);
	if (Operation->bGhostHasIcon)
	{
		Operation->GhostIconBrush = UDsIconLibrary::MakeIconBrush(
			InSourceChip->Icon, Theme.ScaleMetric(Theme.Metrics.ButtonIconSize),
			Operation->GhostInk);
	}

	TSharedRef<SHorizontalBox> Content = SNew(SHorizontalBox);
	if (Operation->bGhostHasIcon)
	{
		Content->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, Theme.GetSpace(EDsSpace::S2), 0.0f)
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
			.TransformPolicy(FDsStyles::GetTextCase(Theme.Label))
			.ColorAndOpacity(FSlateColor(Operation->GhostInk))
		];

	Operation->Decorator = SNew(SBox)
		.HeightOverride(Theme.ScaleMetric(Theme.Metrics.ChipHeight))
		.RenderOpacity(Theme.Metrics.DragGhostOpacity)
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

	ThemeBinding.Bind(this, &UDsDragChip::HandleThemeChanged);

	MyChip = SNew(SDsDragChipSlate, this)
		.ChipBrush(&ChipBrush)
		.IconBrush(&IconBrush);

	SynchronizeProperties();
	return MyChip.ToSharedRef();
}

void UDsDragChip::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	// Owned chip: quiet outline. Accented chip: soft accent fill + accent ink.
	const FLinearColor Ink = bAccented ? Theme.Primary.Base : Theme.TextSecondary;
	ChipBrush = bAccented
		? FDsStyles::MakeRoundedBrush(Theme.Primary.Soft, Theme.RadiusLG,
			Theme.Primary.Base, Theme.BorderThin)
		: FDsStyles::MakeRoundedBrush(FLinearColor::Transparent, Theme.RadiusLG,
			Theme.BorderStrong, Theme.BorderThin);
	IconBrush = Icon.IsNone()
		? FSlateBrush()
		: UDsIconLibrary::MakeIconBrush(Icon,
			Theme.ScaleMetric(Theme.Metrics.ButtonIconSize), Ink);

	if (MyChip.IsValid())
	{
		MyChip->SetLabelStyle(Theme, Ink);
		MyChip->SetFocusRing(FDsStyles::MakeFocusRingParams(Theme), Theme.RadiusLG);
		MyChip->SetMetrics(
			Theme.ScaleMetric(Theme.Metrics.ChipHeight),
			FMargin(Theme.GetSpace(EDsSpace::S2), 0.0f, Theme.GetSpace(EDsSpace::S3), 0.0f),
			Icon.IsNone() ? 0.0f : Theme.GetSpace(EDsSpace::S2));
		// A chip is a draggable object with no other affordance for a screen
		// reader, so its label has to carry the name.
		DsAccessibility::SetLabel(MyChip, Label);
		DsAccessibility::SetChildrenAccessible(MyChip, false);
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
	// A pointer drag beats a carry: whichever device moved last is the one the
	// user is holding.
	FDsDragCarry::Cancel();
	OnDragStarted.Broadcast(this);
	OnDragStartedNative.Broadcast(this);
	SetLiftedVisual(true);
	return FReply::Handled().BeginDragDrop(FDsDragDropOp::New(this));
}

void UDsDragChip::HandleDragEnded()
{
	SetLiftedVisual(false);
}

void UDsDragChip::SetLiftedVisual(bool bLifted)
{
	if (MyChip.IsValid())
	{
		// is-dragging: the source dims while it is out, in a ghost or in hand.
		MyChip->SetRenderOpacity(bLifted ? 0.35f : 1.0f);
	}
}

void UDsDragChip::FocusChip()
{
	if (MyChip.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetKeyboardFocus(MyChip, EFocusCause::SetDirectly);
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
	// A carried chip whose widget is going away would leave the zones focusable
	// with nothing to put in them.
	if (FDsDragCarry::Get() == this)
	{
		FDsDragCarry::Cancel();
	}
	MyChip.Reset();
	ThemeBinding.Unbind();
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

	ThemeBinding.Bind(this, &UDsDropZone::HandleThemeChanged);

	MyZone = SNew(SDsDropZoneSlate, this)
		.ZoneBrush(&ZoneBrush)
		.DragOverBrush(&ZoneDragOverBrush);
	FDsDragCarry::RegisterZone(this);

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
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	ZoneBrush = FDsStyles::MakeRoundedBrush(
		Theme.Surface, Theme.RadiusMD, Theme.BorderColor, Theme.BorderThin);
	// is-drag-over: soft accent wash behind an accent hairline.
	ZoneDragOverBrush = FDsStyles::MakeRoundedBrush(
		Theme.Primary.Soft, Theme.RadiusMD, Theme.Primary.Base, Theme.BorderThin);

	if (MyZone.IsValid())
	{
		MyZone->SetFocusRing(FDsStyles::MakeFocusRingParams(Theme), Theme.RadiusMD);
	}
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
	HandleDropped(Operation.ItemId, Operation.SourceChip.Get());
}

void UDsDropZone::HandleDropped(FName ItemId, UDsDragChip* Chip)
{
	OnItemDropped.Broadcast(this, ItemId, Chip);
	OnItemDroppedNative.Broadcast(this, ItemId, Chip);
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
	FDsDragCarry::UnregisterZone(this);
	MyZone.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsDropZone::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
