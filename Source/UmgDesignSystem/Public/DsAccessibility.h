// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"

class SWidget;

/**
 * Screen-reader labelling for Ds widgets.
 *
 * The runtime path is SWidget::SetAccessibleBehavior, not UWidget's
 * accessibility properties: those are WITH_EDITORONLY_DATA and feed a private
 * USlateAccessibleWidgetData, so a plugin cannot reach them from a packaged
 * build. Setting it on the Slate widget is what UWidget itself ends up doing.
 *
 * What this controls is the *text* a screen reader announces. The reported
 * widget *type* (Button, Slider, CheckBox) comes from the underlying Slate
 * widget's own accessible implementation, which is why Ds widgets built on
 * SButton and SSlider announce correctly for free, and why the custom
 * SDsToggle announces as a generic control until Slate grows a way to declare
 * a type without subclassing FSlateAccessibleWidget.
 *
 * Every call is a no-op when the engine is built without WITH_ACCESSIBILITY,
 * or when screen-reader support is switched off in project settings.
 */
namespace DsAccessibility
{
	/** Announce this exact text. Use the widget's visible label wherever there is one. */
	UMGDESIGNSYSTEM_API void SetLabel(const TSharedPtr<SWidget>& Widget, const FText& Label);

	/** Let Slate pick the most relevant text it can find. The right default for containers. */
	UMGDESIGNSYSTEM_API void SetAuto(const TSharedPtr<SWidget>& Widget);

	/** Hide from screen readers - decorative dividers, spinners, skeleton placeholders. */
	UMGDESIGNSYSTEM_API void SetDecorative(const TSharedPtr<SWidget>& Widget);

	/**
	 * Whether children appear as distinct accessible widgets. Turn it off on a
	 * composed control (an icon + label button) so it announces once instead of
	 * once per part.
	 */
	UMGDESIGNSYSTEM_API void SetChildrenAccessible(const TSharedPtr<SWidget>& Widget, bool bAccessible);

	/** True when the engine and the project both have screen-reader support on. */
	UMGDESIGNSYSTEM_API bool IsEnabled();
}
