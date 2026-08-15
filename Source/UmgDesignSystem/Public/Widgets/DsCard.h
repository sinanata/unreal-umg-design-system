// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Border.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "DsCard.generated.h"

/**
 * A surface container: rounded corners, hairline border, themed fill,
 * comfortable default padding.
 *
 * It is a Border, so it takes one child - drop a VerticalBox inside for card
 * content. Padding stays yours to edit; only the background brush is themed.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsCard : public UBorder
{
	GENERATED_BODY()

public:
	UDsCard();

	/** Elevated cards sit one surface tier up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bElevated = false;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetElevated(bool bInElevated);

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
