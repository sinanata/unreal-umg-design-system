// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsTypes.h"

/**
 * Which input device the player last actually used.
 *
 * Slate tracks whether a gamepad is *attached*, which is the wrong question: a
 * great many keyboard players have a controller plugged in and never touch it.
 * What a prompt needs to know is what they last pressed, and nothing in the
 * engine answers that without CommonInput - a dependency this plugin will not
 * take.
 *
 * So the design system watches for itself, through one Slate input
 * pre-processor registered at module startup. It classifies each event and
 * broadcasts only when the answer changes, which is what lets a screen full of
 * DsInputPrompts restyle exactly once when the player picks up a pad.
 */
struct UMGDESIGNSYSTEM_API FDsInputDevice
{
	/** The last device the player used. Defaults to keyboard and mouse. */
	static EDsInputDevice GetCurrent();

	/** Fired when, and only when, the answer changes. */
	static FSimpleMulticastDelegate& OnDeviceChanged();

	/** Called by the module; not for general use. */
	static void Register();
	static void Unregister();

	/**
	 * Force a device, for tests and for a controls screen that shows every
	 * binding at once. Pass nothing to resume following real input.
	 */
	static void SetDeviceOverride(TOptional<EDsInputDevice> Override);
};
