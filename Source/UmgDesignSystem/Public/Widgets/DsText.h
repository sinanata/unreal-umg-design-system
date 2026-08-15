// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/TextBlock.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "DsText.generated.h"

/**
 * A TextBlock bound to the design system's type ramp: pick a Role (H1..Caption)
 * and optionally a Tone, and font size / weight / color / tracking come from
 * the active theme.
 *
 * Wrapping defaults on, because prose should wrap; uncheck AutoWrapText for
 * single-line labels sitting next to fixed-size siblings.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsText : public UTextBlock
{
	GENERATED_BODY()

public:
	UDsText();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsTextRole Role = EDsTextRole::Body1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsTextTone Tone = EDsTextTone::Default;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetRole(EDsTextRole InRole);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTone(EDsTextTone InTone);

	/** Role and text in one call - the common case when populating a screen. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetRoleAndText(EDsTextRole InRole, FText InText);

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
