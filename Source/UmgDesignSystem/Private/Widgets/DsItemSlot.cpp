// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsItemSlot.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Engine/Texture2D.h"
#include "Slate/SDsButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsItemSlot::RebuildWidget()
{
	MyContent = SNew(SImage).Image(&ContentBrush);
	MyCountText = SNew(STextBlock);

	MyButton = SNew(SDsButton)
		.ButtonStyle(&FrameStyle)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, HandleClicked))
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				MyContent.ToSharedRef()
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)
			[
				SAssignNew(MyCountChip, SBorder)
				.BorderImage(&CountBrush)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					MyCountText.ToSharedRef()
				]
			]
		];

	MyBox = SNew(SBox)[MyButton.ToSharedRef()];

	ThemeBinding.Bind(this, &UDsItemSlot::HandleThemeChanged);

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsItemSlot::ApplyDsStyle()
{
	if (!MyButton.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	// A slot is a square built from the large control height, so a row of them
	// lines up with the buttons beside it and scales with density.
	const float Edge = SlotSize > 0.0f
		? Theme.ScaleMetric(SlotSize)
		: Theme.GetControlHeight(EDsControlSize::Large) * 1.25f;
	MyBox->SetWidthOverride(Edge);
	MyBox->SetHeightOverride(Edge);

	const FLinearColor RarityColor = Theme.GetRarityColor(Rarity);
	const float R = Theme.RadiusMD;

	// Empty slots keep the frame and drop the colour: the grid holds its shape
	// whether or not it is full, which is what stops an inventory reflowing as
	// items come and go.
	const FLinearColor Edge1 = bEmpty ? Theme.BorderColor : RarityColor;
	const FLinearColor Fill = bEmpty
		? Theme.Background
		: RarityColor.CopyWithNewOpacity(0.12f);
	const float Border = bSelected ? Theme.BorderRegular : Theme.BorderThin;

	FrameStyle = FButtonStyle();
	FrameStyle.SetNormal(FDsStyles::MakeRoundedBrush(Fill, R,
		bSelected ? Theme.FocusRing : Edge1, Border));
	FrameStyle.SetHovered(FDsStyles::MakeRoundedBrush(
		bEmpty ? Theme.SurfaceElevated : RarityColor.CopyWithNewOpacity(0.2f), R,
		bSelected ? Theme.FocusRing : Edge1, Border));
	FrameStyle.SetPressed(FDsStyles::MakeRoundedBrush(
		bEmpty ? Theme.SurfaceHover : RarityColor.CopyWithNewOpacity(0.26f), R, Edge1, Border));
	FrameStyle.SetDisabled(FDsStyles::MakeRoundedBrush(Theme.SurfaceElevated, R,
		Theme.BorderColor, Theme.BorderThin));
	FrameStyle.SetNormalForeground(Theme.TextPrimary);
	FrameStyle.SetHoveredForeground(Theme.TextPrimary);
	FrameStyle.SetPressedForeground(Theme.TextPrimary);
	FrameStyle.SetDisabledForeground(Theme.TextDisabled);
	FrameStyle.SetNormalPadding(FMargin(0.0f));
	FrameStyle.SetPressedPadding(FMargin(0.0f));
	MyButton->SetButtonStyle(&FrameStyle);
	MyButton->SetContentPadding(FMargin(Theme.GetSpace(EDsSpace::S1)));
	MyButton->SetPressAnimDuration(Theme.GetMotionFast());
	MyButton->SetFocusRingParams(FDsStyles::MakeFocusRingParams(Theme), R);

	const float ArtSize = Edge * 0.6f;
	if (!bEmpty && Image)
	{
		ContentBrush = FSlateBrush();
		ContentBrush.SetResourceObject(Image);
		ContentBrush.ImageSize = FVector2f(ArtSize, ArtSize);
		ContentBrush.DrawAs = ESlateBrushDrawType::Image;
	}
	else if (!bEmpty)
	{
		ContentBrush = UDsIconLibrary::MakeIconBrush(Icon, ArtSize, RarityColor);
	}
	else
	{
		ContentBrush = FSlateBrush();
		ContentBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	}
	MyContent->SetImage(&ContentBrush);
	MyContent->SetVisibility(bEmpty ? EVisibility::Collapsed : EVisibility::Visible);

	const bool bShowCount = !bEmpty && Count > 1;
	CountBrush = FDsStyles::MakeRoundedBrush(Theme.SurfaceElevated, Theme.RadiusXS,
		Theme.BorderColor, Theme.BorderThin);
	MyCountChip->SetBorderImage(&CountBrush);
	MyCountChip->SetPadding(FMargin(Theme.GetSpace(EDsSpace::S1), 0.0f));
	MyCountChip->SetVisibility(bShowCount ? EVisibility::Visible : EVisibility::Collapsed);
	MyCountText->SetText(FText::AsNumber(Count));
	MyCountText->SetFont(Theme.MakeFontInfo(Theme.Caption.Size, EDsFontWeight::Bold));
	MyCountText->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));

	// Rarity and count are colour and a corner glyph; a screen reader gets them
	// as words or not at all.
	FText Announced = AccessibleLabel;
	if (Announced.IsEmpty())
	{
		Announced = bEmpty
			? LOCTEXT("EmptySlot", "Empty slot")
			: FText::Format(LOCTEXT("ItemSlotA11y", "{0}, {1}, {2}"),
				FText::FromName(Icon),
				FText::FromString(StaticEnum<EDsRarity>()
					->GetDisplayNameTextByValue(static_cast<int64>(Rarity)).ToString()),
				FText::AsNumber(Count));
	}
	DsAccessibility::SetLabel(MyButton, Announced);
	DsAccessibility::SetChildrenAccessible(MyButton, false);
}

void UDsItemSlot::HandleThemeChanged()
{
	if (MyButton.IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsItemSlot::HandleClicked()
{
	OnClicked.Broadcast();
	OnClickedNative.Broadcast();
	return FReply::Handled();
}

void UDsItemSlot::SetItem(UTexture2D* InImage, EDsRarity InRarity, int32 InCount)
{
	Image = InImage;
	Rarity = InRarity;
	Count = FMath::Max(InCount, 0);
	bEmpty = false;
	ApplyDsStyle();
}

void UDsItemSlot::SetEmpty(bool bInEmpty)
{
	bEmpty = bInEmpty;
	ApplyDsStyle();
}

void UDsItemSlot::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	ApplyDsStyle();
}

void UDsItemSlot::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsItemSlot::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBox.Reset();
	MyButton.Reset();
	MyContent.Reset();
	MyCountChip.Reset();
	MyCountText.Reset();
	SlotStyle.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsItemSlot::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
