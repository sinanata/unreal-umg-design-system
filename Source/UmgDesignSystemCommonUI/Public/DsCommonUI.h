// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"

class UDsTheme;

/**
 * The optional bridge between the design system and CommonUI.
 *
 * CommonUI solves input routing, activatable widget stacks, and platform input
 * prompts. It does not give you a palette, a type ramp, or a component
 * language. The design system is the opposite shape, so the two compose - and
 * a studio already committed to CommonUI should not have to choose.
 *
 * Two rules shape this API:
 *
 *  1. **CommonUI is never a dependency.** A project that has not enabled it
 *     still builds this module; every function here simply returns false. That
 *     is what keeps "no dependencies beyond engine modules" true, and it is why
 *     IsAvailable() exists rather than a compile error.
 *
 *  2. **No UCLASS crosses the boundary.** Everything is taken and returned as
 *     UObject*, so this header never mentions a CommonUI type and Unreal Header
 *     Tool never has to reason about a class that may or may not compile. The
 *     implementation does the checked cast; a wrong type is reported, not
 *     crashed on.
 *
 * Typical use, once per style asset at startup:
 *
 *     if (DsCommonUI::IsAvailable())
 *     {
 *         DsCommonUI::ApplyButtonStyle(MyCommonButtonStyle,
 *             *UDsTheme::Resolve(this), TEXT("primary"));
 *     }
 */
namespace DsCommonUI
{
	/**
	 * True when the host project has CommonUI enabled and this bridge is live.
	 *
	 * Check it before reporting a failure: a false return from the functions
	 * below means either "CommonUI is off" or "that object was the wrong type",
	 * and only the second is a bug.
	 */
	UMGDESIGNSYSTEMCOMMONUI_API bool IsAvailable();

	/**
	 * Writes the design system's look for a button variant onto a
	 * UCommonButtonStyle object.
	 *
	 * The variant is a name from UDsTheme::ButtonVariants - the built-in five,
	 * or anything a project registered itself - so a CommonUI button and a
	 * DsButton with the same variant are the same button.
	 *
	 * @return false if CommonUI is absent or the object is not a button style.
	 */
	UMGDESIGNSYSTEMCOMMONUI_API bool ApplyButtonStyle(UObject* CommonButtonStyle,
		const UDsTheme& Theme, FName VariantName = TEXT("primary"));

	/**
	 * Writes a text role and tone onto a UCommonTextStyle object, so CommonUI
	 * text and DsText share one type ramp.
	 *
	 * @return false if CommonUI is absent or the object is not a text style.
	 */
	UMGDESIGNSYSTEMCOMMONUI_API bool ApplyTextStyle(UObject* CommonTextStyle,
		const UDsTheme& Theme, uint8 TextRole, uint8 TextTone);

	/**
	 * Builds a transient UCommonButtonStyle from the theme.
	 *
	 * Useful when a screen wants a styled CommonUI button without an authored
	 * style asset. The caller owns the result through Outer; it is not
	 * registered anywhere and will be collected with its outer.
	 *
	 * @return nullptr if CommonUI is absent.
	 */
	UMGDESIGNSYSTEMCOMMONUI_API UObject* CreateButtonStyle(UObject* Outer,
		const UDsTheme& Theme, FName VariantName = TEXT("primary"));
}
