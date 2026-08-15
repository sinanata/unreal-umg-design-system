// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsPlayerThemeSubsystem.h"

#include "DsTheme.h"
#include "Engine/LocalPlayer.h"

void UDsPlayerThemeSubsystem::SetPlayerTheme(UDsTheme* Theme)
{
	if (PlayerTheme != Theme)
	{
		PlayerTheme = Theme;
		FDsThemeEvents::Broadcast();
	}
}

void UDsPlayerThemeSubsystem::SetPlayerThemePreset(EDsThemePreset Preset)
{
	TObjectPtr<UDsTheme>& Cached = PresetThemes.FindOrAdd(Preset);
	if (!Cached)
	{
		Cached = NewObject<UDsTheme>(this, NAME_None, RF_Transient);
		Cached->ApplyPreset(Preset);
	}
	SetPlayerTheme(Cached);
}

void UDsPlayerThemeSubsystem::SetPlayerAccessibility(bool bReducedMotion, float TextScale,
	EDsDensity Density, EDsColorVision ColorVision)
{
	// Parent the layer to what this player would resolve *without* it, so
	// calling this twice re-derives instead of stacking layer on layer.
	const UDsTheme* Source = PlayerTheme && PlayerTheme->Parent
		? PlayerTheme->Parent.Get()
		: UDsTheme::Resolve(GetLocalPlayer());

	PlayerTheme = UDsTheme::MakeAccessibilityLayer(this, Source, bReducedMotion, TextScale,
		Density, ColorVision);
	FDsThemeEvents::Broadcast();
}

void UDsPlayerThemeSubsystem::ClearPlayerTheme()
{
	SetPlayerTheme(nullptr);
}
