// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsTheme.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Shared fixtures for the automation tests.
 *
 * A **named** namespace, not an anonymous one in each file: unity builds merge
 * these translation units, and three files each declaring their own
 * `DsTestFlags` inside `namespace {}` collide the moment they land in the same
 * blob. Which blob a file lands in depends on how many other files the module
 * has, so the same code compiles in a large host project and fails in a small
 * one - the reason this is a shared header rather than a copied constant.
 */
namespace DsTest
{
	/** Runs in the editor, in a game, and in a commandlet - no world required. */
	constexpr auto Flags =
		EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter;

	/** A transient theme on the dark palette, for a test to mutate freely. */
	inline UDsTheme* MakeTheme()
	{
		UDsTheme* Theme = NewObject<UDsTheme>(GetTransientPackage(), NAME_None, RF_Transient);
		Theme->ApplyPreset(EDsThemePreset::Dark);
		return Theme;
	}

	/** A bare transient theme, before any preset is applied. */
	inline UDsTheme* MakeEmptyTheme()
	{
		return NewObject<UDsTheme>(GetTransientPackage(), NAME_None, RF_Transient);
	}
}

#endif // WITH_DEV_AUTOMATION_TESTS
