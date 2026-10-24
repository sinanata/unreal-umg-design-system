// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsTestCommon.h"

#include "DsIconLibrary.h"
#include "DsMotion.h"
#include "DsStyles.h"
#include "Slate/SDsIconMeter.h"
#include "Slate/SDsPips.h"
#include "Slate/SDsRing.h"
#include "Widgets/DsWorldMarkerLayer.h"

#if WITH_DEV_AUTOMATION_TESTS

// ---------------------------------------------------------------------------
// What "half full" means, as a rectangle.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsMeterFillRectTest,
	"UmgDesignSystem.Meters.FillRect", DsTest::Flags)

bool FDsMeterFillRectTest::RunTest(const FString& Parameters)
{
	FVector2f Offset;
	FVector2f Size;

	// A glyph whose artwork touches its box: half is half.
	DsMotion::FillRect(EDsFillDirection::BottomToTop, 100.0f, 0.0f, 0.5f, 0.0f, 1.0f, Offset, Size);
	TestEqual(TEXT("Bottom-up half starts halfway down"), Offset.Y, 50.0f);
	TestEqual(TEXT("Bottom-up half is half tall"), Size.Y, 50.0f);
	TestEqual(TEXT("Bottom-up half is full width"), Size.X, 100.0f);

	DsMotion::FillRect(EDsFillDirection::LeftToRight, 100.0f, 0.0f, 0.25f, 0.0f, 1.0f, Offset, Size);
	TestEqual(TEXT("Left-to-right quarter starts at the left"), Offset.X, 0.0f);
	TestEqual(TEXT("Left-to-right quarter is a quarter wide"), Size.X, 25.0f);

	DsMotion::FillRect(EDsFillDirection::RightToLeft, 100.0f, 0.0f, 0.25f, 0.0f, 1.0f, Offset, Size);
	TestEqual(TEXT("Right-to-left quarter ends at the right"), Offset.X + Size.X, 100.0f);

	DsMotion::FillRect(EDsFillDirection::TopToBottom, 100.0f, 0.2f, 0.6f, 0.0f, 1.0f, Offset, Size);
	TestEqual(TEXT("A band between two levels starts at the lower"), Offset.Y, 20.0f);
	TestEqual(TEXT("A band between two levels is as tall as their difference"), Size.Y, 40.0f);

	// A glyph drawn inside its box: half the artwork, not half the box.
	DsMotion::FillRect(EDsFillDirection::BottomToTop, 100.0f, 0.0f, 0.5f, 0.2f, 0.8f, Offset, Size);
	TestEqual(TEXT("Half of artwork that runs 20-80 reaches the middle"), Offset.Y, 50.0f);
	TestEqual(TEXT("...and includes the margin under it, so nothing is left unlit below"), Size.Y, 50.0f);

	// Full and empty are whole and nothing, whatever the artwork's margins.
	DsMotion::FillRect(EDsFillDirection::BottomToTop, 100.0f, 0.0f, 1.0f, 0.2f, 0.8f, Offset, Size);
	TestEqual(TEXT("Full covers the whole box"), Size.Y, 100.0f);
	DsMotion::FillRect(EDsFillDirection::BottomToTop, 100.0f, 0.0f, 0.0f, 0.2f, 0.8f, Offset, Size);
	TestEqual(TEXT("Empty covers nothing"), Size.Y, 0.0f);

	return true;
}

// ---------------------------------------------------------------------------
// The follow arrives, and never passes what it follows.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsMotionSmoothDampTest,
	"UmgDesignSystem.Meters.SmoothDamp", DsTest::Flags)

bool FDsMotionSmoothDampTest::RunTest(const FString& Parameters)
{
	// At sixty frames a second, and again at fifteen: the frame length must
	// not decide where a marker ends up, or whether it overshoots.
	for (const float Step : {1.0f / 60.0f, 1.0f / 15.0f})
	{
		FVector2D Position(0.0, 0.0);
		FVector2D Velocity(0.0, 0.0);
		const FVector2D Target(300.0, -120.0);

		double Furthest = 0.0;
		for (float Time = 0.0f; Time < 1.0f; Time += Step)
		{
			DsMotion::SmoothDamp(Position, Velocity, Target, 0.08f, Step);
			Furthest = FMath::Max(Furthest, Position.X);
		}

		TestTrue(FString::Printf(TEXT("Arrives within a pixel at a %.0f ms step"), Step * 1000.0f),
			FVector2D::Distance(Position, Target) < 1.0);
		TestTrue(FString::Printf(TEXT("Never overshoots at a %.0f ms step"), Step * 1000.0f),
			Furthest <= Target.X + 0.01);
	}

	// No smoothing is no lag.
	FVector2D Position(5.0, 5.0);
	FVector2D Velocity(40.0, 0.0);
	DsMotion::SmoothDamp(Position, Velocity, FVector2D(90.0, 10.0), 0.0f, 0.016f);
	TestEqual(TEXT("A smooth time of zero snaps"), Position, FVector2D(90.0, 10.0));
	TestEqual(TEXT("...and stops"), Velocity, FVector2D::ZeroVector);

	float Value = 0.0f;
	float Rate = 0.0f;
	for (int32 Index = 0; Index < 120; ++Index)
	{
		DsMotion::SmoothDamp(Value, Rate, 1.0f, 0.2f, 1.0f / 60.0f);
	}
	TestTrue(TEXT("A level reaches its target in two seconds"), FMath::IsNearlyEqual(Value, 1.0f, 0.002f));

	return true;
}

// ---------------------------------------------------------------------------
// A marker held at the edge, and which way its arrow points.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsMotionClampTest,
	"UmgDesignSystem.Meters.ClampToRect", DsTest::Flags)

bool FDsMotionClampTest::RunTest(const FString& Parameters)
{
	const FVector2D Min(100.0, 100.0);
	const FVector2D Max(900.0, 500.0);

	FVector2D Out;
	float Angle = 0.0f;

	TestFalse(TEXT("A point inside is left alone"),
		DsMotion::ClampToRect(FVector2D(400.0, 250.0), Min, Max, Out, Angle));
	TestEqual(TEXT("...exactly"), Out, FVector2D(400.0, 250.0));

	TestTrue(TEXT("A point off the right is moved"),
		DsMotion::ClampToRect(FVector2D(5000.0, 300.0), Min, Max, Out, Angle));
	TestEqual(TEXT("...to the right edge"), Out.X, 900.0);
	TestEqual(TEXT("...at the height it was heading for"), Out.Y, 300.0);
	TestTrue(TEXT("...and its arrow points right"), FMath::IsNearlyEqual(Angle, 90.0f, 0.5f));

	TestTrue(TEXT("A point above is moved"),
		DsMotion::ClampToRect(FVector2D(500.0, -4000.0), Min, Max, Out, Angle));
	TestEqual(TEXT("...to the top edge"), Out.Y, 100.0);
	TestTrue(TEXT("...and its arrow points up"), FMath::IsNearlyZero(Angle, 0.5f));

	TestTrue(TEXT("A point below is moved"),
		DsMotion::ClampToRect(FVector2D(500.0, 9000.0), Min, Max, Out, Angle));
	TestTrue(TEXT("...and its arrow points down"), FMath::IsNearlyEqual(FMath::Abs(Angle), 180.0f, 0.5f));

	return true;
}

// ---------------------------------------------------------------------------
// The layer's whole judgement of one marker, with no world to project through.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsWorldMarkerResolveTest,
	"UmgDesignSystem.Markers.Resolve", DsTest::Flags)

bool FDsWorldMarkerResolveTest::RunTest(const FString& Parameters)
{
	const FVector2D Layer(1280.0, 720.0);
	const FVector Camera(0.0, 0.0, 0.0);
	const FRotator Looking(0.0, 0.0, 0.0); // down +X, +Y to the right

	FDsWorldMarkerSettings Prompt;
	Prompt.Edge = EDsMarkerEdge::Hide;
	Prompt.ScreenOffset = FVector2D(0.0, -20.0);

	FDsWorldMarkerState State;

	// In view: where the projection says, plus its offset.
	TestTrue(TEXT("A target in view is drawn"),
		UDsWorldMarkerLayer::ResolveMarker(Prompt, Layer, Camera, Looking, FVector(500.0, 0.0, 0.0),
			true, FVector2D(640.0, 360.0), State));
	TestEqual(TEXT("...at its projection, offset"), State.Position, FVector2D(640.0, 340.0));
	TestFalse(TEXT("...and not clamped"), State.bClamped);
	TestEqual(TEXT("...with its distance reported"), State.Distance, 500.0f);

	// Behind the camera: a prompt goes, a guide is held at the edge it is toward.
	TestFalse(TEXT("A prompt behind the camera is not drawn"),
		UDsWorldMarkerLayer::ResolveMarker(Prompt, Layer, Camera, Looking, FVector(-500.0, 300.0, 0.0),
			false, FVector2D::ZeroVector, State));

	FDsWorldMarkerSettings Guide;
	Guide.Edge = EDsMarkerEdge::Clamp;
	Guide.EdgeInset = 40.0f;

	TestTrue(TEXT("A guide behind the camera is drawn"),
		UDsWorldMarkerLayer::ResolveMarker(Guide, Layer, Camera, Looking, FVector(-500.0, 300.0, 0.0),
			false, FVector2D::ZeroVector, State));
	TestTrue(TEXT("...clamped"), State.bClamped);
	TestEqual(TEXT("...on the right edge, since its target is to the right"), State.Position.X, 1240.0);
	TestTrue(TEXT("...with its arrow pointing right"), FMath::IsNearlyEqual(State.Angle, 90.0f, 1.0f));

	// A mirrored projection behind the camera must not be believed.
	TestTrue(TEXT("A guide behind the camera ignores a projection that claims success"),
		UDsWorldMarkerLayer::ResolveMarker(Guide, Layer, Camera, Looking, FVector(-500.0, -300.0, 0.0),
			true, FVector2D(900.0, 360.0), State));
	TestEqual(TEXT("...and is held on the left, where its target really is"), State.Position.X, 40.0);

	// Too far, and nearly too far.
	FDsWorldMarkerSettings Near = Prompt;
	Near.MaxDistance = 1000.0f;
	Near.FadeDistance = 200.0f;

	TestFalse(TEXT("A target past its reach is not drawn"),
		UDsWorldMarkerLayer::ResolveMarker(Near, Layer, Camera, Looking, FVector(1500.0, 0.0, 0.0),
			true, FVector2D(640.0, 360.0), State));
	TestTrue(TEXT("A target near its reach is drawn"),
		UDsWorldMarkerLayer::ResolveMarker(Near, Layer, Camera, Looking, FVector(900.0, 0.0, 0.0),
			true, FVector2D(640.0, 360.0), State));
	TestTrue(TEXT("...half faded"), FMath::IsNearlyEqual(State.Fade, 0.5f, 0.01f));

	return true;
}

// ---------------------------------------------------------------------------
// The widgets themselves: they arrive, and they stop when there is nothing
// left to move - a meter that never stopped would repaint a still screen.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsMeterSettleTest,
	"UmgDesignSystem.Meters.Settle", DsTest::Flags)

bool FDsMeterSettleTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeTheme();

	// An icon meter: a loss, eased to and settled.
	{
		TSharedRef<SDsIconMeter> Meter = SNew(SDsIconMeter).Percent(1.0f);
		FDsIconMeterStyleParams Params = FDsStyles::MakeIconMeterParams(*Theme, EDsAccent::Danger);
		Params.Glyph = UDsIconLibrary::MakeIconBrush(TEXT("heart"), 24.0f);
		Meter->SetStyleParams(Params);

		Meter->SetPercent(0.4f);
		TestTrue(TEXT("A meter that has been told of a loss is moving"), Meter->IsAnimating());
		TestEqual(TEXT("...and has not jumped"), Meter->GetShownPercent(), 1.0f);

		for (int32 Index = 0; Index < 240; ++Index)
		{
			Meter->Advance(1.0f / 60.0f);
		}
		TestEqual(TEXT("...arrives"), Meter->GetShownPercent(), 0.4f);
		TestFalse(TEXT("...and stops"), Meter->IsAnimating());

		Meter->SetPercent(0.9f, /*bAnimate*/ false);
		TestEqual(TEXT("A placed level is there at once"), Meter->GetShownPercent(), 0.9f);
	}

	// Reduced motion: nothing eases, nothing loops.
	{
		Theme->bReducedMotion = true;

		TSharedRef<SDsIconMeter> Meter = SNew(SDsIconMeter).Percent(1.0f);
		FDsIconMeterStyleParams Params = FDsStyles::MakeIconMeterParams(*Theme, EDsAccent::Danger);
		Params.Glyph = UDsIconLibrary::MakeIconBrush(TEXT("heart"), 24.0f);
		Meter->SetStyleParams(Params);
		Meter->SetLowThreshold(0.5f);
		Meter->SetPulseWhenLow(true);
		Meter->SetMotion(EDsIconMotion::Spin);

		Meter->SetPercent(0.1f);
		TestEqual(TEXT("With motion reduced a level is placed"), Meter->GetShownPercent(), 0.1f);
		TestFalse(TEXT("...and neither the pulse nor the loop runs"), Meter->IsAnimating());

		Theme->bReducedMotion = false;
	}

	// A ring.
	{
		TSharedRef<SDsRing> Ring = SNew(SDsRing).Percent(0.0f);
		Ring->SetStyleParams(FDsStyles::MakeRingParams(*Theme, EDsAccent::Primary));
		Ring->SetPercent(1.0f);
		for (int32 Index = 0; Index < 240; ++Index)
		{
			Ring->Advance(1.0f / 60.0f);
		}
		TestEqual(TEXT("A ring closes"), Ring->GetShownPercent(), 1.0f);
		TestFalse(TEXT("...and stops"), Ring->IsAnimating());

		Ring->SetIndeterminate(true);
		TestTrue(TEXT("A spinner keeps turning"), Ring->IsAnimating());
	}

	// Pips: whole ones light, a fraction is kept, and the row never exceeds itself.
	{
		TSharedRef<SDsPips> Pips = SNew(SDsPips).Count(5).Value(0.0f);
		FDsPipsStyleParams Params = FDsStyles::MakePipsParams(*Theme, EDsAccent::Warning);
		Params.Glyph = UDsIconLibrary::MakeIconBrush(TEXT("star"), 20.0f);
		Pips->SetStyleParams(Params);

		Pips->SetValue(2.5f);
		for (int32 Index = 0; Index < 240; ++Index)
		{
			Pips->Advance(1.0f / 60.0f);
		}
		TestEqual(TEXT("A row lit to two and a half shows two and a half"), Pips->GetShownValue(), 2.5f);
		TestFalse(TEXT("...and stops"), Pips->IsAnimating());

		Pips->SetValue(40.0f, /*bAnimate*/ false);
		TestEqual(TEXT("A row cannot be lit past its count"), Pips->GetShownValue(), 5.0f);

		Pips->SetCount(3);
		TestEqual(TEXT("A shorter row keeps no more than it has"), Pips->GetShownValue(), 3.0f);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
