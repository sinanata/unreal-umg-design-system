// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styling/SlateBrush.h"
#include "DsIconLibrary.generated.h"

/**
 * The icon system. 216 white-paint SVGs ship in the plugin's Resources/Icons
 * folder and are rasterized on demand by Slate's vector-graphics cache, so a
 * 16 px chevron and a 48 px trophy come from the same file, crisp at any DPI
 * scale, with no texture assets to import or cook.
 *
 * Icons are addressed by file name: "sword", "chevron_left", "settings".
 * White fill is deliberate - it multiplies cleanly with any tint the theme
 * asks for. Projects can add their own SVG directories (and shadow built-in
 * names) via Project Settings -> Plugins -> UMG Design System.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsIconLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** All icon names, built-ins plus project directories, sorted. */
	UFUNCTION(BlueprintPure, Category = "Design System|Icons")
	static TArray<FName> GetIconNames();

	UFUNCTION(BlueprintPure, Category = "Design System|Icons")
	static bool HasIcon(FName IconName);

	/**
	 * A ready-to-use Slate brush for an icon, e.g. for styling stock widgets.
	 * Ds widgets call this internally; you only need it for custom work.
	 */
	UFUNCTION(BlueprintPure, Category = "Design System|Icons")
	static FSlateBrush MakeIconBrush(FName IconName, float Size = 20.0f,
		FLinearColor Tint = FLinearColor::White);

	/** Absolute file path for an icon, empty if unknown. */
	static FString ResolveIconPath(FName IconName);

	/** Drops the name->path cache; next query rescans the icon directories. */
	static void InvalidateCache();

	/** Options provider for IconName property dropdowns (meta = GetOptions). */
	UFUNCTION()
	static TArray<FString> GetIconNameOptions();

	/** The meta path widgets use to reference GetIconNameOptions. */
	static const TCHAR* GetOptionsMetaPath()
	{
		return TEXT("/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions");
	}
};
