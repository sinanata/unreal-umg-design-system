// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Border.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsSurface.generated.h"

/**
 * A painted container: one surface tier, one radius token, an optional
 * hairline, and padding from the spacing scale.
 *
 * DsCard is the opinionated version of this - surface tier, radius-lg,
 * hairline, comfortable padding - and is what most screens want. Reach for
 * DsSurface when you need a different tier or a squarer corner without
 * hand-building a brush.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSurface : public UBorder
{
	GENERATED_BODY()

public:
	UDsSurface();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSurfaceTier Tier = EDsSurfaceTier::Surface;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsRadius Radius = EDsRadius::LG;

	/** Hairline border in the theme's border color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bBorder = true;

	/** Inner padding, from the spacing scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace Inset = EDsSpace::S4;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTier(EDsSurfaceTier InTier);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetInset(EDsSpace InInset);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	virtual void ApplyDsStyle();
	void HandleThemeChanged();

	FDsThemeBinding ThemeBinding;
};

/**
 * The root of a screen: the deepest surface tier, no border, no corners.
 *
 * Exists so a full-screen menu does not start with a stock Border and a
 * hand-picked colour - the one place almost every project leaks the
 * background out of the design system.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsScreen : public UDsSurface
{
	GENERATED_BODY()

public:
	UDsScreen();

protected:
	/** Square corners: a rounded full-screen background reads as a bug. */
	virtual void ApplyDsStyle() override;
};
