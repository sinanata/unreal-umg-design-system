// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "Styling/SlateBrush.h"
#include "DsDivider.generated.h"

class SBox;
class SImage;

/**
 * A hairline separator in the theme's border color. Horizontal dividers
 * stretch across their slot at 1px tall; vertical ones stand 1px wide.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsDivider : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsOrientation Orientation = EDsOrientation::Horizontal;

	/** Line thickness in px. Zero takes the theme's hairline (BorderThin). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0"))
	float Thickness = 0.0f;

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

	FSlateBrush LineBrush;
	TSharedPtr<SBox> MyBox;
	TSharedPtr<SImage> MyImage;
	FDsThemeBinding ThemeBinding;
};
