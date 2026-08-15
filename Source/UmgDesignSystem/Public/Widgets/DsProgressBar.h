// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ProgressBar.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "DsProgressBar.generated.h"

/**
 * A stock ProgressBar carrying the design-system look: an 8px pill track
 * with an accent-colored pill fill (ds-progress). Pick the Accent to match
 * what the bar communicates (health, XP, danger, ...).
 *
 * For a vertical meter, set the stock BarFillType to BottomToTop (or
 * TopToBottom); BarHeight then reads as the bar's thickness.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsProgressBar : public UProgressBar
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsAccent Accent = EDsAccent::Primary;

	/**
	 * Bar thickness in px. Zero takes the theme metric (ds-progress); larger
	 * values are the ds-meter sizes for game bars.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "64"))
	float BarHeight = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetAccent(EDsAccent InAccent);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetBarHeight(float InBarHeight);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	FDsThemeBinding ThemeBinding;
};
