// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/StackBox.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsStack.generated.h"

/**
 * A vertical or horizontal stack whose spacing is a token.
 *
 * This is the layout primitive the system was missing. Without it a consumer
 * reaches for a stock VerticalBox and hand-types padding on every child -
 * breaking the "never hardcode a spacing" rule at the exact moment it matters
 * most, and freezing a desktop-density layout that will not move when the
 * theme's density does.
 *
 * Pick an Orientation and a Gap; children space themselves, and re-space on a
 * theme change. Per-slot Padding still exists (it is a StackBox underneath)
 * and is added on top of the gap for the rare child that needs an inset.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsStack : public UStackBox
{
	GENERATED_BODY()

public:
	UDsStack();

	/** Space between children, from the spacing scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace Gap = EDsSpace::S2;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetGap(EDsSpace InGap);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	// UPanelWidget interface
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;
	// End UPanelWidget interface

	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	/** Pushes the resolved gap onto every slot but the first. */
	void RefreshGaps();

	FDsThemeBinding ThemeBinding;
};
