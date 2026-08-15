// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/CircularThrobber.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "DsSpinner.generated.h"

/**
 * A loading spinner: accent-colored dots orbiting a circle, self-animating.
 * Size presets: 32/48px spinners plus a compact 20px inline form.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSpinner : public UCircularThrobber
{
	GENERATED_BODY()

public:
	UDsSpinner();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Medium;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsAccent Accent = EDsAccent::Primary;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetAccent(EDsAccent InAccent);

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

	FDsThemeBinding ThemeBinding;
};
