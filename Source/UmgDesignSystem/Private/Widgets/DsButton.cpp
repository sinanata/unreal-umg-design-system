// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsButton.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Framework/Application/SlateApplication.h"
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

	ThemeBinding.Bind(this, &UDsButton::HandleThemeChanged);

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsButton::ApplyDsStyle()
{
	if (!MyButton.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const bool bHasIcon = !Icon.IsNone();
	const bool bIconOnly = bHasIcon && Text.IsEmpty();

	// One shared style per (theme, variant): four hundred primary buttons on a
	// HUD build it once between them and hold a reference each.
	const FName VariantName = FDsStyles::ResolveButtonVariantName(Variant, bIconOnly, CustomVariant);
	ButtonStyle = FDsStyleCache::GetButtonStyle(Theme, VariantName);
	MyButton->SetButtonStyle(ButtonStyle.Get());
	MyButton->SetContentPadding(FDsStyles::GetButtonContentPadding(Theme, Size, bIconOnly));
	MyButton->SetPressScale(bIconOnly ? 0.95f : 0.97f);
	MyButton->SetPressAnimDuration(Theme.GetMotionFast());
	MyButton->SetFocusRingParams(FDsStyles::MakeFocusRingParams(Theme), Theme.RadiusMD);
	MyButton->SetPlateSlant(Theme.Metrics.PlateSlant);

	const float Height = Theme.GetControlHeight(Size);
	MyBox->SetHeightOverride(Height);
	MyBox->SetWidthOverride(bIconOnly ? FOptionalSize(Height) : FOptionalSize());

	MyLabel->SetText(Text);
	MyLabel->SetFont(FDsStyles::GetButtonFont(Theme, Size));
	MyLabel->SetTransformPolicy(FDsStyles::GetTextCase(Theme.Label));
	MyLabel->SetVisibility(Text.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible);

	if (bHasIcon)
	{
		// A labelled button carries a small glyph beside the text; the icon-only
		// form centres a larger one in the square.
		const float IconSize = Theme.ScaleMetric(bIconOnly
			? Theme.Metrics.ButtonIconOnlySize
			: Theme.Metrics.ButtonIconSize);
		IconBrush = UDsIconLibrary::MakeIconBrush(Icon, IconSize);
		MyIcon->SetImage(&IconBrush);
		MyIcon->SetVisibility(EVisibility::Visible);
		if (IconSlot)
		{
			IconSlot->SetPadding(bIconOnly
				? FMargin(0.0f)
				: FMargin(0.0f, 0.0f, Theme.ScaleMetric(Theme.Metrics.ButtonIconGap), 0.0f));
		}
	}
	else
	{
		MyIcon->SetVisibility(EVisibility::Collapsed);
	}

	// The button announces once, as a whole: without this a screen reader would
	// walk the icon and the label as two separate items.
	DsAccessibility::SetLabel(MyButton, AccessibleLabel.IsEmpty() ? Text : AccessibleLabel);
	DsAccessibility::SetChildrenAccessible(MyButton, false);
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
	// Released after the Slate widgets that hold the raw pointer into it.
	ButtonStyle.Reset();

	ThemeBinding.Unbind();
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

void UDsButton::SetCustomVariant(FName InVariant)
{
	CustomVariant = InVariant;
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

void UDsButton::SetAccessibleLabel(FText InLabel)
{
	AccessibleLabel = InLabel;
	ApplyDsStyle();
}

void UDsButton::FocusButton()
{
	if (MyButton.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetKeyboardFocus(MyButton, EFocusCause::SetDirectly);
	}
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
	OnPressedNative.Broadcast();
}

void UDsButton::SlateHandleReleased()
{
	OnReleased.Broadcast();
	OnReleasedNative.Broadcast();
}

void UDsButton::SlateHandleHovered()
{
	OnHovered.Broadcast();
	OnHoveredNative.Broadcast();
}

void UDsButton::SlateHandleUnhovered()
{
	OnUnhovered.Broadcast();
	OnUnhoveredNative.Broadcast();
}

#if WITH_EDITOR
const FText UDsButton::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
