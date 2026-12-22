// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "Styling/SlateBrush.h"
#include "DsIcon.generated.h"

class SImage;

/**
 * A themed vector icon: pick a name from the 213-icon set (plus any project
 * icons), a size preset, and a tone.
 *
 * Rasterized from SVG at the exact on-screen pixel size, so icons stay crisp
 * at any DPI or UI scale.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsIcon : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon = TEXT("star");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconSize Size = EDsIconSize::MD;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconTone Tone = EDsIconTone::Default;

	/** Overrides the Size preset when greater than zero. Still density-scaled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0"))
	float CustomSize = 0.0f;

	/**
	 * What a screen reader announces. Empty means decorative - the right
	 * default, because most icons repeat a label that is already on screen.
	 * Fill it in when the icon is the only thing carrying the meaning.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIcon(FName InIcon);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIconSize(EDsIconSize InSize);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTone(EDsIconTone InTone);

	UFUNCTION(BlueprintCallable, Category = "Design System|Accessibility")
	void SetAccessibleLabel(FText InLabel);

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

	FSlateBrush IconBrush;
	TSharedPtr<SImage> MyImage;
	FDsThemeBinding ThemeBinding;
};
