// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsAvatar.h"

#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Engine/Texture2D.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

namespace
{
	/** The presence dot's color, and whether it draws at all. */
	FLinearColor PresenceColor(const UDsTheme& Theme, EDsPresence Presence)
	{
		switch (Presence)
		{
		case EDsPresence::Online: return Theme.Primary.Base;
		case EDsPresence::Away: return Theme.Warning.Base;
		case EDsPresence::Busy: return Theme.Danger.Base;
		case EDsPresence::Offline: return Theme.TextDisabled;
		case EDsPresence::None:
		default: return FLinearColor::Transparent;
		}
	}
}

TSharedRef<SWidget> UDsAvatar::RebuildWidget()
{
	MyInitials = SNew(STextBlock)
		.Justification(ETextJustify::Center);

	MyPortrait = SNew(SImage)
		.Image(&PortraitBrush);

	MyPresence = SNew(SImage)
		.Image(&PresenceBrush);

	SAssignNew(MyFrame, SBorder)
		.BorderImage(&FrameBrush)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(0.0f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				MyPortrait.ToSharedRef()
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				MyInitials.ToSharedRef()
			]
		];

	// The dot sits on the frame's lower-right edge, in its own overlay so the
	// frame stays a clean circle underneath it.
	MyBox = SNew(SBox)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				MyFrame.ToSharedRef()
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			[
				SAssignNew(MyPresenceBox, SBox)
				[
					MyPresence.ToSharedRef()
				]
			]
		];

	ThemeBinding.Bind(this, &UDsAvatar::HandleThemeChanged);

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

float UDsAvatar::GetDiameter(const UDsTheme& Theme) const
{
	// An avatar lines up with the control it sits beside, so it rides the
	// control-height scale rather than inventing its own.
	return Theme.GetControlHeight(Size);
}

void UDsAvatar::ApplyDsStyle()
{
	if (!MyFrame.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Diameter = GetDiameter(Theme);

	MyBox->SetWidthOverride(Diameter);
	MyBox->SetHeightOverride(Diameter);

	// A rarity ring replaces the hairline rather than sitting outside it, so
	// the avatar's footprint does not change when the ring appears.
	const FLinearColor Ring = bRarityRing ? Theme.GetRarityColor(Rarity) : Theme.BorderColor;
	const float RingWidth = bRarityRing ? Theme.BorderRegular : Theme.BorderThin;
	FrameBrush = FDsStyles::MakeRoundedBrush(Theme.SurfaceElevated, Diameter * 0.5f, Ring, RingWidth);
	MyFrame->SetBorderImage(&FrameBrush);

	const bool bHasImage = Image != nullptr;
	if (bHasImage)
	{
		PortraitBrush.SetResourceObject(Image);
		PortraitBrush.ImageSize = FVector2f(Diameter, Diameter);
		PortraitBrush.DrawAs = ESlateBrushDrawType::Image;
	}
	else
	{
		PortraitBrush = FSlateBrush();
		PortraitBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	}
	MyPortrait->SetImage(&PortraitBrush);
	MyPortrait->SetVisibility(bHasImage ? EVisibility::Visible : EVisibility::Collapsed);

	MyInitials->SetText(Initials);
	MyInitials->SetVisibility(bHasImage || Initials.IsEmpty()
		? EVisibility::Collapsed : EVisibility::Visible);
	// Initials scale with the frame rather than the type ramp: they are a
	// graphic element sized to fill a circle, not a piece of running text.
	MyInitials->SetFont(Theme.MakeFontInfo(Diameter * 0.36f, EDsFontWeight::Bold));
	MyInitials->SetColorAndOpacity(FSlateColor(Theme.TextSecondary));

	const bool bHasPresence = Presence != EDsPresence::None;
	const float DotSize = Diameter * 0.3f;
	PresenceBrush = FDsStyles::MakeRoundedBrush(PresenceColor(Theme, Presence), DotSize * 0.5f,
		Theme.Surface, Theme.BorderRegular, FVector2f(DotSize, DotSize));
	MyPresence->SetImage(&PresenceBrush);
	MyPresenceBox->SetWidthOverride(DotSize);
	MyPresenceBox->SetHeightOverride(DotSize);
	MyPresenceBox->SetVisibility(bHasPresence ? EVisibility::Visible : EVisibility::Collapsed);

	DsAccessibility::SetLabel(MyBox, AccessibleLabel.IsEmpty() ? Initials : AccessibleLabel);
	DsAccessibility::SetChildrenAccessible(MyBox, false);
}

void UDsAvatar::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsAvatar::SetInitials(FText InInitials)
{
	Initials = InInitials;
	ApplyDsStyle();
}

void UDsAvatar::SetImage(UTexture2D* InImage)
{
	Image = InImage;
	ApplyDsStyle();
}

void UDsAvatar::SetPresence(EDsPresence InPresence)
{
	Presence = InPresence;
	ApplyDsStyle();
}

void UDsAvatar::SetRarity(EDsRarity InRarity, bool bInShowRing)
{
	Rarity = InRarity;
	bRarityRing = bInShowRing;
	ApplyDsStyle();
}

void UDsAvatar::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsAvatar::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBox.Reset();
	MyFrame.Reset();
	MyInitials.Reset();
	MyPortrait.Reset();
	MyPresenceBox.Reset();
	MyPresence.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsAvatar::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
