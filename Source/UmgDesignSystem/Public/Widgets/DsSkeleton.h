// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsSkeleton.generated.h"

class SDsSkeleton;

/**
 * A loading placeholder in the shape of the content it stands in for.
 *
 * Shipping this matters more than it looks: a skeleton is the difference
 * between a screen that feels slow and one that feels like it is working, and
 * the only reason projects skip it is that hand-building one costs an evening.
 *
 * Swap it for the real widget when the data arrives; the shapes are sized from
 * tokens so the swap does not shift the layout.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSkeleton : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSkeletonShape Shape = EDsSkeletonShape::Line;

	/** Width in px. Zero fills the available width. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float Width = 0.0f;

	/**
	 * Height in px. Zero takes a sensible default for the shape: the body text
	 * line height for Line, a control height for Block and Circle.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float Height = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetShape(EDsSkeletonShape InShape);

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

	TSharedPtr<SDsSkeleton> MySkeleton;
	FDsThemeBinding ThemeBinding;
};
