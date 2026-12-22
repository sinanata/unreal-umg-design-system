// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsSettings.h"
#include "DsStyles.h"
#include "DsTestCommon.h"
#include "DsTheme.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Tests for the token core.
 *
 * These run headless in a few milliseconds, which is the point: the palette,
 * the inheritance chain, and the contrast maths are the things every widget
 * depends on, and a regression in them is invisible until it reaches a screen.
 */

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeHexTest,
	"UmgDesignSystem.Theme.HexRoundTrip", DsTest::Flags)

bool FDsThemeHexTest::RunTest(const FString& Parameters)
{
	// The palettes are authored as sRGB hex; every one of them has to survive
	// the trip into linear and back, or an imported token document would drift
	// a little further from the designer's file on every round trip.
	const uint32 Samples[] = { 0x000000, 0xFFFFFF, 0x22C55E, 0x0B0F17, 0xF59E0B, 0x7F7F7F };
	for (const uint32 Hex : Samples)
	{
		const FLinearColor Linear = UDsTheme::Hex(Hex);
		const FColor Back = Linear.ToFColor(/*bSRGB*/ true);
		const uint32 Round = (Back.R << 16) | (Back.G << 8) | Back.B;
		TestEqual(FString::Printf(TEXT("0x%06X survives a round trip"), Hex), Round, Hex);
	}

	const FLinearColor WithAlpha = UDsTheme::Hex(0x22C55E, 0.16f);
	TestEqual(TEXT("Alpha is carried through untouched"), WithAlpha.A, 0.16f);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeResolveTest,
	"UmgDesignSystem.Theme.ResolveNeverNull", DsTest::Flags)

bool FDsThemeResolveTest::RunTest(const FString& Parameters)
{
	// The whole "works with zero assets" promise rests on this: whatever you
	// pass, including nothing at all, you get a usable theme back.
	const UDsTheme* FromNull = UDsTheme::Resolve(nullptr);
	TestNotNull(TEXT("Resolve(nullptr) returns a theme"), FromNull);

	const UDsTheme* FromObject = UDsTheme::Resolve(GetTransientPackage());
	TestNotNull(TEXT("Resolve(non-world object) returns a theme"), FromObject);

	// With no project default and no subsystem, both must land on the CDO.
	if (GetDefault<UDsSettings>()->DefaultTheme.IsNull())
	{
		TestEqual(TEXT("Falls back to the class defaults"), FromNull, GetDefault<UDsTheme>());
	}
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemePresetTest,
	"UmgDesignSystem.Theme.PresetsAreDeterministic", DsTest::Flags)

bool FDsThemePresetTest::RunTest(const FString& Parameters)
{
	UDsTheme* A = DsTest::MakeEmptyTheme();
	UDsTheme* B = DsTest::MakeEmptyTheme();

	// Applying a preset twice, from different starting points, must land in the
	// same place - otherwise "reset to dark" is not a reset.
	A->ApplyPreset(EDsThemePreset::Light);
	A->ApplyPreset(EDsThemePreset::Dark);
	B->ApplyPreset(EDsThemePreset::Dark);

	TestEqual(TEXT("Primary base matches"), A->Primary.Base, B->Primary.Base);
	TestEqual(TEXT("Background matches"), A->Background, B->Background);
	TestEqual(TEXT("Radius scale matches"), A->RadiusLG, B->RadiusLG);
	TestEqual(TEXT("Control height matches"),
		A->Metrics.ControlHeightMedium, B->Metrics.ControlHeightMedium);

	// The dark preset is the CDO, by construction.
	const UDsTheme* Cdo = GetDefault<UDsTheme>();
	TestEqual(TEXT("Dark preset equals the class defaults"), B->Primary.Base, Cdo->Primary.Base);
	TestEqual(TEXT("Dark background equals the class defaults"), B->Background, Cdo->Background);

	// Rarity carries meaning, so it must not move between the two moods.
	UDsTheme* LightTheme = DsTest::MakeEmptyTheme();
	LightTheme->ApplyPreset(EDsThemePreset::Light);
	TestEqual(TEXT("Rarity is identical in dark and light"),
		LightTheme->RarityLegendary, B->RarityLegendary);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeInheritanceTest,
	"UmgDesignSystem.Theme.Inheritance", DsTest::Flags)

bool FDsThemeInheritanceTest::RunTest(const FString& Parameters)
{
	UDsTheme* Parent = DsTest::MakeEmptyTheme();
	Parent->ApplyPreset(EDsThemePreset::Dark);
	Parent->Primary.Base = UDsTheme::Hex(0xFF6B35);

	UDsTheme* Child = DsTest::MakeEmptyTheme();
	Child->Parent = Parent;
	Child->RadiusLG = 2.0f;
	Child->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, RadiusLG));
	Child->MaterializeFromParent();

	TestEqual(TEXT("Non-overridden tokens come from the parent"),
		Child->Primary.Base, Parent->Primary.Base);
	TestEqual(TEXT("Overridden tokens are kept"), Child->RadiusLG, 2.0f);

	// The point of inheritance: an upstream change flows through instead of
	// leaving the child frozen on a copy of yesterday's palette.
	Parent->Primary.Base = UDsTheme::Hex(0x00AAFF);
	Child->MaterializeFromParent();
	TestEqual(TEXT("A later parent change flows through"),
		Child->Primary.Base, Parent->Primary.Base);
	TestEqual(TEXT("...without disturbing the override"), Child->RadiusLG, 2.0f);

	Child->ClearOverrides();
	TestEqual(TEXT("Clearing overrides restores the parent value"),
		Child->RadiusLG, Parent->RadiusLG);

	// A cycle must degrade to "ignores its parent", not hang.
	UDsTheme* A = DsTest::MakeEmptyTheme();
	UDsTheme* B = DsTest::MakeEmptyTheme();
	A->Parent = B;
	B->Parent = A;
	A->MaterializeFromParent();
	TestTrue(TEXT("A parent cycle terminates"), true);

	// Self-parenting is the degenerate cycle and must also be survivable.
	UDsTheme* SelfParent = DsTest::MakeEmptyTheme();
	SelfParent->Parent = SelfParent;
	SelfParent->MaterializeFromParent();
	TestTrue(TEXT("Self-parenting terminates"), true);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeDensityTest,
	"UmgDesignSystem.Theme.DensityAndTouchTargets", DsTest::Flags)

bool FDsThemeDensityTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeEmptyTheme();
	Theme->ApplyPreset(EDsThemePreset::Dark);

	const float Base = Theme->GetControlHeight(EDsControlSize::Medium);
	TestEqual(TEXT("Comfortable density is exactly as authored"),
		Base, Theme->Metrics.ControlHeightMedium);

	Theme->Density = EDsDensity::Compact;
	TestTrue(TEXT("Compact is smaller"), Theme->GetControlHeight(EDsControlSize::Medium) < Base);

	Theme->Density = EDsDensity::Spacious;
	TestTrue(TEXT("Spacious is larger"), Theme->GetControlHeight(EDsControlSize::Medium) > Base);

	// Spacing has to scale with density or a compact layout keeps desktop gaps.
	Theme->Density = EDsDensity::Compact;
	TestTrue(TEXT("Spacing scales with density"),
		Theme->GetSpace(EDsSpace::S4) < Theme->GetRawSpace(EDsSpace::S4));

	// Touch enforcement is a floor, not a scale: it must not shrink anything.
	Theme->Density = EDsDensity::Compact;
	Theme->bEnforceMinTouchTarget = true;
	TestTrue(TEXT("Touch enforcement clamps up to the minimum"),
		Theme->GetControlHeight(EDsControlSize::Small) >= Theme->Metrics.MinTouchTarget);

	// Radii deliberately do not scale - a compact button is shorter, not squarer.
	Theme->Density = EDsDensity::Spacious;
	TestEqual(TEXT("Radii ignore density"), Theme->GetRadius(EDsRadius::LG), Theme->RadiusLG);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeReducedMotionTest,
	"UmgDesignSystem.Theme.ReducedMotion", DsTest::Flags)

bool FDsThemeReducedMotionTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeEmptyTheme();
	Theme->ApplyPreset(EDsThemePreset::Dark);

	TestTrue(TEXT("Motion is non-zero by default"), Theme->GetMotionFast() > 0.0f);

	// One flag has to reach every animation in the system, which is why widgets
	// read GetMotionFast rather than the raw token.
	Theme->bReducedMotion = true;
	TestEqual(TEXT("Reduced motion zeroes the fast duration"), Theme->GetMotionFast(), 0.0f);
	TestEqual(TEXT("Reduced motion zeroes the medium duration"), Theme->GetMotionMedium(), 0.0f);
	TestTrue(TEXT("The authored value is untouched"), Theme->MotionFast > 0.0f);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeContrastTest,
	"UmgDesignSystem.Theme.Contrast", DsTest::Flags)

bool FDsThemeContrastTest::RunTest(const FString& Parameters)
{
	// Anchor points from the WCAG definition itself.
	TestEqual(TEXT("Black on white is 21:1"),
		UDsTheme::ContrastRatio(FLinearColor::Black, FLinearColor::White), 21.0f, 0.05f);
	TestEqual(TEXT("A color against itself is 1:1"),
		UDsTheme::ContrastRatio(FLinearColor::White, FLinearColor::White), 1.0f, 0.01f);
	TestEqual(TEXT("The ratio is symmetric"),
		UDsTheme::ContrastRatio(FLinearColor::Black, FLinearColor::White),
		UDsTheme::ContrastRatio(FLinearColor::White, FLinearColor::Black), 0.001f);

	// The shipped palettes must clear AA for body text, or the design system
	// is handing every consumer an accessibility bug as a default.
	for (const EDsThemePreset Preset : { EDsThemePreset::Dark, EDsThemePreset::Light,
		EDsThemePreset::DarkHighContrast, EDsThemePreset::LightHighContrast })
	{
		UDsTheme* Theme = DsTest::MakeEmptyTheme();
		Theme->ApplyPreset(Preset);

		const float OnSurface = UDsTheme::ContrastRatio(Theme->TextPrimary, Theme->Surface);
		const float OnBackground = UDsTheme::ContrastRatio(Theme->TextPrimary, Theme->Background);
		const float SecondaryOnSurface =
			UDsTheme::ContrastRatio(Theme->TextSecondary, Theme->Surface);

		TestTrue(FString::Printf(TEXT("Preset %d: text on surface clears AA (%.2f)"),
			static_cast<int32>(Preset), OnSurface), OnSurface >= 4.5f);
		TestTrue(FString::Printf(TEXT("Preset %d: text on background clears AA (%.2f)"),
			static_cast<int32>(Preset), OnBackground), OnBackground >= 4.5f);
		TestTrue(FString::Printf(TEXT("Preset %d: secondary text clears AA (%.2f)"),
			static_cast<int32>(Preset), SecondaryOnSurface), SecondaryOnSurface >= 4.5f);

		// The focus ring is a non-text indicator, so the bar is 3:1.
		const float FocusOnSurface = UDsTheme::ContrastRatio(Theme->FocusRing, Theme->Surface);
		TestTrue(FString::Printf(TEXT("Preset %d: focus ring is visible on surface (%.2f)"),
			static_cast<int32>(Preset), FocusOnSurface), FocusOnSurface >= 3.0f);
	}
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeColorVisionTest,
	"UmgDesignSystem.Theme.ColorVision", DsTest::Flags)

bool FDsThemeColorVisionTest::RunTest(const FString& Parameters)
{
	for (const EDsColorVision Vision : { EDsColorVision::Deuteranopia,
		EDsColorVision::Protanopia, EDsColorVision::Tritanopia })
	{
		UDsTheme* Theme = DsTest::MakeEmptyTheme();
		Theme->ApplyPreset(EDsThemePreset::Dark);
		Theme->ApplyColorVision(Vision);

		// The five accents must stay distinguishable from each other; a remap
		// that collapses two of them is worse than no remap at all.
		const FLinearColor Accents[] = { Theme->Primary.Base, Theme->Secondary.Base,
			Theme->Tertiary.Base, Theme->Warning.Base, Theme->Danger.Base };
		for (int32 I = 0; I < UE_ARRAY_COUNT(Accents); ++I)
		{
			for (int32 J = I + 1; J < UE_ARRAY_COUNT(Accents); ++J)
			{
				TestFalse(FString::Printf(TEXT("Vision %d: accents %d and %d differ"),
					static_cast<int32>(Vision), I, J), Accents[I].Equals(Accents[J], 0.001f));
			}
		}

		// The variant registry is derived from the accents, so it has to have
		// been re-seeded or every button would keep the old palette.
		TestEqual(TEXT("Button variants track the remapped accents"),
			Theme->GetButtonVariant(TEXT("primary")).Fill, Theme->Primary.Base);
	}
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeAccessibilityLayerTest,
	"UmgDesignSystem.Theme.AccessibilityLayer", DsTest::Flags)

bool FDsThemeAccessibilityLayerTest::RunTest(const FString& Parameters)
{
	UDsTheme* Base = DsTest::MakeEmptyTheme();
	Base->ApplyPreset(EDsThemePreset::Dark);
	Base->Primary.Base = UDsTheme::Hex(0xFF6B35);

	// All defaults means nothing to layer, and resolving one fewer theme is
	// strictly better than resolving an identity.
	TestNull(TEXT("A no-op layer is not created"),
		UDsTheme::MakeAccessibilityLayer(GetTransientPackage(), Base, false, 1.0f,
			EDsDensity::Comfortable, EDsColorVision::Normal));

	UDsTheme* Layer = UDsTheme::MakeAccessibilityLayer(GetTransientPackage(), Base,
		/*bReducedMotion*/ true, /*TextScale*/ 1.3f, EDsDensity::Spacious, EDsColorVision::Normal);
	TestNotNull(TEXT("A layer is created when options differ"), Layer);
	if (!Layer)
	{
		return false;
	}

	TestEqual(TEXT("Reduced motion is applied"), Layer->GetMotionFast(), 0.0f);
	TestEqual(TEXT("Text scale is applied"), Layer->TextScale, 1.3f);
	TestEqual(TEXT("Density is applied"), Layer->Density, EDsDensity::Spacious);
	// Everything else must still come from the base, which is what makes this a
	// layer rather than a copy.
	TestEqual(TEXT("The palette is inherited"), Layer->Primary.Base, Base->Primary.Base);

	Base->Primary.Base = UDsTheme::Hex(0x00AAFF);
	Layer->MaterializeFromParent();
	TestEqual(TEXT("A later palette change still flows through"),
		Layer->Primary.Base, Base->Primary.Base);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeFontFallbackTest,
	"UmgDesignSystem.Theme.FontFallback", DsTest::Flags)

bool FDsThemeFontFallbackTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeEmptyTheme();
	Theme->ApplyPreset(EDsThemePreset::Dark);

	// With no font family assigned the engine's Roboto composite stands in, and
	// it has no SemiBold face - so H3 has to resolve to something real.
	const FSlateFontInfo H3 = Theme->MakeFontInfo(EDsTextRole::H3);
	TestTrue(TEXT("H3 resolves to a usable font"), H3.HasValidFont());
	TestEqual(TEXT("H3 takes the role's size"), H3.Size, Theme->H3.Size);

	// Text scale multiplies every role, which is the accessibility lever.
	Theme->TextScale = 1.5f;
	const FSlateFontInfo Scaled = Theme->MakeFontInfo(EDsTextRole::H3);
	TestEqual(TEXT("Text scale multiplies the size"), Scaled.Size, Theme->H3.Size * 1.5f, 0.01f);

	// Caption tracking is a real token and must survive into Slate.
	Theme->TextScale = 1.0f;
	const FSlateFontInfo Caption = Theme->MakeFontInfo(EDsTextRole::Caption);
	TestEqual(TEXT("Caption carries its tracking"),
		Caption.LetterSpacing, Theme->Caption.LetterSpacing);
	return true;
}

// ---------------------------------------------------------------------------
// A role may be set in capitals, leaning, over a hard block; a control's label by its own.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeTypeSettingTest,
	"UmgDesignSystem.Theme.TypeSetting", DsTest::Flags)

bool FDsThemeTypeSettingTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeEmptyTheme();
	Theme->ApplyPreset(EDsThemePreset::Dark);

	// The presets ask for none of it: a project that never heard of these tokens draws what it drew.
	TestEqual(TEXT("A preset's titles stand upright"), Theme->MakeFontInfo(EDsTextRole::H1).SkewAmount, 0.0f);
	TestTrue(TEXT("A preset's text keeps its case"),
		FDsStyles::GetTextCase(Theme->H1) == ETextTransformPolicy::None);
	TestEqual(TEXT("A preset's label is the size the control asks for"), Theme->MakeLabelFont(16.0f).Size, 16.0f);
	TestEqual(TEXT("A preset's text has no block behind it"),
		FDsStyles::GetTextShadowOffset(*Theme, Theme->H1), FVector2f::ZeroVector);
	TestEqual(TEXT("A preset's pill is a pill"), FDsStyles::GetPillRadius(*Theme, 24.0f), 12.0f);

	Theme->H1.bAllCaps = true;
	Theme->H1.Slant = 9.0f;
	Theme->H1.ShadowOffset = 0.1f;
	Theme->H1.Size = 30.0f;
	Theme->Label.Size = 80.0f;
	Theme->Label.Slant = 9.0f;
	Theme->Label.LetterSpacing = 20;
	Theme->Metrics.PillRoundness = 0.0f;

	TestEqual(TEXT("A slant is an angle, a skew its tangent"),
		Theme->MakeFontInfo(EDsTextRole::H1).SkewAmount, FMath::Tan(FMath::DegreesToRadians(9.0f)), 0.0001f);
	TestTrue(TEXT("Capitals are asked of the block"),
		FDsStyles::GetTextCase(Theme->H1) == ETextTransformPolicy::ToUpper);
	TestEqual(TEXT("The block is a share of the size"),
		FDsStyles::GetTextShadowOffset(*Theme, Theme->H1), FVector2f(3.0f, 3.0f));

	const FSlateFontInfo Label = Theme->MakeLabelFont(20.0f, 90);
	TestEqual(TEXT("A label is a share of the control's own size"), Label.Size, 16.0f, 0.01f);
	TestEqual(TEXT("A label's tracking adds to the control's"), Label.LetterSpacing, 110);
	TestTrue(TEXT("A label leans"), Label.SkewAmount > 0.0f);
	TestEqual(TEXT("A square theme has no pills"), FDsStyles::GetPillRadius(*Theme, 24.0f), 0.0f);

	const FTextBlockStyle Style = FDsStyles::MakeTextStyle(*Theme, EDsTextRole::H1, EDsTextTone::Default);
	TestTrue(TEXT("A text style carries the case"), Style.TransformPolicy == ETextTransformPolicy::ToUpper);
	TestEqual(TEXT("A text style carries the block"), Style.ShadowColorAndOpacity, Theme->TextShadow);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeTokenExtensionTest,
	"UmgDesignSystem.Theme.TokenExtensions", DsTest::Flags)

bool FDsThemeTokenExtensionTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeEmptyTheme();
	Theme->ApplyPreset(EDsThemePreset::Dark);

	// The point of tier 3: a project adds tokens the plugin never heard of.
	const FLinearColor Threat = UDsTheme::Hex(0xFF0055);
	Theme->ExtraColors.Add(TEXT("hud.threat.high"), Threat);
	Theme->ExtraMetrics.Add(TEXT("hud.reticle.size"), 24.0f);

	TestEqual(TEXT("A project color token reads back"),
		Theme->GetColorToken(TEXT("hud.threat.high")), Threat);
	TestEqual(TEXT("An unknown token returns the fallback"),
		Theme->GetColorToken(TEXT("nope"), FLinearColor::Black), FLinearColor::Black);

	// Project metrics scale with density like the built-in ones.
	Theme->Density = EDsDensity::Spacious;
	TestTrue(TEXT("A project metric scales with density"),
		Theme->GetMetricToken(TEXT("hud.reticle.size")) > 24.0f);

	// Variant registration is the fork-avoidance mechanism.
	FDsButtonVariantTokens Brand;
	Brand.Fill = Threat;
	Brand.Ink = FLinearColor::White;
	Theme->ButtonVariants.Add(TEXT("brand"), Brand);
	TestEqual(TEXT("A registered variant resolves"),
		Theme->GetButtonVariant(TEXT("brand")).Fill, Threat);
	TestEqual(TEXT("An unknown variant falls back to primary"),
		Theme->GetButtonVariant(TEXT("missing")).Fill, Theme->Primary.Base);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeDerivedVariantsTest,
	"UmgDesignSystem.Theme.DerivedVariantsFollowTokens", DsTest::Flags)

bool FDsThemeDerivedVariantsTest::RunTest(const FString& Parameters)
{
	// Buttons and badges read the variant registries, not the accents. A palette
	// that writes tier-2 tokens and stops there used to reach every surface and
	// label on screen while every button kept the colors of the preset it started
	// from - which is what this covers.
	UDsTheme* Theme = DsTest::MakeTheme();

	const FLinearColor Brand = UDsTheme::Hex(0xFF6B35);
	Theme->Primary.Base = Brand;
	Theme->Danger.Base = UDsTheme::Hex(0x8800FF);
	Theme->TextOnAccent = FLinearColor::Black;
	Theme->BorderColor = UDsTheme::Hex(0x123456);
	Theme->RefreshDerived();

	TestEqual(TEXT("The primary button follows the accent"),
		Theme->GetButtonVariant(TEXT("primary")).Fill, Brand);
	TestEqual(TEXT("The primary button follows the on-accent ink"),
		Theme->GetButtonVariant(TEXT("primary")).Ink, Theme->TextOnAccent);
	TestEqual(TEXT("The ghost button follows the border token"),
		Theme->GetButtonVariant(TEXT("ghost")).Outline, Theme->BorderColor);
	TestEqual(TEXT("The danger badge follows the accent"),
		Theme->GetBadgeVariant(TEXT("danger")).SolidFill, Theme->Danger.Base);

	// Re-deriving overwrites the built-ins in place; a variant a project added
	// under its own name is data, and data does not get deleted by a restyle.
	FDsButtonVariantTokens Custom;
	Custom.Fill = UDsTheme::Hex(0x00FFAA);
	Theme->ButtonVariants.Add(TEXT("hud.alert"), Custom);
	Theme->Primary.Base = UDsTheme::Hex(0x00AAFF);
	Theme->RefreshDerived();

	TestEqual(TEXT("A project variant survives re-derivation"),
		Theme->GetButtonVariant(TEXT("hud.alert")).Fill, Custom.Fill);
	TestEqual(TEXT("...while the built-ins still follow the accent"),
		Theme->GetButtonVariant(TEXT("primary")).Fill, Theme->Primary.Base);

	// An authored registry is the opt-out: once a theme says it owns the map,
	// re-deriving must not overwrite what was written into it.
	Theme->ButtonVariants[TEXT("primary")].Fill = Brand;
	Theme->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, ButtonVariants));
	Theme->Primary.Base = UDsTheme::Hex(0x112233);
	Theme->RefreshDerived();
	TestEqual(TEXT("An authored registry is left alone"),
		Theme->GetButtonVariant(TEXT("primary")).Fill, Brand);

	// Inheritance: a child that overrides an accent has to get its own buttons,
	// not the parent's, because the child's registry is derived from the child's
	// tokens after materialization.
	UDsTheme* Parent = DsTest::MakeTheme();
	UDsTheme* Child = DsTest::MakeEmptyTheme();
	Child->Parent = Parent;
	Child->Primary = Parent->Primary;
	Child->Primary.Base = Brand;
	Child->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Primary));
	Child->MaterializeFromParent();

	TestEqual(TEXT("A child's buttons follow the child's accent"),
		Child->GetButtonVariant(TEXT("primary")).Fill, Brand);
	TestEqual(TEXT("...and the parent keeps its own"),
		Parent->GetButtonVariant(TEXT("primary")).Fill, Parent->Primary.Base);

	// A parent that authors the registry hands it down intact: an ancestor's
	// authored data is still authored data one level below.
	Parent->ButtonVariants[TEXT("secondary")].Fill = Brand;
	Parent->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, ButtonVariants));
	Child->MaterializeFromParent();
	TestEqual(TEXT("An inherited authored registry is not re-derived"),
		Child->GetButtonVariant(TEXT("secondary")).Fill, Brand);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsThemeVariantInkTest,
	"UmgDesignSystem.Theme.VariantInkStaysReadable", DsTest::Flags)

bool FDsThemeVariantInkTest::RunTest(const FString& Parameters)
{
	// Which ink reads on a saturated fill is a property of the palette. The four
	// built-ins were hand-paired and all clear 3:1, so the fallback must be a
	// no-op on every one of them - it exists for palettes that arrive from a
	// design tool with no such promise.
	const EDsThemePreset Presets[] = { EDsThemePreset::Dark, EDsThemePreset::Light,
		EDsThemePreset::DarkHighContrast, EDsThemePreset::LightHighContrast };
	const TCHAR* AccentVariants[] = { TEXT("secondary"), TEXT("tertiary"), TEXT("danger") };

	for (const EDsThemePreset Preset : Presets)
	{
		UDsTheme* Theme = DsTest::MakeEmptyTheme();
		Theme->ApplyPreset(Preset);

		TestEqual(TEXT("The primary button keeps the hand-paired on-accent ink"),
			Theme->GetButtonVariant(TEXT("primary")).Ink, Theme->TextOnAccent);
		for (const TCHAR* Name : AccentVariants)
		{
			TestEqual(FString::Printf(TEXT("'%s' keeps the hand-paired text-primary ink"), Name),
				Theme->GetButtonVariant(FName(Name)).Ink, Theme->TextPrimary);
		}
	}

	// A palette whose text-primary is a mid grey would put a 1.6:1 label on its
	// own accent - the reading the fallback exists to prevent.
	UDsTheme* Hostile = DsTest::MakeTheme();
	Hostile->TextPrimary = UDsTheme::Hex(0xAEB2C3);
	Hostile->TextOnAccent = FLinearColor::White;
	Hostile->Secondary.Base = UDsTheme::Hex(0x4693D2);
	Hostile->RefreshDerived();

	const FLinearColor Ink = Hostile->GetButtonVariant(TEXT("secondary")).Ink;
	TestNotEqual(TEXT("An unreadable pairing is not kept"), Ink, Hostile->TextPrimary);
	TestTrue(TEXT("The fallback clears the 3:1 floor for UI text"),
		UDsTheme::ContrastRatio(Ink, Hostile->Secondary.Base) >= 3.0f);
	TestTrue(TEXT("The badge's solid ink is rescued the same way"),
		UDsTheme::ContrastRatio(Hostile->GetBadgeVariant(TEXT("info")).SolidInk,
			Hostile->Secondary.Base) >= 3.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
