// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsTypes.h"
#include "Slate/SDsFocusRing.h"
#include "Widgets/Layout/SScrollBox.h"

/**
 * SScrollBox that a controller can get all the way through.
 *
 * Slate's directional navigation searches the hit-test grid, and the hit-test
 * grid only holds what was painted. Everything scrolled past the bottom of a
 * scroll box is therefore invisible to it: pressing down at the last control on
 * screen finds nothing, focus stays put, and the chain looks like it ended -
 * even though the page has another two thousand pixels of controls below. The
 * scroll box cannot scroll to reveal them either, because it only scrolls when
 * focus moves and focus cannot move.
 *
 * So this box answers up and down itself, over its own content rather than over
 * the grid: it collects every focusable descendant (painted or not), picks the
 * nearest one in the direction asked for, and scrolls it into view. Sections
 * with nothing focusable in them contribute no candidates and are skipped
 * without ever ending the chain. Left and right are left to Slate, which is
 * already correct inside a row.
 *
 * Also fixes the trap that comes with a focusable scroll region: with focus on
 * the box itself, Slate looks for something below a rect that covers the whole
 * page and finds nothing. Here, a direction from the box steps into its content.
 */
class UMGDESIGNSYSTEM_API SDsScrollBox : public SScrollBox
{
public:
	/** When the region itself takes focus. See EDsScrollFocus. */
	void SetFocusMode(EDsScrollFocus InMode) { FocusMode = InMode; }

	/** Scroll the focused control into view instantly rather than animating. */
	void SetAnimateNavigationScroll(bool bInAnimate) { bAnimateNavigationScroll = bInAnimate; }

	/** Margin left between the control navigated to and the edge of the region. */
	void SetNavigationPadding(float InPadding) { NavigationPadding = InPadding; }

	// SWidget interface
	virtual bool SupportsKeyboardFocus() const override;
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry,
		const FNavigationEvent& InNavigationEvent) override;
	/** The region owns its focus visual - see DsFocusRing::SuppressEngineFocusRectangle. */
	virtual TOptional<bool> OnQueryShowFocus(const EFocusCause InFocusCause) const override
	{
		return DsFocusRing::SuppressEngineFocusRectangle();
	}
	// End SWidget interface

private:
	/** Every focusable descendant, painted or not, in tree order. */
	void CollectFocusableContent(const TSharedRef<SWidget>& From,
		TArray<TSharedRef<SWidget>>& Out) const;

	/**
	 * The nearest focusable descendant below (or above) the one that has focus.
	 * Prefers a candidate the current control overlaps horizontally, so a row of
	 * buttons drops to the row beneath it rather than to whatever happens to be
	 * closest in tree order.
	 */
	TSharedPtr<SWidget> FindAdjacentControl(const TSharedPtr<SWidget>& Current, bool bDownwards) const;

	EDsScrollFocus FocusMode = EDsScrollFocus::Auto;
	bool bAnimateNavigationScroll = true;
	float NavigationPadding = 0.0f;

	/**
	 * Auto mode walks the content to answer SupportsKeyboardFocus, which Slate
	 * asks often enough during a navigation sweep to be worth not repeating
	 * inside one frame.
	 */
	mutable uint64 FocusableContentFrame = 0;
	mutable bool bContentHasFocusableWidget = false;
};
