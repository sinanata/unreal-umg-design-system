// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ComboBoxString.h"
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

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	FDelegateHandle ThemeChangedHandle;
};
