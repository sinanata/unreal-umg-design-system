// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsButton.h"

#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsButton::UDsButton()
{
}

TSharedRef<SWidget> UDsButton::RebuildWidget()
{
	MyIcon = SNew(SImage)
		.ColorAndOpacity(FSlateColor::UseForeground());

	MyLabel = SNew(STextBlock)
		.ColorAndOpacity(FSlateColor::UseForeground());

	TSharedRef<SHorizontalBox> Content =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
			.Expose(IconSlot)
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				MyIcon.ToSharedRef()
			]
		+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				MyLabel.ToSharedRef()
			];

	MyButton = SNew(SDsButton)
		.ButtonStyle(&ButtonStyle)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, SlateHandleClicked))
		.OnPressed(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandlePressed))
		.OnReleased(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandleReleased))
		.OnHovered(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandleHovered))
		.OnUnhovered(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandleUnhovered))
		[
			Content
		];

	MyBox = SNew(SBox)
		[
			MyButton.ToSharedRef()
		];

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsButton::HandleThemeChanged);
	}

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsButton::ApplyDsStyle()
{
	if (!MyButton.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	const bool bHasIcon = !Icon.IsNone();
	const bool bIconOnly = bHasIcon && Text.IsEmpty();

	ButtonStyle = FDsStyles::MakeButtonStyle(Theme, Variant, bIconOnly);
	MyButton->SetButtonStyle(&ButtonStyle);
	MyButton->SetContentPadding(FDsStyles::GetButtonContentPadding(Theme, Size, bIconOnly));
	MyButton->SetPressScale(bIconOnly ? 0.95f : 0.97f);
	MyButton->SetPressAnimDuration(Theme.MotionFast);

	const float Height = FDsStyles::GetButtonHeight(Size);
	MyBox->SetHeightOverride(Height);
	MyBox->SetWidthOverride(bIconOnly ? FOptionalSize(Height) : FOptionalSize());

	MyLabel->SetText(Text);
	MyLabel->SetFont(FDsStyles::GetButtonFont(Theme, Size));
	MyLabel->SetVisibility(Text.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);

	if (bHasIcon)
	{
		// ds-btn__icon: 14px glyph, 6px gap to the label; icon-only buttons
		// center a 20px glyph in a square (ds-btn--icon).
		const float IconSize = bIconOnly ? 20.0f : 14.0f;
		IconBrush = UDsIconLibrary::MakeIconBrush(Icon, IconSize);
		MyIcon->SetImage(&IconBrush);
		MyIcon->SetVisibility(EVisibility::Visible);
		if (IconSlot)
		{
			IconSlot->SetPadding(bIconOnly ? FMargin(0.0f) : FMargin(0.0f, 0.0f, 6.0f, 0.0f));
		}
	}
	else
	{
		MyIcon->SetVisibility(EVisibility::Collapsed);
	}
}

void UDsButton::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsButton::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsButton::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBox.Reset();
	MyButton.Reset();
	MyIcon.Reset();
	MyLabel.Reset();
	IconSlot = nullptr;

	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

void UDsButton::SetText(FText InText)
{
	Text = InText;
	ApplyDsStyle();
}

void UDsButton::SetVariant(EDsButtonVariant InVariant)
{
	Variant = InVariant;
	ApplyDsStyle();
}

void UDsButton::SetSize(EDsControlSize InSize)
{
	Size = InSize;
	ApplyDsStyle();
}

void UDsButton::SetIcon(FName InIcon)
{
	Icon = InIcon;
	ApplyDsStyle();
}

FReply UDsButton::SlateHandleClicked()
{
	OnClicked.Broadcast();
	OnClickedNative.Broadcast();
	return FReply::Handled();
}

void UDsButton::SlateHandlePressed()
{
	OnPressed.Broadcast();
}

void UDsButton::SlateHandleReleased()
{
	OnReleased.Broadcast();
}

void UDsButton::SlateHandleHovered()
{
	OnHovered.Broadcast();
}

void UDsButton::SlateHandleUnhovered()
{
	OnUnhovered.Broadcast();
}

#if WITH_EDITOR
const FText UDsButton::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
