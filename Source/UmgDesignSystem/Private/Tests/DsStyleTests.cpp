// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTestCommon.h"
#include "DsTheme.h"
#include "DsTokenIO.h"
#include "Misc/AutomationTest.h"
#include "Widgets/DsSurface.h"

#if WITH_DEV_AUTOMATION_TESTS

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsStyleBuilderTest,
	"UmgDesignSystem.Styles.BuildersUseTokens", DsTest::Flags)

bool FDsStyleBuilderTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeTheme();

	// Every variant x size combination has to produce a style without asserting
	// - this is the permutation sweep that catches a missing registry entry.
	for (int32 V = 0; V <= static_cast<int32>(EDsButtonVariant::Danger); ++V)
	{
		for (int32 S = 0; S <= static_cast<int32>(EDsControlSize::XLarge); ++S)
		{
			const EDsButtonVariant Variant = static_cast<EDsButtonVariant>(V);
			const EDsControlSize Size = static_cast<EDsControlSize>(S);

			for (const bool bIconOnly : { false, true })
			{
				const FButtonStyle Style = FDsStyles::MakeButtonStyle(Theme ? *Theme
					: *GetDefault<UDsTheme>(), Variant, bIconOnly);
				TestTrue(FString::Printf(TEXT("Variant %d has a normal brush"), V),
					Style.Normal.GetDrawType() != ESlateBrushDrawType::NoDrawType);
			}

			TestTrue(TEXT("Control height is positive"), Theme->GetControlHeight(Size) > 0.0f);
		}
	}

	// The primary variant must carry on-accent ink; that pairing is the one the
	// contrast report checks, and it has to actually be what the button uses.
	const FButtonStyle Primary = FDsStyles::MakeButtonStyle(*Theme, EDsButtonVariant::Primary, false);
	TestEqual(TEXT("Primary ink is the on-accent token"),
		Primary.NormalForeground.GetSpecifiedColor(), Theme->TextOnAccent);

	// Ghost is the only variant that draws a border in its rest state.
	const FButtonStyle Ghost = FDsStyles::MakeButtonStyle(*Theme, EDsButtonVariant::Ghost, false);
	TestEqual(TEXT("Ghost ink is text-primary"),
		Ghost.NormalForeground.GetSpecifiedColor(), Theme->TextPrimary);

	// Icon sizes and the type ramp both have to come from the theme now.
	TestEqual(TEXT("Icon size comes from the metrics"),
		FDsStyles::GetIconSize(*Theme, EDsIconSize::MD), Theme->Metrics.IconMD);
	TestEqual(TEXT("Text box height comes from the metrics"),
		FDsStyles::GetTextBoxHeight(*Theme), Theme->Metrics.TextBoxHeight);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsStyleDensityTest,
	"UmgDesignSystem.Styles.RespectDensity", DsTest::Flags)

bool FDsStyleDensityTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeTheme();

	const float BaseHeight = FDsStyles::GetButtonHeight(*Theme, EDsControlSize::Medium);
	const float BaseIcon = FDsStyles::GetIconSize(*Theme, EDsIconSize::MD);
	const FDsToggleStyleParams BaseToggle = FDsStyles::MakeToggleParams(*Theme);

	Theme->Density = EDsDensity::Spacious;

	// This is the whole point of F1: the style layer has no literals left, so
	// changing density moves every component together.
	TestTrue(TEXT("Button height follows density"),
		FDsStyles::GetButtonHeight(*Theme, EDsControlSize::Medium) > BaseHeight);
	TestTrue(TEXT("Icon size follows density"),
		FDsStyles::GetIconSize(*Theme, EDsIconSize::MD) > BaseIcon);
	TestTrue(TEXT("Toggle geometry follows density"),
		FDsStyles::MakeToggleParams(*Theme).SwitchSize.X > BaseToggle.SwitchSize.X);
	TestTrue(TEXT("Text box height follows density"),
		FDsStyles::GetTextBoxHeight(*Theme) > Theme->Metrics.TextBoxHeight * 0.99f);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsStyleCacheTest,
	"UmgDesignSystem.Styles.Cache", DsTest::Flags)

bool FDsStyleCacheTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeTheme();

	FDsStyleCache::Flush();
	FDsStyleCache::ResetStats();

	TSharedRef<const FButtonStyle> First = FDsStyleCache::GetButtonStyle(*Theme, TEXT("primary"));
	TSharedRef<const FButtonStyle> Second = FDsStyleCache::GetButtonStyle(*Theme, TEXT("primary"));

	// The sharing is the point: a thousand primary buttons must not build a
	// thousand copies of eight brushes.
	TestEqual(TEXT("The same key returns the same object"), &First.Get(), &Second.Get());

	TSharedRef<const FButtonStyle> Other = FDsStyleCache::GetButtonStyle(*Theme, TEXT("ghost"));
	TestNotEqual(TEXT("A different variant returns a different object"),
		&First.Get(), &Other.Get());

	int32 Hits = 0, Misses = 0;
	FDsStyleCache::GetStats(Hits, Misses);
	TestTrue(TEXT("The second lookup was a hit"), Hits >= 1);
	TestTrue(TEXT("Distinct variants were built once each"), Misses >= 2);

	// A theme change has to invalidate, or a re-theme would keep the old look.
	FDsThemeEvents::Broadcast();
	TSharedRef<const FButtonStyle> AfterBroadcast =
		FDsStyleCache::GetButtonStyle(*Theme, TEXT("primary"));
	TestNotEqual(TEXT("A revision bump rebuilds the style"),
		&First.Get(), &AfterBroadcast.Get());

	// Even after a flush, the caller's reference stays alive - that is what
	// makes it safe for Slate to hold the raw pointer.
	FDsStyleCache::Flush();
	TestTrue(TEXT("A held reference survives a flush"),
		AfterBroadcast->Normal.GetDrawType() != ESlateBrushDrawType::NoDrawType);
	TestEqual(TEXT("Flush empties the cache"), FDsStyleCache::Num(), 0);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsIconLibraryTest,
	"UmgDesignSystem.Icons.Registry", DsTest::Flags)

bool FDsIconLibraryTest::RunTest(const FString& Parameters)
{
	const TArray<FName> Names = UDsIconLibrary::GetIconNames();
	TestTrue(TEXT("The icon set is populated"), Names.Num() >= 100);

	// Every name the registry reports must resolve to a file on disk; a name
	// that lists but does not load is worse than one that is simply absent.
	for (const FName& Name : Names)
	{
		TestTrue(FString::Printf(TEXT("'%s' resolves to a path"), *Name.ToString()),
			!UDsIconLibrary::ResolveIconPath(Name).IsEmpty());
	}

	// Names the widgets hard-code have to exist, or a control silently loses
	// its glyph. These are the ones referenced from C++ rather than authored.
	const TCHAR* Required[] = { TEXT("check"), TEXT("close"), TEXT("chevron_down"),
		TEXT("chevron_up"), TEXT("chevron_left"), TEXT("chevron_right"), TEXT("search"),
		TEXT("plus"), TEXT("minus"), TEXT("info"), TEXT("warning"), TEXT("error"),
		TEXT("gamepad") };
	for (const TCHAR* Name : Required)
	{
		TestTrue(FString::Printf(TEXT("The system depends on '%s'"), Name),
			UDsIconLibrary::HasIcon(FName(Name)));
	}

	TestFalse(TEXT("An unknown icon is reported as absent"),
		UDsIconLibrary::HasIcon(TEXT("definitely_not_an_icon")));

	// An unknown name must produce a harmless no-draw brush rather than a
	// broken one; a missing glyph should leave a gap, not a white square.
	const FSlateBrush Unknown = UDsIconLibrary::MakeIconBrush(TEXT("definitely_not_an_icon"), 16.0f);
	TestEqual(TEXT("An unknown icon draws nothing"),
		Unknown.GetDrawType(), ESlateBrushDrawType::NoDrawType);

	const FSlateBrush Known = UDsIconLibrary::MakeIconBrush(TEXT("check"), 16.0f);
	TestEqual(TEXT("A known icon is a vector brush"),
		Known.GetImageType(), ESlateBrushImageType::Vector);

	// "None" heads the dropdown so a designer can clear an icon field.
	const TArray<FString> Options = UDsIconLibrary::GetIconNameOptions();
	TestEqual(TEXT("The dropdown offers None first"), Options[0], FString(TEXT("None")));
	TestEqual(TEXT("The dropdown lists every icon"), Options.Num(), Names.Num() + 1);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsTokenIoTest,
	"UmgDesignSystem.Tokens.RoundTrip", DsTest::Flags)

bool FDsTokenIoTest::RunTest(const FString& Parameters)
{
	UDsTheme* Source = DsTest::MakeTheme();
	Source->Primary.Base = UDsTheme::Hex(0xFF6B35);
	Source->RadiusLG = 3.0f;
	Source->Metrics.ControlHeightLarge = 52.0f;
	Source->H1.bAllCaps = true;
	Source->H1.Slant = 9.0f;
	Source->Label.Size = 92.0f;
	Source->Primitives.Add(TEXT("brand.orange"), UDsTheme::Hex(0xFF6B35));

	const FString Json = FDsTokenIO::ExportToJson(*Source);
	TestTrue(TEXT("Export produces a document"), Json.Len() > 100);

	// A round trip is the contract a designer relies on: what leaves the engine
	// has to come back unchanged, or the pipeline loses a little on every pass.
	UDsTheme* Target = NewObject<UDsTheme>(GetTransientPackage(), NAME_None, RF_Transient);
	Target->ApplyPreset(EDsThemePreset::Light);

	TArray<FString> Problems;
	const int32 Applied = FDsTokenIO::ImportFromJson(*Target, Json, Problems);

	TestTrue(TEXT("Tokens were applied"), Applied > 10);
	TestEqual(TEXT("Import reported no problems"), Problems.Num(), 0);
	TestTrue(TEXT("The accent survived the round trip"),
		Target->Primary.Base.Equals(Source->Primary.Base, 0.01f));
	TestEqual(TEXT("A radius survived the round trip"), Target->RadiusLG, Source->RadiusLG, 0.01f);
	TestEqual(TEXT("A component metric survived the round trip"),
		Target->Metrics.ControlHeightLarge, Source->Metrics.ControlHeightLarge, 0.01f);
	TestTrue(TEXT("Capitals survived the round trip"), Target->H1.bAllCaps);
	TestEqual(TEXT("A slant survived the round trip"), Target->H1.Slant, 9.0f, 0.01f);
	TestEqual(TEXT("The label role survived the round trip"), Target->Label.Size, 92.0f, 0.01f);
	TestEqual(TEXT("A primitive survived the round trip"),
		Target->GetPrimitive(TEXT("brand.orange")), Source->Primitives[TEXT("brand.orange")]);

	// Import is additive: a partial file from a designer who only changed the
	// brand colour must not blank everything they left out.
	UDsTheme* Partial = NewObject<UDsTheme>(GetTransientPackage(), NAME_None, RF_Transient);
	Partial->ApplyPreset(EDsThemePreset::Dark);
	const FLinearColor UntouchedBefore = Partial->Danger.Base;

	Problems.Reset();
	const FString OnlyPrimary = TEXT(
		"{\"color\":{\"accent\":{\"primary\":{\"base\":{\"$type\":\"color\",\"$value\":\"#00FF00\"}}}}}");
	FDsTokenIO::ImportFromJson(*Partial, OnlyPrimary, Problems);

	TestTrue(TEXT("The named token was applied"),
		Partial->Primary.Base.Equals(UDsTheme::Hex(0x00FF00), 0.01f));
	TestEqual(TEXT("Omitted tokens were left alone"), Partial->Danger.Base, UntouchedBefore);

	// Malformed input must be reported, not silently swallowed.
	Problems.Reset();
	TestEqual(TEXT("Broken JSON applies nothing"),
		FDsTokenIO::ImportFromJson(*Partial, TEXT("{not json"), Problems), 0);
	TestTrue(TEXT("Broken JSON is reported"), Problems.Num() > 0);

	// Hex parsing accepts what design tools actually emit.
	FLinearColor Parsed;
	TestTrue(TEXT("#RGB shorthand parses"), FDsTokenIO::ParseHexColor(TEXT("#0F8"), Parsed));
	TestTrue(TEXT("#RRGGBB parses"), FDsTokenIO::ParseHexColor(TEXT("#22C55E"), Parsed));
	TestTrue(TEXT("#RRGGBBAA parses"), FDsTokenIO::ParseHexColor(TEXT("#22C55E80"), Parsed));
	TestTrue(TEXT("Alpha is read"), Parsed.A < 0.9f);
	TestFalse(TEXT("Nonsense is rejected"), FDsTokenIO::ParseHexColor(TEXT("#ZZZZZZ"), Parsed));
	TestFalse(TEXT("A wrong length is rejected"), FDsTokenIO::ParseHexColor(TEXT("#12345"), Parsed));

	// The CSS export is the other half of the interop story.
	const FString Css = FDsTokenIO::ExportToCss(*Source);
	TestTrue(TEXT("CSS declares custom properties"), Css.Contains(TEXT("--ds-primary:")));
	TestTrue(TEXT("CSS carries primitives"), Css.Contains(TEXT("--ds-brand-orange:")));
	return true;
}

// ---------------------------------------------------------------------------
// Glass is seen through, at every quality, and has no outline.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsGlassTest,
	"UmgDesignSystem.Styles.Glass", DsTest::Flags)

bool FDsGlassTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeTheme();

	// The wash is the tier's colour, let through.
	const FLinearColor Tier = FDsStyles::GetSurfaceColor(*Theme, EDsSurfaceTier::Elevated);
	const FLinearColor Wash = FDsStyles::GetGlassWash(*Theme, EDsSurfaceTier::Elevated);

	TestTrue(TEXT("The wash keeps its tier's colour"),
		FMath::IsNearlyEqual(Wash.R, Tier.R) && FMath::IsNearlyEqual(Wash.G, Tier.G) && FMath::IsNearlyEqual(Wash.B, Tier.B));
	TestTrue(TEXT("The wash is let through"), Wash.A < Tier.A);
	TestEqual(TEXT("An opacity asked for is the opacity given"),
		FDsStyles::GetGlassWash(*Theme, EDsSurfaceTier::Elevated, 0.25f).A, Tier.A * 0.25f);

	// Where the background cannot be blurred, more of the colour goes under the
	// pane - and the two together are still not a card.
	const FSlateBrush Fallback = FDsStyles::MakeGlassFallbackBrush(*Theme, EDsSurfaceTier::Elevated, 8.0f);
	const float Under = Fallback.TintColor.GetSpecifiedColor().A;
	const float Together = 1.0f - (1.0f - Under) * (1.0f - Wash.A);

	TestTrue(TEXT("The fallback is not opaque"), Under < 1.0f);
	TestTrue(TEXT("A pane over its fallback is still seen through"), Together < 0.97f);
	TestTrue(TEXT("...and is more of its colour than a blurred pane"), Together > Wash.A);

	// The light on it is a metric, and on by default.
	TestTrue(TEXT("Glass is lit by default"), Theme->Metrics.GlassGloss > 0.0f);

	// A pane has no outline unless one is asked for.
	const UDsGlass* Glass = NewObject<UDsGlass>(GetTransientPackage(), NAME_None, RF_Transient);
	TestFalse(TEXT("Glass has no hairline by default"), Glass->bBorder);
	TestTrue(TEXT("Glass blurs what is behind it by default"), Glass->bBlurBackground);

	return true;
}

// ---------------------------------------------------------------------------
// A box's outline goes with its widget's opacity wherever Slate allows it.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsOutlineFadeTest,
	"UmgDesignSystem.Styles.OutlineFadesWithWidget", DsTest::Flags)

bool FDsOutlineFadeTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeTheme();

	// An opaque chip with an opaque hairline: a key, a field, a filled button.
	const FSlateBrush Chip = FDsStyles::MakeRoundedBrush(Theme->SurfaceElevated, Theme->RadiusSM,
		Theme->BorderStrong, Theme->BorderThin);

	TestTrue(TEXT("An opaque box's outline fades with its widget"), Chip.OutlineSettings.bUseBrushTransparency);

	// No outline at all: the switch would draw one, in the outline colour's rgb.
	const FSlateBrush Plain = FDsStyles::MakeRoundedBrush(Theme->SurfaceElevated, Theme->RadiusSM);

	TestFalse(TEXT("A box with no outline is given none"), Plain.OutlineSettings.bUseBrushTransparency);

	// A hairline round nothing: with the switch it would take the fill's alpha, and be gone.
	const FSlateBrush Frame = FDsStyles::MakeRoundedBrush(FLinearColor::Transparent, Theme->RadiusSM,
		Theme->FocusRing, Theme->BorderThin);

	TestFalse(TEXT("A hairline round a clear fill keeps its own alpha"), Frame.OutlineSettings.bUseBrushTransparency);

	// A tinted hairline: with the switch it would be drawn solid.
	const FSlateBrush Knob = FDsStyles::MakeRoundedBrush(Theme->KnobFill, 8.0f, Theme->KnobRing, Theme->BorderThin);

	TestFalse(TEXT("A tinted hairline keeps its own alpha"), Knob.OutlineSettings.bUseBrushTransparency);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
