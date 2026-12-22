// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsThemeBinding.h"
#include "Components/ComboBoxString.h"

class SBorder;
class SBox;
#include "DsDropdown.generated.h"

/**
 * A stock ComboBoxString carrying the design-system look (ds-dropdown): the
 * closed field is the 40px input well with a chevron, and the open menu is
 * an elevated card whose rows wash surface-hover on hover and soft accent
 * when selected. Options, selection API, and events are inherited unchanged.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsDropdown : public UComboBoxString
{
	GENERATED_BODY()

public:
	UDsDropdown();

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/**
	 * The closed field's value and each row of the open menu: body-1 of the
	 * theme in use, its case and slant included. The stock widget sets both in
	 * a font fixed when it was constructed, and has no case at all.
	 */
	virtual TSharedRef<SWidget> HandleGenerateWidget(TSharedPtr<FString> Item) const override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	/** Wrapper that holds the field height; updated when density changes. */
	TSharedPtr<SBox> MyHeightBox;

	/**
	 * Supplies the inherited foreground the combo's text resolves against.
	 * UComboBoxString fixes its ForegroundColor at construction, so this is the
	 * only way the selected value can follow a runtime theme swap.
	 */
	TSharedPtr<SBorder> MyForegroundHost;

	/**
	 * The closed field has no focused state of its own - the style's pressed
	 * brush only shows while the menu is opening - so the ring is what tells a
	 * controller user the dropdown is where they are.
	 */
	TSharedPtr<class SDsFocusRing> MyFocusRing;

	FDsThemeBinding ThemeBinding;
};
