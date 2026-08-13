// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DsTypes.h"
#include "DsThemeSubsystem.generated.h"

class UDsTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsOnThemeChanged, const UDsTheme*, NewTheme);

/**
 * Owns the active theme for one game instance and broadcasts theme swaps.
 *
 * Every Ds widget re-resolves and re-applies its style when the theme
 * changes, so SetActiveThemePreset(EDsThemePreset::Light) at runtime
 * repaints the entire UI in one call.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsThemeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** The theme this game instance runs on. Null until set = project default / built-in dark. */
	UFUNCTION(BlueprintPure, Category = "Design System|Theme")
	const UDsTheme* GetActiveTheme() const { return ActiveTheme; }

	/** Swap the active theme asset. Null reverts to the project default. Repaints all Ds widgets. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Theme")
	void SetActiveTheme(UDsTheme* Theme);

	/** Swap to one of the built-in palettes (a transient theme object, no asset needed). */
	UFUNCTION(BlueprintCallable, Category = "Design System|Theme")
	void SetActiveThemePreset(EDsThemePreset Preset);

	/** Fired after the active theme changes. */
	UPROPERTY(BlueprintAssignable, Category = "Design System|Theme")
	FDsOnThemeChanged OnThemeChanged;

private:
	UPROPERTY(Transient)
	TObjectPtr<UDsTheme> ActiveTheme;

	/** Lazily-built transient instances of the built-in palettes, one per preset. */
	UPROPERTY(Transient)
	TMap<EDsThemePreset, TObjectPtr<UDsTheme>> PresetThemes;

	void BroadcastChange();
};
