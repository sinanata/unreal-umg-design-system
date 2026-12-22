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

	/**
	 * Keep the case the text was written in, whatever the role asks for. For
	 * words that are somebody's own - a message, a code to be copied - in a
	 * theme that sets its roles in capitals.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bAsWritten = false;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetRole(EDsTextRole InRole);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTone(EDsTextTone InTone);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetAsWritten(bool bInAsWritten);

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

	/** Whether the block behind the letters is the role's own, and so goes with it. One set by hand is left alone. */
	bool bRoleShadow = false;

	FDsThemeBinding ThemeBinding;
};
