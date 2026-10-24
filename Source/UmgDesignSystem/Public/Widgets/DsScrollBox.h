// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Components/ContentWidget.h"
#include "Styling/SlateTypes.h"
#include "DsScrollBox.generated.h"

class SDsFocusRing;
class SDsScrollBox;
class SScrollBar;

/**
 * A themed vertical scroll container (one child): an 8px pill scrollbar in
 * border-strong that brightens under the cursor - no track, no arrow
 * buttons. bAutoHideScrollbar fades the bar out when idle and back in on
 * scroll or hover.
 *
 * Three things it does that a stock SScrollBox does not, all of them the
 * difference between "scrolls" and "reachable without a mouse":
 *
 *  - It scrolls the newly focused widget into view. Slate defaults this off,
 *    which is why tabbing past the last visible control looks like the focus
 *    chain died: focus moves on, the page does not.
 *  - The region itself takes focus, when nothing inside it can, and wears a
 *    ring while it holds it - so a scroll area whose content is a wall of text
 *    can still be scrolled with a stick or a wheel.
 *  - Up and down are answered over its own content rather than over the
 *    hit-test grid, which only holds what was painted. See SDsScrollBox: this
 *    is what lets a controller reach the bottom of a long page at all.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsScrollBox : public UContentWidget
{
	GENERATED_BODY()

public:
	/** Fade the bar out when idle; it returns on scroll or hover. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bAutoHideScrollbar = false;

	/**
	 * When the region itself takes focus, so a gamepad can scroll it. Auto is
	 * the accessible answer: a scroll area whose content has nothing focusable
	 * in it - a wall of text, a log - is unreachable without this, and a page
	 * of controls is reached through those controls and would only gain a stop
	 * that shows nothing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsScrollFocus FocusMode = EDsScrollFocus::Auto;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void ScrollToStart();

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void ScrollToEnd();

	/** Brings a widget somewhere inside the region to its top. Takes effect on the next layout. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void ScrollWidgetIntoView(UWidget* WidgetToFind, bool bAnimate = false);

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

	TSharedPtr<SDsScrollBox> MyScrollBox;
	TSharedPtr<SScrollBar> MyScrollBar;
	TSharedPtr<SDsFocusRing> MyFocusRing;
	FDsThemeBinding ThemeBinding;
};
