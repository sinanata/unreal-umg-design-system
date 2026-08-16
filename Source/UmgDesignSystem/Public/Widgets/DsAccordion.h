// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ContentWidget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "Templates/PimplPtr.h"
#include "DsAccordion.generated.h"

class SBorder;
class SBox;
class SImage;
class STextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsAccordionEvent, bool, bExpanded);

/**
 * A titled section that folds away: a header row that toggles, and one child
 * shown while expanded.
 *
 * The right control for long settings pages and inventories - it keeps a
 * screen scannable without hiding structure behind a tab the player has to
 * discover. The chevron rotates through the theme's transition duration, so
 * reduced motion turns the rotation into a snap without this widget knowing.
 *
 * The collapsed child is *collapsed*, not hidden: Slate skips layout for it
 * entirely, which is the difference that matters on a page of twenty sections.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsAccordion : public UContentWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bExpanded = false;

	/** Optional leading glyph in the header. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsAccordionEvent OnExpansionChanged;

	/** C++ mirror of OnExpansionChanged. */
	TMulticastDelegate<void(bool)> OnExpansionChangedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetExpanded(bool bInExpanded);

	UFUNCTION(BlueprintPure, Category = "Design System")
	bool IsExpanded() const { return bExpanded; }

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void ToggleExpanded();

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
	FReply HandleHeaderClicked();

	FSlateBrush PanelBrush;
	FSlateBrush LeadIconBrush;
	FSlateBrush ChevronBrush;

	TSharedPtr<SBorder> MyPanel;
	TSharedPtr<STextBlock> MyTitle;
	TSharedPtr<SImage> MyLeadIcon;
	TSharedPtr<SBox> MyLeadIconBox;
	TSharedPtr<SImage> MyChevron;
	TSharedPtr<SBox> MyChevronBox;
	TSharedPtr<SBox> MyContentBox;
	TPimplPtr<struct FDsAccordionHeader> Header;

	FDsThemeBinding ThemeBinding;
};
