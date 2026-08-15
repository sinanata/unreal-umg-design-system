// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsThemeBinding.h"
#include "Components/MultiLineEditableTextBox.h"

class SBox;
#include "DsTextArea.generated.h"

/**
 * A stock MultiLineEditableTextBox carrying the design-system look
 * (ds-textarea): the recessed input well with uniform padding, a 96px floor
 * that grows with content, and an accent border on focus. Pair with a
 * caption label for a character counter via OnTextChanged.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsTextArea : public UMultiLineEditableTextBox
{
	GENERATED_BODY()

public:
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

	/** Wrapper that holds the multiline floor; updated when density changes. */
	TSharedPtr<SBox> MyHeightBox;

	FDsThemeBinding ThemeBinding;
};
