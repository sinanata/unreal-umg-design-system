// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "Styling/SlateBrush.h"
#include "DsBadge.generated.h"

class SDsPlate;
class SBox;
class STextBlock;

/**
 * A small status label: 22px tall, caption-size bold text, soft accent fill
 * (ds-badge) or solid accent fill (ds-tag), optionally pill-shaped.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsBadge : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsBadgeVariant Variant = EDsBadgeVariant::Neutral;

	/** A variant from UDsTheme::BadgeVariants, overriding Variant when set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsStyleLibrary.GetBadgeVariantOptions"))
	FName CustomVariant;

	/** Solid accent fill with on-accent ink instead of the default soft fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bSolid = false;

	/** Full pill corners (ds-tag / ds-chip) instead of radius-sm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bPill = false;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetText(FText InText);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetVariant(EDsBadgeVariant InVariant);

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

	FSlateBrush BadgeBrush;
	TSharedPtr<SBox> MyBox;
	TSharedPtr<SDsPlate> MyBorder;
	TSharedPtr<STextBlock> MyText;
	FDsThemeBinding ThemeBinding;
};
