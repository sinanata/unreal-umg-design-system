// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsGalleryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "DsFocus.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "DsThemeSubsystem.h"
#include "Widgets/DsBadge.h"
#include "Widgets/DsButton.h"
#include "Widgets/DsCard.h"
#include "Widgets/DsDivider.h"
#include "Widgets/DsDragDrop.h"
#include "Widgets/DsDropdown.h"
#include "Widgets/DsGalleryPalettes.h"
#include "Widgets/DsIcon.h"
#include "Widgets/DsIconMeter.h"
#include "Widgets/DsInputPrompt.h"
#include "Widgets/DsPips.h"
#include "Widgets/DsProgressBar.h"
#include "Widgets/DsRangeSlider.h"
#include "Widgets/DsRing.h"
#include "Widgets/DsScrollBox.h"
#include "Widgets/DsSearchBox.h"
#include "Widgets/DsSlider.h"
#include "Widgets/DsSpinner.h"
#include "Widgets/DsSurface.h"
#include "Widgets/DsTabs.h"
#include "Widgets/DsText.h"
#include "Widgets/DsTextArea.h"
#include "Widgets/DsTextBox.h"
#include "Widgets/DsToggle.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

bool UDsGalleryWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (bResult && WidgetTree && !WidgetTree->RootWidget && !HasAnyFlags(RF_ClassDefaultObject))
	{
		BuildContent();
	}
	return bResult;
}

void UDsGalleryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ThemeBinding.Bind(this, &UDsGalleryWidget::RefreshChrome);
	RefreshChrome();
	WireHeaderNavigation();
}

void UDsGalleryWidget::ScrollGalleryToEnd()
{
	if (Sections)
	{
		Sections->ScrollToEnd();
	}
}

bool UDsGalleryWidget::ScrollGalleryToSection(const FString& SectionName)
{
	const FString Wanted = SectionName.Replace(TEXT(" "), TEXT(""));
	if (!Sections || Wanted.IsEmpty())
	{
		return false;
	}

	for (const TPair<FString, TWeakObjectPtr<UWidget>>& Card : SectionCards)
	{
		if (Card.Value.IsValid() && Card.Key.Replace(TEXT(" "), TEXT("")).Contains(Wanted, ESearchCase::IgnoreCase))
		{
			Sections->ScrollWidgetIntoView(Card.Value.Get());
			return true;
		}
	}
	return false;
}

bool UDsGalleryWidget::ApplyPaletteByName(const FString& PaletteName)
{
	const TArrayView<const FDsGalleryPalette> Palettes = DsGalleryPalettes::Get();
	for (int32 Index = 0; Index < Palettes.Num(); ++Index)
	{
		if (PaletteName.Equals(Palettes[Index].Name, ESearchCase::IgnoreCase) ||
			PaletteName.Equals(FString(Palettes[Index].Name).Replace(TEXT(" "), TEXT("")), ESearchCase::IgnoreCase))
		{
			ApplyPaletteChip(Index);
			return true;
		}
	}
	return false;
}

void UDsGalleryWidget::NativeDestruct()
{
	ThemeBinding.Unbind();
	Super::NativeDestruct();
}

void UDsGalleryWidget::BuildContent()
{
	RootBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("GalleryRoot"));
	RootBorder->SetBrush(FSlateColorBrush(FLinearColor::White));
	RootBorder->SetPadding(FMargin(24.0f));
	WidgetTree->RootWidget = RootBorder;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	RootBorder->SetContent(Column);

	// ---- Header: title, light-theme switch, close button ----
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	{
		UDsText* Title = MakeText(EDsTextRole::H1, LOCTEXT("GalleryTitle", "UMG Design System"));
		Header->AddChildToHorizontalBox(Title)->SetVerticalAlignment(VAlign_Center);

		USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		Header->AddChildToHorizontalBox(Spacer)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

		UDsText* ToggleLabel = MakeText(EDsTextRole::Body1, LOCTEXT("LightTheme", "Light theme"));
		UHorizontalBoxSlot* LabelSlot = Header->AddChildToHorizontalBox(ToggleLabel);
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		LabelSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

		UDsToggle* ThemeToggle = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
		ThemeToggle->OnCheckStateChanged.AddDynamic(this, &UDsGalleryWidget::HandleThemeToggle);
		HeaderThemeToggle = ThemeToggle;
		UHorizontalBoxSlot* ToggleSlot = Header->AddChildToHorizontalBox(ThemeToggle);
		ToggleSlot->SetVerticalAlignment(VAlign_Center);
		ToggleSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));

		UDsButton* CloseButton = MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Medium, FText::GetEmpty(), TEXT("close"));
		CloseButton->OnClicked.AddDynamic(this, &UDsGalleryWidget::HandleCloseClicked);
		Header->AddChildToHorizontalBox(CloseButton)->SetVerticalAlignment(VAlign_Center);
	}
	Column->AddChildToVerticalBox(Header);

	UDsDivider* HeaderRule = WidgetTree->ConstructWidget<UDsDivider>(UDsDivider::StaticClass());
	Column->AddChildToVerticalBox(HeaderRule)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));

	// ---- Scrollable card grid (the page wears the system scrollbar) ----
	Sections = WidgetTree->ConstructWidget<UDsScrollBox>(UDsScrollBox::StaticClass());
	UVerticalBoxSlot* ScrollSlot = Column->AddChildToVerticalBox(Sections);
	ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ScrollSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));

	// Fixed-width section cards in a wrapping row: the grid reflows with the
	// viewport, and the 16px gutters come from the wrap box, not the cards.
	CardGrid = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
	CardGrid->SetInnerSlotPadding(FVector2D(16.0, 16.0));
	Sections->SetContent(CardGrid);

	// Foundations first, then controls, then composed patterns.
	BuildColorsSection();
	BuildTypographySection();
	BuildButtonsSection();
	BuildInputsSection();
	BuildTabsSection();
	BuildTabbedPanelsSection();
	BuildVerticalTabsSection();
	BuildMetersSection();
	BuildGlyphMetersSection();
	BuildGlassSection();
	BuildCardsSection();
	BuildBadgesSection();
	BuildIconsSection();
	BuildTogglesSection();
	BuildSlidersSection();
	BuildOverlaysSection();
	BuildEmptyStateSection();
	BuildDragDropSection();
	BuildStepperPaginationSection();
	BuildLoadingSection();
	BuildAvatarsSection();
	BuildScrollbarsSection();
}

void UDsGalleryWidget::WireHeaderNavigation()
{
	// The header is a fixed row above a scrolling page, and that hop is the one
	// place geometric navigation has nothing to aim at: the toggle sits at the
	// far right with empty space beneath it, so a controller pressing down finds
	// nothing and the chain ends before it starts. Everything *inside* the page
	// is the scroll box's job.
	//
	// Wired here rather than where the widgets are built, because an explicit
	// rule captures the target's Slate widget as it is applied and the Slate
	// tree does not exist until the gallery is constructed.
	if (HeaderThemeToggle && FirstPageControl)
	{
		const TSharedPtr<SWidget> Header = HeaderThemeToggle->GetCachedWidget();
		const TSharedPtr<SWidget> Page = FirstPageControl->GetCachedWidget();
		DsFocus::LinkNavigation(Header, EUINavigation::Down, Page);
		DsFocus::LinkNavigation(Page, EUINavigation::Up, Header);
	}
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

UVerticalBox* UDsGalleryWidget::BeginSection(const FString& Label, float Width)
{
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Box->SetWidthOverride(Width);

	UDsCard* Card = WidgetTree->ConstructWidget<UDsCard>(UDsCard::StaticClass());
	Box->AddChild(Card);

	CurrentSection = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(CurrentSection);

	// Card title: caption-size bold with 1px-equivalent tracking, in
	// text-secondary. Font at build time, color re-tinted on theme change.
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetText(FText::FromString(Label.ToUpper()));
	Title->SetFont(Theme.MakeFontInfo(Theme.Caption.Size, EDsFontWeight::Bold, 90));
	Title->SetColorAndOpacity(FSlateColor(Theme.TextSecondary));
	SectionTitles.Add(Title);
	// 4px here + the first row's default 8px top = the 12px title gap.
	CurrentSection->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));

	if (UWrapBoxSlot* AddedSlot = CardGrid->AddChildToWrapBox(Box))
	{
		// Cards in a wrapped line stretch to the line's tallest card, so
		// short cards read as surface instead of leaving page-bg voids.
		AddedSlot->SetVerticalAlignment(VAlign_Fill);
	}
	SectionCards.Emplace(Label, Box);
	return CurrentSection;
}

UHorizontalBox* UDsGalleryWidget::AddRow(float TopPadding)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	CurrentSection->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, TopPadding, 0.0f, 0.0f));
	return Row;
}

UWrapBox* UDsGalleryWidget::AddWrapRow(float TopPadding)
{
	UWrapBox* Wrap = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
	CurrentSection->AddChildToVerticalBox(Wrap)->SetPadding(FMargin(0.0f, TopPadding, 0.0f, 0.0f));
	return Wrap;
}

UDsText* UDsGalleryWidget::MakeText(EDsTextRole Role, const FText& Text, EDsTextTone Tone, bool bWrap)
{
	UDsText* Widget = WidgetTree->ConstructWidget<UDsText>(UDsText::StaticClass());
	Widget->Role = Role;
	Widget->Tone = Tone;
	Widget->SetText(Text);
	Widget->SetAutoWrapText(bWrap);
	return Widget;
}

UDsButton* UDsGalleryWidget::MakeButton(EDsButtonVariant Variant, EDsControlSize Size,
	const FText& Text, FName Icon)
{
	UDsButton* Button = WidgetTree->ConstructWidget<UDsButton>(UDsButton::StaticClass());
	Button->Variant = Variant;
	Button->Size = Size;
	Button->Text = Text;
	Button->Icon = Icon;
	return Button;
}

UImage* UDsGalleryWidget::MakeChromeBox(float Width, float Height, float Radius,
	TFunction<FLinearColor(const UDsTheme&)> ColorGetter)
{
	UImage* Image = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Image->SetBrush(FDsStyles::MakeRoundedBrush(FLinearColor::White, Radius,
		FLinearColor::Transparent, 0.0f, FVector2f(Width, Height)));
	ColorBindings.Emplace(Image, MoveTemp(ColorGetter));
	return Image;
}

void UDsGalleryWidget::AddSwatchRow(const FString& Label,
	TFunction<FLinearColor(const UDsTheme&)> ColorGetter)
{
	UHorizontalBox* Row = AddRow();

	// A hairline ring behind the fill keeps surface-colored swatches
	// visible on the card they are drawn over.
	UOverlay* Dot = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Dot->AddChildToOverlay(MakeChromeBox(16.0f, 16.0f, 8.0f,
		[](const UDsTheme& T) { return T.BorderStrong; }));
	if (UOverlaySlot* FillSlot = Dot->AddChildToOverlay(MakeChromeBox(14.0f, 14.0f, 7.0f, ColorGetter)))
	{
		FillSlot->SetHorizontalAlignment(HAlign_Center);
		FillSlot->SetVerticalAlignment(VAlign_Center);
	}
	UHorizontalBoxSlot* DotSlot = Row->AddChildToHorizontalBox(Dot);
	DotSlot->SetVerticalAlignment(VAlign_Center);
	DotSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

	UDsText* Name = MakeText(EDsTextRole::Body2, FText::FromString(Label));
	UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Name);
	NameSlot->SetVerticalAlignment(VAlign_Center);
	NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// The hex read-out is rewritten from the same getter on theme change.
	UDsText* Hex = MakeText(EDsTextRole::Body2, FText::GetEmpty(), EDsTextTone::Secondary);
	Row->AddChildToHorizontalBox(Hex)->SetVerticalAlignment(VAlign_Center);
	HexBindings.Emplace(Hex, MoveTemp(ColorGetter));
}

// ---------------------------------------------------------------------------
// Sections
// ---------------------------------------------------------------------------

void UDsGalleryWidget::BuildColorsSection()
{
	BeginSection(TEXT("Colors"), 280.0f);

	// Palette shelf first: the built-in moods plus twelve Codigrate IDE
	// palettes, each one SetActiveTheme call away - the whole gallery repaints.
	UWrapBox* Shelf = AddWrapRow();

	auto AddChip = [this, Shelf](const FText& Label, TFunction<void()> OnClick)
	{
		UDsButton* Chip = MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, Label);
		Chip->OnClickedNative.AddLambda(MoveTemp(OnClick));
		if (!FirstPageControl)
		{
			FirstPageControl = Chip;
		}
		if (UWrapBoxSlot* AddedSlot = Shelf->AddChildToWrapBox(Chip))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 8.0f));
		}
	};

	TWeakObjectPtr<UDsGalleryWidget> WeakThis(this);
	AddChip(LOCTEXT("PaletteDark", "Dark (default)"),
		[WeakThis]() { if (WeakThis.IsValid()) { WeakThis->ApplyPresetChip(EDsThemePreset::Dark); } });
	AddChip(LOCTEXT("PaletteLight", "Light"),
		[WeakThis]() { if (WeakThis.IsValid()) { WeakThis->ApplyPresetChip(EDsThemePreset::Light); } });

	const TArrayView<const FDsGalleryPalette> Palettes = DsGalleryPalettes::Get();
	PaletteThemeCache.SetNum(Palettes.Num());
	for (int32 Index = 0; Index < Palettes.Num(); ++Index)
	{
		AddChip(FText::FromString(Palettes[Index].Name),
			[WeakThis, Index]() { if (WeakThis.IsValid()) { WeakThis->ApplyPaletteChip(Index); } });
	}

	// Live token read-out: one row per token, hex tracking the active theme.
	AddSwatchRow(TEXT("Primary"), [](const UDsTheme& T) { return T.Primary.Base; });
	AddSwatchRow(TEXT("Primary Hover"), [](const UDsTheme& T) { return T.Primary.Hover; });
	AddSwatchRow(TEXT("Secondary"), [](const UDsTheme& T) { return T.Secondary.Base; });
	AddSwatchRow(TEXT("Tertiary"), [](const UDsTheme& T) { return T.Tertiary.Base; });
	AddSwatchRow(TEXT("Warning"), [](const UDsTheme& T) { return T.Warning.Base; });
	AddSwatchRow(TEXT("Danger"), [](const UDsTheme& T) { return T.Danger.Base; });
	AddSwatchRow(TEXT("Text Primary"), [](const UDsTheme& T) { return T.TextPrimary; });
	AddSwatchRow(TEXT("Text Secondary"), [](const UDsTheme& T) { return T.TextSecondary; });
	AddSwatchRow(TEXT("Text Disabled"), [](const UDsTheme& T) { return T.TextDisabled; });
	AddSwatchRow(TEXT("Background"), [](const UDsTheme& T) { return T.Background; });
	AddSwatchRow(TEXT("Surface"), [](const UDsTheme& T) { return T.Surface; });
	AddSwatchRow(TEXT("Surface Elevated"), [](const UDsTheme& T) { return T.SurfaceElevated; });
	AddSwatchRow(TEXT("Border"), [](const UDsTheme& T) { return T.BorderColor; });
	AddSwatchRow(TEXT("Rarity Common"), [](const UDsTheme& T) { return T.RarityCommon; });
	AddSwatchRow(TEXT("Rarity Rare"), [](const UDsTheme& T) { return T.RarityRare; });
	AddSwatchRow(TEXT("Rarity Epic"), [](const UDsTheme& T) { return T.RarityEpic; });
	AddSwatchRow(TEXT("Rarity Legendary"), [](const UDsTheme& T) { return T.RarityLegendary; });
}

void UDsGalleryWidget::BuildTypographySection()
{
	BeginSection(TEXT("Typography"), 360.0f);

	struct FRoleSample { EDsTextRole Role; const TCHAR* Sample; };
	const FRoleSample Samples[] =
	{
		{ EDsTextRole::H1, TEXT("H1 - Forge your legend") },
		{ EDsTextRole::H2, TEXT("H2 - Season of the wolf") },
		{ EDsTextRole::H3, TEXT("H3 - Inventory") },
		{ EDsTextRole::Body1, TEXT("Body 1 - The quick brown fox jumps over the lazy dog.") },
		{ EDsTextRole::Body2, TEXT("Body 2 - Supporting copy reads one step quieter.") },
		{ EDsTextRole::Caption, TEXT("CAPTION - 240 GOLD") },
	};

	for (const FRoleSample& S : Samples)
	{
		UDsText* Text = MakeText(S.Role, FText::FromString(S.Sample), EDsTextTone::Default, /*bWrap*/ true);
		CurrentSection->AddChildToVerticalBox(Text)->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));
	}
}

void UDsGalleryWidget::BuildButtonsSection()
{
	BeginSection(TEXT("Buttons"), 460.0f);

	struct FVariantSample { EDsButtonVariant Variant; const TCHAR* Label; };
	const FVariantSample Variants[] =
	{
		{ EDsButtonVariant::Primary, TEXT("Primary") },
		{ EDsButtonVariant::Secondary, TEXT("Secondary") },
		{ EDsButtonVariant::Tertiary, TEXT("Tertiary") },
		{ EDsButtonVariant::Ghost, TEXT("Ghost") },
		{ EDsButtonVariant::Danger, TEXT("Danger") },
	};

	// A quiet caption over each group keeps the wrap breaks reading as
	// deliberate rows instead of arbitrary reflow.
	auto AddGroupLabel = [this](const FText& Label)
	{
		UDsText* Caption = MakeText(EDsTextRole::Body2, Label, EDsTextTone::Secondary);
		CurrentSection->AddChildToVerticalBox(Caption)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	};
	auto AddButtonCell = [](UWrapBox* Wrap, UDsButton* Button)
	{
		if (UWrapBoxSlot* AddedSlot = Wrap->AddChildToWrapBox(Button))
		{
			AddedSlot->SetVerticalAlignment(VAlign_Center);
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 8.0f));
		}
	};

	AddGroupLabel(LOCTEXT("ButtonGroupVariants", "Variants"));
	UWrapBox* VariantRow = AddWrapRow(4.0f);
	for (const FVariantSample& V : Variants)
	{
		AddButtonCell(VariantRow, MakeButton(V.Variant, EDsControlSize::Medium, FText::FromString(V.Label)));
	}
	UDsButton* DisabledButton = MakeButton(EDsButtonVariant::Primary, EDsControlSize::Medium, LOCTEXT("Disabled", "Disabled"));
	DisabledButton->SetIsEnabled(false);
	AddButtonCell(VariantRow, DisabledButton);

	AddGroupLabel(LOCTEXT("ButtonGroupSizes", "Sizes"));
	UWrapBox* SizeRow = AddWrapRow(4.0f);
	AddButtonCell(SizeRow, MakeButton(EDsButtonVariant::Primary, EDsControlSize::Small, LOCTEXT("GetStarted", "Get started")));
	AddButtonCell(SizeRow, MakeButton(EDsButtonVariant::Primary, EDsControlSize::Medium, LOCTEXT("GetStarted", "Get started")));
	AddButtonCell(SizeRow, MakeButton(EDsButtonVariant::Primary, EDsControlSize::Large, LOCTEXT("GetStarted", "Get started")));

	AddGroupLabel(LOCTEXT("ButtonGroupIcons", "With icons"));
	UWrapBox* IconRow = AddWrapRow(4.0f);
	AddButtonCell(IconRow, MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Medium, FText::GetEmpty(), TEXT("settings")));
	AddButtonCell(IconRow, MakeButton(EDsButtonVariant::Danger, EDsControlSize::Medium, FText::GetEmpty(), TEXT("trash")));
	AddButtonCell(IconRow, MakeButton(EDsButtonVariant::Primary, EDsControlSize::Medium, LOCTEXT("Save", "Save"), TEXT("check")));
}

void UDsGalleryWidget::BuildIconsSection()
{
	BeginSection(TEXT("Icons"), 700.0f);

	UWrapBox* Wrap = AddWrapRow();
	for (const FName& IconName : UDsIconLibrary::GetIconNames())
	{
		UDsIcon* Icon = WidgetTree->ConstructWidget<UDsIcon>(UDsIcon::StaticClass());
		Icon->Icon = IconName;
		Icon->Size = EDsIconSize::LG;
		Icon->SetToolTipText(FText::FromName(IconName));
		if (UWrapBoxSlot* AddedSlot = Wrap->AddChildToWrapBox(Icon))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 10.0f));
		}
	}
}

void UDsGalleryWidget::BuildInputsSection()
{
	BeginSection(TEXT("Inputs"), 280.0f);

	UWrapBox* Row = AddWrapRow();

	auto AddSizedInput = [this, Row](UDsTextBox*& OutBox)
	{
		USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SizeBox->SetWidthOverride(240.0f);
		OutBox = WidgetTree->ConstructWidget<UDsTextBox>(UDsTextBox::StaticClass());
		SizeBox->AddChild(OutBox);
		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(SizeBox))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 8.0f));
		}
	};

	UDsTextBox* Standard = nullptr;
	AddSizedInput(Standard);
	Standard->SetHintText(LOCTEXT("HintUsername", "Username"));

	UDsTextBox* Password = nullptr;
	AddSizedInput(Password);
	Password->SetHintText(LOCTEXT("HintPassword", "Password"));
	Password->SetIsPassword(true);

	UDsTextBox* Disabled = nullptr;
	AddSizedInput(Disabled);
	Disabled->SetHintText(LOCTEXT("HintDisabled", "Disabled"));
	Disabled->SetIsEnabled(false);

	// Search: the input well with a leading magnifier.
	auto AddSizedCell = [this, Row](UWidget* Widget)
	{
		USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SizeBox->SetWidthOverride(240.0f);
		SizeBox->AddChild(Widget);
		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(SizeBox))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 8.0f));
		}
	};

	UDsSearchBox* Search = WidgetTree->ConstructWidget<UDsSearchBox>(UDsSearchBox::StaticClass());
	Search->HintText = LOCTEXT("HintSearch", "Search items");
	AddSizedCell(Search);

	// Dropdown: the well again, opening an elevated menu.
	UDsDropdown* Dropdown = WidgetTree->ConstructWidget<UDsDropdown>(UDsDropdown::StaticClass());
	Dropdown->AddOption(TEXT("Common"));
	Dropdown->AddOption(TEXT("Rare"));
	Dropdown->AddOption(TEXT("Epic"));
	Dropdown->AddOption(TEXT("Legendary"));
	Dropdown->SetSelectedIndex(0);
	AddSizedCell(Dropdown);

	// Textarea with a live character counter underneath.
	UVerticalBox* AreaCell = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

	USizeBox* AreaBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	AreaBox->SetWidthOverride(240.0f);
	UDsTextArea* Area = WidgetTree->ConstructWidget<UDsTextArea>(UDsTextArea::StaticClass());
	Area->SetText(LOCTEXT("TextAreaDemo", "Multi-line notes wrap automatically once they reach the edge of the field."));
	Area->OnTextChanged.AddDynamic(this, &UDsGalleryWidget::HandleTextAreaChanged);
	AreaBox->AddChild(Area);
	AreaCell->AddChildToVerticalBox(AreaBox);

	TextAreaCounter = MakeText(EDsTextRole::Caption, FText::GetEmpty(), EDsTextTone::Disabled);
	UVerticalBoxSlot* CounterSlot = AreaCell->AddChildToVerticalBox(TextAreaCounter);
	CounterSlot->SetHorizontalAlignment(HAlign_Right);
	CounterSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	HandleTextAreaChanged(Area->GetText());

	if (UWrapBoxSlot* AreaSlot = Row->AddChildToWrapBox(AreaCell))
	{
		AreaSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 8.0f));
	}
}

void UDsGalleryWidget::BuildTabsSection()
{
	BeginSection(TEXT("Tabs & Filters"), 460.0f);

	UWrapBox* Row = AddWrapRow();

	auto AddCell = [Row](UWidget* Widget, float RightPad = 8.0f)
	{
		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(Widget))
		{
			AddedSlot->SetVerticalAlignment(VAlign_Center);
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, RightPad, 8.0f));
		}
	};

	// The segmented strip is a real DsTabs; chips and view toggles follow.
	USizeBox* TabsBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	TabsBox->SetWidthOverride(220.0f);
	UDsTabs* FilterTabs = WidgetTree->ConstructWidget<UDsTabs>(UDsTabs::StaticClass());
	FilterTabs->TabLabels = { LOCTEXT("TabAll", "All"), LOCTEXT("TabOwned", "Owned"), LOCTEXT("TabNew", "New") };
	TabsBox->AddChild(FilterTabs);
	AddCell(TabsBox, 20.0f);

	// Filter chips.
	auto AddChipBadge = [this, &AddCell](const FText& Text, EDsBadgeVariant Variant)
	{
		UDsBadge* Chip = WidgetTree->ConstructWidget<UDsBadge>(UDsBadge::StaticClass());
		Chip->Text = Text;
		Chip->Variant = Variant;
		Chip->bPill = true;
		AddCell(Chip);
	};
	AddChipBadge(LOCTEXT("ChipSwords", "SWORDS"), EDsBadgeVariant::Success);
	AddChipBadge(LOCTEXT("ChipBows", "BOWS"), EDsBadgeVariant::Neutral);
	AddChipBadge(LOCTEXT("ChipStaves", "STAVES"), EDsBadgeVariant::Neutral);

	// View toggle: list / cards.
	AddCell(MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::GetEmpty(), TEXT("list")));
	AddCell(MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::GetEmpty(), TEXT("cards")));
}

void UDsGalleryWidget::BuildTabbedPanelsSection()
{
	BeginSection(TEXT("Tabbed Panels"), 320.0f);

	UDsTabs* Tabs = WidgetTree->ConstructWidget<UDsTabs>(UDsTabs::StaticClass());
	Tabs->TabLabels = {
		LOCTEXT("PanelGraphics", "Graphics"),
		LOCTEXT("PanelAudio", "Audio"),
		LOCTEXT("PanelControls", "Controls") };
	Tabs->OnTabChanged.AddDynamic(this, &UDsGalleryWidget::HandleDemoTabChanged);
	CurrentSection->AddChildToVerticalBox(Tabs)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 12.0f));

	DemoTabPanels = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	CurrentSection->AddChildToVerticalBox(DemoTabPanels);

	// Settings rows: a body-1 label pushing its control to the right edge.
	auto AddSettingRow = [this](UVerticalBox* Panel, const FText& Label, UWidget* Control)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(MakeText(EDsTextRole::Body1, Label));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Row->AddChildToHorizontalBox(Control)->SetVerticalAlignment(VAlign_Center);
		Panel->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	};
	auto MakeSized = [this](UWidget* Widget, float Width)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(Width);
		Box->AddChild(Widget);
		return Box;
	};

	// Graphics: quality dropdown + fullscreen switch.
	UVerticalBox* Graphics = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UDsDropdown* Quality = WidgetTree->ConstructWidget<UDsDropdown>(UDsDropdown::StaticClass());
	Quality->AddOption(TEXT("Low"));
	Quality->AddOption(TEXT("Medium"));
	Quality->AddOption(TEXT("High"));
	Quality->AddOption(TEXT("Ultra"));
	Quality->SetSelectedIndex(2);
	AddSettingRow(Graphics, LOCTEXT("SettingQuality", "Quality"), MakeSized(Quality, 140.0f));
	UDsToggle* Fullscreen = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	Fullscreen->bIsChecked = true;
	AddSettingRow(Graphics, LOCTEXT("SettingFullscreen", "Fullscreen"), Fullscreen);
	DemoTabPanels->AddChild(Graphics);

	// Audio: two volume sliders.
	UVerticalBox* Audio = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UDsSlider* Master = WidgetTree->ConstructWidget<UDsSlider>(UDsSlider::StaticClass());
	Master->SetValue(0.8f);
	AddSettingRow(Audio, LOCTEXT("SettingMaster", "Master"), MakeSized(Master, 110.0f));
	UDsSlider* Music = WidgetTree->ConstructWidget<UDsSlider>(UDsSlider::StaticClass());
	Music->SetValue(0.55f);
	AddSettingRow(Audio, LOCTEXT("SettingMusic", "Music"), MakeSized(Music, 110.0f));
	DemoTabPanels->AddChild(Audio);

	// Controls: invert toggle + sensitivity slider.
	UVerticalBox* Controls = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UDsToggle* InvertY = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	AddSettingRow(Controls, LOCTEXT("SettingInvertY", "Invert Y"), InvertY);
	UDsSlider* Sensitivity = WidgetTree->ConstructWidget<UDsSlider>(UDsSlider::StaticClass());
	Sensitivity->SetValue(0.4f);
	AddSettingRow(Controls, LOCTEXT("SettingSensitivity", "Sensitivity"), MakeSized(Sensitivity, 110.0f));
	DemoTabPanels->AddChild(Controls);
}

void UDsGalleryWidget::BuildVerticalTabsSection()
{
	BeginSection(TEXT("Vertical Tabs"), 460.0f);

	CurrentSection->AddChildToVerticalBox(
		MakeText(EDsTextRole::Body2,
			LOCTEXT("SideNavHint", "A side nav is the same tab strip, stood upright."),
			EDsTextTone::Secondary))
		->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));

	UHorizontalBox* Row = AddRow(12.0f);

	// The nav: icons + labels, soft accent wash on the active item.
	USizeBox* NavBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	NavBox->SetWidthOverride(150.0f);
	UDsTabs* SideNav = WidgetTree->ConstructWidget<UDsTabs>(UDsTabs::StaticClass());
	SideNav->Orientation = EDsOrientation::Vertical;
	SideNav->TabLabels = {
		LOCTEXT("SideNavGraphics", "Graphics"),
		LOCTEXT("SideNavAudio", "Audio"),
		LOCTEXT("SideNavControls", "Controls") };
	SideNav->TabIcons = { TEXT("sun"), TEXT("sound"), TEXT("bolt") };
	SideNav->OnTabChanged.AddDynamic(this, &UDsGalleryWidget::HandleSideTabChanged);
	NavBox->AddChild(SideNav);
	UHorizontalBoxSlot* NavSlot = Row->AddChildToHorizontalBox(NavBox);
	NavSlot->SetVerticalAlignment(VAlign_Top);
	NavSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));

	// The panels beside it.
	DemoSideTabPanels = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	UHorizontalBoxSlot* PanelsSlot = Row->AddChildToHorizontalBox(DemoSideTabPanels);
	PanelsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	PanelsSlot->SetVerticalAlignment(VAlign_Top);

	auto AddSettingRow = [this](UVerticalBox* Panel, const FText& Label, UWidget* Control)
	{
		UHorizontalBox* SettingRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UHorizontalBoxSlot* LabelSlot = SettingRow->AddChildToHorizontalBox(
			MakeText(EDsTextRole::Body1, Label, EDsTextTone::Secondary));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		SettingRow->AddChildToHorizontalBox(Control)->SetVerticalAlignment(VAlign_Center);
		Panel->AddChildToVerticalBox(SettingRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	};
	auto MakeSized = [this](UWidget* Widget, float Width)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(Width);
		Box->AddChild(Widget);
		return Box;
	};

	// Graphics: preset dropdown + vsync switch.
	UVerticalBox* Graphics = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UDsDropdown* Preset = WidgetTree->ConstructWidget<UDsDropdown>(UDsDropdown::StaticClass());
	Preset->AddOption(TEXT("Low"));
	Preset->AddOption(TEXT("Medium"));
	Preset->AddOption(TEXT("High"));
	Preset->AddOption(TEXT("Ultra"));
	Preset->SetSelectedIndex(3);
	AddSettingRow(Graphics, LOCTEXT("SideNavPreset", "Preset"), MakeSized(Preset, 140.0f));
	UDsToggle* VSync = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	VSync->bIsChecked = true;
	AddSettingRow(Graphics, LOCTEXT("SideNavVSync", "VSync"), VSync);
	DemoSideTabPanels->AddChild(Graphics);

	// Audio: master volume + subtitles.
	UVerticalBox* Audio = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UDsSlider* Master = WidgetTree->ConstructWidget<UDsSlider>(UDsSlider::StaticClass());
	Master->SetValue(0.8f);
	AddSettingRow(Audio, LOCTEXT("SideNavMaster", "Master"), MakeSized(Master, 110.0f));
	UDsToggle* Subtitles = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	AddSettingRow(Audio, LOCTEXT("SideNavSubtitles", "Subtitles"), Subtitles);
	DemoSideTabPanels->AddChild(Audio);

	// Controls: invert + sensitivity.
	UVerticalBox* Controls = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UDsToggle* InvertY = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	AddSettingRow(Controls, LOCTEXT("SideNavInvertY", "Invert Y"), InvertY);
	UDsSlider* Sensitivity = WidgetTree->ConstructWidget<UDsSlider>(UDsSlider::StaticClass());
	Sensitivity->SetValue(0.4f);
	AddSettingRow(Controls, LOCTEXT("SideNavSensitivity", "Sensitivity"), MakeSized(Sensitivity, 110.0f));
	DemoSideTabPanels->AddChild(Controls);
}

void UDsGalleryWidget::BuildTogglesSection()
{
	BeginSection(TEXT("Toggles, Checks & Radios"), 280.0f);

	UWrapBox* Row = AddWrapRow();

	auto AddControl = [this, Row](UWidget* Control, const FText& Label)
	{
		UHorizontalBox* Pair = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Pair->AddChildToHorizontalBox(Control)->SetVerticalAlignment(VAlign_Center);
		UDsText* Text = MakeText(EDsTextRole::Body1, Label);
		UHorizontalBoxSlot* TextSlot = Pair->AddChildToHorizontalBox(Text);
		TextSlot->SetVerticalAlignment(VAlign_Center);
		TextSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(Pair))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 20.0f, 24.0f));
		}
	};

	UDsToggle* On = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	On->bIsChecked = true;
	AddControl(On, LOCTEXT("ToggleOn", "Notifications"));

	UDsToggle* Off = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	AddControl(Off, LOCTEXT("ToggleOff", "Auto-equip"));

	UDsToggle* ToggleDisabled = WidgetTree->ConstructWidget<UDsToggle>(UDsToggle::StaticClass());
	ToggleDisabled->SetIsEnabled(false);
	AddControl(ToggleDisabled, LOCTEXT("ToggleDisabled", "Cross-play"));

	UDsCheckBox* Checked = WidgetTree->ConstructWidget<UDsCheckBox>(UDsCheckBox::StaticClass());
	Checked->bIsChecked = true;
	AddControl(Checked, LOCTEXT("CheckOn", "Remember me"));

	UDsCheckBox* Unchecked = WidgetTree->ConstructWidget<UDsCheckBox>(UDsCheckBox::StaticClass());
	AddControl(Unchecked, LOCTEXT("CheckOff", "Stream mode"));

	// Radio group: clicking one unchecks the others through GroupName.
	UWrapBox* RadioRow = AddWrapRow(4.0f);
	auto AddRadio = [this, RadioRow](const FText& Label, bool bChecked, bool bEnabled = true)
	{
		UHorizontalBox* Pair = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UDsRadio* Radio = WidgetTree->ConstructWidget<UDsRadio>(UDsRadio::StaticClass());
		Radio->GroupName = TEXT("GalleryDifficulty");
		Radio->bIsChecked = bChecked;
		Radio->SetIsEnabled(bEnabled);
		Pair->AddChildToHorizontalBox(Radio)->SetVerticalAlignment(VAlign_Center);
		UDsText* Text = MakeText(EDsTextRole::Body1, Label);
		UHorizontalBoxSlot* TextSlot = Pair->AddChildToHorizontalBox(Text);
		TextSlot->SetVerticalAlignment(VAlign_Center);
		TextSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
		if (UWrapBoxSlot* AddedSlot = RadioRow->AddChildToWrapBox(Pair))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 20.0f, 24.0f));
		}
		return Radio;
	};
	AddRadio(LOCTEXT("RadioCasual", "Casual"), true);
	AddRadio(LOCTEXT("RadioNormal", "Normal"), false);
	AddRadio(LOCTEXT("RadioHardcore", "Hardcore"), false);
	AddRadio(LOCTEXT("RadioLegend", "Legend"), false, /*bEnabled*/ false);
}

void UDsGalleryWidget::BuildSlidersSection()
{
	BeginSection(TEXT("Sliders & Progress"), 280.0f);

	auto AddGroupLabel = [this](const FText& Label)
	{
		UDsText* Caption = MakeText(EDsTextRole::Body2, Label, EDsTextTone::Secondary);
		CurrentSection->AddChildToVerticalBox(Caption)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	};
	auto AddSizedRow = [this](UWidget* Widget)
	{
		UHorizontalBox* Row = AddRow(4.0f);
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(240.0f);
		Box->AddChild(Widget);
		Row->AddChildToHorizontalBox(Box)->SetVerticalAlignment(VAlign_Center);
	};

	AddGroupLabel(LOCTEXT("SliderGroupSlider", "Slider"));
	UDsSlider* Slider = WidgetTree->ConstructWidget<UDsSlider>(UDsSlider::StaticClass());
	Slider->SetValue(0.4f);
	AddSizedRow(Slider);

	AddGroupLabel(LOCTEXT("SliderGroupRange", "Range"));
	UDsRangeSlider* Range = WidgetTree->ConstructWidget<UDsRangeSlider>(UDsRangeSlider::StaticClass());
	Range->LowerValue = 0.25f;
	Range->UpperValue = 0.75f;
	AddSizedRow(Range);

	AddGroupLabel(LOCTEXT("SliderGroupProgress", "Progress"));
	auto AddProgress = [this, &AddSizedRow](EDsAccent Accent, float Percent)
	{
		UDsProgressBar* Bar = WidgetTree->ConstructWidget<UDsProgressBar>(UDsProgressBar::StaticClass());
		Bar->Accent = Accent;
		Bar->SetPercent(Percent);
		AddSizedRow(Bar);
	};
	AddProgress(EDsAccent::Primary, 0.65f);
	AddProgress(EDsAccent::Warning, 0.35f);
	AddProgress(EDsAccent::Danger, 0.15f);
}

void UDsGalleryWidget::BuildMetersSection()
{
	BeginSection(TEXT("Game Meters"), 460.0f);

	auto AddMeter = [this](const FText& Label, EDsAccent Accent, float Height, float Percent)
	{
		UHorizontalBox* Row = AddRow(6.0f);
		USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		LabelBox->SetWidthOverride(80.0f);
		LabelBox->AddChild(MakeText(EDsTextRole::Caption, Label));
		UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelBox);
		LabelSlot->SetVerticalAlignment(VAlign_Center);

		USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		BarBox->SetWidthOverride(280.0f);
		UDsProgressBar* Bar = WidgetTree->ConstructWidget<UDsProgressBar>(UDsProgressBar::StaticClass());
		Bar->Accent = Accent;
		Bar->BarHeight = Height;
		Bar->SetPercent(Percent);
		BarBox->AddChild(Bar);
		UHorizontalBoxSlot* BarSlot = Row->AddChildToHorizontalBox(BarBox);
		BarSlot->SetVerticalAlignment(VAlign_Center);
	};

	AddMeter(LOCTEXT("MeterHP", "HP"), EDsAccent::Primary, 20.0f, 0.76f);
	AddMeter(LOCTEXT("MeterXP", "XP"), EDsAccent::Secondary, 10.0f, 0.42f);
	AddMeter(LOCTEXT("MeterRage", "RAGE"), EDsAccent::Danger, 24.0f, 0.58f);

	// Vertical meters: the same widget with BarFillType BottomToTop.
	UHorizontalBox* VerticalRow = AddRow(16.0f);
	auto AddVerticalMeter = [this, VerticalRow](const FText& Label, EDsAccent Accent, float Percent)
	{
		UVerticalBox* Cell = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(20.0f);
		Box->SetHeightOverride(120.0f);
		UDsProgressBar* Bar = WidgetTree->ConstructWidget<UDsProgressBar>(UDsProgressBar::StaticClass());
		Bar->Accent = Accent;
		Bar->BarHeight = 20.0f;
		Bar->SetBarFillType(EProgressBarFillType::BottomToTop);
		Bar->SetPercent(Percent);
		Box->AddChild(Bar);
		Cell->AddChildToVerticalBox(Box)->SetHorizontalAlignment(HAlign_Center);
		UVerticalBoxSlot* CapSlot = Cell->AddChildToVerticalBox(MakeText(EDsTextRole::Caption, Label));
		CapSlot->SetHorizontalAlignment(HAlign_Center);
		CapSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
		UHorizontalBoxSlot* CellSlot = VerticalRow->AddChildToHorizontalBox(Cell);
		CellSlot->SetVerticalAlignment(VAlign_Bottom);
		CellSlot->SetPadding(FMargin(0.0f, 0.0f, 24.0f, 0.0f));
	};
	AddVerticalMeter(LOCTEXT("VMeterHP", "HP"), EDsAccent::Primary, 0.76f);
	AddVerticalMeter(LOCTEXT("VMeterMana", "MANA"), EDsAccent::Secondary, 0.42f);
	AddVerticalMeter(LOCTEXT("VMeterRage", "RAGE"), EDsAccent::Danger, 0.58f);
}

void UDsGalleryWidget::BuildGlyphMetersSection()
{
	BeginSection(TEXT("Icon Meters, Rings & Pips"), 460.0f);

	const auto AddCell = [](UHorizontalBox* Row, UWidget* Widget, float RightPad = 20.0f)
	{
		if (UHorizontalBoxSlot* AddedSlot = Row->AddChildToHorizontalBox(Widget))
		{
			AddedSlot->SetVerticalAlignment(VAlign_Center);
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, RightPad, 0.0f));
		}
	};

	// Glyphs that fill: the shape says what, the level says how much.
	UHorizontalBox* Meters = AddRow(8.0f);
	const auto AddMeter = [this, Meters, &AddCell](FName Icon, EDsAccent Accent, float Percent, float Low)
	{
		UDsIconMeter* Meter = WidgetTree->ConstructWidget<UDsIconMeter>(UDsIconMeter::StaticClass());
		Meter->Icon = Icon;
		Meter->Accent = Accent;
		Meter->Size = EDsIconSize::XL;
		Meter->Percent = Percent;
		Meter->LowThreshold = Low;
		AddCell(Meters, Meter);
	};
	AddMeter(TEXT("heart"), EDsAccent::Danger, 0.76f, 0.0f);
	AddMeter(TEXT("bubbles"), EDsAccent::Secondary, 0.42f, 0.0f);
	AddMeter(TEXT("magazine"), EDsAccent::Warning, 0.6f, 0.0f);
	AddMeter(TEXT("shield"), EDsAccent::Primary, 1.0f, 0.0f);
	AddMeter(TEXT("heart"), EDsAccent::Danger, 0.16f, 0.25f);

	// Rings: time, with a glyph that says what the time is for.
	UHorizontalBox* Rings = AddRow(16.0f);
	const auto AddRing = [this, Rings, &AddCell](FName Icon, EDsAccent Accent, float Percent, bool bSpin, bool bDrain)
	{
		UDsRing* Ring = WidgetTree->ConstructWidget<UDsRing>(UDsRing::StaticClass());
		Ring->Icon = Icon;
		Ring->Accent = Accent;
		Ring->Percent = Percent;
		Ring->bIndeterminate = bSpin;
		Ring->bCounterClockwise = bDrain;
		Ring->LowThreshold = bDrain ? 0.2f : 0.0f;
		AddCell(Rings, Ring);
	};
	AddRing(TEXT("parachute"), EDsAccent::Primary, 0.35f, false, false);
	AddRing(TEXT("clock"), EDsAccent::Secondary, 0.72f, false, false);
	AddRing(TEXT("refresh"), EDsAccent::Tertiary, 0.0f, true, false);
	AddRing(TEXT("hourglass"), EDsAccent::Warning, 0.14f, false, true);

	// Pips: a count read as a shape, and a fraction that makes the row a timer.
	UHorizontalBox* Pips = AddRow(16.0f);
	const auto AddPips = [this, Pips, &AddCell](FName Icon, EDsAccent Accent, float Value, EDsIconMotion Motion)
	{
		UDsPips* Row = WidgetTree->ConstructWidget<UDsPips>(UDsPips::StaticClass());
		Row->Icon = Icon;
		Row->Accent = Accent;
		Row->Value = Value;
		Row->Motion = Motion;
		AddCell(Pips, Row);
	};
	AddPips(TEXT("star"), EDsAccent::Warning, 3.0f, EDsIconMotion::None);
	AddPips(TEXT("star"), EDsAccent::Warning, 2.4f, EDsIconMotion::Blink);
	AddPips(TEXT("fist"), EDsAccent::Danger, 4.0f, EDsIconMotion::None);

	// Keys and buttons as pictures: a mouse button reads in any language.
	UHorizontalBox* Keys = AddRow(16.0f);
	const auto AddKey = [this, Keys, &AddCell](const FText& Key, FName Icon)
	{
		UDsInputPrompt* Prompt = WidgetTree->ConstructWidget<UDsInputPrompt>(UDsInputPrompt::StaticClass());
		Prompt->KeyboardKey = Key;
		Prompt->KeyboardIcon = Icon;
		Prompt->bOverrideDevice = true;
		Prompt->Device = EDsInputDevice::KeyboardMouse;
		AddCell(Keys, Prompt, 8.0f);
	};
	AddKey(LOCTEXT("KeyE", "E"), NAME_None);
	AddKey(LOCTEXT("KeyLeftMouse", "Left mouse button"), TEXT("mouse_left"));
	AddKey(LOCTEXT("KeyRightMouse", "Right mouse button"), TEXT("mouse_right"));
	AddKey(LOCTEXT("KeyWheel", "Mouse wheel"), TEXT("mouse_wheel"));
	AddKey(LOCTEXT("KeySpace", "Space"), TEXT("key_space"));
	AddKey(LOCTEXT("KeyShift", "Shift"), TEXT("key_shift"));
}

void UDsGalleryWidget::BuildGlassSection()
{
	BeginSection(TEXT("Glass"), 360.0f);

	// A strip of the accents, and a pane of glass over it: what is behind
	// shows through, blurred, under a wash of the surface.
	UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	CurrentSection->AddChildToVerticalBox(Stack)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));

	UHorizontalBox* Behind = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Behind->AddChildToHorizontalBox(MakeChromeBox(82.0f, 120.0f, 0.0f, [](const UDsTheme& T) { return T.Primary.Base; }));
	Behind->AddChildToHorizontalBox(MakeChromeBox(82.0f, 120.0f, 0.0f, [](const UDsTheme& T) { return T.Secondary.Base; }));
	Behind->AddChildToHorizontalBox(MakeChromeBox(82.0f, 120.0f, 0.0f, [](const UDsTheme& T) { return T.Warning.Base; }));
	Behind->AddChildToHorizontalBox(MakeChromeBox(82.0f, 120.0f, 0.0f, [](const UDsTheme& T) { return T.Danger.Base; }));
	Stack->AddChildToOverlay(Behind);

	UDsGlass* Glass = WidgetTree->ConstructWidget<UDsGlass>(UDsGlass::StaticClass());
	Glass->Radius = EDsRadius::LG;
	UVerticalBox* Words = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Words->AddChildToVerticalBox(MakeText(EDsTextRole::H3, LOCTEXT("GlassTitle", "A pane of glass")));
	Words->AddChildToVerticalBox(MakeText(EDsTextRole::Body2,
		LOCTEXT("GlassBody", "For a panel over a moving picture."), EDsTextTone::Secondary));
	Glass->SetContent(Words);

	if (UOverlaySlot* GlassSlot = Stack->AddChildToOverlay(Glass))
	{
		GlassSlot->SetHorizontalAlignment(HAlign_Fill);
		GlassSlot->SetVerticalAlignment(VAlign_Center);
		GlassSlot->SetPadding(FMargin(24.0f, 0.0f));
	}
}

void UDsGalleryWidget::BuildBadgesSection()
{
	BeginSection(TEXT("Badges & Tags"), 360.0f);

	UWrapBox* Row = AddWrapRow();

	struct FBadgeSample { EDsBadgeVariant Variant; const TCHAR* Label; bool bSolid; bool bPill; };
	const FBadgeSample Samples[] =
	{
		{ EDsBadgeVariant::Neutral, TEXT("DRAFT"), false, false },
		{ EDsBadgeVariant::Success, TEXT("COMMON"), false, false },
		{ EDsBadgeVariant::Info, TEXT("RARE"), false, false },
		{ EDsBadgeVariant::Special, TEXT("EPIC"), false, false },
		{ EDsBadgeVariant::Warning, TEXT("LEGENDARY"), false, false },
		{ EDsBadgeVariant::Danger, TEXT("EXPIRED"), false, false },
		{ EDsBadgeVariant::Success, TEXT("EQUIPPED"), false, true },
		{ EDsBadgeVariant::Warning, TEXT("AMPHIBIOUS"), true, true },
	};

	for (const FBadgeSample& S : Samples)
	{
		UDsBadge* Badge = WidgetTree->ConstructWidget<UDsBadge>(UDsBadge::StaticClass());
		Badge->Variant = S.Variant;
		Badge->Text = FText::FromString(S.Label);
		Badge->bSolid = S.bSolid;
		Badge->bPill = S.bPill;
		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(Badge))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 8.0f));
		}
	}
}

void UDsGalleryWidget::BuildCardsSection()
{
	BeginSection(TEXT("Cards"), 640.0f);

	UWrapBox* Row = AddWrapRow();
	auto AddCardCell = [Row](UWidget* Widget)
	{
		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(Widget))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 12.0f));
		}
	};

	// Item card: icon plate, name + meta, meter, badge + action.
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(300.0f);
		UDsCard* Card = WidgetTree->ConstructWidget<UDsCard>(UDsCard::StaticClass());
		Box->AddChild(Card);
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(Content);

		UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		{
			UOverlay* Plate = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
			Plate->AddChildToOverlay(MakeChromeBox(56.0f, 56.0f, 12.0f,
				[](const UDsTheme& T) { return T.SurfaceElevated; }));
			UDsIcon* PlateIcon = WidgetTree->ConstructWidget<UDsIcon>(UDsIcon::StaticClass());
			PlateIcon->Icon = TEXT("paw");
			PlateIcon->Size = EDsIconSize::XL;
			PlateIcon->Tone = EDsIconTone::Accent;
			if (UOverlaySlot* IconSlot = Plate->AddChildToOverlay(PlateIcon))
			{
				IconSlot->SetHorizontalAlignment(HAlign_Center);
				IconSlot->SetVerticalAlignment(VAlign_Center);
			}
			Head->AddChildToHorizontalBox(Plate)->SetVerticalAlignment(VAlign_Center);

			UVerticalBox* Names = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			Names->AddChildToVerticalBox(MakeText(EDsTextRole::H3, LOCTEXT("CardPetName", "Forest Wolf")));
			Names->AddChildToVerticalBox(MakeText(EDsTextRole::Caption, LOCTEXT("CardPetMeta", "COMPANION / LVL 12")))
				->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
			UHorizontalBoxSlot* NamesSlot = Head->AddChildToHorizontalBox(Names);
			NamesSlot->SetVerticalAlignment(VAlign_Center);
			NamesSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
		}
		Content->AddChildToVerticalBox(Head);

		UDsProgressBar* Health = WidgetTree->ConstructWidget<UDsProgressBar>(UDsProgressBar::StaticClass());
		Health->SetPercent(0.72f);
		Content->AddChildToVerticalBox(Health)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

		UHorizontalBox* Foot = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		{
			UDsBadge* Badge = WidgetTree->ConstructWidget<UDsBadge>(UDsBadge::StaticClass());
			Badge->Variant = EDsBadgeVariant::Special;
			Badge->Text = LOCTEXT("CardPetRarity", "EPIC");
			Foot->AddChildToHorizontalBox(Badge)->SetVerticalAlignment(VAlign_Center);

			USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
			Foot->AddChildToHorizontalBox(Spacer)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

			Foot->AddChildToHorizontalBox(MakeButton(EDsButtonVariant::Secondary, EDsControlSize::Small,
				LOCTEXT("CardEquip", "Equip")))->SetVerticalAlignment(VAlign_Center);
		}
		Content->AddChildToVerticalBox(Foot)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

		AddCardCell(Box);
	}

	// Detail card: title + info rows separated by hairlines.
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(260.0f);
		UDsCard* Card = WidgetTree->ConstructWidget<UDsCard>(UDsCard::StaticClass());
		Box->AddChild(Card);
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(Content);

		Content->AddChildToVerticalBox(MakeText(EDsTextRole::H3, LOCTEXT("CardStatsTitle", "Match stats")));

		auto AddInfoRow = [this, Content](const FText& Label, const FText& Value, bool bRule)
		{
			if (bRule)
			{
				UDsDivider* Rule = WidgetTree->ConstructWidget<UDsDivider>(UDsDivider::StaticClass());
				Content->AddChildToVerticalBox(Rule)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 8.0f));
			}
			else
			{
				USpacer* Gap = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
				Gap->SetSize(FVector2D(1.0f, 8.0f));
				Content->AddChildToVerticalBox(Gap);
			}
			UHorizontalBox* InfoRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			InfoRow->AddChildToHorizontalBox(MakeText(EDsTextRole::Body2, Label))->SetVerticalAlignment(VAlign_Center);
			USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
			InfoRow->AddChildToHorizontalBox(Spacer)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			InfoRow->AddChildToHorizontalBox(MakeText(EDsTextRole::Body1, Value))->SetVerticalAlignment(VAlign_Center);
			Content->AddChildToVerticalBox(InfoRow);
		};

		AddInfoRow(LOCTEXT("StatWins", "Wins"), FText::FromString(TEXT("18")), false);
		AddInfoRow(LOCTEXT("StatKD", "K / D"), FText::FromString(TEXT("2.4")), true);
		AddInfoRow(LOCTEXT("StatStreak", "Best streak"), FText::FromString(TEXT("7")), true);

		AddCardCell(Box);
	}

	// Elevated card: one surface tier up.
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(260.0f);
		UDsCard* Card = WidgetTree->ConstructWidget<UDsCard>(UDsCard::StaticClass());
		Card->bElevated = true;
		Box->AddChild(Card);
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(Content);
		Content->AddChildToVerticalBox(MakeText(EDsTextRole::H3, LOCTEXT("CardElevTitle", "Elevated card")));
		Content->AddChildToVerticalBox(MakeText(EDsTextRole::Body2,
			LOCTEXT("CardElevBody", "One surface tier up, for content that floats above the page."),
			EDsTextTone::Default, /*bWrap*/ true))->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
		AddCardCell(Box);
	}
}

void UDsGalleryWidget::BuildOverlaysSection()
{
	BeginSection(TEXT("Dialogs & Toasts"), 700.0f);

	UWrapBox* Row = AddWrapRow();
	auto AddCell = [Row](UWidget* Widget)
	{
		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(Widget))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 12.0f));
		}
	};

	// Confirm dialog.
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(340.0f);
		UDsCard* Dialog = WidgetTree->ConstructWidget<UDsCard>(UDsCard::StaticClass());
		Dialog->bElevated = true;
		Box->AddChild(Dialog);
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Dialog->SetContent(Content);

		Content->AddChildToVerticalBox(MakeText(EDsTextRole::H3, LOCTEXT("DialogTitle", "Delete this save?")));
		Content->AddChildToVerticalBox(MakeText(EDsTextRole::Body2,
			LOCTEXT("DialogBody", "The slot and its 41 hours of progress are gone for good. This cannot be undone."),
			EDsTextTone::Default, /*bWrap*/ true))->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));

		UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		Actions->AddChildToHorizontalBox(Spacer)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Actions->AddChildToHorizontalBox(MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Medium,
			LOCTEXT("DialogCancel", "Cancel")))->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		Actions->AddChildToHorizontalBox(MakeButton(EDsButtonVariant::Danger, EDsControlSize::Medium,
			LOCTEXT("DialogDelete", "Delete")));
		Content->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));

		AddCell(Box);
	}

	// Toasts: colored leading strip + tinted icon + copy.
	auto AddToast = [this, &AddCell](FName IconName, EDsIconTone Tone, const FText& Text,
		TFunction<FLinearColor(const UDsTheme&)> EdgeColor)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(300.0f);
		UDsCard* Toast = WidgetTree->ConstructWidget<UDsCard>(UDsCard::StaticClass());
		Toast->bElevated = true;
		Toast->SetPadding(FMargin(0.0f));
		Box->AddChild(Toast);

		UHorizontalBox* ToastRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Toast->SetContent(ToastRow);

		UImage* Edge = MakeChromeBox(4.0f, 24.0f, 2.0f, MoveTemp(EdgeColor));
		UHorizontalBoxSlot* EdgeSlot = ToastRow->AddChildToHorizontalBox(Edge);
		EdgeSlot->SetVerticalAlignment(VAlign_Fill);
		EdgeSlot->SetPadding(FMargin(8.0f, 8.0f, 0.0f, 8.0f));

		UDsIcon* Icon = WidgetTree->ConstructWidget<UDsIcon>(UDsIcon::StaticClass());
		Icon->Icon = IconName;
		Icon->Tone = Tone;
		UHorizontalBoxSlot* IconCell = ToastRow->AddChildToHorizontalBox(Icon);
		IconCell->SetVerticalAlignment(VAlign_Center);
		IconCell->SetPadding(FMargin(10.0f, 14.0f, 0.0f, 14.0f));

		UHorizontalBoxSlot* TextCell = ToastRow->AddChildToHorizontalBox(
			MakeText(EDsTextRole::Body1, Text));
		TextCell->SetVerticalAlignment(VAlign_Center);
		TextCell->SetPadding(FMargin(10.0f, 14.0f, 14.0f, 14.0f));

		AddCell(Box);
	};

	AddToast(TEXT("check"), EDsIconTone::Accent, LOCTEXT("ToastSuccess", "Item equipped"),
		[](const UDsTheme& T) { return T.Primary.Base; });
	AddToast(TEXT("wifi"), EDsIconTone::Danger, LOCTEXT("ToastDanger", "Connection lost"),
		[](const UDsTheme& T) { return T.Danger.Base; });
}

void UDsGalleryWidget::BuildEmptyStateSection()
{
	BeginSection(TEXT("Empty State"), 360.0f);

	UVerticalBox* Empty = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

	UOverlay* Circle = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Circle->AddChildToOverlay(MakeChromeBox(64.0f, 64.0f, 32.0f,
		[](const UDsTheme& T) { return T.SurfaceElevated; }));
	UDsIcon* Icon = WidgetTree->ConstructWidget<UDsIcon>(UDsIcon::StaticClass());
	Icon->Icon = TEXT("bag");
	Icon->Size = EDsIconSize::LG;
	if (UOverlaySlot* IconSlot = Circle->AddChildToOverlay(Icon))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetVerticalAlignment(VAlign_Center);
	}
	Empty->AddChildToVerticalBox(Circle)->SetHorizontalAlignment(HAlign_Center);

	UVerticalBoxSlot* TitleSlot = Empty->AddChildToVerticalBox(
		MakeText(EDsTextRole::H3, LOCTEXT("EmptyTitle", "No items yet")));
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

	UVerticalBoxSlot* BodySlot = Empty->AddChildToVerticalBox(
		MakeText(EDsTextRole::Body2, LOCTEXT("EmptyBody", "Loot you pick up will show here.")));
	BodySlot->SetHorizontalAlignment(HAlign_Center);
	BodySlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));

	UVerticalBoxSlot* CtaSlot = Empty->AddChildToVerticalBox(
		MakeButton(EDsButtonVariant::Primary, EDsControlSize::Small, LOCTEXT("EmptyCta", "Browse store")));
	CtaSlot->SetHorizontalAlignment(HAlign_Center);
	CtaSlot->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

	CurrentSection->AddChildToVerticalBox(Empty)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 4.0f));
}

void UDsGalleryWidget::BuildDragDropSection()
{
	BeginSection(TEXT("Drag & Drop"), 360.0f);

	CurrentSection->AddChildToVerticalBox(
		MakeText(EDsTextRole::Body2, LOCTEXT("DragDropHint", "Drag a chip between the two zones."), EDsTextTone::Secondary))
		->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));

	UHorizontalBox* Zones = AddRow();

	auto MakeZone = [this](const FText& Caption,
		TObjectPtr<UDsDropZone>& OutZone, TObjectPtr<UVerticalBox>& OutList)
	{
		OutZone = WidgetTree->ConstructWidget<UDsDropZone>(UDsDropZone::StaticClass());
		OutZone->OnItemDropped.AddDynamic(this, &UDsGalleryWidget::HandleChipDropped);

		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetMinDesiredHeight(130.0f);

		// Chips reparent into this list; the caption stays as the first child.
		OutList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		OutList->AddChildToVerticalBox(
			MakeText(EDsTextRole::Caption, Caption, EDsTextTone::Secondary))
			->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		Box->AddChild(OutList);
		OutZone->SetContent(Box);
		return ToRawPtr(OutZone);
	};

	UHorizontalBoxSlot* BackpackSlot = Zones->AddChildToHorizontalBox(
		MakeZone(LOCTEXT("ZoneBackpack", "BACKPACK"), BackpackZone, BackpackList));
	BackpackSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BackpackSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

	UHorizontalBoxSlot* ChestSlot = Zones->AddChildToHorizontalBox(
		MakeZone(LOCTEXT("ZoneChest", "CHEST"), ChestZone, ChestList));
	ChestSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ChestSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));

	auto AddChip = [this](UVerticalBox* List, FName Id, const FText& Label, FName IconName, bool bAccented)
	{
		UDsDragChip* Chip = WidgetTree->ConstructWidget<UDsDragChip>(UDsDragChip::StaticClass());
		Chip->ItemId = Id;
		Chip->Label = Label;
		Chip->Icon = IconName;
		Chip->bAccented = bAccented;
		if (UVerticalBoxSlot* AddedSlot = List->AddChildToVerticalBox(Chip))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			AddedSlot->SetHorizontalAlignment(HAlign_Left);
		}
	};
	AddChip(BackpackList, TEXT("frog"), LOCTEXT("ChipFrog", "Frog"), TEXT("paw"), false);
	AddChip(BackpackList, TEXT("herb"), LOCTEXT("ChipHerb", "Herb"), TEXT("leaf"), false);
	AddChip(ChestList, TEXT("relic"), LOCTEXT("ChipRelic", "Relic"), TEXT("gift"), true);
}

void UDsGalleryWidget::BuildStepperPaginationSection()
{
	auto AddCell = [](UHorizontalBox* Row, UWidget* Widget, float RightPad = 8.0f)
	{
		UHorizontalBoxSlot* AddedSlot = Row->AddChildToHorizontalBox(Widget);
		AddedSlot->SetVerticalAlignment(VAlign_Center);
		AddedSlot->SetPadding(FMargin(0.0f, 0.0f, RightPad, 0.0f));
	};

	// Quantity stepper.
	BeginSection(TEXT("Quantity Selector"), 200.0f);
	UHorizontalBox* StepperRow = AddRow();
	AddCell(StepperRow, MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::FromString(TEXT("-"))), 0.0f);
	USizeBox* Count = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Count->SetWidthOverride(40.0f);
	UDsText* CountText = MakeText(EDsTextRole::Body1, FText::FromString(TEXT("2")));
	CountText->SetJustification(ETextJustify::Center);
	Count->AddChild(CountText);
	AddCell(StepperRow, Count, 0.0f);
	AddCell(StepperRow, MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::FromString(TEXT("+"))), 0.0f);

	// Pagination.
	BeginSection(TEXT("Pagination"), 320.0f);
	UHorizontalBox* PageRow = AddRow();
	AddCell(PageRow, MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::GetEmpty(), TEXT("chevron_left")));
	AddCell(PageRow, MakeButton(EDsButtonVariant::Primary, EDsControlSize::Small, FText::FromString(TEXT("1"))));
	AddCell(PageRow, MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::FromString(TEXT("2"))));
	AddCell(PageRow, MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::FromString(TEXT("3"))));
	AddCell(PageRow, MakeButton(EDsButtonVariant::Ghost, EDsControlSize::Small, FText::GetEmpty(), TEXT("chevron_right")));
}

void UDsGalleryWidget::BuildAvatarsSection()
{
	auto AddCell = [](UHorizontalBox* Row, UWidget* Widget, float RightPad = 16.0f)
	{
		UHorizontalBoxSlot* AddedSlot = Row->AddChildToHorizontalBox(Widget);
		AddedSlot->SetVerticalAlignment(VAlign_Center);
		AddedSlot->SetPadding(FMargin(0.0f, 0.0f, RightPad, 0.0f));
	};

	// Notification bell with an unread dot.
	BeginSection(TEXT("Notification Badge"), 200.0f);
	UHorizontalBox* BellRow = AddRow();
	UOverlay* Bell = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UDsIcon* BellIcon = WidgetTree->ConstructWidget<UDsIcon>(UDsIcon::StaticClass());
	BellIcon->Icon = TEXT("bell");
	BellIcon->Size = EDsIconSize::LG;
	BellIcon->Tone = EDsIconTone::Primary;
	Bell->AddChildToOverlay(BellIcon);
	if (UOverlaySlot* DotSlot = Bell->AddChildToOverlay(MakeChromeBox(8.0f, 8.0f, 4.0f,
		[](const UDsTheme& T) { return T.Danger.Base; })))
	{
		DotSlot->SetHorizontalAlignment(HAlign_Right);
		DotSlot->SetVerticalAlignment(VAlign_Top);
	}
	AddCell(BellRow, Bell);

	// Initial avatars, one with a status dot.
	BeginSection(TEXT("Avatars"), 200.0f);
	UHorizontalBox* Row = AddRow();
	auto MakeAvatar = [this](const FText& Initials, bool bStatusDot)
	{
		UOverlay* Avatar = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Avatar->AddChildToOverlay(MakeChromeBox(40.0f, 40.0f, 20.0f,
			[](const UDsTheme& T) { return T.SurfaceHover; }));
		if (UOverlaySlot* TextSlot = Avatar->AddChildToOverlay(
			MakeText(EDsTextRole::Caption, Initials, EDsTextTone::Primary)))
		{
			TextSlot->SetHorizontalAlignment(HAlign_Center);
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (bStatusDot)
		{
			if (UOverlaySlot* DotSlot = Avatar->AddChildToOverlay(MakeChromeBox(10.0f, 10.0f, 5.0f,
				[](const UDsTheme& T) { return T.Primary.Base; })))
			{
				DotSlot->SetHorizontalAlignment(HAlign_Right);
				DotSlot->SetVerticalAlignment(VAlign_Bottom);
			}
		}
		return Avatar;
	};

	AddCell(Row, MakeAvatar(LOCTEXT("AvatarSA", "SA"), true), 8.0f);
	AddCell(Row, MakeAvatar(LOCTEXT("AvatarKD", "KD"), false), 8.0f);
	AddCell(Row, MakeAvatar(LOCTEXT("AvatarMX", "MX"), false), 0.0f);
}

void UDsGalleryWidget::BuildScrollbarsSection()
{
	BeginSection(TEXT("Scrollbars"), 320.0f);

	auto AddDemo = [this](const FText& Caption, bool bAutoHide)
	{
		CurrentSection->AddChildToVerticalBox(
			MakeText(EDsTextRole::Body2, Caption, EDsTextTone::Secondary))
			->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 4.0f));

		UDsScrollBox* Scroll = WidgetTree->ConstructWidget<UDsScrollBox>(UDsScrollBox::StaticClass());
		Scroll->bAutoHideScrollbar = bAutoHide;

		UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		for (int32 Index = 1; Index <= 8; ++Index)
		{
			List->AddChildToVerticalBox(MakeText(EDsTextRole::Body2,
				FText::Format(LOCTEXT("ScrollDemoRow", "List row {0}"), FText::AsNumber(Index))))
				->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		}
		Scroll->SetContent(List);

		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetHeightOverride(110.0f);
		Box->AddChild(Scroll);
		CurrentSection->AddChildToVerticalBox(Box);
	};

	AddDemo(LOCTEXT("ScrollAlways", "Always visible"), false);
	AddDemo(LOCTEXT("ScrollAutoHide", "Auto-hiding - scroll or hover to reveal"), true);
}

void UDsGalleryWidget::BuildLoadingSection()
{
	BeginSection(TEXT("Loading"), 660.0f);

	UWrapBox* Row = AddWrapRow();

	// Skeleton card: static placeholder shapes in the elevation tint.
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(260.0f);
		UDsCard* Card = WidgetTree->ConstructWidget<UDsCard>(UDsCard::StaticClass());
		Box->AddChild(Card);
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(Content);

		UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Head->AddChildToHorizontalBox(MakeChromeBox(40.0f, 40.0f, 20.0f,
			[](const UDsTheme& T) { return T.SurfaceElevated; }));
		UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Lines->AddChildToVerticalBox(MakeChromeBox(140.0f, 12.0f, 6.0f,
			[](const UDsTheme& T) { return T.SurfaceElevated; }));
		Lines->AddChildToVerticalBox(MakeChromeBox(90.0f, 12.0f, 6.0f,
			[](const UDsTheme& T) { return T.SurfaceElevated; }))->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		UHorizontalBoxSlot* LinesSlot = Head->AddChildToHorizontalBox(Lines);
		LinesSlot->SetVerticalAlignment(VAlign_Center);
		LinesSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
		Content->AddChildToVerticalBox(Head);

		Content->AddChildToVerticalBox(MakeChromeBox(228.0f, 12.0f, 6.0f,
			[](const UDsTheme& T) { return T.SurfaceElevated; }))->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

		if (UWrapBoxSlot* AddedSlot = Row->AddChildToWrapBox(Box))
		{
			AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 24.0f, 8.0f));
		}
	}

	// Spinners.
	UHorizontalBox* Spinners = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const EDsControlSize Sizes[] = { EDsControlSize::Small, EDsControlSize::Medium, EDsControlSize::Large };
	for (EDsControlSize S : Sizes)
	{
		UDsSpinner* Spinner = WidgetTree->ConstructWidget<UDsSpinner>(UDsSpinner::StaticClass());
		Spinner->Size = S;
		UHorizontalBoxSlot* AddedSlot = Spinners->AddChildToHorizontalBox(Spinner);
		AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 24.0f, 0.0f));
		AddedSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UWrapBoxSlot* SpinnersSlot = Row->AddChildToWrapBox(Spinners))
	{
		SpinnersSlot->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));
	}
}

// ---------------------------------------------------------------------------
// Theme plumbing
// ---------------------------------------------------------------------------

void UDsGalleryWidget::RefreshChrome()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	if (RootBorder)
	{
		RootBorder->SetBrushColor(Theme.Background);
	}

	for (const auto& Binding : ColorBindings)
	{
		if (UImage* Image = Binding.Key.Get())
		{
			Image->SetColorAndOpacity(Binding.Value(Theme));
		}
	}

	for (const TWeakObjectPtr<UTextBlock>& Title : SectionTitles)
	{
		if (UTextBlock* Label = Title.Get())
		{
			Label->SetColorAndOpacity(FSlateColor(Theme.TextSecondary));
		}
	}

	for (const auto& Binding : HexBindings)
	{
		if (UDsText* Label = Binding.Key.Get())
		{
			const FColor Color = Binding.Value(Theme).ToFColor(/*bSRGB*/ true);
			Label->SetText(FText::FromString(
				FString::Printf(TEXT("#%02X%02X%02X"), Color.R, Color.G, Color.B)));
		}
	}
}

void UDsGalleryWidget::SetActiveThemeOnSubsystem(UDsTheme* Theme, TOptional<EDsThemePreset> Preset)
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UDsThemeSubsystem* Subsystem = GameInstance->GetSubsystem<UDsThemeSubsystem>())
		{
			if (Preset.IsSet())
			{
				Subsystem->SetActiveThemePreset(Preset.GetValue());
			}
			else
			{
				Subsystem->SetActiveTheme(Theme);
			}
		}
	}
}

void UDsGalleryWidget::ApplyPresetChip(EDsThemePreset Preset)
{
	SetActiveThemeOnSubsystem(nullptr, Preset);
}

void UDsGalleryWidget::ApplyPaletteChip(int32 PaletteIndex)
{
	const TArrayView<const FDsGalleryPalette> Palettes = DsGalleryPalettes::Get();
	if (!Palettes.IsValidIndex(PaletteIndex) || !PaletteThemeCache.IsValidIndex(PaletteIndex))
	{
		return;
	}

	TObjectPtr<UDsTheme>& Cached = PaletteThemeCache[PaletteIndex];
	if (!Cached)
	{
		Cached = NewObject<UDsTheme>(this, NAME_None, RF_Transient);
		DsGalleryPalettes::ApplyToTheme(Palettes[PaletteIndex], *Cached);
	}
	SetActiveThemeOnSubsystem(Cached, TOptional<EDsThemePreset>());
}

void UDsGalleryWidget::HandleThemeToggle(bool bIsChecked)
{
	ApplyPresetChip(bIsChecked ? EDsThemePreset::Light : EDsThemePreset::Dark);
}

void UDsGalleryWidget::HandleCloseClicked()
{
	if (OnCloseRequested.IsBound())
	{
		OnCloseRequested.Execute();
	}
	else
	{
		RemoveFromParent();
	}
}

void UDsGalleryWidget::HandleDemoTabChanged(int32 TabIndex)
{
	if (DemoTabPanels)
	{
		DemoTabPanels->SetActiveWidgetIndex(TabIndex);
	}
}

void UDsGalleryWidget::HandleSideTabChanged(int32 TabIndex)
{
	if (DemoSideTabPanels)
	{
		DemoSideTabPanels->SetActiveWidgetIndex(TabIndex);
	}
}

void UDsGalleryWidget::HandleTextAreaChanged(const FText& Text)
{
	if (TextAreaCounter)
	{
		TextAreaCounter->SetText(FText::FromString(
			FString::Printf(TEXT("%d / 120"), Text.ToString().Len())));
	}
}

void UDsGalleryWidget::HandleChipDropped(UDsDropZone* Zone, FName ItemId, UDsDragChip* Chip)
{
	// Mirror the showcase behavior: a drop into the other zone moves the chip.
	UVerticalBox* TargetList =
		Zone == BackpackZone ? ToRawPtr(BackpackList) :
		Zone == ChestZone ? ToRawPtr(ChestList) : nullptr;
	if (!Chip || !TargetList || Chip->GetParent() == TargetList)
	{
		return;
	}

	Chip->RemoveFromParent();
	if (UVerticalBoxSlot* AddedSlot = TargetList->AddChildToVerticalBox(Chip))
	{
		AddedSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		AddedSlot->SetHorizontalAlignment(HAlign_Left);
	}
}

#if WITH_EDITOR
const FText UDsGalleryWidget::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
