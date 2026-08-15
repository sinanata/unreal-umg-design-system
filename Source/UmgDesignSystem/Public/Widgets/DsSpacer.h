// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Spacer.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsSpacer.generated.h"

/**
 * Fixed empty space, sized by a token.
 *
 * Epic's own UMG optimization guidance calls out that a Spacer is
 * significantly cheaper than a SizeBox for fixed space, which is why this
 * derives from Spacer rather than wrapping anything - and why reaching for it
 * beats padding a SizeBox around nothing.
 *
 * Prefer a DsStack's Gap where the space is *between* siblings; use this for
 * the deliberate one-off, like separating a form from its action row.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSpacer : public USpacer
{
	GENERATED_BODY()

public:
	UDsSpacer();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace Space = EDsSpace::S4;

	/** Which axis the space occupies; the other axis stays zero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsOrientation Orientation = EDsOrientation::Vertical;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetSpace(EDsSpace InSpace);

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
