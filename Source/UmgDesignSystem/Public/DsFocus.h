// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Types/SlateEnums.h"

class SWidget;

/**
 * Getting focus *into* a screen, which is the half of gamepad support that no
 * widget can do for itself.
 *
 * A UMG widget added to the viewport does not take focus. The viewport keeps
 * it, `SViewport` swallows navigation as game input, and every control on the
 * screen sits there inert until a mouse click moves focus into the tree - the
 * bug that reads as "the gamepad does nothing until I click". A screen that
 * expects a controller has to hand focus to something on open, and hand it back
 * to the game on close.
 */
namespace DsFocus
{
	/**
	 * The first widget under Root that can take keyboard focus, depth first, so
	 * it matches the order navigation would visit. Skips anything collapsed,
	 * hidden, or disabled. Null when the tree has no focusable control.
	 */
	UMGDESIGNSYSTEM_API TSharedPtr<SWidget> FindFirstControl(const TSharedPtr<SWidget>& Root);

	/**
	 * Hand keyboard and gamepad focus to the first control under Root. Returns
	 * false when there is nothing to focus, which is worth logging in a screen
	 * that expected to be navigable.
	 *
	 * Focus is given with EFocusCause::Navigation so the screen opens looking
	 * the way it looks to a controller user - the focus ring visible, on the
	 * first control - rather than looking untouched until the first input.
	 */
	UMGDESIGNSYSTEM_API bool FocusFirstControl(const TSharedPtr<SWidget>& Root, int32 UserIndex = 0);

	/**
	 * Send navigation from one control to another explicitly, for the hops
	 * geometry cannot make: a fixed header above a scrolling page, a sidebar
	 * beside a list, anywhere the next control is not where the direction
	 * points.
	 *
	 * Both ends are resolved with FindFirstControl, which is the difference
	 * between this and `UWidget::SetNavigationRuleExplicit`. That one aims at
	 * the target's *cached* Slate widget, and a UMG widget's cached widget is
	 * usually a wrapper - a box holding the height, a border carrying the
	 * foreground - that cannot take focus. Slate then tries to focus something
	 * that refuses it and the navigation quietly does nothing, which looks
	 * exactly like the rule was never set.
	 *
	 * Takes the widgets a UMG caller has to hand (`Widget->GetCachedWidget()`).
	 * Returns false when either end has no focusable control in it.
	 */
	UMGDESIGNSYSTEM_API bool LinkNavigation(const TSharedPtr<SWidget>& From, EUINavigation Direction,
		const TSharedPtr<SWidget>& To);
}
