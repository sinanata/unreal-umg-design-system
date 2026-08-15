// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"

class FSpawnTabArgs;
class SDockTab;

/**
 * Window -> Design System: the gallery, without pressing Play.
 *
 * The first-run experience used to be "build, launch, press Play, type
 * Ds.Gallery at the console". This makes it a menu item, which is the
 * difference between a system people evaluate and one they do not.
 *
 * UDsGalleryWidget is a UUserWidget, so it needs a world; the editor world
 * serves, and TakeWidget() hands back the Slate tree a dock tab can host.
 */
class FDsGalleryTab
{
public:
	static void Register();
	static void Unregister();

private:
	static TSharedRef<SDockTab> Spawn(const FSpawnTabArgs& Args);

	static const FName TabId;
};
