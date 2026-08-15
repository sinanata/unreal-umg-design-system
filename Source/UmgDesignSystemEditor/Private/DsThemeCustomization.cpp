// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsThemeCustomization.h"

#include "DesktopPlatformModule.h"
#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "DsTheme.h"
#include "DsTokenIO.h"
#include "Framework/Application/SlateApplication.h"
#include "IDesktopPlatform.h"
#include "IPropertyUtilities.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystemEditor"

namespace
{
	/** WCAG 2.1 thresholds. Body text needs 4.5; large text and UI edges need 3.0. */
	constexpr float ContrastAA = 4.5f;
	constexpr float ContrastAALarge = 3.0f;
	constexpr float ContrastAAA = 7.0f;

	/** A colored chip, so the report shows the pair as well as scoring it. */
	TSharedRef<SWidget> MakeSwatch(FLinearColor Color)
	{
		return SNew(SBox)
			.WidthOverride(18.0f)
			.HeightOverride(18.0f)
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("WhiteBrush"))
				.ColorAndOpacity(Color)
			];
	}
}

TSharedRef<IDetailCustomization> FDsThemeCustomization::MakeInstance()
{
	return MakeShared<FDsThemeCustomization>();
}

FDsThemeCustomization::~FDsThemeCustomization()
{
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
	}
}

void FDsThemeCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	PropertyUtilities = DetailBuilder.GetPropertyUtilities();

	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);
	if (Objects.Num() != 1)
	{
		// Multi-select editing of themes is legitimate, but a contrast report
		// for several palettes at once would be meaningless.
		return;
	}

	UDsTheme* Theme = Cast<UDsTheme>(Objects[0].Get());
	if (!Theme)
	{
		return;
	}

	// The report has to move when the colours do, or it is worse than nothing:
	// a stale "AA pass" next to a palette that no longer passes.
	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddLambda([this]()
			{
				if (TSharedPtr<IPropertyUtilities> Utilities = PropertyUtilities.Pin())
				{
					Utilities->RequestRefresh();
				}
			});
	}

	BuildInheritanceSummary(DetailBuilder, *Theme);
	BuildContrastReport(DetailBuilder, *Theme);
	BuildTokenPipeline(DetailBuilder, *Theme);
}

void FDsThemeCustomization::BuildInheritanceSummary(IDetailLayoutBuilder& DetailBuilder,
	UDsTheme& Theme)
{
	IDetailCategoryBuilder& Category = DetailBuilder.EditCategory(
		TEXT("Inheritance"), LOCTEXT("InheritanceCategory", "Inheritance"),
		ECategoryPriority::Important);

	const FText Summary = Theme.Parent
		? FText::Format(
			LOCTEXT("InheritsFrom", "Inherits from {0}. This theme authors {1} of its own tokens; the rest follow the parent."),
			FText::FromString(GetNameSafe(Theme.Parent)),
			FText::AsNumber(Theme.OverriddenTokens.Num()))
		: LOCTEXT("NoParent",
			"No parent. Every token is authored here. Set a Parent to inherit a palette and override only what differs.");

	Category.AddCustomRow(LOCTEXT("InheritanceRow", "Inheritance"))
		.WholeRowContent()
		[
			SNew(STextBlock)
			.Text(Summary)
			.AutoWrapText(true)
		];
}

void FDsThemeCustomization::AddContrastRow(IDetailCategoryBuilder& Category, const FText& Label,
	FLinearColor Foreground, FLinearColor Background, float RequiredRatio)
{
	const float Ratio = UDsTheme::ContrastRatio(Foreground, Background);
	const bool bPasses = Ratio >= RequiredRatio;
	const bool bAAA = Ratio >= ContrastAAA;

	const FText Verdict = bAAA
		? LOCTEXT("ContrastAAA", "AAA")
		: bPasses
			? LOCTEXT("ContrastAA", "AA")
			: LOCTEXT("ContrastFail", "FAIL");

	// Semantic colour, not the accent: this is a pass/fail readout.
	const FLinearColor VerdictColor = bPasses
		? FLinearColor(0.13f, 0.77f, 0.37f)
		: FLinearColor(0.94f, 0.27f, 0.27f);

	FNumberFormattingOptions RatioFormat;
	RatioFormat.MaximumFractionalDigits = 2;
	RatioFormat.MinimumFractionalDigits = 2;

	Category.AddCustomRow(Label)
		.NameContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
			[
				MakeSwatch(Background)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				MakeSwatch(Foreground)
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Label).Font(IDetailLayoutBuilder::GetDetailFont())
			]
		]
		.ValueContent()
		.MinDesiredWidth(160.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				SNew(STextBlock)
				.Text(FText::AsNumber(Ratio, &RatioFormat))
				.Font(IDetailLayoutBuilder::GetDetailFont())
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Verdict)
				.ColorAndOpacity(FSlateColor(VerdictColor))
				.Font(IDetailLayoutBuilder::GetDetailFontBold())
			]
		];
}

void FDsThemeCustomization::BuildContrastReport(IDetailLayoutBuilder& DetailBuilder, UDsTheme& Theme)
{
	IDetailCategoryBuilder& Category = DetailBuilder.EditCategory(
		TEXT("ContrastReport"), LOCTEXT("ContrastCategory", "Contrast Report"),
		ECategoryPriority::Important);

	Category.AddCustomRow(LOCTEXT("ContrastHelp", "About"))
		.WholeRowContent()
		[
			SNew(STextBlock)
			.AutoWrapText(true)
			.Text(LOCTEXT("ContrastHelpText",
				"WCAG 2.1 ratios for the pairs this palette actually renders. Body text needs 4.5, "
				"large text and UI edges 3.0. A failing row is a screen someone will not be able to read."))
		];

	// Body text on each surface tier - the pairs that carry most of the words.
	AddContrastRow(Category, LOCTEXT("TextOnBackground", "Text primary on background"),
		Theme.TextPrimary, Theme.Background, ContrastAA);
	AddContrastRow(Category, LOCTEXT("TextOnSurface", "Text primary on surface"),
		Theme.TextPrimary, Theme.Surface, ContrastAA);
	AddContrastRow(Category, LOCTEXT("TextOnElevated", "Text primary on elevated"),
		Theme.TextPrimary, Theme.SurfaceElevated, ContrastAA);
	AddContrastRow(Category, LOCTEXT("SecondaryOnSurface", "Text secondary on surface"),
		Theme.TextSecondary, Theme.Surface, ContrastAA);
	AddContrastRow(Category, LOCTEXT("SecondaryOnElevated", "Text secondary on elevated"),
		Theme.TextSecondary, Theme.SurfaceElevated, ContrastAA);

	// Button ink on each filled variant. Read the pair off the registry rather
	// than off the ink and accent tokens: the registry is what a button paints,
	// so this stays true for an authored variant and for the readability
	// fallback that rescues a hostile palette.
	auto AddVariantRow = [this, &Category, &Theme](const FText& Label, const TCHAR* VariantName)
	{
		const FDsButtonVariantTokens& V = Theme.GetButtonVariant(VariantName);
		AddContrastRow(Category, Label, V.Ink, V.Fill, ContrastAA);
	};

	AddVariantRow(LOCTEXT("InkOnPrimary", "Button ink on primary"), TEXT("primary"));
	AddVariantRow(LOCTEXT("InkOnSecondary", "Button ink on secondary"), TEXT("secondary"));
	AddVariantRow(LOCTEXT("InkOnTertiary", "Button ink on tertiary"), TEXT("tertiary"));
	AddVariantRow(LOCTEXT("InkOnDanger", "Button ink on danger"), TEXT("danger"));

	// Non-text pairs: the 3.0 bar for edges and indicators.
	AddContrastRow(Category, LOCTEXT("BorderOnSurface", "Border on surface (UI edge)"),
		Theme.BorderColor, Theme.Surface, ContrastAALarge);
	AddContrastRow(Category, LOCTEXT("FocusOnSurface", "Focus ring on surface"),
		Theme.FocusRing, Theme.Surface, ContrastAALarge);
	AddContrastRow(Category, LOCTEXT("FocusOnPrimary", "Focus ring on primary fill"),
		Theme.FocusRing, Theme.Primary.Base, ContrastAALarge);
}

void FDsThemeCustomization::BuildTokenPipeline(IDetailLayoutBuilder& DetailBuilder, UDsTheme& Theme)
{
	IDetailCategoryBuilder& Category = DetailBuilder.EditCategory(
		TEXT("DesignTokens"), LOCTEXT("TokensCategory", "Design Tokens"),
		ECategoryPriority::Uncommon);

	UDsTheme* ThemePtr = &Theme;

	Category.AddCustomRow(LOCTEXT("TokensHelp", "About"))
		.WholeRowContent()
		[
			SNew(STextBlock)
			.AutoWrapText(true)
			.Text(LOCTEXT("TokensHelpText",
				"Round-trip this palette through the W3C design-token format, so a design tool and the "
				"game share one source of truth. Import is additive: tokens the file omits are left alone."))
		];

	Category.AddCustomRow(LOCTEXT("TokensButtons", "Design token actions"))
		.WholeRowContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 4, 8, 4)
			[
				SNew(SButton)
				.Text(LOCTEXT("ExportJson", "Export tokens (JSON)"))
				.ToolTipText(LOCTEXT("ExportJsonTip", "Write this theme as a W3C DTCG token document."))
				.OnClicked(FOnClicked::CreateSP(this, &FDsThemeCustomization::ExportTokens, ThemePtr, false))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 4, 8, 4)
			[
				SNew(SButton)
				.Text(LOCTEXT("ExportCss", "Export CSS variables"))
				.ToolTipText(LOCTEXT("ExportCssTip",
					"Write this theme as CSS custom properties, for a companion web build."))
				.OnClicked(FOnClicked::CreateSP(this, &FDsThemeCustomization::ExportTokens, ThemePtr, true))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 4, 0, 4)
			[
				SNew(SButton)
				.Text(LOCTEXT("ImportTokens", "Import tokens"))
				.ToolTipText(LOCTEXT("ImportTokensTip",
					"Apply a W3C DTCG token document onto this theme."))
				.OnClicked(FOnClicked::CreateSP(this, &FDsThemeCustomization::ImportTokens, ThemePtr))
			]
		];
}

FReply FDsThemeCustomization::ExportTokens(UDsTheme* Theme, bool bCss)
{
	IDesktopPlatform* Desktop = FDesktopPlatformModule::Get();
	if (!Desktop || !Theme)
	{
		return FReply::Handled();
	}

	const FString Extension = bCss ? TEXT("css") : TEXT("json");
	const FString Filter = bCss
		? TEXT("CSS custom properties (*.css)|*.css")
		: TEXT("Design token document (*.json)|*.json");

	TArray<FString> Files;
	const bool bPicked = Desktop->SaveFileDialog(
		FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
		TEXT("Export design tokens"),
		FPaths::ProjectDir(),
		FString::Printf(TEXT("%s.%s"), *Theme->GetName(), *Extension),
		Filter,
		EFileDialogFlags::None,
		Files);

	if (bPicked && Files.Num() > 0)
	{
		FDsTokenIO::ExportToFile(*Theme, Files[0]);
	}
	return FReply::Handled();
}

FReply FDsThemeCustomization::ImportTokens(UDsTheme* Theme)
{
	IDesktopPlatform* Desktop = FDesktopPlatformModule::Get();
	if (!Desktop || !Theme)
	{
		return FReply::Handled();
	}

	TArray<FString> Files;
	const bool bPicked = Desktop->OpenFileDialog(
		FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
		TEXT("Import design tokens"),
		FPaths::ProjectDir(),
		FString(),
		TEXT("Design token document (*.json)|*.json"),
		EFileDialogFlags::None,
		Files);

	if (bPicked && Files.Num() > 0)
	{
		// A transaction so a bad import is one Ctrl+Z away - a token file can
		// rewrite sixty properties at once.
		const FScopedTransaction Transaction(LOCTEXT("ImportTokensTransaction", "Import design tokens"));
		Theme->Modify();

		TArray<FString> Problems;
		FDsTokenIO::ImportFromFile(*Theme, Files[0], Problems);

		if (TSharedPtr<IPropertyUtilities> Utilities = PropertyUtilities.Pin())
		{
			Utilities->RequestRefresh();
		}
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
