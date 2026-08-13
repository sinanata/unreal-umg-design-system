// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Slider.h"
#include "DsSlider.generated.h"

/**
 * A stock Slider carrying the design-system look: 6px pill track, 18px
 * circular thumb in text-primary so it inverts cleanly between themes
 * (ds-slider). All Slider behavior and events are inherited unchanged.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSlider : public USlider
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

	FDelegateHandle ThemeChangedHandle;
};
