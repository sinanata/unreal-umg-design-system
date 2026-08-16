// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsStyles.h"
#include "DsThemeBinding.h"
#include "DsRangeSlider.generated.h"

class SDsRangeSlider;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDsRangeChangedEvent, float, LowerValue, float, UpperValue);

/**
 * A dual-thumb slider (ds-range): 6px pill track, an accent fill spanning
 * the thumbs, two 18px circular thumbs in text-primary. Values are
 * normalized [0..1]; the lower value can never pass the upper.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsRangeSlider : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float LowerValue = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float UpperValue = 0.75f;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsRangeChangedEvent OnValuesChanged;

	/** C++ mirror of OnValuesChanged. */
	TMulticastDelegate<void(float, float)> OnValuesChangedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetValues(float InLowerValue, float InUpperValue);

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

	TSharedPtr<SDsRangeSlider> MyRangeSlider;
	FDsThemeBinding ThemeBinding;
};
