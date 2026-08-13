// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsThemeSubsystem.h"

#include "DsSettings.h"
#include "DsTheme.h"

DEFINE_LOG_CATEGORY_STATIC(LogDsTheme, Log, All);

void UDsThemeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Resolve the project default up front so a missing (un-cooked) theme asset
	// surfaces as one clear warning at startup instead of a silently different UI.
	const UDsSettings* Settings = GetDefault<UDsSettings>();
	if (Settings && !Settings->DefaultTheme.IsNull())
	{
		ActiveTheme = Settings->DefaultTheme.LoadSynchronous();
		if (!ActiveTheme)
		{
			UE_LOG(LogDsTheme, Warning,
				TEXT("Default theme '%s' could not be loaded (not cooked?). ")
				TEXT("Falling back to the built-in dark palette. See the cooking note ")
				TEXT("in Project Settings -> Plugins -> UMG Design System."),
				*Settings->DefaultTheme.ToString());
		}
	}
}

void UDsThemeSubsystem::SetActiveTheme(UDsTheme* Theme)
{
	if (ActiveTheme != Theme)
	{
		ActiveTheme = Theme;
		BroadcastChange();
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

void UDsThemeSubsystem::BroadcastChange()
{
	OnThemeChanged.Broadcast(ActiveTheme);
	FDsThemeEvents::OnThemeChanged.Broadcast();
}
