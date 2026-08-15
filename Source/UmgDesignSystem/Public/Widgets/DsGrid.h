// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/WrapBox.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsGrid.generated.h"

/**
 * A wrapping grid whose gutters are a token.
 *
 * The layout behind the gallery's own section grid, and behind any inventory,
 * palette, or card wall: children flow left to right and wrap, with even
 * spacing that follows the theme rather than a literal typed into a slot.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsGrid : public UWrapBox
{
	GENERATED_BODY()

public:
	UDsGrid();

	/** Gutter between cells, horizontally and vertically. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace Gutter = EDsSpace::S4;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetGutter(EDsSpace InGutter);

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
