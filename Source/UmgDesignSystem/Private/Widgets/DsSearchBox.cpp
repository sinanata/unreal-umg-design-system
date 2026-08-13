// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSearchBox.h"

#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsSearchBox::RebuildWidget()
{
	ApplyDsStyle();

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsSearchBox::HandleThemeChanged);
	}

	// The well owns all the chrome; the field inside is borderless, so the
	// magnifier, the text, and the clear button share one visual container.
	MyField = SNew(SEditableTextBox)
		.Style(&FieldStyle)
		.HintText_Lambda([this]() { return HintText; })
		.Text(CurrentText)
		.OnTextChanged_Lambda([this](const FText& Text)
			{
				CurrentText = Text;
				OnTextChanged.Broadcast(Text);
			})
		.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
			{
				CurrentText = Text;
				OnTextCommitted.Broadcast(Text);
			});

	SAssignNew(MyWell, SBorder)
		.BorderImage_Lambda([this]() -> const FSlateBrush*
			{
				if (MyField.IsValid() && (MyField->HasKeyboardFocus() || MyField->HasFocusedDescendants()))
				{
					return &WellFocusBrush;
				}
				return MyWell.IsValid() && MyWell->IsHovered() ? &WellHoverBrush : &WellBrush;
			})
		.Padding(FMargin(12.0f, 0.0f))
		.VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, 12.0f, 0.0f)
			[
				SNew(SImage)
				.Image(&GlassBrush)
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				MyField.ToSharedRef()
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(12.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.ButtonStyle(&ClearButtonStyle)
				.ContentPadding(FMargin(0.0f))
				.Visibility_Lambda([this]()
					{
						return CurrentText.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
					})
				.OnClicked_Lambda([this]()
					{
						// SetText fires the changed lambda; just hand focus back.
						if (MyField.IsValid())
						{
							MyField->SetText(FText::GetEmpty());
							FSlateApplication::Get().SetKeyboardFocus(MyField);
						}
						return FReply::Handled();
					})
				[
					SNew(SImage)
					.Image(&ClearBrush)
				]
			]
		];

	return SNew(SBox)
		.HeightOverride(FDsStyles::GetTextBoxHeight())
		.VAlign(VAlign_Fill)
		[
			MyWell.ToSharedRef()
		];
}

void UDsSearchBox::ApplyDsStyle()
{
	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	const float R = Theme.RadiusMD;

	WellBrush = FDsStyles::MakeRoundedBrush(Theme.Background, R, Theme.BorderColor, Theme.BorderThin);
	WellHoverBrush = FDsStyles::MakeRoundedBrush(Theme.Background, R, Theme.BorderStrong, Theme.BorderThin);
	WellFocusBrush = FDsStyles::MakeRoundedBrush(Theme.Surface, R, Theme.Primary.Base, Theme.BorderThin);
	GlassBrush = UDsIconLibrary::MakeIconBrush(TEXT("search"), 18.0f, Theme.TextSecondary);
	ClearBrush = UDsIconLibrary::MakeIconBrush(TEXT("close"), 16.0f, Theme.TextSecondary);

	const FSlateBrush NoBrush = FDsStyles::MakeRoundedBrush(FLinearColor::Transparent, 0.0f);

	FieldStyle = FEditableTextBoxStyle::GetDefault();
	FieldStyle.SetBackgroundImageNormal(NoBrush);
	FieldStyle.SetBackgroundImageHovered(NoBrush);
	FieldStyle.SetBackgroundImageFocused(NoBrush);
	FieldStyle.SetBackgroundImageReadOnly(NoBrush);
	FTextBlockStyle TextStyle = FTextBlockStyle::GetDefault();
	TextStyle.SetFont(Theme.MakeFontInfo(EDsTextRole::Body1));
	TextStyle.SetColorAndOpacity(FSlateColor::UseForeground());
	FieldStyle.SetTextStyle(TextStyle);
	FieldStyle.SetForegroundColor(Theme.TextPrimary);
	FieldStyle.SetFocusedForegroundColor(Theme.TextPrimary);
	FieldStyle.SetBackgroundColor(FLinearColor::White);
	FieldStyle.SetPadding(FMargin(0.0f));

	ClearButtonStyle = FButtonStyle();
	ClearButtonStyle.SetNormal(NoBrush);
	ClearButtonStyle.SetHovered(NoBrush);
	ClearButtonStyle.SetPressed(NoBrush);
	ClearButtonStyle.SetDisabled(NoBrush);
	ClearButtonStyle.SetNormalForeground(Theme.TextSecondary);
	ClearButtonStyle.SetHoveredForeground(Theme.TextPrimary);
	ClearButtonStyle.SetPressedForeground(Theme.TextPrimary);
	ClearButtonStyle.SetNormalPadding(FMargin(0.0f));
	ClearButtonStyle.SetPressedPadding(FMargin(0.0f));
}

void UDsSearchBox::HandleThemeChanged()
{
	if (MyWell.IsValid())
	{
		// Brushes and styles are re-filled in place; Slate keeps the pointers.
		ApplyDsStyle();
	}
}

FText UDsSearchBox::GetText() const
{
	return CurrentText;
}

void UDsSearchBox::SetText(const FText& InText)
{
	CurrentText = InText;
	if (MyField.IsValid())
	{
		MyField->SetText(InText);
	}
}

void UDsSearchBox::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsSearchBox::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyWell.Reset();
	MyField.Reset();
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsSearchBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
