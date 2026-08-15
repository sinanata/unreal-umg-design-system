// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsThemeBinding.h"
#include "Components/EditableTextBox.h"

class SBox;
#include "DsTextBox.generated.h"

/**
 * A stock EditableTextBox carrying the design-system look: a 40px recessed
 * well on the deepest surface tier that lifts to surface with an accent
 * border on focus (ds-input). HintText, password mode, and all events are
 * inherited unchanged.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsTextBox : public UEditableTextBox
{
	GENERATED_BODY()

public:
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

	/**
	 * Stable storage for the style handed to Slate. UEditableTextBox's
	 * SetWidgetStyle points the live SEditableTextBox at its ARGUMENT
	 * (&InStyle, not &WidgetStyle - UE 5.8, EditableTextBox.cpp:397), so
	 * passing a temporary leaves Slate reading a dead stack value on the
	 * next prepass.
	 *
	 * Holding the cache's shared style satisfies that: the address handed to
	 * Slate belongs to an object this widget keeps alive, and every text box
	 * in the project shares the one instance.
	 */
	TSharedPtr<const FEditableTextBoxStyle> StyleRef;

	/** Wrapper that holds the input height; updated when density changes. */
	TSharedPtr<SBox> MyHeightBox;

	FDsThemeBinding ThemeBinding;
};
