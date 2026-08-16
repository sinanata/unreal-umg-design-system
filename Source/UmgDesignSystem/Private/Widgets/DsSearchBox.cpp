// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSearchBox.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SDsFocusRing.h"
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

	ThemeBinding.Bind(this, &UDsSearchBox::HandleThemeChanged);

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
				OnTextChangedNative.Broadcast(Text);
			})
		.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
			{
				CurrentText = Text;
				OnTextCommitted.Broadcast(Text);
				OnTextCommittedNative.Broadcast(Text);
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
		.Padding_Lambda([this]() { return FieldPadding; })
		.VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.Expose(GlassSlot)
			.AutoWidth()
			.VAlign(VAlign_Center)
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
			.Expose(ClearSlot)
			.AutoWidth()
			.VAlign(VAlign_Center)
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

	// The well already swaps to its focused brush; the scope draws no ring and
	// exists to take Slate's built-in focus rectangle off the field and the
	// clear button inside it.
	MyHeightBox = SNew(SBox)
		.VAlign(VAlign_Fill)
		[
			SNew(SDsFocusRing)
			.RingWidth(0.0f)
			[
				MyWell.ToSharedRef()
			]
		];

	ApplyDsStyle();
	return MyHeightBox.ToSharedRef();
}

void UDsSearchBox::ApplyDsStyle()
{
	// SynchronizeProperties runs whether or not Slate is alive, and the exposed
	// slot pointers below belong to a box that ReleaseSlateResources destroyed.
	if (!MyWell.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float R = Theme.RadiusMD;

	WellBrush = FDsStyles::MakeRoundedBrush(Theme.Background, R, Theme.BorderColor, Theme.BorderThin);
	WellHoverBrush = FDsStyles::MakeRoundedBrush(Theme.Background, R, Theme.BorderStrong, Theme.BorderThin);
	WellFocusBrush = FDsStyles::MakeRoundedBrush(Theme.Surface, R, Theme.FocusRing,
		FMath::Max(Theme.Metrics.FocusRingWidth, Theme.BorderThin));
	GlassBrush = UDsIconLibrary::MakeIconBrush(TEXT("search"),
		Theme.ScaleMetric(Theme.Metrics.NavIconSize), Theme.TextSecondary);
	ClearBrush = UDsIconLibrary::MakeIconBrush(TEXT("close"),
		Theme.GetIconSize(EDsIconSize::SM), Theme.TextSecondary);

	// The gap between the glyphs and the field matches the well's own inset, so
	// the magnifier, the text, and the clear button read as one control.
	FieldPadding = FMargin(Theme.GetSpace(EDsSpace::S3), 0.0f);
	if (GlassSlot)
	{
		GlassSlot->SetPadding(FMargin(0.0f, 0.0f, FieldPadding.Left, 0.0f));
	}
	if (ClearSlot)
	{
		ClearSlot->SetPadding(FMargin(FieldPadding.Left, 0.0f, 0.0f, 0.0f));
	}
	if (MyHeightBox.IsValid())
	{
		MyHeightBox->SetHeightOverride(FDsStyles::GetTextBoxHeight(Theme));
	}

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

	DsAccessibility::SetLabel(MyField, HintText);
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
	MyHeightBox.Reset();
	MyField.Reset();
	// Raw slot pointers die with the box that owns them; leaving them set is a
	// use-after-free the moment SynchronizeProperties runs again.
	GlassSlot = nullptr;
	ClearSlot = nullptr;
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsSearchBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
