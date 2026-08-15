// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsThemeSubsystem.h"

#include "DsLog.h"
#include "DsSettings.h"
#include "DsTheme.h"

void UDsThemeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Resolve the project default up front so a missing (un-cooked) theme asset
	// surfaces as one clear warning at startup instead of a silently different UI.
	const UDsSettings* Settings = GetDefault<UDsSettings>();
	if (Settings && !Settings->DefaultTheme.IsNull())
	{
		BaseTheme = Settings->DefaultTheme.LoadSynchronous();
		if (!BaseTheme)
		{
			UE_LOG(LogDsTheme, Warning,
				TEXT("Default theme '%s' could not be loaded (not cooked?). ")
				TEXT("Falling back to the built-in dark palette. See the cooking note ")
				TEXT("in Project Settings -> Plugins -> UMG Design System."),
				*Settings->DefaultTheme.ToString());
		}
	}

	// Project-wide accessibility defaults, so a build can ship with reduced
	// motion or a larger text scale on without any gameplay code.
	if (Settings)
	{
		bReducedMotion = Settings->bReducedMotion;
		TextScale = Settings->TextScale;
		Density = Settings->Density;
		ColorVision = Settings->ColorVision;
	}

	ActiveTheme = BaseTheme;
	if (UDsTheme* Layer = UDsTheme::MakeAccessibilityLayer(this, BaseTheme, bReducedMotion,
		TextScale, Density, ColorVision))
	{
		ActiveTheme = Layer;
	}
}

void UDsThemeSubsystem::SetActiveTheme(UDsTheme* Theme)
{
	if (BaseTheme != Theme)
	{
		BaseTheme = Theme;
		RebuildActiveTheme();
	}
}

void UDsThemeSubsystem::SetActiveThemePreset(EDsThemePreset Preset)
{
	TObjectPtr<UDsTheme>& Cached = PresetThemes.FindOrAdd(Preset);
	if (!Cached)
	{
		Cached = NewObject<UDsTheme>(this, NAME_None, RF_Transient);
		Cached->ApplyPreset(Preset);
	}
	SetActiveTheme(Cached);
}

void UDsThemeSubsystem::SetReducedMotion(bool bEnabled)
{
	if (bReducedMotion != bEnabled)
	{
		bReducedMotion = bEnabled;
		RebuildActiveTheme();
	}
}

void UDsThemeSubsystem::SetTextScale(float Scale)
{
	const float Clamped = FMath::Clamp(Scale, 0.5f, 2.0f);
	if (!FMath::IsNearlyEqual(TextScale, Clamped))
	{
		TextScale = Clamped;
		RebuildActiveTheme();
	}
}

void UDsThemeSubsystem::SetDensity(EDsDensity InDensity)
{
	if (Density != InDensity)
	{
		Density = InDensity;
		RebuildActiveTheme();
	}
}

void UDsThemeSubsystem::SetColorVision(EDsColorVision InColorVision)
{
	if (ColorVision != InColorVision)
	{
		ColorVision = InColorVision;
		RebuildActiveTheme();
	}
}

void UDsThemeSubsystem::RebuildActiveTheme()
{
	// The layer is rebuilt from BaseTheme every time rather than mutated, so a
	// palette swap and an accessibility change compose in either order.
	UDsTheme* Layer = UDsTheme::MakeAccessibilityLayer(this, BaseTheme, bReducedMotion,
		TextScale, Density, ColorVision);
	ActiveTheme = Layer ? Layer : BaseTheme.Get();

	OnThemeChanged.Broadcast(ActiveTheme);
	FDsThemeEvents::Broadcast();
}
