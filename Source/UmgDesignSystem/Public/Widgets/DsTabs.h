// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsStyles.h"
#include "DsThemeBinding.h"
#include "DsTabs.generated.h"

class SBorder;
class SBox;
class SDsButton;
class STextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsTabsChangedEvent, int32, TabIndex);

/**
 * A tab strip in two orientations.
 *
 * Horizontal (ds-tabs): 32px pill tabs sharing the width of a 4px-padded
 * elevated container; the active tab wears the accent with on-accent ink.
 * The width is shared evenly for as long as every label fits its share; a
 * longer label takes what it needs first.
 *
 * Vertical (side nav): 40px items with optional leading icons stacked in a
 * surface panel; the active item wears a soft accent wash with accent ink
 * and a bold label - a quieter statement of the same idea.
 *
 * Pair with a WidgetSwitcher (or any panel logic) through OnTabChanged for
 * a tabbed panel; the strip itself only owns which tab is active.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsTabs : public UWidget
{
	GENERATED_BODY()

public:
	/** One entry per tab, in order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	TArray<FText> TabLabels;

	/** Optional leading icons, index-aligned with TabLabels (vertical shows 18px glyphs). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	TArray<FName> TabIcons;

	/** Horizontal = segmented strip; Vertical = side nav. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsOrientation Orientation = EDsOrientation::Horizontal;

	/** Which tab wears the accent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0"))
	int32 ActiveIndex = 0;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsTabsChangedEvent OnTabChanged;

	/** C++ mirror of OnTabChanged. */
	TMulticastDelegate<void(int32)> OnTabChangedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetActiveIndex(int32 InIndex);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTabLabels(const TArray<FText>& InLabels);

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
	void RebuildTabs();
	void RefreshTabStates();
	void HandleThemeChanged();

	/** Slate reads container and tab styles by pointer; members outlive it. */
	FDsTabsStyleParams Params;

	/** Icon brushes handed to Slate by pointer; sized once per rebuild. */
	TArray<FSlateBrush> IconBrushStorage;

	TSharedPtr<SBorder> ContainerBorder;
	TSharedPtr<SBox> TabsHost;
	/**
	 * SDsButton rather than SButton: a tab strip is one of the first things a
	 * gamepad lands on, so tabs need the focus ring and the press feedback
	 * every other button in the system has.
	 */
	TArray<TSharedPtr<SDsButton>> TabButtons;
	TArray<TSharedPtr<STextBlock>> TabTexts;
	FDsThemeBinding ThemeBinding;
};
