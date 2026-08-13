// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ContentWidget.h"
#include "Styling/SlateTypes.h"
#include "DsScrollBox.generated.h"

class SScrollBar;
class SScrollBox;

/**
 * A themed vertical scroll container (one child): an 8px pill scrollbar in
 * border-strong that brightens under the cursor - no track, no arrow
 * buttons. bAutoHideScrollbar fades the bar out when idle and back in on
 * scroll or hover.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsScrollBox : public UContentWidget
{
	GENERATED_BODY()

public:
	/** Fade the bar out when idle; it returns on scroll or hover. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bAutoHideScrollbar = false;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void ScrollToStart();

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void ScrollToEnd();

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

	/** Slate reads the bar style by pointer; the member outlives the widget. */
	FScrollBarStyle BarStyleStorage;

	TSharedPtr<SScrollBox> MyScrollBox;
	TSharedPtr<SScrollBar> MyScrollBar;
	FDelegateHandle ThemeChangedHandle;
};
